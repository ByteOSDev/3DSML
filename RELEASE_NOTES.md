# 3DSML 0.2.0-dev.3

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

## Important limitations

This build is an early development snapshot. Music, Notes, and Power are placeholders. YACM does not install titles or perform destructive file operations; queue entries are informational and reset when the app exits. The build has compiled successfully on the development Mac, but it has not been tested on a physical Nintendo 3DS.

A CIA package can be generated locally with `make cia`, but it is not hardware-validated. Use the `.3dsx` build for development testing only until the checklist is completed.

## Testing feedback

Please report the console model, exact reproduction steps, and any error messages. O3DS testing is especially important because it is the project's baseline hardware target.
