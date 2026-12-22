#include "disc.h"

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--help")) {
        puts("Inkdisc " INK_VERSION " | TXT + music | /tmp/sdcard/Books and Music");
        return 0;
    }
    return disc_run();
}
