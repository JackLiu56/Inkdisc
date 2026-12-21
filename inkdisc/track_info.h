/* Prefer the exact sample count when a FLAC or PCM WAV header supplies it.
   The SDK does not specify units for bitRate and duration. */
#ifndef INK_TRACK_INFO_H
#define INK_TRACK_INFO_H
static unsigned little32(const unsigned char *b) {
    return b[0] | ((unsigned)b[1] << 8) | ((unsigned)b[2] << 16) | ((unsigned)b[3] << 24);
}
static int header_seconds(FILE *f, int rate, int *bits) {
    unsigned char b[42];
    if (!f || rate <= 0 || fread(b, 1, 12, f) != 12)
        return 0;
    uint64_t frames = 0;
    if (!memcmp(b, "fLaC", 4) && (b[4] & 127) == 0 && b[7] == 34) {
        if (fread(b + 12, 1, 30, f) != 30)
            return 0;
        unsigned sr = ((unsigned)b[18] << 12) | ((unsigned)b[19] << 4) | (b[20] >> 4);
        if (sr != (unsigned)rate)
            return 0;
        *bits = 1 + ((b[20] & 1) << 4) + (b[21] >> 4);
        frames = b[21] & 15;
        for (int k = 22; k <= 25; k++)
            frames = frames * 256 + b[k];
    } else if (!memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WAVE", 4)) {
        unsigned align = 0;
        for (int i = 0; i < 128 && fread(b, 1, 8, f) == 8; i++) {
            unsigned size = little32(b + 4);
            if (size > 0x7ffffffdu)
                break;
            if (!memcmp(b, "fmt ", 4) && size >= 16) {
                if (fread(b, 1, 16, f) != 16 || little32(b + 4) != (unsigned)rate)
                    return 0;
                unsigned fmt = b[0] + 256u * b[1];
                if (fmt != 1 && fmt != 3 && fmt != 65534)
                    return 0;
                align = b[12] + 256u * b[13];
                *bits = b[14] + 256 * b[15];
                size -= 16;
            } else if (!memcmp(b, "data", 4) && align) {
                frames = size / align;
                break;
            }
            if (fseek(f, (long)(size + (size & 1)), SEEK_CUR))
                break;
        }
    }
    if (!frames || frames > (uint64_t)rate * 604800)
        return 0;
    return (int)((frames + rate - 1) / rate);
}
static void complete_info(SongInfo *m, int64_t bytes, int raw_time, int raw_rate, FILE *f) {
    m->seconds = header_seconds(f, m->rate, &m->bits);
    int kbps = raw_rate > 32000 ? raw_rate / 1000 : raw_rate;
    if (kbps < 1 || kbps > 64000)
        kbps = 0;
    double guess = bytes > 0 && kbps ? bytes * 0.008 / kbps : 0;
    if (!m->seconds && raw_time > 0) {
        double t = raw_time;
        if (guess > 0) {
            if (fabs(t / 1000 - guess) < fabs(t - guess))
                t /= 1000;
            if (t < guess / 5 || t > guess * 5)
                t = guess;
        } else if (t >= 10000)
            t /= 1000;
        if (t >= 0.5 && t <= 604800)
            m->seconds = (int)(t + 0.5);
    }
    if (!m->seconds && guess >= 0.5 && guess <= 604800)
        m->seconds = (int)(guess + 0.5);
    if (m->seconds && bytes > 0) {
        double avg = bytes * 0.008 / m->seconds;
        if (avg > 0 && avg <= 64000 && (!kbps || kbps > avg * 4 || kbps < avg / 4))
            kbps = (int)(avg + 0.5);
    }
    if (m->bits < 1 || m->bits > 64)
        m->bits = 0;
    m->kbps = kbps;
}
#endif
