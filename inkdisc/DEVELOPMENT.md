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
| browser.c | Shared book and music list gestures, row rendering and folder history |
| button.c | Touch targets, cancellation, press feedback and player key pulses |
| animation.c | Frame timing, transition composition and saved motion options |
| main.c, disc.c | Entry point, hardware, event loop and shutdown |
| reader.c | Library, current book, pagination, navigation and progress |
| page_jump.c | Keypad, range checks, cancellation and pending requests |
| text.c, paint.c | Decoding, round layout, fonts, text widths and drawing |
| storage.c | Paths and persistent settings |
| settings.c, screen.c, battery.c | Brightness, About, sleep, hardware keys, local time and battery |
| music.c, player_ui.c | Library, playlist, playback controls and sound screens |
| audio.c, engine.c | Decoder worker, PCM queue and output |
| track_info.c, gain_check.c | Metadata and optional read-only mixer diagnostics |

Each source file compiles separately. Add new modules to CORE or MODULES in the Makefile. Generated dependency files track header changes.

The reader exposes page numbers starting at 1. The final entry of the offset array marks the end of the last complete page. A pending request leaves the current page untouched until both offsets are known. The regular event loop keeps processing playback and touch input.

## Animation pipeline

Use button_box for a control with a background or button_area for a row or icon. Register controls during painting. The release handler dispatches the original control center only when the gesture remains on that control. Brightness and seeking retain their own drag handlers.

The compositor holds two extra 360 × 360 32-bit snapshots (1,036,800 bytes total). Input changes the reader state immediately. Intermediate frames use the snapshots without repeating text layout. A new page request interrupts an unfinished turn. Tapping a moving menu finishes it without activating a control underneath. The top STATUS_HEIGHT rows stay fixed, including the clock and charging indicator.

The display loop calls poll_clock separately from the battery gauge. Monotonic ticks throttle clock reads to once per second while awake. The wall clock supplies local time, so changing the system time cannot affect animation timing or screen timeout. Only a change in the displayed HH:MM or availability requests a repaint. The first iteration after sleep bypasses the throttle.

Settings use a separate data/motion file. Bits 0 and 1 enable button and menu feedback, bits 2–3 select the page effect and bits 4–5 select speed. The second field is the format version. Invalid or absent settings use defaults.

## Folder lists

The list owns touches that start inside its four-row viewport. A drag cancels the pending tap. On release, elapsed time drives deceleration and alignment to the nearest 44-pixel row. Turning off Menus skips both animations. Six cached strips store the icons and labels, using about 185 KiB for pixels. Parent positions are kept separately for the two lists until the app closes.

The book and music lists share the right-edge scrollbar in paint.c. Its centerline is 12 pixels inside the circular display. The renderer caches antialiasing coverage for the track and thumb independently of the theme. Pixel offsets map to angles, so the thumb moves continuously during a drag and snaps with the list.

## Desktop checks

Use a disposable copy of the source on Windows. Run `inkdisc\tests\run.cmd` from an x64 Visual Studio Developer Command Prompt. Set SDK_ROOT to the SDK directory, put the x64 freetype.dll directory on PATH, and install Microsoft YaHei. The tests use simulated hardware and the production pagination, storage and PCM code. They write temporary files and 360 × 360 BGRA captures in the test directory.

Set the optional INK_CAPTURE environment variable to an output path before running the host suite to record the motion test as raw 360 × 360 BGRA frames at a simulated 30 fps. This is a visual preview. Use the device for performance measurements.

Set INK_BROWSER_CAPTURE to a file path to record the folder test in the same format. The test also writes gesture.csv with the input and scroll state. On the device, try a long folder while listening, stop a flick with a tap, open a folder and go back. Confirm the position and current track.

For a device check, open a large TXT file and jump while pagination is running. Cancel another request, reopen the book and verify the location. Repeat after changing the text size. Check the playback keys, sleep and wake while music plays.
