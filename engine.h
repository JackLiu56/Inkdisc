/* Single-producer, single-consumer PCM queue. A cell belongs to one thread until
 * its release store. The decoder may prepare the next file while output runs. */
#ifndef INK_ENGINE_H
#define INK_ENGINE_H
#define VOL_MAX 120
#define START_LIMIT 32
#define OLD_CEILING_STEP 104
#define BLOCK 512
#define CAPACITY 256
enum AudioState {
    A_IDLE,
    A_OPEN,
    A_PLAY,
    A_PAUSE,
    A_END,
    A_CODEC,
    A_FILE,
    A_OUTPUT,
    A_THREAD,
    A_SEEK,
    A_REQUEUE,
    A_CONFIG
};
enum Order { IN_ORDER, REPEAT_ONE, REPEAT_LIST, RANDOM_TRACK };
static int transport, cancel_track, pause_track, clock_sec, sample_rate, volume_step = START_LIMIT;
static int duration_sec, track_bits, track_kbps, playing_index, play_mode, dac_choice,
    redirect_index;
/* Only the UI edits the profile. Publish the final DAC code as a single
 * atomic value so an output thread never sees half of a profile change. */
static int high_gain, balanced, output_code = 104;
static int curve_code(int step, int high, int bal) {
    if (step <= 0)
        return 255;
    if (step > VOL_MAX)
        step = VOL_MAX;
    int code;
    if (step <= 3)
        code = 226 - 8 * step;
    else if (step <= 10)
        code = 220 - 6 * step;
    else if (step <= 22)
        code = 200 - 4 * step;
    else if (step <= 36)
        code = 156 - 2 * step;
    else
        code = 120 - step;
    if (bal && step < 40)
        code += step <= 36 ? 4 : 40 - step;
    return code + (high ? 0 : 12);
}
static int attenuation(int step) { return curve_code(step, high_gain, balanced); }
static void publish_volume(int step) {
    step = step < 0 ? 0 : step > VOL_MAX ? VOL_MAX : step;
    SEND_AUDIO(volume_step, step);
    SEND_AUDIO(output_code, attenuation(step));
}
static int safe_step(int step, int minimum_attenuation) {
    while (step > 0 && attenuation(step) < minimum_attenuation)
        --step;
    return step;
}
static void select_profile(int high, int bal) {
    int old = READ_AUDIO(output_code);
    high_gain = high;
    balanced = bal;
    publish_volume(safe_step(READ_AUDIO(volume_step), old));
}
static int audio_live(int state) {
    return state == A_OPEN || state == A_PLAY || state == A_PAUSE || state == A_SEEK;
}
static int audio_state(void) { return READ_AUDIO(transport); }
static void audio_toggle(void) {
    if (audio_live(audio_state()))
        SEND_AUDIO(pause_track, !READ_AUDIO(pause_track));
}
static int next_song(int current, int count, int mode, uint32_t *seed) {
    if (count < 1)
        return -1;
    if (mode == REPEAT_ONE)
        return current;
    if (mode == RANDOM_TRACK && count > 1) {
        *seed = *seed * 1664525u + 1013904223u;
        return (current + 1 + (int)((*seed >> 8) % (unsigned)(count - 1))) % count;
    }
    if (current + 1 < count)
        return current + 1;
    return mode == IN_ORDER ? -1 : 0;
}
typedef struct {
    int index, rate, bits, kbps, seconds;
} SongInfo;
typedef struct {
    SongInfo info;
    int frames, first, offset, ending, order, next;
    int32_t data[BLOCK * 2];
} Cell;
typedef struct {
    Cell *cells;
    int head, tail, initial, skip;
    uint32_t seed;
} Pipeline;
typedef struct {
    void *pcm, *dac;
    int rate, config, level;
} Output;
typedef int (*ReadBlock)(int, char *, int);
static int open_device(Output *out, int rate, int config);
static int close_device(Output *out, int drain);
static int set_level(void *dac, int code);
static int send_block(void *pcm, const int32_t *data, unsigned frames);
static void wait_audio(void);
static int queue_next(int n) { return (n + 1) % CAPACITY; }
static Cell *reserve_slot(Pipeline *pipe) {
    int head = READ_AUDIO(pipe->head);
    while (!READ_AUDIO(cancel_track)) {
        if (queue_next(head) != READ_AUDIO(pipe->tail))
            return &pipe->cells[head];
        wait_audio();
    }
    return NULL;
}
static void publish(Pipeline *pipe) { SEND_AUDIO(pipe->head, queue_next(READ_AUDIO(pipe->head))); }
static void end_marker(Pipeline *pipe, int state, int order, int next) {
    Cell *c = reserve_slot(pipe);
    if (!c)
        return;
    c->ending = state;
    c->order = order;
    c->next = next;
    publish(pipe);
}
/* AudioCodecSeek's time unit is unspecified in the SDK. Decode and discard
 * stereo frames instead of guessing. The UI can cancel between reads. */
static int queue_track(Pipeline *pipe, ReadBlock read_block, int handle, SongInfo meta,
                       int offset) {
    int retries = 0, first = 1;
    int64_t skip = (int64_t)offset * meta.rate;
    for (;;) {
        Cell *c = reserve_slot(pipe);
        if (!c)
            return A_IDLE;
        int bytes = read_block(handle, (char *)c->data, (int)sizeof c->data);
        if (bytes == 0 && ++retries <= 20) {
            for (int i = 0; i < 5; i++) wait_audio();
            continue;
        }
        if (bytes == -1 && !first)
            return A_END;
        if (bytes <= 0 || bytes > (int)sizeof c->data || bytes % 8)
            return A_FILE;
        retries = 0;
        int n = bytes / 8;
        if (skip >= n) {
            skip -= n;
            continue;
        }
        if (skip) {
            n -= (int)skip;
            memmove(c->data, c->data + 2 * (int)skip, (size_t)n * 8);
            skip = 0;
        }
        c->info = meta;
        c->ending = 0;
        c->first = first;
        c->offset = offset;
        c->frames = n;
        first = 0;
        publish(pipe);
    }
}
static void show_track(SongInfo info, int offset) {
    SEND_AUDIO(sample_rate, info.rate);
    SEND_AUDIO(track_bits, info.bits);
    SEND_AUDIO(track_kbps, info.kbps);
    SEND_AUDIO(duration_sec, info.seconds);
    SEND_AUDIO(clock_sec, offset);
    SEND_AUDIO(playing_index, info.index);
}
static int setup_output(Output *out, int rate) {
    int config = READ_AUDIO(dac_choice);
    if (out->pcm && (out->rate != rate || config != out->config)) {
        if (close_device(out, 1))
            return A_OUTPUT;
    }
    if (!out->pcm) {
        int rc = open_device(out, rate, config);
        if (rc)
            return rc;
        out->rate = rate;
        out->config = config;
        out->level = -1;
    }
    int level = READ_AUDIO(output_code);
    if (level != out->level) {
        if (set_level(out->dac, level))
            return A_OUTPUT;
        out->level = level;
    }
    return 0;
}
/* Prime only a fresh stream. The producer publishes whole cells and cannot
 * recycle them until tail advances. Never wait for the next track or hold
 * the output open for preroll at a normal gapless boundary. */
static int prime_stream(Pipeline *pipe, int cursor, int rate) {
    int frames = 0, waits = 0;
    while (!READ_AUDIO(cancel_track)) {
        int head = READ_AUDIO(pipe->head);
        while (cursor != head) {
            const Cell *c = &pipe->cells[cursor];
            if (c->ending || c->info.rate != rate)
                return 1;
            frames += c->frames;
            if (frames >= rate / 25)
                return 1;
            cursor = queue_next(cursor);
        }
        if (queue_next(head) == READ_AUDIO(pipe->tail) || ++waits > 40)
            return 1;
        wait_audio();
    }
    return 0;
}
static int consume_queue(Pipeline *pipe, int count) {
    Output out = {NULL, NULL, 0, 0, 0};
    int result = A_IDLE, partial = 0, last = pipe->initial;
    static const int32_t silence[BLOCK * 2] = {0};
    while (!READ_AUDIO(cancel_track)) {
        int t0 = READ_AUDIO(pipe->tail);
        if (t0 == READ_AUDIO(pipe->head)) {
            wait_audio();
            continue;
        }
        Cell *c = &pipe->cells[t0];
        if (c->ending) {
            int state = c->ending, mode = READ_AUDIO(play_mode);
            if (state == A_END && mode != c->order) {
                uint32_t seed = (uint32_t)last + READ_AUDIO(clock_sec) + 17u;
                int n = next_song(last, count, mode, &seed);
                if (n != c->next) {
                    SEND_AUDIO(redirect_index, n);
                    result = n < 0 ? A_END : A_REQUEUE;
                    break;
                }
            }
            if (state != A_END || c->next < 0) {
                result = state;
                break;
            }
            /* No stop, drain or inserted silence across a compatible boundary. */
            SEND_AUDIO(pipe->tail, queue_next(t0));
            continue;
        }
        if (!out.pcm && !prime_stream(pipe, t0, c->info.rate))
            break;
        int rc = setup_output(&out, c->info.rate);
        if (rc) {
            result = rc;
            break;
        }
        if (c->first) {
            last = c->info.index;
            partial = 0;
            show_track(c->info, c->offset);
            c->first = 0;
        }
        int pause = READ_AUDIO(pause_track);
        SEND_AUDIO(transport, pause ? A_PAUSE : A_PLAY);
        unsigned frames = pause ? BLOCK : (unsigned)c->frames;
        if (send_block(out.pcm, pause || out.level == 255 ? silence : c->data, frames)) {
            result = A_OUTPUT;
            break;
        }
        if (pause)
            continue;
        partial += (int)frames;
        if (partial >= out.rate) {
            partial -= out.rate;
            SEND_AUDIO(clock_sec, READ_AUDIO(clock_sec) + 1);
        }
        SEND_AUDIO(pipe->tail, queue_next(t0));
    }
    if (close_device(&out, result == A_END || result == A_REQUEUE || result == A_FILE))
        result = A_OUTPUT;
    return result;
}
#endif
