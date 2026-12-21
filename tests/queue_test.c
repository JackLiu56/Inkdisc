/* MSVC /std:c11 queue_test.c. Run the production PCM queue concurrently with
 * counters in both channels, uneven song lengths and multiple sample rates. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define READ_AUDIO(x) ((int)InterlockedCompareExchange((volatile LONG *)&(x), 0, 0))
#define SEND_AUDIO(x, v) ((void)InterlockedExchange((volatile LONG *)&(x), (LONG)(v)))
#include "../engine.h"
static Pipeline q;
static int in_frame, out_frame, remaining, opened, closed, drained;
static int read_pcm(int handle, char *buffer, int bytes) {
    (void)handle;
    if (!remaining)
        return -1;
    int n = remaining > bytes / 8 ? bytes / 8 : remaining;
    int32_t *dst = (int32_t *)buffer;
    for (int i = 0; i < n; i++) {
        ++in_frame;
        *dst++ = in_frame;
        *dst++ = -in_frame;
    }
    remaining -= n;
    return n * 8;
}
static void wait_audio(void) { Sleep(1); }
static int open_device(Output *o, int rate, int config) {
    (void)rate;
    (void)config;
    assert(!o->pcm);
    o->pcm = o->dac = o;
    opened++;
    return 0;
}
static int close_device(Output *o, int drain) {
    if (o->pcm) {
        closed++;
        drained += drain;
    }
    memset(o, 0, sizeof *o);
    return 0;
}
static int set_level(void *dac, int step) {
    assert(dac && step == curve_code(START_LIMIT, 0, 0));
    return 0;
}
static int send_block(void *sink, const int32_t *src, unsigned frames) {
    assert(sink && frames && frames <= BLOCK);
    for (unsigned k = 0; k < frames; k++) {
        ++out_frame;
        assert(src[2 * k] == out_frame && src[2 * k + 1] == -out_frame);
    }
    if ((out_frame % 67) == 0)
        Sleep(1);
    return 0;
}
#define COUNT 96
static DWORD WINAPI producer(LPVOID unused) {
    (void)unused;
    for (int i = 0; i < COUNT; i++) {
        SongInfo m = {i, (i / 16) % 2 ? 48000 : 44100, 16, 900, 3};
        remaining = 88001 + i;
        int state = queue_track(&q, read_pcm, i, m, 0);
        if (state == A_IDLE)
            return 1;
        assert(state == A_END);
        end_marker(&q, A_END, IN_ORDER, i == COUNT - 1 ? -1 : i + 1);
    }
    return 0;
}
static HANDLE launch(void) {
    memset(&q, 0, sizeof q);
    q.cells = calloc(CAPACITY, sizeof(Cell));
    assert(q.cells);
    in_frame = out_frame = opened = closed = drained = cancel_track = 0;
    HANDLE h = CreateThread(NULL, 0, producer, NULL, 0, NULL);
    assert(h);
    return h;
}
static void join_test(HANDLE h, DWORD expected) {
    assert(WaitForSingleObject(h, 5000) == WAIT_OBJECT_0);
    DWORD status;
    assert(GetExitCodeThread(h, &status) && status == expected);
    CloseHandle(h);
    free(q.cells);
}
int main(void) {
    HANDLE h = launch();
    assert(consume_queue(&q, COUNT) == A_END);
    join_test(h, 0);
    assert(out_frame == in_frame && out_frame == COUNT * 88001 + COUNT * (COUNT - 1) / 2);
    assert(opened == 6 && closed == 6 && drained == 6);
    printf("PASS: %d exact stereo frames, %d tracks, %d rate groups\n", out_frame, COUNT, opened);
    h = launch();
    for (int i = 0; i < 5000 && READ_AUDIO(q.head) < CAPACITY - 1; i++)
        Sleep(1);
    assert(READ_AUDIO(q.head) == CAPACITY - 1);
    SEND_AUDIO(cancel_track, 1);
    join_test(h, 1);
    puts("PASS: cancellation with full buffer");
    return 0;
}
