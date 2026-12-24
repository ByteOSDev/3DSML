# 3DSML Theme Format

Status: partially implemented. QR capture, HTTPS ZIP download, bounded allowlisted extraction, LZ11 decoding, static background extraction, imported-theme activation, per-module assignment, RGB565 background rendering, and manifest palette overrides exist. Preview display and BCSTM playback remain outstanding and all rendering requires O3DS validation.

## Goals

- Keep imported themes inside `sdmc:/3ds/3DSML/themes/`.
- Never write to Nintendo HOME Menu extdata or Anemone's installed-theme data.
- Keep built-in palettes available as recovery choices.
- Validate every path, file size, image dimension, and audio header before activation.
- Allow themes with only a palette, only artwork, or only music; unsupported assets must not make a theme unusable.

## Package layout

A 3DSML theme package is a ZIP containing one `theme.ini` and optional assets:

```
ExampleTheme/
  theme.ini
  preview.png
  background_top.png
  background_bottom.png
  music.bcstm
```

The importer must accept a bounded archive size, reject absolute paths, parent-directory components, duplicate normalized paths, symlinks, encrypted entries, and decompressed-size overflows. Extraction must occur in a temporary directory. A theme becomes visible only after every declared asset passes validation and the final directory rename succeeds.

## Manifest

UTF-8, line-oriented key/value format. Unknown keys are ignored for forward compatibility. Values are bounded and must not contain control characters.

```ini
format=1
name=Example Theme
author=Theme Author
source=https://example.invalid/theme
background_top=background_top.png
background_bottom=background_bottom.png
preview=preview.png
music=music.bcstm
color_background=#F1EDE4
color_panel=#FFFFFF
color_text=#252B35
color_muted=#747D89
color_accent=#7865C9
color_accent_dark=#5947A7
color_line=#E2DED6
```

Missing colors inherit the selected built-in preset. Missing artwork and music are valid. The importer must not treat an arbitrary Anemone `body_LZ.bin` as a PNG or assume it is directly renderable by Citro2D.

## Asset support and validation

- PNG backgrounds: validate PNG signature, dimensions, decoded byte budget, and texture limits before GPU allocation. Keep a low-memory fallback for O3DS.
- BCSTM: validate magic, block offsets, channel count, sample rate, loop points, and total decoded/streamed memory before playback. Use bounded streaming; do not decode a full track into RAM.
- Preview: optional, bounded thumbnail; never required for activation.
- Attribution: retain source and author metadata in the manager.

## Anemone compatibility

Anemone QR codes resolve to theme ZIP URLs. 3DSML captures one frame from the outer camera, decodes HTTPS URLs with quirc, downloads with certificate verification and bounded transfer size, and extracts only allowlisted assets from a ZIP using miniz. Path traversal, encrypted entries, symlinks, duplicate assets, and excessive expanded sizes are rejected. HOME Menu `body_LZ.bin` is a separate binary format; conversion must be implemented and tested rather than guessed.

The current YACM conversion action accepts a standalone `body_LZ.bin`, validates the LZ11 stream and HOME Menu body version, then exports supported static RGB565 backgrounds as row-major files named `background_top.rgb565` and `background_bottom.rgb565` in a new folder under `sdmc:/3ds/3DSML/themes/`. It does not yet parse ZIP archives, display the converted images, or activate imported themes. Unsupported or malformed body data is rejected without changing the active palette.

## Theme manager behavior

- List built-in and imported themes with name, author, and preview when available.
- Preview without applying.
- Apply a built-in palette globally or assign a built-in palette independently to each of the nine modules. The per-module assignment UI is implemented. Imported-theme assignment remains pending.
- Delete imported themes only after confirmation; built-in themes cannot be deleted.
- Restore the built-in default if the active imported theme is removed.
- Expose music enable, mute, volume, and loop settings only after the BCSTM backend is validated on O3DS.
\n## Current conversion output\n\n`ThemeAssets::ConvertBodyLZ` accepts LZ11-compressed HOME Menu `body_LZ.bin` data and exports only the supported static top/bottom RGB565 texture frames. Output is row-major RGB565, 240 rows high; top output is 412 or 1008 pixels wide and bottom output is 320 or 1008 pixels wide. Animated bottom flipbook backgrounds currently export only their first frame. The conversion does not modify HOME Menu extdata.\n\n## Import manager status\n\nThe Settings theme manager lists imported folders, supports QR imports and confirmed deletion, and lets the user apply an imported theme globally or to a selected module using L/R to choose the target. Converted RGB565 backgrounds are loaded as Citro3D textures and drawn behind the interface. Palette values are read from supported `color_*` manifest keys; when absent, a palette is derived from the converted top background. PNG preview display and BCSTM playback remain unimplemented.\n

## Audio backend selection

At boot, 3DSML checks for `sdmc:/3ds/dspfirm.cdc` and presents OpenDSP, firmware-dump, and no-sound choices. When the dump is absent, the firmware option displays instructions for creating a personal dump with DSP1 and lets the user re-check. The application never dumps or redistributes Nintendo firmware itself. BCSTM theme playback remains a separate, unimplemented feature.


## Audio setup behavior

At startup, the app checks for `sdmc:/3ds/dspfirm.cdc` and presents OpenDSP (**EASY**), DSP firmware dump (**RECOMMENDED**), and no sound (**NOT RECOMMENDED**). 3DSML does not create the proprietary firmware dump itself. If absent, instructions point to Luma3DS Rosalina's **Miscellaneous options → Dump DSP firmware**. The choice and **Don't show again** setting are saved in `sdmc:/3ds/3dsml_audio.cfg`; Settings → Console can change them later. OpenDSP is reused after successful initialization; the dump option continues prompting until the dump is found; no-sound continues prompting unless the checkbox is enabled.
