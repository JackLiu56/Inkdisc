# Inkdisc 1.8.2

- Curve the scrollbar along the right edge of the round screen in the book and music lists. Its rounded thumb follows the list as you drag or flick.
- Keep the thumb visible in long folders and hide the bar when everything fits on screen.
- Cache the shape of the arc and test the scrollbar at the start, middle and end of the list in all three themes.

# Inkdisc 1.8.1

- Display the DISC local time in 24-hour format alongside the battery on every screen.
- Keep the clock and charging indicator fixed during page turns and menu transitions. Book layout and pagination are unchanged.
- Pause clock checks while the screen is off and refresh on wake. A failed clock read shows --:-- until the next successful check.

# Inkdisc 1.8.0

- Scroll vertically in the book and music lists. Flick for momentum and tap to stop without opening a file. Rows snap into place when scrolling ends.
- Keep controls in place and show a scrollbar and item range. Move up or down four rows with the arrows. Keep the last four items visible at the end of a long list.
- Slide into folders and restore the previous position on return. Turn off Menus for direct dragging without inertia or animated transitions.
- Keep horizontal page turns in books and preserve the playback queue while browsing.
- Add desktop tests for gestures, navigation, large folders and playback during scrolling.

# Inkdisc 1.7.0

- Add press and release feedback across the library, reader, keypad, settings and player. Slide off a button to cancel.
- Add Cover, Slide, Fade and Off for page turns. Preview the effect in Settings > Animations > Page turn.
- Configure button feedback and menu transitions independently. Choose Fast, Normal or Slow for menu and page transitions.
- Keep rapid page turns responsive by skipping intermediate frames. Reuse rendered pages during transitions.
- Add desktop tests for animation timing, touch cancellation, saved preferences and playback controls during transitions.

# Inkdisc 1.6.0

- Replace Start over with Go to in the reading menu. Enter a page number, or tap First for page 1. The two ten-percent shortcuts stay in place.
- Accept requests while the book is being paginated. Cancel or correct an out-of-range page without moving the reading position.
- Split the application into 16 separately compiled C files. Preserve the existing settings and reading progress formats.
- Add desktop tests for page selection, repositioning after a font change, persistence and playback controls.

# Inkdisc 1.5.0

- Open Settings from the library or the reading menu. About shows the installed build version.
- Adjust the backlight with a slider or the minus and plus buttons. Inkdisc remembers the level, restores it on wake and returns to the original brightness on normal exit.
- Follow system uses the brightness from launch. Screen timeout is now in Settings.
- Existing reading positions, themes, language and music settings are preserved.

# Inkdisc 1.4.5

- Test release workflow

# Inkdisc 1.4.4

- Removed the manual jack selector. Both outputs use the previous 3.5 mm curve. For users of the 4.4 mm setting, this can raise the digital level by up to 2 dB below step 40.
- Low and High now keep the volume step fixed. Selecting High immediately adds 6 dB at any nonzero step. The launch limit and the key repeat limit remain active.
- Added battery percentage and charging and low-battery indicators on all screens. Reads capacity and current_now from cw221X-bat every three seconds while awake.
- Preserved 1.4.3 preferences while retiring the jack bit. No changes to PCM buffering, playback order, DRE or filters.

# Inkdisc 1.4.3

- Added Sound > Gain with Low and High digital gain and manual jack selection. The player shows gain and DAC attenuation in dB.
- Added four 120-step curves. Profile changes can reduce the step to keep the digital level from rising. Launch level stays at or below -52 dB.
- Added sound_v2 and conservative import from sound_v1. Playback order, DRE and filter selections carry over.
- Added bounded startup prebuffering in the decoder queue. Automatic equal-rate transitions keep the existing output session.
- Extended tests for volume curves, profile transitions, startup limits, settings migration, short songs, cancellation and unity output.

# Inkdisc 1.4.2

Volume zero mutes. Steps 1 through 88 retain the previous 0.5 dB spacing.
Steps 89 through 120 use 1 dB spacing. Step 104 matches the former maximum
of -16 dB. Step 120 now uses zero digital attenuation, 16 dB above the
previous maximum. This controls DAC attenuation only. It leaves hardware
gain selection to the firmware and driver. Start low with headphones off
your ears. Use individual presses or taps above 104. Hardware auto-repeat
stops increasing at 104. The launch ceiling remains 48.

The optional gain-check.txt marker enables a local mixer report on the first
audio open of each run. The installation package leaves diagnostics off.
The filter names, DRE settings, progress files and startup volume cap are
unchanged. Physical gain and output levels have not been verified on DISC.

# Inkdisc 1.4.1

The filter picker and the Sound screen now use the DISC menu labels.
The IDs and the preference format are unchanged. An existing selection
keeps the same SDK filter after an upgrade. Audio gain, volume, DRE,
playback and reading behavior are unchanged.

| SDK index | English | Chinese |
| --- | --- | --- |
| 0 | FAST_LL | 短延迟陡降 |
| 1 | SLOW_LL | 短延时缓降 |
| 2 | SLOW_PC | 缓降 |
| 3 | FAST_PC | 陡降 |
| 4 | NON_OS | 参考超级缓降 |
| 5 | Wideband_FF | 参考短延时陡降 |

# Inkdisc 1.4

Changes from Inkdisc 1.3 for the dual-CS43131 DISC.

- Added 120 levels, a mute position, volume memory and a launch ceiling of 48. This is an independent scale. The maximum attenuation code at the loudest position is unchanged from 1.3.
- Added a bilingual Sound screen with playback order, DRE, six PCM filters and a reset action for DAC overrides. The first run leaves both DAC options at SDK defaults.
- Added repeat one, repeat all and shuffle alongside sequential playback.
- Added source rate, bit depth, bitrate, total time and touch seeking when metadata allows. Long jumps use cancellable decoding and can take time.
- Added buffered equal-rate automatic transitions. The player reopens the audio output for rate changes. Tracks containing padding may still have gaps.
- Retained bilingual reading, TXT layout, reading progress, screen timeout, launcher icon and the sample book. New sound preferences use a separate file.

## Validation

The desktop tests exercise queue continuity, simulated rate changes, volume, fault handling, progress, UI navigation and screen sleep. The separate Windows stress test covers 96 synthetic tracks and 8,452,656 stereo frames. Test the DAC, output level, real decoder, touchscreen, DRE and filter changes on a physical unit. The optional WAV pair tests a four-second boundary with no intentional silence.
