#include "storage.h"

char store[CAP];
int join(char *dst, const char *parent, const char *child) {
    int n = snprintf(dst, CAP, "%s/%s", parent, child);
    return n > 0 && n < CAP;
}
int read_setting(const char *key, unsigned *a, unsigned *b) {
    char path[CAP];
    if (!join(path, store, key))
        return 0;
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    int ok = fscanf(f, "%u %u", a, b) == 2;
    fclose(f);
    return ok;
}
int write_setting(const char *key, unsigned a, unsigned b) {
    char path[CAP], tmp[CAP];
    if (!join(path, store, key) || !join(tmp, store, ".pending"))
        return 0;
    if (NEWDIR(store) && errno != EEXIST)
        return 0;
#ifdef _WIN32
    FILE *f = fopen(tmp, "wb");
#else
    struct stat info;
    if (lstat(store, &info) || !S_ISDIR(info.st_mode))
        return 0;
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0)
        return 0;
    FILE *f = fdopen(fd, "wb");
    if (!f)
        close(fd);
#endif
    if (!f)
        return 0;
    int ok = fprintf(f, "%u %u\n", a, b) > 0;
    if (fclose(f))
        ok = 0;
#ifdef _WIN32
    if (ok)
        remove(path);
#endif
    return ok && !rename(tmp, path);
}
