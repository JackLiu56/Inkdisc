/* MSVC test with an artificial mixer. Only read operations are provided. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <direct.h>
#include <process.h>
#define CAP 4096
#define READ_AUDIO(x) (x)
#define DISC_HW_PCM_CARD 0
#define O_CLOEXEC _O_NOINHERIT
#define O_NOFOLLOW 0
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#define lstat stat
#define open(path, flags, mode) _open(path, flags, _S_IREAD | _S_IWRITE)
#define close _close
#define fdopen _fdopen
static int volume_step = 48, probes, failed;
static int join(char *dst, const char *parent, const char *name) {
    int n = snprintf(dst, CAP, "%s/%s", parent, name);
    return n > 0 && n < CAP;
}
struct mixer {
    int x;
};
struct mixer_ctl {
    int x;
};
enum mixer_ctl_type { MIXER_CTL_TYPE_BOOL, MIXER_CTL_TYPE_ENUM, MIXER_CTL_TYPE_INT };
static struct mixer *mixer_open(unsigned card) {
    static struct mixer mock;
    assert(!card);
    probes++;
    return failed ? NULL : &mock;
}
static void mixer_close(struct mixer *m) { assert(m); }
static unsigned mixer_get_num_ctls(struct mixer *m) { return 1; }
static struct mixer_ctl *mixer_get_ctl(struct mixer *m, unsigned i) {
    static struct mixer_ctl ctl;
    assert(i == 0);
    return &ctl;
}
static const char *mixer_ctl_get_name(struct mixer_ctl *c) { return "Test switch"; }
static enum mixer_ctl_type mixer_ctl_get_type(struct mixer_ctl *c) { return MIXER_CTL_TYPE_ENUM; }
static unsigned mixer_ctl_get_num_values(struct mixer_ctl *c) { return 1; }
static int mixer_ctl_get_value(struct mixer_ctl *c, unsigned i) { return (probes - 1) % 2; }
static unsigned mixer_ctl_get_num_enums(struct mixer_ctl *c) { return 2; }
static const char *mixer_ctl_get_enum_string(struct mixer_ctl *c, unsigned i) {
    return i ? "B" : "A";
}
#include "../gain_check.h"
static void verify(const char *name, const char *a, const char *b) {
    char buffer[1024] = {0};
    FILE *f = fopen(name, "r");
    assert(f);
    fread(buffer, 1, sizeof buffer - 1, f);
    fclose(f);
    assert(strstr(buffer, a) && strstr(buffer, b));
}
int main(void) {
    char work[80];
    snprintf(work, sizeof work, "mixer-test-%d", _getpid());
    assert(!_mkdir(work) && !_chdir(work));
    prepare_observation(".");
    assert(!begin_observation(44100, 0) && !probes);
    FILE *mark = fopen("gain-check.txt", "w");
    assert(mark);
    fclose(mark);
    prepare_observation(".");
    FILE *f = begin_observation(44100, 0);
    assert(f);
    finish_observation(f, 0);
    verify("gain-001.txt", "0 (A)", "1 (B)");
    assert(probes == 2 && !begin_observation(44100, 0));
    observation_attempted = 0;
    failed = 1;
    f = begin_observation(44100, 0);
    assert(f);
    finish_observation(f, 5);
    verify("gain-002.txt", "mixer unavailable", "open_status=5");
    verify("gain-001.txt", "0 (A)", "1 (B)");
    remove("gain-check.txt");
    remove("gain-001.txt");
    remove("gain-002.txt");
    assert(!_chdir(".."));
    _rmdir(work);
    puts("PASS: marker off, both snapshots, one report per run, existing data preserved, mixer "
         "failure");
    return 0;
}
