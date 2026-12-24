# 3DSML Theme Format

Status: partially implemented. QR capture, verified HTTPS ZIP download, bounded allowlisted extraction, LZ11 decoding, static RGB565 background extraction/rendering, imported-theme activation, global/per-module assignment, manifest palette overrides, and a converted-background preview are implemented. Standalone PNG background/preview decoding and BCSTM playback remain outstanding. Physical Original 3DS validation is still required.

## Goals

- Keep imported themes inside `sdmc:/3ds/3DSML/themes/`.
- Never write to Nintendo HOME Menu extdata or Anemone's installed-theme data.
- Keep built-in palettes available as recovery choices.
- Validate every path, file size, image dimension, and audio header before activation.
- Allow themes with only a palette, only artwork, or only music; unsupported assets must not make a theme unusable.

## Package layout

```text
ExampleTheme/
  theme.ini
  preview.png
  background_top.png
  background_bottom.png
  music.bcstm
```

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

Missing colors inherit the selected built-in preset or the palette derived from converted top-screen artwork. Missing artwork and music are valid.

## Asset support and validation

- `body_LZ.bin`: bounded LZ11 decompression and supported static HOME Menu RGB565 top/bottom frame extraction. The extracted files are rendered as Citro3D textures. Animated flipbook sequences and other HOME Menu effects are not reproduced.
- `background_top.png`, `background_bottom.png`: currently extracted and signature-checked, but not decoded or rendered.
- `preview.png`: currently extracted and signature-checked, but the manager preview instead displays the converted top-screen RGB565 artwork when available.
- `music.bcstm`: currently extracted and checked for CSTM/FSTM magic. It is not decoded or played. BCSTM parsing, bounded streaming, looping, and controls must be implemented and tested before claiming music support.
- Palette values: supported `color_*` keys in `theme.ini` override the selected preset. If no manifest palette is provided, a fallback palette is derived from converted top-screen artwork.

## Anemone compatibility

Anemone QR codes resolve to theme ZIP URLs. 3DSML captures one frame from the outer camera, decodes HTTPS URLs with quirc, downloads with certificate verification and bounded transfer size, and extracts only allowlisted assets from a ZIP using miniz. Path traversal, encrypted entries, symlinks, duplicate assets, and excessive expanded sizes are rejected. HOME Menu `body_LZ.bin` is a separate binary format; conversion supports selected static RGB565 frames only.

## Theme manager and persistence

The Settings theme manager lists imported folders, starts QR imports, and deletes imported themes only after confirmation. Press A to apply the selected imported theme to the current assignment target; use L/R to cycle between Global and the nine modules. Assignments are saved in `sdmc:/3ds/3DSML/theme_assignments.dat`. Removing a theme clears references to it. The manager preview displays the converted top-screen background, not `preview.png`.

Built-in palettes can still be assigned globally or independently to each module. Imported themes and built-in palettes are separate assignment types; applying a built-in palette does not erase the imported-theme assignment.

## Remaining work

- [ ] Decode and render standalone PNG background assets.
- [ ] Display the package's `preview.png` in the theme manager.
- [ ] Implement BCSTM parsing and bounded streaming playback, including looping and music controls.
- [ ] Test theme switching, texture memory, palette contrast, and audio on an Original Nintendo 3DS.

## Audio backend selection

At boot, 3DSML checks for `sdmc:/3ds/dspfirm.cdc` and presents OpenDSP, firmware-dump, and no-sound choices. When the dump is absent, the firmware option displays instructions for creating a personal dump with Luma3DS Rosalina. The application never dumps or redistributes Nintendo firmware itself. BCSTM theme playback remains unimplemented.
