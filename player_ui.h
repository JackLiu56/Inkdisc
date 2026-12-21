/* Sound and transport controls for the 360-pixel circular display. */
#ifndef INK_PLAYER_UI_H
#define INK_PLAYER_UI_H
static const char *mode_name(int m) {
    switch (m) {
    case REPEAT_ONE:
        return UI("单曲循环", "Repeat one");
    case REPEAT_LIST:
        return UI("列表循环", "Repeat all");
    case RANDOM_TRACK:
        return UI("随机播放", "Shuffle");
    default:
        return UI("顺序播放", "In order");
    }
}
static const char *filter_name(int f) {
    switch (f) {
    case 0:
        return UI("短延迟陡降", "FAST_LL");
    case 1:
        return UI("短延时缓降", "SLOW_LL");
    case 2:
        return UI("缓降", "SLOW_PC");
    case 3:
        return UI("陡降", "FAST_PC");
    case 4:
        return UI("参考超级缓降", "NON_OS");
    case 5:
        return UI("参考短延时陡降", "Wideband_FF");
    default:
        return UI("默认", "Default");
    }
}
static void pill(int x, int y, int w, int h, const char *txt, int px, int active) {
    box(x - w / 2, y - h / 2, w, h, h / 2, active ? t.accent : t.tile);
    label(txt, x, y, px, w - 10, 1, active ? t.bg : t.accent);
}
static void sound_tap(int x, int y) {
    int config = READ_AUDIO(dac_choice);
    update = 1;
    if (view == GAIN) {
        if (y >= 278 && y <= 333 && abs(x - 180) < 75) {
            view = SOUND;
            return;
        }
        if (abs(x - 113) > 60 && abs(x - 247) > 60)
            return;
        if (abs(y - 106) <= 25)
            select_profile(x > 180, balanced);
        else if (abs(y - 195) <= 25)
            select_profile(high_gain, x > 180);
        else
            return;
        mark_audio_settings();
        return;
    }
    if (view == FILTERS) {
        if (y > 267 && y < 337 && abs(x - 180) < 88) {
            view = SOUND;
            return;
        }
        for (int i = 0; i < 6; i++) {
            int cx = 110 + 140 * (i % 2), cy = 103 + 56 * (i / 2);
            if (abs(x - cx) <= 66 && abs(y - cy) <= 25) {
                SEND_AUDIO(dac_choice, ((i + 1) << 2) | (config & 3));
                mark_audio_settings();
                view = SOUND;
                return;
            }
        }
        return;
    }
    if (abs(x - 180) > 146)
        return;
    if (y >= 60 && y <= 102) {
        SEND_AUDIO(play_mode, (READ_AUDIO(play_mode) + 1) % 4);
    } else if (y >= 107 && y <= 149) {
        int val = config & 3;
        SEND_AUDIO(dac_choice, (config & ~3) | ((val + 1) % 3));
    } else if (y >= 154 && y <= 196) {
        view = FILTERS;
        return;
    } else if (y >= 201 && y <= 243) {
        view = GAIN;
        return;
    } else if (y >= 246 && y <= 278 && abs(x - 180) < 114) {
        SEND_AUDIO(dac_choice, 0);
    } else if (y >= 281 && y <= 343 && abs(x - 180) < 85) {
        view = PLAYER;
        return;
    } else
        return;
    mark_audio_settings();
}
static void paint_sound(void) {
    int cfg = READ_AUDIO(dac_choice), f = (cfg >> 2) - 1, d = cfg & 3;
    if (view == FILTERS) {
        middle(UI("数字滤波器", "DAC filter"), 46, 21, 184, t.fg);
        for (int i = 0; i < 6; i++)
            pill(110 + 140 * (i % 2), 103 + 56 * (i / 2), 131, 46, filter_name(i), 16, f == i);
        middle(UI("切换时声音会短暂停顿", "Brief pause on change"), 260, 14, 236, t.muted);
        pill(180, 304, 116, 39, UI("返回", "Back"), 17, 0);
        return;
    }
    char profile[64];
    if (view == GAIN) {
        middle(UI("数字增益", "Digital gain"), 48, 21, 194, t.fg);
        pill(113, 106, 116, 46, UI("低增益", "Low"), 18, !high_gain);
        pill(247, 106, 116, 46, UI("高增益", "High"), 18, high_gain);
        middle(UI("耳机接口 · 手动选择", "Jack · manual"), 154, 16, 252, t.muted);
        pill(113, 195, 116, 46, "3.5 mm", 18, !balanced);
        pill(247, 195, 116, 46, "4.4 mm", 18, balanced);
        snprintf(profile, sizeof profile, UI("音量  %d / 120", "Vol  %d / 120"), READ_AUDIO(volume_step));
        middle(profile, 241, 16, 245, t.fg);
        middle(UI("切换时自动限制音量", "Level protected on change"), 263, 14, 245, t.muted);
        pill(180, 304, 116, 39, UI("返回", "Back"), 17, 0);
        return;
    }
    snprintf(profile, sizeof profile, "%s · %s", high_gain ? UI("高", "High") : UI("低", "Low"),
             balanced ? "4.4" : "3.5");
    middle(UI("声音设置", "Sound"), 36, 21, 176, t.fg);
    const char *left[] = {UI("播放模式", "Order"), "DRE", UI("滤波器", "Filter"), UI("增益", "Gain")};
    const char *right[] = {mode_name(READ_AUDIO(play_mode)),
                           d == 1   ? UI("关", "Off")
                           : d == 2 ? UI("开", "On")
                                    : UI("默认", "Default"),
                           filter_name(f), profile};
    for (int i = 0; i < 4; i++) {
        int cy = 81 + i * 47;
        box(52, cy - 20, 256, 40, 20, t.tile);
        label(left[i], 71, cy, 17, 84, 0, t.fg);
        label(right[i], 219, cy, 16, 128, 1, t.accent);
        arrow(289, cy, 1, t.accent);
    }
    middle(UI("恢复 DAC 默认设置", "Reset DAC defaults"), 260, 16, 209, t.accent);
    if (!audio_saved)
        middle(UI("未保存", "Not saved"), 278, 14, 185, t.fg);
    else if (audio_state() == A_CONFIG)
        middle(UI("设置失败", "DAC error"), 278, 14, 185, t.fg);
    pill(180, 310, 123, 39, UI("返回", "Back"), 17, 0);
}
static void paint_player(void) {
    char s[112], name[256], depth[26] = "", bitrate[26] = "";
    music_header(UI("选歌", "Files"));
    int state = audio_state(), sec = READ_AUDIO(clock_sec), rate = READ_AUDIO(sample_rate),
        bits = READ_AUDIO(track_bits), kbps = READ_AUDIO(track_kbps),
        duration = READ_AUDIO(duration_sec), vol = READ_AUDIO(volume_step);
    strcpy(name, playlist[position_song].name);
    char *ext = strrchr(name, '.');
    if (ext)
        *ext++ = 0;
    middle(name, 82, 20, 254, t.fg);
    if (bits)
        snprintf(depth, sizeof depth, "  ·  %d bit", bits);
    if (kbps)
        snprintf(bitrate, sizeof bitrate, "  ·  %d kbps", kbps);
    if (rate)
        snprintf(s, sizeof s, "%d Hz%s%s", rate, depth, bitrate);
    else
        snprintf(s, sizeof s, "%s   ·   %d / %d", ext ? ext : "", position_song + 1, list_count);
    middle(s, 106, 14, 286, t.muted);
    int live = state == A_PLAY || state == A_PAUSE;
    if (live && duration > 0) {
        if (scrub_x >= 0)
            sec = seek_second(scrub_x, duration);
        snprintf(s, sizeof s, "%02d:%02d", sec / 60, sec % 60);
        label(s, 78, 129, 14, 72, 1, t.fg);
        snprintf(s, sizeof s, "%02d:%02d", duration / 60, duration % 60);
        label(s, 282, 129, 14, 72, 1, t.fg);
        middle(state == A_PAUSE ? play_status(state) : mode_name(READ_AUDIO(play_mode)), 129, 14,
               120, t.accent);
        int px = sec >= duration ? 250 : (int)((int64_t)sec * 250 / duration);
        box(55, 145, 250, 5, 2, t.rule);
        if (px)
            box(55, 145, px, 5, 2, t.accent);
        int radius = scrub_x >= 0 ? 9 : 6;
        box(55 + px - radius, 147 - radius, radius * 2, radius * 2, radius, t.accent);
    } else {
        if (live || state == A_SEEK)
            snprintf(s, sizeof s, "%s   %02d:%02d", play_status(state), sec / 60, sec % 60);
        else
            snprintf(s, sizeof s, "%s", play_status(state));
        middle(s, 137, 16, 298, t.accent);
    }
    int show_pause = audio_live(state) && !READ_AUDIO(pause_track);
    pill(81, 190, 82, 44, UI("上一首", "Prev"), 17, 0);
    pill(180, 190, 100, 51, show_pause ? UI("暂停", "Pause") : UI("播放", "Play"), 19, 1);
    pill(279, 190, 82, 44, UI("下一首", "Next"), 17, 0);
    pill(82, 246, 57, 43, "−", 25, 0);
    pill(278, 246, 57, 43, "+", 25, 0);
    snprintf(s, sizeof s, UI("音量 %d / %d", "Vol %d / %d"), vol, VOL_MAX);
    int extended = vol > OLD_CEILING_STEP;
    middle(s, 231, 16, 134, extended ? t.accent : t.fg);
    int code = attenuation(vol);
    const char *gain = high_gain ? UI("高", "High") : UI("低", "Low");
    if (vol)
        snprintf(s, sizeof s, "%s  %s%d%s dB", gain, code ? "-" : "", code / 2, code & 1 ? ".5" : "");
    else
        snprintf(s, sizeof s, UI("%s  静音", "%s  Mute"), gain);
    middle(s, 250, 14, 129, extended ? t.accent : t.muted);
    int bar_y = 263;
    box(120, bar_y, 120, 5, 2, t.rule);
    if (vol)
        box(120, bar_y, vol, 5, 2, t.accent);
    pill(131, 302, 88, 42, UI("停止", "Stop"), 17, 0);
    pill(229, 302, 88, 42, UI("设置", "Sound"), 17, 0);
}
#endif
