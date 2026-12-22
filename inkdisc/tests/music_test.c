#include "test_common.h"
#include "animation.h"
#include "button.h"
/* Inject deterministic stereo frames into the same decoder queue and consumer
 * used on DISC. A skipped or duplicated sample fails the counter checks. */
static int reads, writes, failure, read_mode, drains, level_seen, opens, closes, expected,
    config_seen;
static int simulated_read(int handle, char *out, int len) {
    assert(len == BLOCK * 8);
    reads++;
    if (read_mode == 1)
        return 0;
    if (read_mode == 2)
        return 11;
    if (read_mode == 3)
        return len + 8;
    if (reads > 2)
        return -1;
    int frames = reads == 1 ? BLOCK : 319;
    int32_t *pcm = (int32_t *)out;
    for (int i = 0; i < frames; i++) {
        int value = handle * 831 + (reads - 1) * BLOCK + i + 1;
        pcm[2 * i] = value;
        pcm[2 * i + 1] = -value;
    }
    return frames * 8;
}
int send_block(void *sink, const int32_t *pcm, unsigned frames) {
    assert(sink);
    writes++;
    if (pause_track || !volume_step) {
        for (unsigned i = 0; i < frames * 2; i++)
            assert(!pcm[i]);
        if (pause_track)
            pause_track = 0;
        else
            expected += (int)frames;
    } else
        for (unsigned i = 0; i < frames; i++) {
            assert(pcm[2 * i] == expected && pcm[2 * i + 1] == -expected);
            expected++;
        }
    if (failure == 2 && writes == 1)
        dac_choice = 6;
    if (failure == 4 && writes == 1)
        select_gain(1);
    if (failure == 3 && writes == 1)
        publish_volume(120);
    return failure == 1;
}
void wait_audio(void) { assert(read_mode == 1); }
int set_level(void *dac, int step) {
    assert(dac);
    level_seen = step;
    return 0;
}
int open_device(Output *out, int rate, int config) {
    assert(!out->pcm && !out->dac && rate > 0);
    out->pcm = out->dac = out;
    config_seen = config;
    opens++;
    return 0;
}
int close_device(Output *out, int drain) {
    if (out->pcm) {
        if (drain)
            drains++;
        closes++;
    }
    memset(out, 0, sizeof *out);
    return 0;
}
static Pipeline mock_pipeline;
static void mock_reset(void) {
    static Cell cells[CAPACITY];
    memset(&mock_pipeline, 0, sizeof mock_pipeline);
    mock_pipeline.cells = cells;
    reads = writes = opens = closes = drains = level_seen = config_seen = 0;
    failure = read_mode = cancel_track = clock_sec = play_mode = dac_choice = pause_track = 0;
    publish_volume(START_LIMIT);
    expected = 1;
}
static int mock_enqueue(int index, int rate, int offset, int next) {
    SongInfo meta = {index, rate, 16, 900, 3};
    reads = 0;
    int rc = queue_track(&mock_pipeline, simulated_read, index, meta, offset);
    if (rc != A_IDLE)
        end_marker(&mock_pipeline, rc, IN_ORDER, next);
    return rc;
}
void check_audio(void) {
    const int at[] = {1, 2, 3, 4, 10, 11, 22, 23, 36, 37, 39, 40, 41, 48, 88, 104, 119, 120};
    const int po[] = {218,210,202,196,160,156,112,110,84,83,81,80,79,72,32,16,1,0};
    for (int p = 0; p < 2; ++p) {
        select_gain(p);
        assert(attenuation(-1) == 255 && attenuation(0) == 255);
        for (unsigned i = 0; i < sizeof at / sizeof *at; ++i)
            assert(attenuation(at[i]) == po[i] + (p ? 0 : 12));
        for (int v = 0; v <= VOL_MAX; ++v) {
            assert(!v || attenuation(v) < attenuation(v - 1));
            publish_volume(v);
            int before = output_code;
            select_gain(!p);
            assert(volume_step == v && output_code == attenuation(v));
            assert(output_code == before + (!v ? 0 : p ? 12 : -12));
            select_gain(!p);
            assert(volume_step == v && output_code == attenuation(v));
            select_gain(p);
            assert(volume_step == v && output_code == before);
        }
    }
    select_gain(0);
    publish_volume(START_LIMIT);
    puts("PASS: both gain directions retain steps 0-120, mute and 6 dB difference");
    mock_reset();
    Cell *cells = mock_pipeline.cells;
    for (int i = 0; i < 4; i++) {
        cells[i].frames = 512;
        cells[i].info.rate = 44100;
        cells[i].ending = 0;
    }
    mock_pipeline.head = 4;
    assert(prime_stream(&mock_pipeline, 0, 44100));
    mock_pipeline.head = 2;
    cells[1].ending = A_END;
    assert(prime_stream(&mock_pipeline, 0, 44100));
    mock_pipeline.head = 1;
    read_mode = 1;
    assert(prime_stream(&mock_pipeline, 0, 44100));
    cancel_track = 1;
    assert(!prime_stream(&mock_pipeline, 0, 44100));
    puts("PASS: startup queue threshold, short clip, timeout and cancellation");
    assert(song_file("a.FLAC") && song_file("1.mp3") && song_file("a.WaV"));
    assert(!song_file("x.wav.txt") && !song_file("folder"));
    for (int mixed = 0; mixed < 2; mixed++) {
        mock_reset();
        assert(mock_enqueue(0, 44100, 0, 1) == A_END);
        assert(mock_enqueue(1, mixed ? 48000 : 44100, 0, -1) == A_END);
        assert(consume_queue(&mock_pipeline, 2) == A_END);
        assert(expected == 1663 && opens == 1 + mixed && drains == opens && closes == opens &&
               playing_index == 1);
    }
    mock_reset();
    mock_enqueue(0, 610, 1, -1);
    expected = 611;
    assert(consume_queue(&mock_pipeline, 1) == A_END && expected == 832 && clock_sec == 1);
    mock_reset();
    pause_track = 1;
    mock_enqueue(0, 44100, 0, -1);
    assert(consume_queue(&mock_pipeline, 1) == A_END && writes == 3 && expected == 832);
    mock_reset();
    publish_volume(0);
    mock_enqueue(0, 44100, 0, -1);
    assert(consume_queue(&mock_pipeline, 1) == A_END && level_seen == 255 && expected == 832);
    mock_reset();
    failure = 1;
    mock_enqueue(0, 44100, 0, -1);
    assert(consume_queue(&mock_pipeline, 1) == A_OUTPUT && !drains && closes == 1);
    mock_reset();
    failure = 4;
    publish_volume(70);
    assert(output_code == 62);
    mock_enqueue(0, 44100, 0, -1);
    assert(consume_queue(&mock_pipeline, 1) == A_END && volume_step == 70 && level_seen == 50);
    assert(expected == 832 && opens == 1 && closes == 1 && drains == 1);
    select_gain(0);
    mock_reset();
    failure = 3;
    high_gain = 1;
    mock_enqueue(0, 44100, 0, -1);
    assert(consume_queue(&mock_pipeline, 1) == A_END && level_seen == 0 && expected == 832);
    assert(opens == 1 && drains == 1 && closes == 1);
    high_gain = 0;
    mock_reset();
    failure = 2;
    mock_enqueue(0, 44100, 0, -1);
    assert(consume_queue(&mock_pipeline, 1) == A_END && config_seen == 6 && opens == 2 &&
           closes == 2);
    mock_reset();
    mock_enqueue(0, 44100, 0, 1);
    play_mode = REPEAT_ONE;
    assert(consume_queue(&mock_pipeline, 2) == A_REQUEUE && redirect_index == 0);
    for (int i = 1; i <= 3; i++) {
        mock_reset();
        read_mode = i;
        assert(mock_enqueue(0, 44100, 0, -1) == A_FILE);
        assert(consume_queue(&mock_pipeline, 1) == A_FILE && !writes);
        if (i == 1)
            assert(reads == 21);
    }
    mock_reset();
    cancel_track = 1;
    assert(mock_enqueue(0, 44100, 0, -1) == A_IDLE && !reads);
    uint32_t seed = 1;
    assert(next_song(2, 3, IN_ORDER, &seed) == -1);
    assert(next_song(2, 3, REPEAT_ONE, &seed) == 2);
    assert(next_song(2, 3, REPEAT_LIST, &seed) == 0);
    assert(next_song(0, 1, RANDOM_TRACK, &seed) == 0);
    for (int i = 0; i < 99; i++)
        assert(next_song(i % 4, 4, RANDOM_TRACK, &seed) != i % 4);
    SongInfo m = {0, 44100, 16, 0, 0};
    complete_info(&m, 7200000, 180000, 320000, NULL);
    assert(m.kbps == 320 && m.seconds == 180);
    complete_info(&m, 7200000, 180, 320, NULL);
    assert(m.kbps == 320 && m.seconds == 180);
    unsigned char flac[42] = {'f', 'L', 'a', 'C', 0, 0, 0, 34};
    flac[18] = 10;
    flac[19] = 196;
    flac[20] = 66;
    flac[21] = 240;
    flac[23] = 1;
    flac[24] = 88;
    flac[25] = 136;
    FILE *fp = fopen("test_header.tmp", "wb+");
    assert(fp);
    assert(fwrite(flac, 1, 42, fp) == 42);
    rewind(fp);
    assert(header_seconds(fp, 44100, &m.bits) == 2 && m.bits == 16);
    fclose(fp);
    remove("test_header.tmp");
    audio_stop();
    puts("PASS: exact stereo boundary, rate change, seek, mute, failures, shuffle, filter restart "
         "and metadata");
}

void check_migration(void) {
    char saved[CAP];
    strcpy(saved, store);
    strcpy(store, "test-migration");
    assert(!_mkdir(store));
    for (int v = 0; v <= 120; ++v) {
        assert(write_setting("sound_v1", (unsigned)v, 106));
        load_audio_settings();
        int legacy = !v ? 255 : v <= 88 ? 152 - v : 2 * (120 - v);
        assert(!high_gain && play_mode == 2 && dac_choice == 26);
        assert(volume_step <= v && output_code >= legacy && output_code >= 104);
    }
    for (int p = 0; p < 4; ++p) {
        /* Both legacy jack values must yield the same playback settings. */
        unsigned old = 106u | (unsigned)(p << 7);
        assert(write_setting("sound_v2", 120, old));
        load_audio_settings();
        assert(high_gain == (p & 1) && play_mode == 2 && dac_choice == 26);
        assert(output_code == 104 && volume_step == (high_gain ? 26 : 32));
        publish_volume(17);
        mark_audio_settings();
        save_audio_settings();
        unsigned step, packed;
        assert(read_setting("sound_v2", &step, &packed) && step == 17 && packed == (old & 255u));
        load_audio_settings();
        assert(volume_step == 17 && high_gain == (p & 1));
    }
    assert(write_setting("sound_v2", 120, 512));
    load_audio_settings();
    assert(volume_step == START_LIMIT && !high_gain && !dac_choice && !play_mode);
    assert(!remove("test-migration/sound_v1"));
    assert(!remove("test-migration/sound_v2"));
    assert(!_rmdir(store));
    strcpy(store, saved);
    puts("PASS: legacy migration, all launch ceilings and invalid profile fallback");
}
void check_music(void) {
    assert(view == TEXT && current == 1 && !english);
    tap(180, 180);
    tap(181, 289);
    assert(view == SONGS && ntracks == 5);
    render("songs.raw");
    turn(1);
    assert(offset_song == 1); /* The final four of five entries fill the window. */
    turn(-1);
    assert(offset_song == 0);
    tap(140, 162);
    assert(view == PLAYER && list_count == 4 && position_song == 0);
    clock_sec = 83;
    render("music.raw");
    tap(182, 145);
    assert(clock_sec == 131);
    audio_toggle();
    assert(pause_track);
    assert(scrub_begin(86, 146));
    scrub_end(180, 1);
    assert(clock_sec == 129 && audio_state() == A_PAUSE);
    audio_toggle();
    transport = A_PLAY;
    assert(scrub_begin(180, 150));
    scrub_end(305, 0);
    assert(clock_sec == 129);
    tap(230, 301);
    assert(view == SOUND);
    publish_volume(70);
    tap(170, 222);
    assert(view == GAIN);
    render("gain-zh.raw");
    tap(247, 195);
    assert(!high_gain && volume_step == 70 && output_code == 62);
    tap(249, 123);
    assert(high_gain && volume_step == 70 && output_code == 50);
    tap(111, 123);
    assert(!high_gain && volume_step == 70 && output_code == 62);
    tap(249, 123);
    assert(high_gain && volume_step == 70 && output_code == 50);
    english = 1;
    theme = 1;
    render("gain-en.raw");
    tap(180, 304);
    assert(view == SOUND);
    render("sound-en.raw");
    save_audio_settings();
    select_gain(0);
    load_audio_settings();
    assert(high_gain && volume_step == 26 && output_code == 104);
    tap(170, 222);
    tap(113, 195);
    assert(high_gain && volume_step == 26);
    tap(111, 123);
    assert(!high_gain && volume_step == 26 && output_code == 116);
    tap(180, 304);
    english = theme = 0;
    tap(170, 97);
    assert(play_mode == REPEAT_ONE);
    tap(170, 97);
    assert(play_mode == REPEAT_LIST);
    tap(172, 128);
    assert(dac_choice == 1);
    tap(172, 175);
    assert(view == FILTERS);
    tap(250, 103);
    assert(view == SOUND && dac_choice == 9);
    render("sound.raw");
    tap(170, 175);
    english = 1;
    theme = 1;
    render("filter-en.raw");
    const char *expected_names[6][2] = {
        {"短延迟陡降", "FAST_LL"},
        {"短延时缓降", "SLOW_LL"},
        {"缓降", "SLOW_PC"},
        {"陡降", "FAST_PC"},
        {"参考超级缓降", "NON_OS"},
        {"参考短延时陡降", "Wideband_FF"}};
    for (int lang = 0; lang < 2; ++lang) {
        english = lang;
        for (int i = 0; i < 6; ++i) {
            const char *name = filter_name(i);
            assert(!strcmp(name, expected_names[i][lang]));
            size_set(16);
            int width = 0;
            Pos p = 0, n = (Pos)strlen(name);
            while (p < n)
                width += advance(utf8((const Byte *)name, n, &p));
            assert(width <= 121);
            tap(110 + 140 * (i % 2), 103 + 56 * (i / 2));
            assert(view == SOUND && dac_choice == (i + 1) * 4 + 1);
            assert(!strcmp(filter_name((dac_choice >> 2) - 1), name));
            tap(170, 175);
        }
    }
    puts("PASS: 12 exact filter labels, text widths, SDK slot order, DRE preservation");
    english = 0;
    theme = 0;
    render("filter-zh.raw");
    tap(180, 306);
    render("sound-zh.raw");
    tap(170, 175);
    english = 1;
    theme = 1;
    render("filter-en.raw");
    tap(180, 306);
    assert(view == SOUND);
    tap(170, 128);
    assert(dac_choice == 26);
    publish_volume(115);
    mark_audio_settings();
    music_poll(900);
    load_audio_settings();
    assert(volume_step == START_LIMIT && play_mode == REPEAT_LIST && dac_choice == 26);
    publish_volume(17);
    mark_audio_settings();
    save_audio_settings();
    load_audio_settings();
    assert(volume_step == 17);
    tap(180, 254);
    assert(!dac_choice);
    tap(170, 96);
    assert(play_mode == RANDOM_TRACK);
    tap(170, 96);
    assert(play_mode == IN_ORDER);
    publish_volume(48);
    mark_audio_settings();
    save_audio_settings();
    tap(180, 305);
    assert(view == PLAYER);
    english = 0;
    theme = 0;
    tap(229, 45);
    tap(138, 118);
    assert(view == SONGS && strcmp(music_dir, album_dir) && audio_state() == A_PLAY);
    tap(180, 323);
    tap(229, 45);
    assert(view == PLAYER);
    tap(278, 188);
    assert(position_song == 1);
    tap(82, 188);
    assert(position_song == 0);
    tap(180, 188);
    assert(pause_track);
    tap(180, 188);
    assert(!pause_track);
    tap(130, 45);
    assert(view == MENU);
    tap(180, 245);
    assert(view == PAGE_JUMP && audio_live(audio_state()));
    motion_reset();
    motion_frame(1000);
    button_down(92, 121, 1010);
    motion_frame(1070);
    button_up(92, 121, 1, 1080);
    motion_frame(1090);
    assert(view == PAGE_JUMP && current == 1);
    int old_pause = pause_track;
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(view == PAGE_JUMP && pause_track != old_pause);
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(pause_track == old_pause && current == 1);
    tap(132, 310);
    tap(260, 290);
    assert(view == TEXT && current == 1);
    handle_key(DISC_HW_KEY_VOLUME_UP, 1);
    assert(current == 1 && volume_step == 49);
    motion_reset();
    motion_frame(1200);
    tap(291, 160);
    assert(current == 2);
    motion_frame(1220);
    assert(motion_busy());
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(pause_track != old_pause);
    motion_frame(1300);
    handle_key(DISC_HW_KEY_PLAY, 1);
    motion_frame(1450);
    assert(!motion_busy() && current == 2 && pause_track == old_pause);
    tap(51, 160);
    assert(current == 1);
    activity();
    sim_time += 120001;
    check_idle(1);
    assert(asleep && audio_state() == A_PLAY);
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(asleep && pause_track);
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(!pause_track);
    handle_key(DISC_HW_KEY_VOLUME_DOWN, 1);
    assert(volume_step == 48);
    playing_index = 1;
    music_poll(50);
    assert(position_song == 1 && audio_state() == A_PLAY && asleep);
    handle_key(DISC_HW_KEY_POWER, 1);
    sim_time += 200;
    accept_touch(0);
    assert(!asleep && view == TEXT && current == 1);
    music_poll(1200);
    tap(180, 180);
    tap(181, 289);
    assert(view == PLAYER);
    english = 1;
    theme = 1;
    clock_sec = 126;
    render("music-en.raw");
    tap(229, 45);
    render("songs-en.raw");
    check_song_scroll();
    tap(229, 45);
    english = 0;
    theme = 0;
    for (int i = 0; i < 130; i++)
        tap(277, 252);
    assert(volume_step == VOL_MAX);
    render("full-level.raw");
    publish_volume(103);
    handle_key(DISC_HW_KEY_VOLUME_UP, 2);
    assert(volume_step == 104);
    handle_key(DISC_HW_KEY_VOLUME_UP, 2);
    assert(volume_step == 104);
    handle_key(DISC_HW_KEY_VOLUME_UP, 1);
    assert(volume_step == 105);
    handle_key(DISC_HW_KEY_VOLUME_DOWN, 2);
    assert(volume_step == 104);
    publish_volume(120);
    mark_audio_settings();
    save_audio_settings();
    load_audio_settings();
    assert(volume_step == START_LIMIT);
    publish_volume(120);
    puts("PASS: 120 levels, High unity at 120, repeat guard at 104, startup ceiling 32");
    for (int i = 0; i < 130; i++)
        tap(82, 252);
    assert(volume_step == 0);
    publish_volume(48);
    play_index(list_count - 1);
    transport = A_END;
    music_poll(100);
    assert(audio_state() == A_END);
    tap(180, 188);
    assert(audio_state() == A_PLAY);
    transport = A_CODEC;
    music_poll(50);
    assert(audio_state() == A_CODEC);
    render("error.raw");
    tap(130, 302);
    assert(audio_state() == A_IDLE);
    tap(130, 45);
    tap(260, 290);
    assert(view == TEXT && current == 1);
    music_exit();
    puts("PASS: player navigation, folder snapshot, keys, sleep, auto-next, end of list, stop and "
         "return");
}
