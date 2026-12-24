# 3DSML Beta 4 — v0.4.0-beta.4

**Release stage:** Development beta  
**Target:** Original Nintendo 3DS first

Beta 4 completes the Anemone theme-import pipeline and adds streamed BCSTM theme music, alongside the launcher, audio, and stability improvements from the earlier Beta 4 work. Source implementation is complete for the listed features; physical Original 3DS validation remains a release gate.

## Added

### Anemone theme support
- Added outer-camera QR scanning for Anemone theme links, with HTTPS-only URL validation.
- Added bounded HTTPS ZIP downloading and safe extraction of recognized theme assets.
- Added protections against unsafe archive paths, symlinks, encrypted entries, duplicate assets, unsupported entries, and excessive expanded sizes.
- Added LZ11 decompression and conversion of supported static `body_LZ.bin` top/bottom backgrounds.
- Added PNG decoding and RGB565 conversion for supported 8-bit RGB, RGBA, indexed, grayscale, and grayscale-alpha artwork.
- Added imported-theme previews, custom top/bottom backgrounds, and palette derivation from imported artwork.
- Added persistent global and per-module imported-theme assignments for all nine modules.
- Added imported-theme deletion with assignment cleanup and failed-import staging cleanup.

### Theme music and audio
- Added bounded BCSTM parsing and streamed playback for little-endian CSTM files.
- Added PCM8, PCM16, and DSP ADPCM playback for one- and two-channel streams.
- Added BCSTM loop handling, pause/resume, stop, and end-of-stream cleanup.
- Added automatic playback of the active imported theme's `music.bcstm`, when present.
- Added BCSTM files to the Music library, with L to pause/resume and Y to stop.
- Added OpenDSP as an audio backend option alongside a personal DSP firmware dump and no-sound mode.
- Kept firmware dumping user-initiated through Luma3DS Rosalina; 3DSML does not extract or distribute Nintendo firmware.

## Fixes and improvements

- Corrected the Regular launcher touch hitbox for Wide icon spacing so the final visible tile remains selectable.
- Repositioned Regular-layout spacing controls and hid them in List/Grid layouts to prevent overlap.
- Kept Settings D-pad focus synchronized with controls selected by touch.
- Updated Music and Notes top-screen status text to reflect current state and controls.
- Removed unsupported M4A files from the Music library.
- Added compressed-audio path, sample-rate, and channel-count validation before buffer allocation.
- Validated WAV sample rate, block alignment, and data alignment before playback.
- Skipped directories and non-regular files when scanning Music and Notes libraries.
- Hardened OBJ face-index parsing against integer overflow, malformed indices, and invalid floating-point geometry.
- Added scrolling to the Notes list, Music library, and YACM file browser, with touch hitboxes aligned to visible rows.
- Validated drawing-note data length/count before loading and preserved note extensions during rename.
- Prevented rename operations from silently replacing existing files.
- Deferred automatic update checks until Wi-Fi is connected.
- Increased the bounded GitHub release-list response capacity and reject truncated/oversized responses.
- Stable-only checks use GitHub's latest-stable endpoint; all-build checks inspect the newest ten releases.
- Corrected the updater CIA URL to match versioned release asset filenames.

## Existing functionality retained

- Eight built-in color presets and Regular/List/Grid launcher layouts.
- Compact, Normal, and Wide launcher spacing.
- YACM file and installed-title management, CIA installation, queueing, and nearby transfers.
- WAV playback and optional Ogg Vorbis/MP3 playback when the corresponding devkitPro decoder ports are installed.
- Notes editing and touch drawing.
- Store catalog browsing and staged downloads.
- Updater release checks and staged CIA downloads.
- 3D OBJ Model Viewer with physical-slider-controlled stereoscopic rendering.

## Known limitations

- Physical Original 3DS testing has not yet been completed.
- Animated HOME Menu theme flipbook frames and other HOME Menu-specific effects are not reproduced.
- Standalone PNG support is limited to non-interlaced, 8-bit RGB/RGBA/indexed/grayscale/grayscale-alpha images up to 512×256.
- BCSTM support is limited to little-endian CSTM, PCM8/PCM16/DSP ADPCM, and one or two channels. IMA ADPCM, FSTM, big-endian files, and more than two channels are unsupported.
- BCSTM loop starts must align to a stream block; otherwise the track plays through once.
- Ogg Vorbis and MP3 playback still depend on optional devkitPro decoder ports.
- The OBJ viewer reads texture coordinates but does not render texture maps.

## Validation status

- Source-level review and documentation updates are complete.
- GitHub Actions clean devkitARM build passed on commit `196cae0`; the `.3dsx` and ELF outputs were verified and uploaded as build artifacts.
- CIA packaging was skipped because `makerom` is not installed in the CI container; `make cia` still needs a local devkitPro environment with `makerom` and `smdhtool`.
- The build reports non-fatal compiler warnings in vendored OpenDSP/Opusfile sources. The project-source build completed successfully.
- Physical Original 3DS testing remains required for camera capture, theme rendering, audio formats, looping, pause/resume, memory use, and general stability.
- Do not describe this beta as hardware-verified until the physical test checklist in `TESTING.md` is completed.

## QR downloads

Generate Beta 4 download QR codes only after the Beta 4 GitHub release is published with its exact 3DSX and CIA assets. Until then, existing download QR codes remain tied to the latest published release.
