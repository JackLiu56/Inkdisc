#ifndef INK_APP_H
#define INK_APP_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#define NEWDIR(p) _mkdir(p)
#define ROOT "Books"
#else
#include <dirent.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#define NEWDIR(p) mkdir((p), 0755)
#define ROOT "/tmp/sdcard"
#endif
#define CAP 4096
#define LIMIT 4096
#define SHOWN 4
typedef struct {
    char name[256];
    int folder;
} Entry;
enum View { SHELF, TEXT, MENU, NOTICE, TIMEOUT, SONGS, PLAYER, SOUND, FILTERS, GAIN,
            SETTINGS, BRIGHTNESS, ABOUT, PAGE_JUMP, ANIMATIONS, PAGE_STYLE, MOTION_SPEED };
#define UI(zh, en) (english ? (en) : (zh))
#ifndef INK_VERSION
#define INK_VERSION "dev"
#endif

#ifdef INK_TEST
#define TEST_LINK
#else
#define TEST_LINK static
#endif

extern enum View view;
extern int update, quit, english, theme, locating;
extern unsigned timeout_sec;

#endif
