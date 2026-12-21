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
