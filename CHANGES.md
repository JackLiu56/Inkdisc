# Inkdisc 1.2 for DISC

Changes relative to the Inkdisc main archive at commit `873d7b74877f8012ab22e9c1faf857b91527a008`.

## Reader

- `reader.c` adds the Screen off menu in both languages. Open it from the library or the reading menu. Choose 30 seconds, 1, 2, 5 or 10 minutes, or Never. The default is 2 minutes. The reader stores this preference in `data/screen_timeout`.
- `screen.h` tracks inactivity, saves progress before sleep, restores brightness on wake and ignores residual touches until release. It skips automatic sleep while a finger is down, while locating a page or when the hardware keys are unavailable.
- `disc.h` connects those functions to the hardware. Rendering and pagination pause while the screen is dark. Press Power briefly to wake it.

## Packaging and checks

- `Makefile` tracks the new header and packages the original English `assets/sample.txt` as `Books/Please-Hold.txt`. It also copies the full guide to the card.
- `README.md` and `README-English.txt` cover the new settings. `User-Guide.txt` replaces the versioned 1.1 guide. The Inkdisc notice includes the new version.
- `tests/check.c` exercises timeout choices, preference loading, wake behavior, simulated hardware failures and pagination of Please Hold. `tests/icons.js` supports the additional preview frames.

## Upgrade

Exit Inkdisc and merge the new app files into the existing folder. Keep your data, personal font and books. The launcher name, icon, text decoder, font renderer and existing progress format are unchanged. The TF archive reuses the 1.2 MIPS executable because the production sources match that build byte for byte. It contains no user preferences. Test sleep and wake on your DISC before relying on the timer.
