#include "../gain_check.h"
#include <assert.h>
#include <process.h>
int volume_step = 48, probes, failed;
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
