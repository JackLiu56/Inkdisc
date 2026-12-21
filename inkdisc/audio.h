/* All decoder calls run in one producer. The PCM consumer owns the DAC.
 * The UI stops and joins both workers before replacing the playlist. */
#ifndef INK_AUDIO_H
#define INK_AUDIO_H
#include <time.h>
#ifdef _WIN32
#define READ_AUDIO(x) (x)
#define SEND_AUDIO(x, v) ((x) = (v))
#else
#include <pthread.h>
#include <dlfcn.h>
#include <sys/ioctl.h>
#include <sound/asound.h>
#include <asoundlib.h>
#include "disc_hw.h"
#define MAKE_NEW_FIIO_DECODER
#include "fiio_decoder.h"
#define READ_AUDIO(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define SEND_AUDIO(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)
#endif

#include "engine.h"
#include "track_info.h"
#ifndef _WIN32
static int send_block(void *sink, const int32_t *samples, unsigned frames) {
    struct pcm *pcm = sink;
    while (frames) {
        int n = pcm_writei(pcm, samples, frames);
        if (n < 0 || (unsigned)n > frames)
            return -1;
        if (!n)
            break;
        frames -= (unsigned)n;
        samples += n * 2;
    }
    return 0;
}
static int set_level(void *dac, int code) {
    return disc_hw_audio_set_attenuation(dac, (unsigned)code, (unsigned)code);
}
static int drain_song(void *sink) {
    int rc;
    do {
        rc = ioctl(pcm_get_file_descriptor(sink), SNDRV_PCM_IOCTL_DRAIN);
    } while (rc < 0 && errno == EINTR && !READ_AUDIO(cancel_track));
    return rc;
}
static void wait_audio(void) { usleep(1000); }
typedef struct {
    __typeof__(wzInitAllFileHandle) *init;
    __typeof__(WzCloseAllFileHandle) *done;
    __typeof__(GetAudioMediaInfo) *info;
    __typeof__(AudioCodecOpen) *open;
    ReadBlock read;
    __typeof__(AudioCodecClose) *close;
} Codec;
static int bind_codec(void *lib, Codec *api) {
    if (!lib || !dlsym(lib, "GetAudioMediaInfoSimple"))
        return 0;
    api->init = dlsym(lib, "wzInitAllFileHandle");
    api->done = dlsym(lib, "WzCloseAllFileHandle");
    api->info = dlsym(lib, "GetAudioMediaInfo");
    api->open = dlsym(lib, "AudioCodecOpen");
    api->read = dlsym(lib, "AudioCodecRead");
    api->close = dlsym(lib, "AudioCodecClose");
    return api->init && api->done && api->info && api->open && api->read && api->close;
}
static void discard_tags(struct MediaInfo *p) {
    if (!p)
        return;
    free(p->title);
    free(p->artist);
    free(p->album);
    free(p->style);
    free(p->album_artist);
    free(p->data);
    free(p->disc);
    free(p->track);
    free(p->lrc);
    free(p->cue_sheet);
    free(p);
}

static int close_device(Output *out, int drain) {
    int rc = 0;
    if (out->pcm) {
        if (drain && !READ_AUDIO(cancel_track))
            rc = drain_song(out->pcm);
        pcm_stop(out->pcm);
        pcm_close(out->pcm);
    }
    if (out->dac)
        disc_hw_audio_close(out->dac);
    memset(out, 0, sizeof *out);
    return rc;
}
#include "gain_check.h"
static int configure_output(Output *out, int rate, int config) {
    disc_hw_audio *dac = NULL;
    if (disc_hw_audio_open(&dac, (unsigned)rate))
        return A_OUTPUT;
    out->dac = dac;
    int filter = (config >> 2) - 1, dre = (config & 3) - 1;
    /* Reconfigure only with PCM closed. Reapply attenuation after the filter. */
    if (filter >= 0 && disc_hw_audio_set_filter(dac, (disc_hw_dac_filter)filter))
        return A_CONFIG;
    if (dre >= 0 && disc_hw_audio_set_dre(dac, dre))
        return A_CONFIG;
    if (set_level(dac, READ_AUDIO(output_code)))
        return A_OUTPUT;
    struct pcm_config cfg = {.channels = 2,
                             .rate = (unsigned)rate,
                             .period_size = (unsigned)rate / 50,
                             .period_count = 4,
                             .format = PCM_FORMAT_S32_LE,
                             .start_threshold = 1};
    struct pcm *pcm = pcm_open(DISC_HW_PCM_CARD, DISC_HW_PCM_DEVICE, PCM_OUT, &cfg);
    out->pcm = pcm;
    return pcm && pcm_is_ready(pcm) ? 0 : A_OUTPUT;
}
static int open_device(Output *out, int rate, int config) {
    FILE *report = begin_observation(rate, config);
    int status = configure_output(out, rate, config);
    finish_observation(report, status);
    return status;
}
static int decode_file(Codec *api, Pipeline *pipe, int index, int offset) {
    char path[CAP];
    struct stat st;
    if (!join(path, album_dir, playlist[index].name) || lstat(path, &st) || !S_ISREG(st.st_mode))
        return A_FILE;
    struct MediaInfo *info = NULL;
    int ok = api->info(path, &info);
    if (ok <= 0 || !info || info->sampleRate < 8000 || info->sampleRate > 768000 ||
        (info->channels != 1 && info->channels != 2)) {
        discard_tags(info);
        return A_FILE;
    }
    SongInfo m = {index, info->sampleRate, info->bit_per_sample, 0, 0};
    FILE *f = fopen(path, "rb");
    complete_info(&m, st.st_size, info->duration, info->bitRate, f);
    if (f)
        fclose(f);
    discard_tags(info);
    if (READ_AUDIO(cancel_track))
        return A_IDLE;
    int handle = api->open(path, NULL, NULL, 0);
    if (handle < 0)
        return A_FILE;
    int result = queue_track(pipe, api->read, handle, m, offset);
    api->close(handle);
    return result;
}
static void *decode_worker(void *arg) {
    Pipeline *pipe = arg;
    Codec api;
    void *lib = dlopen("/usr/lib/libfiio_decoder.so", RTLD_NOW | RTLD_LOCAL);
    if (!bind_codec(lib, &api)) {
        end_marker(pipe, A_CODEC, 0, -1);
    } else {
        api.init();
        int index = pipe->initial, offset = pipe->skip;
        while (!READ_AUDIO(cancel_track)) {
            int result = decode_file(&api, pipe, index, offset);
            if (READ_AUDIO(cancel_track))
                break;
            int mode = READ_AUDIO(play_mode);
            int n = result == A_END ? next_song(index, list_count, mode, &pipe->seed) : -1;
            end_marker(pipe, result, mode, n);
            if (n < 0)
                break;
            index = n;
            offset = 0;
        }
        api.done();
    }
    if (lib)
        dlclose(lib);
    return NULL;
}
static Pipeline pipeline;
static pthread_t audio_thread;
static int thread_exists;
static void *audio_worker(void *arg) {
    Pipeline *pipe = arg;
    int result = A_THREAD;
    pthread_t producer;
    pipe->cells = calloc(CAPACITY, sizeof(Cell));
    if (pipe->cells && !pthread_create(&producer, NULL, decode_worker, pipe)) {
        result = consume_queue(pipe, list_count);
        SEND_AUDIO(cancel_track, 1);
        pthread_join(producer, NULL);
    }
    free(pipe->cells);
    pipe->cells = NULL;
    SEND_AUDIO(transport, result);
    return NULL;
}
#endif
static void audio_stop(void) {
    SEND_AUDIO(cancel_track, 1);
#ifndef _WIN32
    if (thread_exists) {
        pthread_join(audio_thread, NULL);
        thread_exists = 0;
    }
#endif
    SEND_AUDIO(transport, A_IDLE);
    SEND_AUDIO(pause_track, 0);
    SEND_AUDIO(clock_sec, 0);
    SEND_AUDIO(sample_rate, 0);
    SEND_AUDIO(duration_sec, 0);
    SEND_AUDIO(track_bits, 0);
    SEND_AUDIO(track_kbps, 0);
}
static void audio_start(int index, int offset, int paused) {
    audio_stop();
    SEND_AUDIO(cancel_track, 0);
    SEND_AUDIO(playing_index, index);
    SEND_AUDIO(clock_sec, offset);
    SEND_AUDIO(pause_track, paused);
    SEND_AUDIO(transport, offset ? A_SEEK : A_OPEN);
#ifndef _WIN32
    memset(&pipeline, 0, sizeof pipeline);
    pipeline.initial = index;
    pipeline.skip = offset;
    pipeline.seed = (uint32_t)time(NULL) ^ (uint32_t)clock() ^ (unsigned)index;
    if (pthread_create(&audio_thread, NULL, audio_worker, &pipeline)) {
        SEND_AUDIO(transport, A_THREAD);
        return;
    }
    thread_exists = 1;
#else
    sample_rate = 44100;
    track_bits = 16;
    track_kbps = 854;
    duration_sec = 258;
    transport = paused ? A_PAUSE : A_PLAY;
#endif
}
#endif
