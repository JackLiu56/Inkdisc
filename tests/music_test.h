/* Exercise the production decode loop with deterministic PCM and fault injection. */
static int reads, writes, failure, read_mode, drains, level_seen;
static int simulated_read(int handle, char *out, int len) {
    assert(handle == 7 && len == 4096);
    reads++;
    memset(out, 0x24, (size_t)len);
    if (read_mode == 1)
        return 0;
    if (read_mode == 2)
        return 11;
    if (read_mode == 3)
        return len + 8;
    return reads > 2 ? -1 : len;
}
static int send_block(void *sink, const int32_t *samples, unsigned frames) {
    (void)sink;
    assert(frames == BLOCK);
    writes++;
    if (pause_track || !volume_step) {
        for (unsigned i = 0; i < frames * 2; i++)
            assert(!samples[i]);
        if (pause_track) {
            assert(reads == 0);
            pause_track = 0;
        }
    } else
        assert(samples[0] == 0x24242424);
    return failure;
}
static void retry_later(void) {}
static int drain_song(void *sink) {
    (void)sink;
    drains++;
    return 0;
}
static int set_level(void *dac, int step) {
    (void)dac;
    level_seen = step;
    return 0;
}
static int simulate(int mode) {
    read_mode = mode;
    reads = writes = drains = clock_sec = 0;
    return stream_song(simulated_read, 7, NULL, NULL, 1024);
}
static void check_audio(void) {
    assert(attenuation(0) == 255 && attenuation(6) == 104 && attenuation(VOL_MAX) == 32);
    for (int i = 1; i <= VOL_MAX; i++)
        assert(attenuation(i) < attenuation(i - 1));
    assert(song_file("a.FLAC") && song_file("1.mp3") && song_file("a.WaV"));
    assert(!song_file("x.wav.txt") && !song_file("folder"));
    audio_start("mock");
    pause_track = 1;
    assert(simulate(0) == A_END && clock_sec == 1 && writes == 3 && drains == 1);
    volume_step = 0;
    assert(simulate(0) == A_END && level_seen == 0);
    volume_step = 6;
    assert(simulate(1) == A_FILE && reads == 21);
    assert(simulate(2) == A_FILE && !writes);
    assert(simulate(3) == A_FILE && !writes);
    failure = 1;
    assert(simulate(0) == A_OUTPUT);
    failure = 0;
    audio_stop();
    assert(simulate(0) == A_IDLE && !reads);
    puts("PASS: PCM loop, pause silence, mute, level curve, EOF, decode errors and output failure");
}
static void check_music(void) {
    assert(view == TEXT && current == 1 && !english);
    tap(180, 180);
    tap(181, 289);
    assert(view == SONGS && ntracks == 5);
    render("songs.raw");
    turn(1);
    assert(offset_song == 4);
    turn(-1);
    assert(offset_song == 0);
    tap(140, 162);
    assert(view == PLAYER && list_count == 4 && position_song == 0);
    clock_sec = 83;
    render("music.raw");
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
    tap(260, 290);
    assert(view == TEXT && current == 1);
    handle_key(DISC_HW_KEY_VOLUME_UP, 1);
    assert(current == 1 && volume_step == 7);
    tap(291, 160);
    assert(current == 2);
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
    assert(volume_step == 6);
    transport = A_END;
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
    tap(229, 45);
    english = 0;
    theme = 0;
    for (int i = 0; i < 40; i++)
        tap(277, 252);
    assert(volume_step == VOL_MAX);
    for (int i = 0; i < 40; i++)
        tap(82, 252);
    assert(volume_step == 0);
    volume_step = 6;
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
    tap(180, 310);
    assert(audio_state() == A_IDLE);
    tap(130, 45);
    tap(260, 290);
    assert(view == TEXT && current == 1);
    music_exit();
    puts("PASS: player navigation, folder snapshot, keys, sleep, auto-next, end of list, stop and "
         "return");
}
