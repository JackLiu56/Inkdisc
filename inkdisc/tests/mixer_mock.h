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
#define DISC_HW_PCM_CARD 0
#define O_CLOEXEC _O_NOINHERIT
#define O_NOFOLLOW 0
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#define lstat stat
#define open(path, flags, mode) _open(path, flags, _S_IREAD | _S_IWRITE)
#define close _close
#define fdopen _fdopen
extern int probes, failed;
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
