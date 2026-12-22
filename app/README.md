# 3DSML application

This directory contains the native Nintendo 3DS application.

## Build

Run from this directory on the development Mac after installing devkitPro's 3DS toolchain and Citro2D/Citro3D:

```sh
make
```

The build produces `3DSML.3dsx`. The current first milestone is the two-screen launcher and input/navigation foundation. Module screens are placeholders until their implementations are added.

## Architecture

- `source/main.cpp` — application lifecycle, input dispatch, and screen routing.
- `source/ui.*` — shared Citro2D rendering helpers and palette.
- `source/launcher.*` — horizontal five-app launcher and selection.
- `source/modules.*` — module routing and temporary module screens.

The implementation targets the original 3DS first. Avoid allocating large frame buffers or loading large assets into memory; keep textures and audio buffers bounded.
