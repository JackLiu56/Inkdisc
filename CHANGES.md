# Inkdisc 1.3

Changes relative to the Inkdisc-main 1.2 source package.

- Added local music playback from the library and reading menu. MP3, FLAC and WAV use the firmware decoder and wired output. The player shows elapsed time, the reported sample rate, playback status and volume.
- Added folder browsing, automatic next track, previous, next, pause, resume and stop. Playback continues while reading and while the display sleeps.
- Added a playback worker in `audio.h` and a bilingual browser and player in `music.h`. The reader and music browser keep separate file lists.
- Updated `screen.h` for hardware controls and `disc.h` for queue advancement during display sleep. Volume keys turn pages again after Stop. The center of the reading screen always opens the menu once pagination is ready.
- Updated the Makefile to include the decoder and tinyalsa headers and create the Music folder. Updated the English guides, test harness and previews.
- Preserved the app name, icon, sample book, settings and reading positions. No preference migration is required.

## Physical device checks still needed

1. Use wired output with headphones off your ears. Try a 44.1 kHz stereo WAV at a low level, then an MP3 and a 48 kHz FLAC.
2. Check pause, volume zero, manual track changes and automatic transitions between different rates.
3. Open a book, turn pages, let the display time out and check that playback continues. Test the hardware keys before waking the display.
4. Stop music, verify page keys, exit and confirm the original player works again. Check that the book position survives relaunch.
