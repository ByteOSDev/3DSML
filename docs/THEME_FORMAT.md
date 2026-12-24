# 3DSML Theme Format

Status: specification for the next theme-system implementation phase.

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

Anemone QR codes resolve to theme ZIP URLs. Importing one requires camera capture, QR decoding, HTTPS download with certificate verification and bounded redirects, ZIP inspection/extraction, and format-specific asset conversion. HOME Menu `body_LZ.bin` is a separate binary format; conversion must be implemented and tested rather than guessed.

The first supported import milestone may import a ZIP only when it contains assets that the 3DSML parser explicitly supports. Unsupported body data must produce a clear message and leave the active theme unchanged.

## Theme manager behavior

- List built-in and imported themes with name, author, and preview when available.
- Preview without applying.
- Apply to all screens/modules or choose a per-module assignment. Per-module palette assignment storage is implemented; the UI and imported-theme assignment path remain pending.
- Delete imported themes only after confirmation; built-in themes cannot be deleted.
- Restore the built-in default if the active imported theme is removed.
- Expose music enable, mute, volume, and loop settings only after the BCSTM backend is validated on O3DS.
