#include "gain_check.h"
#include "storage.h"
#include "engine.h"

/* Optional, read-only ALSA mixer observations. No private control writes, no
 * guessing at hardware registers. Enabled only by the marker next to the app. */
#ifdef INK_TEST
#include "tests/mixer_mock.h"
#else
#include "disc_hw.h"
#include <asoundlib.h>
#endif
static char observation_home[CAP];
TEST_LINK int observation_attempted;
void prepare_observation(const char *home) {
    char marker[CAP];
    struct stat st;
    if (join(marker, home, "gain-check.txt") && !lstat(marker, &st) && S_ISREG(st.st_mode))
        strcpy(observation_home, home);
}
static void observe_mixer(FILE *f, const char *stage) {
    fprintf(f, "\n[%s]\n", stage);
    struct mixer *m = mixer_open(DISC_HW_PCM_CARD);
    if (!m) {
        fprintf(f, "mixer unavailable\n");
        return;
    }
    unsigned total = mixer_get_num_ctls(m);
    fprintf(f, "controls=%u\n", total);
    for (unsigned i = 0; i < total && i < 1024; i++) {
        struct mixer_ctl *ctl = mixer_get_ctl(m, i);
        if (!ctl) continue;
        const char *name = mixer_ctl_get_name(ctl);
        enum mixer_ctl_type type = mixer_ctl_get_type(ctl);
        fprintf(f, "%u\t%s\t", i, name ? name : "?");
        if (type == MIXER_CTL_TYPE_INT || type == MIXER_CTL_TYPE_BOOL ||
            type == MIXER_CTL_TYPE_ENUM) {
            unsigned n = mixer_ctl_get_num_values(ctl);
            for (unsigned j = 0; j < n && j < 16; j++) {
                int value = mixer_ctl_get_value(ctl, j);
                fprintf(f, "%s%d", j ? "," : "", value);
                if (type == MIXER_CTL_TYPE_ENUM && value >= 0 &&
                    (unsigned)value < mixer_ctl_get_num_enums(ctl)) {
                    const char *text = mixer_ctl_get_enum_string(ctl, (unsigned)value);
                    if (text) fprintf(f, " (%s)", text);
                }
            }
        } else fputs("non-scalar", f);
        fputc('\n', f);
    }
    mixer_close(m);
}
FILE *begin_observation(int rate, int config) {
    if (!observation_home[0] || observation_attempted) return NULL;
    observation_attempted = 1;
    for (int i = 1; i <= 8; i++) {
        char name[32], path[CAP];
        snprintf(name, sizeof name, "gain-%03d.txt", i);
        if (!join(path, observation_home, name)) return NULL;
        int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (fd < 0) {
            if (errno == EEXIST) continue;
            return NULL;
        }
        FILE *f = fdopen(fd, "w");
        if (!f) { close(fd); return NULL; }
        fprintf(f, "Inkdisc " INK_VERSION "\ncard=%u rate=%d config=%d volume=%d\n",
                (unsigned)DISC_HW_PCM_CARD, rate, config, READ_AUDIO(volume_step));
        observe_mixer(f, "before_dac");
        fflush(f);
        return f;
    }
    return NULL;
}
void finish_observation(FILE *log, int status) {
    if (!log) return;
    fprintf(log, "open_status=%d volume=%d\n", status, READ_AUDIO(volume_step));
    if (!status) observe_mixer(log, "after_pcm_open");
    fclose(log);
}
