# 3DSML 0.2.0-beta.2

**Release stage:** Development snapshot
**Date:** 2026-12-22

## What is included

- Everything from the completed `0.1.0-beta.1` launcher foundation.
- Persistent settings and last-app restoration.
- Warm, Midnight, and Mint themes with a Settings screen.
- Three-section Settings navigation with General, Themes, and Launcher views.
- YACM Browser, Storage, and Queue views with CIA filtering, sorting, file sizes, and SD free-space information.
- A bounded in-memory CIA staging queue with explicit non-installing behavior.
- A documented physical-test checklist.
- Bug fixes for launcher restoration, shared text rendering, settings validation, and SD path/file metadata handling.
- Native 3DS software-keyboard editing for text notes.
- Bounded 16-bit PCM WAV playback through NDSP; other formats remain queue-only.
- Explicit CIA queue confirmation and AM-backed installation.
- Touch drawing notes saved as compact `.draw` files.
- Homebrew Launcher loader handoff path with error feedback.
- Optional streaming Ogg Vorbis and MP3 decoder backends with bounded NDSP buffers.
- Libctru-backed Power off, Restart, and Sleep calls with error feedback.

## Important limitations

This is a major beta snapshot. The local build remains WAV-only because optional decoder ports are not installed; builds made after installing the documented ports enable Ogg Vorbis and MP3 streaming. M4A decoding remains unavailable. All install, playback, drawing, power, and handoff paths require physical Original 3DS testing.

A CIA package can be generated locally with `make cia`, but it is not hardware-validated. Use the `.3dsx` build for development testing only until the checklist is completed.

## Testing feedback

Please report the console model, exact reproduction steps, and any error messages. O3DS testing is especially important because it is the project's baseline hardware target.
