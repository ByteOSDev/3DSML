# Anemone theme integration

## Goal

Import themes from Anemone3DS QR codes and use supported assets inside 3DSML. Imported files remain under 3DSML's SD-card directory. The importer does not install themes into or modify Nintendo HOME Menu extdata.

## Import pipeline

1. Capture a frame with the outer camera and decode an HTTPS URL with quirc.
2. Download the ZIP with TLS certificate validation and bounded transfer size.
3. Inspect the archive with miniz and extract only allowlisted files. Reject unsafe paths, symlinks, encrypted or unsupported entries, duplicate assets, and excessive expanded sizes.
4. Convert supported static HOME Menu LZ11 RGB565 backgrounds.
5. Decode supported PNG artwork and convert it to RGB565 textures.
6. Validate and store BCSTM music for streamed playback.
7. Save the theme under `sdmc:/3ds/3DSML/themes/`.

## Implemented features

- [x] QR capture and HTTPS URL validation.
- [x] Bounded HTTPS ZIP download.
- [x] Safe allowlisted extraction and cleanup of failed imports.
- [x] LZ11 decompression and static top/bottom background extraction from `body_LZ.bin`.
- [x] PNG decoding for 8-bit RGB, RGBA, indexed, grayscale, and grayscale-alpha images.
- [x] PNG CRC checking, size/dimension bounds, filter reconstruction, and RGB565 conversion.
- [x] Custom top- and bottom-screen background rendering.
- [x] Imported-theme preview rendering, preferring `preview.png` and falling back to converted top-screen artwork.
- [x] Imported-theme activation and persistent global/per-module assignment for all nine modules.
- [x] Palette overrides from supported `color_*` keys in `theme.ini`, with an artwork-derived fallback palette.
- [x] Confirmed deletion, including generated textures and assignment cleanup.
- [x] BCSTM stream parsing, block-based streaming, DSP ADPCM/PCM8/PCM16 playback, looping, pause, resume, and stop.
- [x] Automatic playback of the active imported theme's `music.bcstm`.
- [x] Music library support for BCSTM files with pause and stop controls.

## Compatibility limits

- HOME Menu `body_LZ.bin` animation, flipbook frames, and other HOME Menu effects are not reproduced; supported static RGB565 frames are converted.
- Standalone PNG support is limited to non-interlaced, 8-bit RGB/RGBA/indexed/grayscale/grayscale-alpha images up to 512×256. Other PNG bit depths and interlaced images are rejected.
- BCSTM playback supports little-endian CSTM files, one or two channels, PCM8, PCM16, and DSP ADPCM, with bounded file and block sizes. IMA ADPCM, FSTM, big-endian files, and streams with more than two channels are not supported.
- BCSTM loop points must begin on a block boundary for looping. If a loop start is not block-aligned, playback falls back to playing through once.
- Physical Original 3DS testing is still required for audio stability, texture memory, frame pacing, camera capture, and theme switching.

## Persistence

Imported-theme global and per-module assignments are stored in `sdmc:/3ds/3DSML/theme_assignments.dat`. Imported assets are stored under `sdmc:/3ds/3DSML/themes/`. Removing a theme clears assignments that refer to it.

## References

- [Anemone3DS usage guide](https://github.com/astronautlevel2/Anemone3DS/wiki/Usage)
- [Anemone3DS source and releases](https://github.com/astronautlevel2/Anemone3DS)
- [3DS HOME Menu BCSTM format notes](https://www.3dbrew.org/wiki/BCSTM)
