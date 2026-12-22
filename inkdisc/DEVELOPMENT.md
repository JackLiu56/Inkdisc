# Building Inkdisc

From the directory containing `inkdisc/` on Linux or WSL, run

```sh
make -C inkdisc SDK_ROOT="$HOME/snowsky_disc_third_party_application" -j2 package
```

The [DISC SDK](https://github.com/GoldMinerFangFish/snowsky_disc_third_party_application) provides the MIPS cross-compiler, headers and libraries. Its GCC requires libisl.so.19 on the build host. The release workflow pins SDK commit `6289c1dde513f51773eb4c9e9f6382515e772755`.

The TF card layout is written to `inkdisc/build/tfcard/`. The Makefile reads VERSION from the repository root. When a release archive contains only the inkdisc folder, it reads the first heading in CHANGES.md. Keep those values in sync.

## Module ownership

| Files | Responsibility |
| --- | --- |
| main.c, disc.c | Entry point, hardware, event loop and shutdown |
| reader.c | Library, current book, pagination, navigation and progress |
| page_jump.c | Keypad, range checks, cancellation and pending requests |
| text.c, paint.c | Decoding, round layout, fonts, text widths and drawing |
| storage.c | Paths and persistent settings |
| settings.c, screen.c, battery.c | Brightness, About, sleep, hardware keys and battery |
| music.c, player_ui.c | Library, playlist, playback controls and sound screens |
| audio.c, engine.c | Decoder worker, PCM queue and output |
| track_info.c, gain_check.c | Metadata and optional read-only mixer diagnostics |

Each source file compiles separately. Add new modules to CORE or MODULES in the Makefile. Generated dependency files track header changes.

The reader exposes page numbers starting at 1. The final entry of the offset array marks the end of the last complete page. A pending request leaves the current page untouched until both offsets are known. The regular event loop keeps processing playback and touch input.

## Desktop checks

Use a disposable copy of the source on Windows. Run `inkdisc\tests\run.cmd` from an x64 Visual Studio Developer Command Prompt. Set SDK_ROOT to the SDK directory, put the x64 freetype.dll directory on PATH, and install Microsoft YaHei. The tests use simulated hardware and the production pagination, storage and PCM code. They write temporary files and 360 × 360 BGRA captures in the test directory.

For a device check, open a large TXT file and jump while pagination is running. Cancel another request, reopen the book and verify the location. Repeat after changing the text size. Check the playback keys, sleep and wake while music plays.
