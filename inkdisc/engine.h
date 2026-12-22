#ifndef INK_ENGINE_H
#define INK_ENGINE_H

#include "app.h"
#if defined(INK_QUEUE_TEST) && defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define READ_AUDIO(x) ((int)InterlockedCompareExchange((volatile LONG *)&(x), 0, 0))
#define SEND_AUDIO(x, v) ((void)InterlockedExchange((volatile LONG *)&(x), (LONG)(v)))
#elif defined(_WIN32)
#define READ_AUDIO(x) (x)
#define SEND_AUDIO(x, v) ((x) = (v))
#else
#define READ_AUDIO(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define SEND_AUDIO(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)
#endif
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
#ifdef INK_TEST
int curve_code(int step, int high);
#endif
int attenuation(int step);
void publish_volume(int step);
int startup_step(int step, int minimum_attenuation);
void select_gain(int high);
int audio_live(int state);
int audio_state(void);
void audio_toggle(void);
int next_song(int current, int count, int mode, uint32_t *seed);
void end_marker(Pipeline *pipe, int state, int order, int next);
int queue_track(Pipeline *pipe, ReadBlock read_block, int handle, SongInfo meta,
                       int offset);
#ifdef INK_TEST
int prime_stream(Pipeline *pipe, int cursor, int rate);
#endif
int consume_queue(Pipeline *pipe, int count);
extern int transport, cancel_track, pause_track, clock_sec, sample_rate, volume_step;
extern int duration_sec, track_bits, track_kbps, playing_index, play_mode, dac_choice,
    redirect_index;
extern int high_gain, output_code;

#endif
