# Inkdisc · 墨页

**English** · [简体中文](./README.zh-CN.md)

[![Latest release](https://img.shields.io/github/v/release/JackLiu56/Inkdisc?style=flat-square&color=166454)](https://github.com/JackLiu56/Inkdisc/releases/latest)
[![Release asset downloads](https://img.shields.io/github/downloads/JackLiu56/Inkdisc/total?style=flat-square&color=316859)](https://github.com/JackLiu56/Inkdisc/releases)
[![GitHub stars](https://img.shields.io/github/stars/JackLiu56/Inkdisc?style=flat-square&color=a34429)](https://github.com/JackLiu56/Inkdisc/stargazers)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-Support%20my%20projects-yellow?logo=buymeacoffee)](https://www.buymeacoffee.com/jackliu56)

Read a book and listen to music on your **SNOWSKY DISC**. Inkdisc fits each line of text to the round display, remembers your place, and keeps your music playing when you return to the book or turn off the screen.

**[Download for DISC](https://github.com/JackLiu56/Inkdisc/releases/latest)** · [User guide](./inkdisc/User-Guide.txt) · [Changelog](./inkdisc/CHANGES.md) · [Report an issue](https://github.com/JackLiu56/Inkdisc/issues)

![Inkdisc on the round DISC display, showing a book, the reading menu and the music player](./inkdisc/screenshots/Inkdisc-Cover-EN.png)

## Install on DISC

You’ll need a SNOWSKY DISC with third-party app support and a writable microSD (TF) card.

1. Open the [latest release](https://github.com/JackLiu56/Inkdisc/releases/latest) and download the archive ending in **`-TF.zip`** under **Assets**. The `-source.zip` file and GitHub’s **Source code** archives are for developers.
2. Unzip the package. Merge the `apps/`, `Books/` and `Music/` folders into the **root of the card**. Open `apps/inkdisc/` from the card root and check that it contains `app.json`.
3. Insert the card, open `apps/inkdisc/app.json` in the DISC file browser and confirm installation. Keep the card inserted.
4. Launch **墨页**. Tap **English** in the upper right of the library to change the menu language. Try the included story [Please Hold](./inkdisc/assets/sample.txt).

**Updating?** Exit Inkdisc first. Replace matching app files, keep `apps/inkdisc/data/`, your custom `font.ttf` and your books, then open `app.json` again. Your reading positions and preferences live in `data/`.

## Read with music

Open a book, tap the center of the page and choose **Music**. Select a track, tap **‹ Menu**, then **Resume**. You can turn pages by touch while the physical buttons control playback.

| Action | Touch | Hardware keys |
| --- | --- | --- |
| Browse books or music | Drag up or down, or tap the arrows to move four rows | Volume + / − when playback is stopped |
| Previous / next page | Tap left / right, or swipe right / left | Volume + / − when playback is stopped |
| Reading menu | Tap the center of the page | Play when playback is stopped |
| Go to a page | Tap **Go to** in the reading menu, enter a number and tap **Go** | — |
| Pause / resume music | Tap **Pause** or **Play** in the player | Play while a track is active |
| Adjust volume | Tap **−** or **+** in the player | Volume keys while playing or paused |
| Turn the screen off or wake it | Open **Settings → Screen timeout** from the library or reading menu | Short press Power |

Tap **Stop** in the player to return the keys to reading mode. Pausing keeps them assigned to music.

## Features

- **Reading** — Five text sizes, Paper, Night and Jade themes, automatic progress saving and jumps of about 10% through a book.
- **Page numbers** — Tap **First** for page 1. You can enter a page while the total shows **…** and cancel while waiting. Changing the font or size changes page numbers.
- **Books** — Put plain `.txt` files up to 12 MiB each in `Books/`. Use UTF-8, UTF-16 with a byte order mark, or common GBK text. Convert EPUB and PDF books to plain text first.
- **Music** — Browse local MP3, FLAC and WAV files in `Music/`. Play in order, repeat one, repeat all or shuffle. Drag the progress bar to seek when the duration is known.
- **Sound** — Adjust 120 volume steps, Low or High digital gain, DRE and six DAC filters. Step 0 mutes playback.
- **Folders** — In the library and music list, a curved scrollbar shows your position when a folder has more than four items. Flick to scroll, then tap the moving list to stop it. Rows snap into place when scrolling ends. Go up one level to return to the same spot. Turn off **Menus** in **Settings → Animations** for direct dragging without inertia.
- **Animations** — Open **Settings → Animations** to toggle button and menu feedback. Tap **Page turn** to preview Cover, Slide or Fade, or choose Off. Speed applies to menu and page transitions.
- **Brightness** — In **Settings → Brightness**, drag the slider or tap **− / +** to adjust the backlight from 5% to 100%. Inkdisc remembers your choice. **Follow system** uses the brightness at launch. Exiting normally restores that level.
- **About** — Open **Settings → About** to check the installed version, even when offline.
- **Clock** — Every screen shows the local time on your DISC in 24-hour format beside the battery. The clock stays in place during page turns and refreshes when you wake the screen.
- **Screen timeout** — Set the timeout to 30 seconds or to 1, 2, 5 or 10 minutes. Choose **Never** to keep the display on. The default is two minutes.

<details>
<summary><strong>View nine screens</strong></summary>

![Library, reading, text settings, brightness, music library, player, sound, gain and filters](./inkdisc/screenshots/Inkdisc-Overview-EN.png)

![Settings, animation controls and page turn preview](./inkdisc/screenshots/Inkdisc-Motion-EN.png)

The previews show sample books and tracks. A green bolt indicates charging. When the battery is discharging at 15% or below, the icon turns red.

</details>

## Playback notes

**Lower the volume before selecting High.** At the same nonzero volume step, High applies 6 dB less digital attenuation. Switching gain keeps the volume number fixed. Both headphone jacks use the same curve.

Inkdisc plays through the wired outputs using the DISC firmware decoder. Bluetooth, USB audio and streaming are unsupported. If books open but music fails, check the firmware and try a stereo 44.1 kHz WAV file.

Automatic transitions between tracks at the same sample rate keep the audio output open. A continuous FLAC or WAV album is a good test. MP3 padding, changes in sample rate and slow storage can still cause audible gaps.

<details>
<summary><strong>Audio implementation and diagnostics</strong></summary>

One thread decodes stereo S32_LE frames into a queue. Another handles PCM output and the DAC. At 44.1 kHz the app requests four 882-frame periods, about 80 ms in total. When opening a stream it first queues about 40 ms of audio if available. Consecutive tracks at the same sample rate reuse the stream.

For a read-only snapshot of ALSA mixer controls, follow the [optional diagnostic instructions](./inkdisc/tests/gain-check.txt). Diagnostics are off by default. Remove the marker file when you finish testing.

</details>

## Build from source

Use Linux or WSL 2 on x86-64. Keep both repositories on the Linux filesystem. The [DISC SDK](https://github.com/GoldMinerFangFish/snowsky_disc_third_party_application) supplies the MIPS cross-compiler and libraries.

```sh
cd ~
git clone https://github.com/GoldMinerFangFish/snowsky_disc_third_party_application.git
git clone https://github.com/JackLiu56/Inkdisc.git
cd Inkdisc
make -C inkdisc SDK_ROOT="$HOME/snowsky_disc_third_party_application" package
```

Run the make command from the repository root. It uses [inkdisc/Makefile](./inkdisc/Makefile). If you downloaded the `-source.zip` archive, extract it and run the same command from the folder containing `inkdisc/`.

Copy the **contents** of `inkdisc/build/tfcard/` to the card. To put the output beside the `inkdisc/` source folder, add `B=../Inkdisc-build` to the make command. The package will be in `Inkdisc-build/tfcard/` under the repository root.

<details>
<summary><strong>Compiler troubleshooting and audio tests</strong></summary>

If `cc1` reports a missing host library such as `libisl.so.19`, run this check in the SDK directory and install the matching host libraries.

```sh
cd "$HOME/snowsky_disc_third_party_application"
LD_LIBRARY_PATH="$PWD/toolchain/usr/lib/x86_64-linux-gnu" ldd toolchain/usr/lib/gcc-cross/mipsel-linux-gnu/8/cc1
```

The [queue test](./inkdisc/tests/queue_test.c) checks frame continuity on Windows. The [WAV generator](./inkdisc/tests/gapless_pair.py) creates two consecutive files for listening tests on DISC. When [reporting an issue](https://github.com/JackLiu56/Inkdisc/issues), include the DISC firmware, Inkdisc release, file format and steps to reproduce it.

</details>

## Credits

Inkdisc is a third-party project built with the DISC SDK, LVGL, FreeType, lv_drivers and tinyalsa. See the [component notices](./inkdisc/assets/licenses/) for details. The device supplies the system font and audio decoder.

[Source layout, build and tests](./inkdisc/DEVELOPMENT.md)
