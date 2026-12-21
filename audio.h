/* The UI owns the playlist. Only the audio worker touches the decoder, PCM and DAC. */
#ifndef INK_AUDIO_H
#define INK_AUDIO_H
enum AudioState { A_IDLE, A_OPEN, A_PLAY, A_PAUSE, A_END, A_CODEC, A_FILE, A_OUTPUT, A_THREAD };
static int transport, cancel_track, pause_track, clock_sec, sample_rate, volume_step = 6;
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

/* One step at a time. Volume always starts low on launch. */
#define VOL_MAX 24
static unsigned attenuation(int step) {
    return step <= 0 ? 255u : (unsigned)(128 - 4 * (step > VOL_MAX ? VOL_MAX : step));
}
static int audio_live(int state) { return state == A_OPEN || state == A_PLAY || state == A_PAUSE; }
static int audio_state(void) { return READ_AUDIO(transport); }
static void audio_toggle(void) {
    if (audio_live(audio_state()))
        SEND_AUDIO(pause_track, !READ_AUDIO(pause_track));
}

/* Never interpret a partial stereo frame as a new block. Zero on the first
   blocking tinyalsa 1.1.1 write means that the whole block was accepted. */
#define BLOCK 512
typedef int (*ReadBlock)(int, char *, int);
static int send_block(void *sink, const int32_t *samples, unsigned frames);
static int drain_song(void *sink);
static int set_level(void *dac, int step);
static void retry_later(void);
static int stream_song(ReadBlock read_block, int handle, void *sink, void *dac, int rate) {
    int32_t samples[BLOCK * 2];
    int retries = 0, level = -1, frames = 0, played = 0;
    while (!READ_AUDIO(cancel_track)) {
        int step = READ_AUDIO(volume_step);
        if (step != level) {
            if (set_level(dac, step))
                return A_OUTPUT;
            level = step;
        }
        if (READ_AUDIO(pause_track)) {
            /* Feed silence to avoid an underrun without moving the decoder. */
            SEND_AUDIO(transport, A_PAUSE);
            memset(samples, 0, sizeof samples);
            if (send_block(sink, samples, BLOCK))
                return A_OUTPUT;
            continue;
        }
        int n = read_block(handle, (char *)samples, (int)sizeof samples);
        if (n == 0 && ++retries <= 20) {
            retry_later();
            continue;
        }
        if (n == -1 && played)
            return drain_song(sink) ? A_OUTPUT : A_END;
        if (n <= 0 || n > (int)sizeof samples || n % 8)
            return A_FILE;
        if (READ_AUDIO(cancel_track))
            break;
        retries = 0;
        if (!step)
            memset(samples, 0, (size_t)n);
        if (send_block(sink, samples, (unsigned)n / 8))
            return A_OUTPUT;
        played = 1;
        SEND_AUDIO(transport, A_PLAY);
        frames += n / 8;
        if (frames >= rate) {
            frames -= rate;
            SEND_AUDIO(clock_sec, READ_AUDIO(clock_sec) + 1);
        }
    }
    return A_IDLE;
}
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
static int set_level(void *dac, int step) {
    unsigned a = attenuation(step);
    return disc_hw_audio_set_attenuation(dac, a, a);
}
static int drain_song(void *sink) {
    int rc;
    do {
        rc = ioctl(pcm_get_file_descriptor(sink), SNDRV_PCM_IOCTL_DRAIN);
    } while (rc < 0 && errno == EINTR && !READ_AUDIO(cancel_track));
    return rc;
}
static void retry_later(void) { usleep(5000); }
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
static int run_codec(Codec *api, char *path) {
    struct MediaInfo *tags = NULL;
    int ok = api->info(path, &tags);
    int rate = ok > 0 && tags ? tags->sampleRate : 0;
    int channels = ok > 0 && tags ? tags->channels : 0;
    discard_tags(tags);
    if (rate < 8000 || rate > 768000 || (channels != 1 && channels != 2))
        return A_FILE;
    if (READ_AUDIO(cancel_track))
        return A_IDLE;
    int handle = api->open(path, NULL, NULL, 0);
    if (handle < 0)
        return A_FILE;
    disc_hw_audio *dac = NULL;
    struct pcm *pcm = NULL;
    int result = A_OUTPUT;
    if (!READ_AUDIO(cancel_track) && !disc_hw_audio_open(&dac, (unsigned)rate)) {
        struct pcm_config cfg = {.channels = 2,
                                 .rate = (unsigned)rate,
                                 .period_size = (unsigned)rate / 50,
                                 .period_count = 4,
                                 .format = PCM_FORMAT_S32_LE,
                                 .start_threshold = 1};
        if (!set_level(dac, READ_AUDIO(volume_step))) {
            pcm = pcm_open(DISC_HW_PCM_CARD, DISC_HW_PCM_DEVICE, PCM_OUT, &cfg);
            if (pcm && pcm_is_ready(pcm)) {
                SEND_AUDIO(sample_rate, rate);
                result = stream_song(api->read, handle, pcm, dac, rate);
                pcm_stop(pcm);
            }
            if (pcm)
                pcm_close(pcm);
        }
        disc_hw_audio_close(dac);
    }
    api->close(handle);
    return result;
}
static pthread_t audio_thread;
static int thread_exists;
static char audio_path[CAP];
static void *audio_worker(void *arg) {
    Codec api;
    void *lib = dlopen("/usr/lib/libfiio_decoder.so", RTLD_NOW | RTLD_LOCAL);
    int result = A_CODEC;
    if (bind_codec(lib, &api)) {
        api.init();
        result = run_codec(&api, (char *)arg);
        api.done();
    }
    if (lib)
        dlclose(lib);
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
}
static void audio_start(const char *path) {
    audio_stop();
    SEND_AUDIO(cancel_track, 0);
    SEND_AUDIO(transport, A_OPEN);
#ifndef _WIN32
    struct stat st;
    if (strlen(path) >= sizeof audio_path || lstat(path, &st) || !S_ISREG(st.st_mode)) {
        SEND_AUDIO(transport, A_FILE);
        return;
    }
    strcpy(audio_path, path);
    if (pthread_create(&audio_thread, NULL, audio_worker, audio_path)) {
        SEND_AUDIO(transport, A_THREAD);
        return;
    }
    thread_exists = 1;
#else
    (void)path;
    sample_rate = 44100;
    transport = A_PLAY;
#endif
}
#endif
