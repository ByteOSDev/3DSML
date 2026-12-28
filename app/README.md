# 3DSML application

This directory contains the native Nintendo 3DS application.

## Build

Run from this directory on a devkitPro/devkitARM environment with Citro2D/Citro3D and the 3ds-curl, 3ds-mbedtls, and 3ds-zlib ports installed:

```sh
make
```

The default build produces `3DSML.3dsx` and `3DSML.elf`. `make cia` additionally produces a development CIA package when `makerom` and `smdhtool` are available.

The application includes WAV and BCSTM playback in either audio mode, plus MP3 and Ogg Vorbis playback in OpenDSP audio mode. MP3 and Ogg Vorbis use decoder implementations bundled into the pinned OpenDSP library; no separate compressed-audio ports are required. MP3/Ogg streaming requires OpenDSP audio mode. MP3 support targets MPEG-1 Layer III at 32, 44.1, and 48 kHz. M4A/MP4 containers are not supported yet: the bundled AAC decoder accepts ADTS AAC streams, not AAC tracks inside MP4. BCSTM playback supports little-endian CSTM streams using PCM8, PCM16, and DSP ADPCM for one or two channels. The app can automatically play an imported theme's `music.bcstm`.

Anemone theme import includes HTTPS QR scanning, bounded ZIP extraction, LZ11 background conversion, supported PNG decoding, RGB565 background rendering, previews, persistent global/per-module assignments, and BCSTM music. Physical Original 3DS testing remains outstanding.

At startup, the user selects OpenDSP, a personal DSP firmware dump, or no sound. 3DSML does not extract or distribute Nintendo firmware.

## Architecture

- `source/main.cpp` — application lifecycle, input dispatch, frame updates, and screen routing.
- `source/ui.*` — shared Citro2D rendering helpers, imported-theme backgrounds, and palette handling.
- `source/launcher.*` — launcher layouts and selection.
- `source/modules.*` — module routing, music controls, theme music synchronization, and module screens.
- `source/settings.*` — bounded SD-backed preferences, per-module built-in palettes, update settings, and the Extensive errors preference.
- `source/http_client.*` — HTTPS-only libcurl transport with mbedTLS, Luma CA-bundle verification, HTTPS-only redirects, and bounded diagnostic reporting.
- `source/theme_assets.*` — bounded LZ11/PNG decoding and allowlisted Anemone ZIP imports.
- `source/theme_qr.*` and `source/quirc/` — outer-camera QR URL capture and decoding.
- `source/bcstm_stream.*` and `source/audio_decoder.*` — bounded BCSTM streaming and OpenDSP-backed MP3/Ogg playback.
- `source/miniz/` — ZIP archive inspection, extraction, and PNG DEFLATE support.

The implementation targets the Original 3DS first. Keep allocations bounded and avoid loading complete music tracks or large asset collections into RAM.
