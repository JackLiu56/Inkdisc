# Inkdisc 1.4.3

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-Support%20my%20projects-yellow?logo=buymeacoffee)](https://www.buymeacoffee.com/jackliu56)

![Inkdisc-1.4.3-Cover-EN](docs/Inkdisc-1.4.3-Cover-EN.png)
![Inkdisc-1.4.3-Overview-EN](docs/Inkdisc-1.4.3-Overview-EN.png)

Inkdisc is an offline TXT reader with local music playback for the round 360 x 360 display on the dual-CS43131 SNOWSKY DISC. This source edition includes English documentation, one English sample story, [Please Hold](assets/sample.txt). The app still offers both Chinese and English menus. See [User-Guide.txt](User-Guide.txt) for installation, controls and troubleshooting.

See [CHANGES.md](CHANGES.md) for changes since 1.4.2.

## Local music

Tap **Music** on the shelf or in the reading menu. Put MP3, FLAC and WAV files in `Music/` on the card or browse from the root. Open a track, then tap **Library** or **Menu** to go back. Playback continues through screen sleep. While playing or paused, the hardware keys control volume and pause. Use touch for reading. **Stop** releases the audio session.

The **Sound** button opens playback order, DRE, filter and digital gain controls. Tap or drag the progress bar to seek. See [User-Guide.txt](User-Guide.txt) for limits and troubleshooting.

### Audio design

This build targets local wired output on the dual-CS43131 DISC. It dynamically loads the newer firmware `/usr/lib/libfiio_decoder.so` ABI and needs `GetAudioMediaInfoSimple` as an ABI marker. The SDK headers are compiled with `MAKE_NEW_FIIO_DECODER`. The firmware decoder is not bundled. The app does not take over the stock queue or provide Bluetooth, USB or network playback.

A producer decodes one file at a time into a single-producer, single-consumer ring of 256 cells, each holding up to 512 stereo S32_LE frames. A separate worker owns PCM and the DAC session. It keeps both open across automatic equal-rate transitions. At a rate change it drains the old stream and opens a new one without requesting app-side resampling. The 1 MiB queue is bounded and cancellation interrupts waits for free space. The UI joins both workers before replacing the folder snapshot.

The SDK does not document the time unit of AudioCodecSeek. Seeking restarts decoding off the UI thread and discards frames up to the target second. Long seeks may take time. FLAC STREAMINFO and standard WAV headers supply durations when available. Other durations and bitrates are estimates from file size and decoder metadata. The display reports source information, not a measurement of the DAC.

### Volume profiles and startup

Open Sound > Gain to choose Low or High and select the jack manually.
The 3.5 mm and 4.4 mm profiles adjust digital attenuation. They do not
route audio, switch an analog amplifier or follow the system setting.
The first launch defaults to Low and 3.5 mm. Start quietly with your
headphones off your ears. Check the level before listening.

Volume zero mutes. At the same step from 1 to 120, High applies 6 dB
less attenuation. At 120 the display reads -6 dB on Low and 0 dB on
High. These figures describe DAC settings. Actual loudness depends on
your headphones and output. The jack curves differ below step 40.

When switching profiles, Inkdisc lowers the step if needed to avoid a
louder digital setting. For example, Low 70 becomes High 58 at -31 dB.
Switching back to Low keeps 58 and plays more quietly. At the very
lowest steps, switching can mute output. Raise the volume one step at
a time. Holding Volume + stops at 104. Use single presses above 104.

Inkdisc stores the profile and volume in apps/inkdisc/data/sound_v2.
On launch it recalls up to step 32 on Low, 26 on High with 3.5 mm or
28 on High with 4.4 mm. This limits startup to -52 dB or quieter.
Older settings are imported from sound_v1 without overwriting it.
Volume numbers can differ substantially from earlier versions.

The mapping models wired volume paths observed on DISC firmware 2.73. The UI publishes one atomic half-dB attenuation code. The audio worker applies it with disc_hw_audio_set_attenuation() to both channels without reopening PCM. Mute uses code 255 and silent frames. Code 0 passes the original samples at unity. Analog output has not been measured.

The second field in sound_v2 stores order in bits 0–1, DRE in 2–3, filter in 4–6, High in 7 and 4.4 mm in 8. Reset DAC defaults only clears DRE and filter overrides. Inkdisc never writes the firmware settings database.

### PCM timing

At 44.1 kHz Inkdisc requests four 882-frame periods, or 80 ms in total. A stock session used two 7,056-frame periods, or 320 ms. A larger hardware queue can delay a pause because Inkdisc sends silence while paused. On first open the consumer looks ahead for about 40 ms in the existing queue, with at most 40 one-millisecond waits. A track boundary, a full ring or cancellation ends the wait early. Subsequent same-rate songs reuse the stream without priming. The change leaves the source samples and the ALSA buffer size unchanged. Check timing and underruns on a real DISC.

## Optional mixer check

See [the optional marker and instructions](tests/gain-check.txt). The installation package excludes that file. The check reads public controls before and after opening the output and writes a new local report. It never selects a gain. Run `tests/gain_check_test.c` with MSVC to check the marker, mock mixer and report handling.

## Screen timeout

Select **Screen off** from the library or **Screen** from the reading menu. Pick 30 seconds, 1, 2, 5 or 10 minutes, or **Never**. The default is two minutes. A short press of Power wakes the display and restores brightness. This only controls the display inside Inkdisc.

The app saves seconds and a format version in `data/screen_timeout`. A zero delay means Never. Missing or invalid preferences fall back to two minutes. Keep `data/`, your personal font and your books when updating. Existing language, style and reading position formats are unchanged.

The app measures inactivity with a monotonic clock. Input restarts the timer. While the display is dark it skips rendering and pagination. Touch input sleeps before the LCD and wakes after it. The wake guard ignores residual touches until release. Automatic blanking is suspended when the key device is unavailable.

## Build in Linux or WSL 2

Use the SNOWSKY DISC third-party app SDK. The reference checkout is commit `6289c1d`. The SDK provides the MIPS GCC 8 toolchain, LVGL 8.4, FreeType, the framebuffer and touch drivers, tinyalsa and the DISC hardware library. Keep the checkout on a Linux filesystem to preserve executable bits, symbolic links and case-sensitive names.

Extract the archive so that `examples/inkdisc/Makefile` is inside the SDK. For a fresh installation, run these commands from the SDK root. Replace the archive path with its actual location. If you already have an inkdisc directory, back up your modifications and merge the updated sources, headers, Makefile, documentation and assets before building. Run `make -C examples/inkdisc clean` first if the previous build directory still contains the old sample book. This removes the generated build directory.

```sh
unzip -n "/path/to/Inkdisc-1.4.3-source.zip" -d examples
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
make B=../Inkdisc-1.4.3 SDK_ROOT="$HOME/snowsky_disc_third_party_application" package
```

Use `../Inkdisc-1.4.3/tfcard/` for installation. The default clean target only removes the local `build/` directory.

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
| engine.h | PCM queue, output transitions, track ordering and gain mapping |
| track_info.h | Source metadata and duration estimation |
| player_ui.h | Bilingual player, progress and DAC settings |
| tests/queue_test.c | Two-thread frame integrity and cancellation tests |
| tests/gapless_pair.py | Optional continuous WAV pair for device checks |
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

Run the standalone queue stress test from a Visual Studio developer prompt in `tests/`.

```bat
cl /std:c11 /O2 queue_test.c
queue_test.exe
```

Run `python gapless_pair.py` to create a quiet two-file WAV fixture. Each file is four seconds. The desktop tests check raw PCM continuity, not timing or analog behavior. Real gaps remain possible with slow storage, decoder delay or padding, output underruns and unsupported source rates.

The 1.4.3 installation build used Clang and LLD with the SDK's MIPS headers, startup objects and libraries. Its ELF headers matched little-endian MIPS32r2 O32 FP64, the loader was `/lib/ld-linux-mipsn8.so.1`, and the highest glibc symbol version was GLIBC_2.28. The supplied Makefile follows the SDK GCC build path. That path has not been run in WSL for this edition.

The desktop tests simulate the decoder stream, PCM writes, display, touch power and physical keys. They cannot confirm audible playback or compatibility with a particular firmware decoder. Desktop checks cannot verify the physical keys, touch calibration, power handling, firmware fonts or TF card permissions on a DISC. Review the SDK's redistribution terms for the hardware library before publishing a binary.
