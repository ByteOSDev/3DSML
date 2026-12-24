# 3DSML application

This directory contains the native Nintendo 3DS application.

## Build

Run from this directory on the development Mac after installing devkitPro's 3DS toolchain and Citro2D/Citro3D:

```sh
make
```

The default build produces `3DSML.3dsx` and `3DSML.elf`. `make cia` additionally produces a beta CIA package. Settings, YACM, Music, Notes, and Power have integrated workflows including WAV playback, optional OGG/MP3 streaming, text/drawing notes, confirmed CIA installation, and guarded power/handoff actions. M4A decoding, full Anemone QR/ZIP importing, converted-background rendering, BCSTM playback, and physical validation remain outstanding.

## Architecture

- `source/main.cpp` — application lifecycle, input dispatch, and screen routing.
- `source/ui.*` — shared Citro2D rendering helpers and palette.
- `source/launcher.*` — horizontal five-app launcher and selection.
- `source/modules.*` — module routing and temporary module screens.
- `source/settings.*` — bounded SD-backed preferences, global palettes, and per-module palette assignments.\n- `source/theme_assets.*` — bounded LZ11 decoding and HOME Menu static RGB565 background extraction.

The implementation targets the original 3DS first. Avoid allocating large frame buffers or loading large assets into memory; the YACM browser caps visible entries and does not preload a whole SD card.
