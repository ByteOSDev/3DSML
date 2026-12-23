# 3DSML 0.2.0-beta.13

**Release stage:** Development snapshot
**Date:** 2026-12-23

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
- Decoder-enabled build promotion for environments with the official 3DS decoder ports installed.
- Libctru-backed Power off, Restart, and Sleep calls with error feedback.
- Theme-aware launcher icons and refreshed HOME Menu SMDH metadata.
- Note and CIA action menus with guarded destructive actions.
- Smoother interpolated drawing strokes with stroke breaks preserved on save.
- Top-locked YACM navigation header and larger, less crowded file rows.
- Settings update channel selection, GitHub release checks, and bounded CIA update staging.
- START-to-quit behavior from the launcher and modules.
- X-to-quit support from the launcher.
- Hold-B CIA-install cancellation with HOME-button blocking only during the active install.
- Installed Titles view with default filtering of unnamed/numeric-only title entries.
- Bounded local-network CIA send/receive support on port 5050.
- QR code downloads for the `.3dsx` and `.cia` assets.
- GitHub updater request and redirect handling compatible with the installed libctru HTTP service.
- Clear Stable-only messaging when no stable release exists yet.
- Settings version display sourced from `VERSION`.
- QR codes updated to the beta.12 assets.
- Promoted the updater diagnostics and 20-second GitHub response timeout from the beta.12 development snapshot.
- Retained certificate-validated GitHub/Store requests with USERTrust and DigiCert default roots.
- Retained the 3DS-style top bar with Wi-Fi strength, battery bars, and an `IDLE` operation indicator.
- Store app with Universal-DB as the default UniStore catalog and HTTPS custom repository downloads.
- Offline Help app covering common beginner 3DS homebrew workflows.
- Store catalog browsing with 3DSX/CIA filtering and selected-file downloads.
- Bounded UniStore parsing and download error handling for Original 3DS memory constraints.

## Important limitations

This is a major beta snapshot. Builds made after installing the documented ports enable Ogg Vorbis and MP3 streaming; builds without them remain WAV-only. M4A decoding remains unavailable. The updater stages an official GitHub CIA for manual installation; it does not overwrite the running title. Nearby transfer is CIA-only and writes to the inbox without installing. Installed-title export is not included because the current AM target exposes metadata but not a general CIA export operation. Store parses UniStore catalogs and downloads selected 3DSX/CIA files into `sdmc:/3DSML/downloads/`, but does not install them automatically; Universal-DB is the default source. `IDLE` in the top bar means no active operation; it is not a Wi-Fi status. Wi-Fi strength is shown separately. The updater and Store keep HTTPS certificate verification enabled; whether the certificate roots and GitHub endpoints work on an Original 3DS still requires physical testing. All install, playback, drawing, power, updater, Store, network, input, and handoff paths require physical Original 3DS testing.

A CIA package can be generated locally with `make cia`, but it is not hardware-validated. Use the `.3dsx` build for development testing only until the checklist is completed.

## Testing feedback

Please report the console model, exact reproduction steps, and any error messages. O3DS testing is especially important because it is the project's baseline hardware target.
