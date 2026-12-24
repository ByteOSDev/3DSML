# 3DSML Theme Format

Status: implemented in source; physical Original 3DS validation remains. The importer supports QR capture, verified HTTPS ZIP downloads, bounded allowlisted extraction, static LZ11 backgrounds, standalone PNG artwork, imported-theme activation, global/per-module assignments, palette overrides, previews, and BCSTM playback.

## Goals

- Keep imported themes inside `sdmc:/3ds/3DSML/themes/`.
- Never write to Nintendo HOME Menu extdata or Anemone's installed-theme data.
- Keep built-in palettes available as recovery choices.
- Validate paths, file sizes, image dimensions, and audio metadata before use.
- Allow themes with only a palette, artwork, or music.

## Package layout

```text
ExampleTheme/
  theme.ini
  body_LZ.bin
  preview.png
  background_top.png
  background_bottom.png
  bgm.bcstm
```

The Anemone importer also accepts uppercase `BODY_LZ.BIN` and `BGM.BCSTM`. Music is stored canonically as `music.bcstm`.

## Manifest

UTF-8, line-oriented key/value format. Unknown keys are ignored. Supported color keys accept six-digit hexadecimal RGB values.

```ini
format=1
name=Example Theme
author=Theme Author
source=https://example.invalid/theme
color_background=#F1EDE4
color_panel=#FFFFFF
color_text=#252B35
color_muted=#747D89
color_accent=#7865C9
color_accent_dark=#5947A7
color_line=#E2DED6
```

Missing colors use an artwork-derived palette when converted top-screen artwork exists; otherwise the selected built-in palette remains in effect.

## Asset support

- `body_LZ.bin`: bounded LZ11 decompression and extraction of supported static HOME Menu RGB565 top/bottom frames. Animated frames and HOME Menu-specific effects are not reproduced.
- `background_top.png`, `background_bottom.png`: decoded and converted to RGB565 screen backgrounds.
- `preview.png`: decoded and converted to RGB565 for the imported-theme manager preview.
- PNG decoder: non-interlaced, 8-bit RGB, RGBA, indexed, grayscale, and grayscale-alpha; maximum source dimensions 512×256; chunk CRCs are checked.
- `bgm.bcstm`: stored as `music.bcstm` and streamed through NDSP. Supported encodings are PCM8, PCM16, and DSP ADPCM. The stream is limited to one or two channels, 8–48 kHz, and 16 MiB. IMA ADPCM, FSTM, big-endian CSTM, and more than two channels are unsupported.
- BCSTM loop points are honored when the loop start is block-aligned. Non-aligned loop starts play through once rather than attempting an incorrect loop.
- Palette values: supported `color_*` keys override the artwork-derived or built-in palette.

## Anemone compatibility and safety

Anemone QR codes resolve to theme ZIP URLs. 3DSML captures a frame with the outer camera, accepts HTTPS URLs only, downloads with certificate validation, and extracts only recognized files. Path traversal, symlinks, encrypted entries, duplicate assets, unsupported archive entries, and excessive expanded sizes are rejected. Failed imports remove their staging directory and partial assets.

Imported files and assignments remain within 3DSML's own SD-card directory. The importer does not install the theme into HOME Menu extdata.

## Theme manager and persistence

The Settings theme manager lists imported themes, starts QR imports, shows the converted preview, and deletes a theme only after confirmation. Press A to apply the selected imported theme to the assignment target; use L/R to cycle between Global and the nine modules. Assignments are stored in `sdmc:/3ds/3DSML/theme_assignments.dat`.

When a module with an assigned imported theme becomes active, its `music.bcstm` starts automatically if present. The Music library also lists BCSTM files from `sdmc:/music`; L pauses/resumes and Y stops playback.

## Remaining validation

- [ ] Validate outer-camera QR capture on an Original 3DS.
- [ ] Verify top/bottom texture positioning, palette contrast, and memory use on an Original 3DS.
- [ ] Verify BCSTM PCM8, PCM16, and DSP ADPCM playback, stereo routing, looping, pause/resume, stop, and end-of-stream cleanup on an Original 3DS.
- [ ] Verify switching between themes with and without music and deleting the active theme.
- [ ] Verify malformed ZIP, PNG, and BCSTM samples fail without crashes or partial theme folders.

## Audio backend selection

At boot, 3DSML offers OpenDSP, a local DSP firmware dump, and no sound. The firmware-dump option uses `sdmc:/3ds/dspfirm.cdc`; when the file is absent, the app explains how to create a personal dump through Luma3DS Rosalina. 3DSML does not dump or redistribute Nintendo firmware.
