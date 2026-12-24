# Anemone theme integration

## Goal

Import themes from the same QR codes used by Anemone3DS and use supported assets inside 3DSML. Imported files stay inside 3DSML's SD-card directory; the app does not install themes into or modify HOME Menu extdata.

## Supported import pipeline

1. Capture a QR frame with the outer camera and decode its HTTPS URL with quirc.
2. Download the ZIP over verified HTTPS with a bounded transfer.
3. Inspect and extract only allowlisted files with miniz. Reject unsafe paths, symlinks, encrypted entries, duplicate assets, unsupported entries, and size overflows.
4. Validate and decompress supported LZ11 `body_LZ.bin` files.
5. Convert supported static top/bottom HOME Menu RGB565 textures to row-major files.
6. Store imported themes under `sdmc:/3ds/3DSML/themes/`.

## Current implementation

- [x] Eight built-in color presets.
- [x] Regular, List, and Grid launcher layouts.
- [x] QR camera capture and HTTPS URL decoding.
- [x] Bounded HTTPS ZIP download and allowlisted extraction.
- [x] ZIP path, symlink, encryption, duplicate, and expanded-size validation.
- [x] LZ11 decoding and bounded static background extraction from `body_LZ.bin`.
- [x] Converted RGB565 background rendering on both screens.
- [x] Imported theme activation and persistent global assignment.
- [x] Persistent per-module imported theme assignment for all nine modules.
- [x] Palette overrides from supported `color_*` keys in `theme.ini`.
- [x] Derived palette fallback based on converted top background artwork.
- [x] Imported-theme manager with listing, QR import, confirmed deletion, and a preview of converted top-screen artwork.
- [ ] Decode and display the package's standalone `preview.png`.
- [ ] Decode standalone `background_top.png` and `background_bottom.png` assets.
- [ ] BCSTM parsing, streaming playback, looping, and music controls.
- [ ] Physical Original 3DS validation of theme rendering, memory use, and audio.

## Current limitations

Anemone's HOME Menu format is not a one-to-one match for 3DSML. The importer currently converts supported static RGB565 frames from `body_LZ.bin`; animated flipbook frames and other HOME Menu effects are not reproduced. The manager preview uses the converted top-screen background, not the ZIP's standalone `preview.png`.

The ZIP importer recognizes and stores BCSTM music assets, but 3DSML does not yet decode or play them. It must not be described as supporting theme music until a bounded streaming decoder is implemented and tested on Original 3DS hardware.

## Persistence

Imported-theme global and per-module assignments are stored in `sdmc:/3ds/3DSML/theme_assignments.dat`. Imported files are stored under `sdmc:/3ds/3DSML/themes/`. Removing an imported theme clears any assignments that refer to it.

## References

- [Anemone3DS usage guide](https://github.com/astronautlevel2/Anemone3DS/wiki/Usage)
- [Anemone3DS source and releases](https://github.com/astronautlevel2/Anemone3DS)
- [3DS HOME Menu BCSTM format notes](https://www.3dbrew.org/wiki/BCSTM)
