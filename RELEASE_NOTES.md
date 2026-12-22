# 3DSML 0.2.0-dev.5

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
- Libctru-backed Power off, Restart, and Sleep calls with error feedback.

## Important limitations

This build is an early development snapshot. Music playback, YACM installation, note drawing, and Homebrew Launcher handoff remain incomplete. Power calls are implemented but not hardware-validated. The build has compiled successfully on the development Mac, but it has not been tested on a physical Nintendo 3DS.

A CIA package can be generated locally with `make cia`, but it is not hardware-validated. Use the `.3dsx` build for development testing only until the checklist is completed.

## Testing feedback

Please report the console model, exact reproduction steps, and any error messages. O3DS testing is especially important because it is the project's baseline hardware target.
