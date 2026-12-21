# Inkdisc 1.3

Inkdisc is an offline TXT reader with local music playback for the round 360 x 360 display on the dual-CS43131 SNOWSKY DISC. This source edition includes English documentation, one English sample story, [Please Hold](assets/sample.txt). The app still offers both Chinese and English menus. See [User-Guide.txt](User-Guide.txt) for installation, controls and troubleshooting.

See [CHANGES.md](CHANGES.md) for changes since 1.2.

## Local music

Tap **Music** on the shelf or in the reading menu. Put MP3, FLAC and WAV files in `Music/` on the card or browse from the root. Open a track, then tap **Library** or **Menu** to go back. Playback continues through screen sleep. While playing or paused, the hardware keys control volume and pause. Use touch for reading. **Stop** releases the audio session.

This release targets the DISC analog output only. It follows the SDK Wooden Fish example and loads the firmware's `/usr/lib/libfiio_decoder.so` at runtime. The new MediaInfo ABI is required. The decoder is not bundled. An unavailable decoder leaves TXT reading functional. Playback starts at a low app-specific level on each launch. Tracks are ordered by filename within one directory. There is no background playback after exit, stock queue handoff, seeking, network streaming, Bluetooth or USB output.

The worker opens a fresh DAC session and stereo S32_LE PCM at the reported track rate. No application resampling is requested. The rate displayed comes from file metadata. Actual hardware rate and end-to-end fidelity require device verification. Pause writes silence to keep PCM running. Stop closes PCM before the DAC. Tracks are opened separately and transitions are not gapless.

## Screen timeout

Select **Screen off** from the library or **Screen** from the reading menu. Pick 30 seconds, 1, 2, 5 or 10 minutes, or **Never**. The default is two minutes. A short press of Power wakes the display and restores brightness. This only controls the display inside Inkdisc.

The app saves seconds and a format version in `data/screen_timeout`. A zero delay means Never. Missing or invalid preferences fall back to two minutes. Keep `data/`, your personal font and your books when updating. Existing language, style and reading position formats are unchanged.

The app measures inactivity with a monotonic clock. Input restarts the timer. While the display is dark it skips rendering and pagination. Touch input sleeps before the LCD and wakes after it. The wake guard ignores residual touches until release. Automatic blanking is suspended when the key device is unavailable.

## Build in Linux or WSL 2

Use the SNOWSKY DISC third-party app SDK. The reference checkout is commit `6289c1d`. The SDK provides the MIPS GCC 8 toolchain, LVGL 8.4, FreeType, the framebuffer and touch drivers, tinyalsa and the DISC hardware library. Keep the checkout on a Linux filesystem to preserve executable bits, symbolic links and case-sensitive names.

Extract the archive so that `examples/inkdisc/Makefile` is inside the SDK. For a fresh installation, run these commands from the SDK root. Replace the archive path with its actual location. If you already have an inkdisc directory, back up your modifications and merge the updated sources, headers, Makefile, documentation and assets before building. Run `make -C examples/inkdisc clean` first if the previous build directory still contains the old sample book. This removes the generated build directory.

```sh
unzip -n "/path/to/Inkdisc-1.3-source.zip" -d examples
make -C examples/inkdisc package
file examples/inkdisc/build/inkdisc
```

The installation tree is under `examples/inkdisc/build/tfcard/`. In WSL, you can open it in Windows Explorer.

```sh
explorer.exe "$(wslpath -w "$PWD/examples/inkdisc/build/tfcard")"
```

Copy the contents of that directory to the card. The executable is a little-endian MIPS32r2 program. It cannot run directly on an x86-64 WSL host.

### Standalone source tree in WSL

From the folder that contains this Makefile, you can build into a sibling directory. Adjust the SDK location if needed.

```sh
make B=../Inkdisc-1.3 SDK_ROOT="$HOME/snowsky_disc_third_party_application" package
```

Use `../Inkdisc-1.3/tfcard/` for installation. The default clean target only removes the local `build/` directory.

### Compiler dependencies

The SDK's compiler runs on the host. If GCC reports that cc1 cannot load a library such as `libisl.so.19`, check its host dependencies from the SDK root.

```sh
LD_LIBRARY_PATH="$PWD/toolchain/usr/lib/x86_64-linux-gnu" \
  ldd toolchain/usr/lib/gcc-cross/mipsel-linux-gnu/8/cc1
```

Use a host library matching the requested ABI. The Makefile links directly to `libtinyalsa.so.1.1.1` because Windows checkouts may turn a symbolic link into a small text file.

### VS Code

Open the SDK root in a WSL window. Merge the task from `tasks.json` into the root `.vscode/tasks.json`. If another build task is already the default, choose one default or use **Terminal > Run Build Task** to select Inkdisc.

## Source map

| File | Responsibility |
| --- | --- |
| reader.c | Library, input, reading state, progress and incremental page indexing |
| text.h | UTF-8, UTF-16 and GBK decoding, newline normalization and line widths for the circular display |
| paint.h | FreeType rendering into the 360 x 360 pixel buffer used by the LVGL canvas |
| screen.h | Inactivity timing, hardware key handling, manual sleep, automatic sleep and wake protection |
| audio.h | Decoder binding, playback worker, PCM, pause and DAC volume |
| music.h | File browser, playback queue, controls and bilingual screens |
| tests/music_test.h | Simulated audio streaming, playback and key routing tests |
| disc.h | Display rotation, touch, physical keys, power handling and cleanup |
| assets/ | Manifest, icon, encoding table, sample book and third-party notices |
| gen_gbk.py | Optional Python 3 script that regenerates the bundled GBK lookup table |
| tests/check.c | Windows tests for all timeout choices, clock rollover, wake behavior, display errors, text, pagination and preferences |
| tests/icons.js | Optional Node.js script that regenerates the icon and can encode preview frames |

The index stores byte offsets in normalized UTF-8. Layout runs in batches so key handling can continue as a large book is indexed. The reader opens an audio session only after a track is selected.

## Verification and limits

The optional Windows tests require MSVC, a compatible FreeType development library and Microsoft YaHei. Compile `tests/check.c` with `/utf-8 /std:c11`, link FreeType and run it from `tests/`. The tests write raw preview frames there and temporary preferences under `assets/data/`. The package target excludes both.

The 1.3 installation build used Clang and LLD with the SDK's MIPS headers, startup objects and libraries. Its ELF headers matched little-endian MIPS32r2 O32 FP64, the loader was `/lib/ld-linux-mipsn8.so.1`, and the highest glibc symbol version was GLIBC_2.28. The supplied Makefile follows the SDK GCC build path. That path has not been run in WSL for this edition.

The desktop tests simulate the decoder stream, PCM writes, display, touch power and physical keys. They cannot confirm audible playback or compatibility with a particular firmware decoder. Desktop checks cannot verify the physical keys, touch calibration, power handling, firmware fonts or TF card permissions on a DISC. Review the SDK's redistribution terms for the hardware library before publishing a binary.
