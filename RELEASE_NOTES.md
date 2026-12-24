# 3DSML Beta 4 — v0.4.0-beta.4

**Release stage:** Development beta  
**Target:** Original Nintendo 3DS (O3DS)

Beta 4 is a focused stability and usability pass over the Beta 3 launcher, Settings, Music, and updater code.

## Fixes and improvements

- Corrected the Regular launcher touch hitbox for Wide icon spacing so the last visible tile can be selected across its full width.
- Repositioned the Regular-layout spacing controls to fit within the bottom screen.
- Hid Regular-only spacing controls in List and Grid layouts so they no longer overlap the Grid row selector.
- Kept Settings D-pad focus synchronized with controls selected by touch.
- Updated the Music top-screen status to show the current playback message.
- Updated the Notes top-screen status to reflect the active note state and current controls.
- Removed M4A files from the Music library because no M4A decoder is implemented.
- Added validation for compressed audio sample rates and mono/stereo channel counts before allocating playback buffers.
- Added null and empty path validation to the compressed audio player.
- Validated WAV sample rate, channel block alignment, and data alignment before playback.
- Skipped directories and non-regular files when scanning Music and Notes libraries.
- Hardened OBJ face-index parsing against integer overflow and malformed indices; rejected non-finite or extreme vertex/normal values.
- Added scrolling to the Notes list, Music library, and YACM file browser for entries beyond the first screen; touch hitboxes now follow the visible rows.
- Validated drawing-note data length/count before loading and preserved note extensions during rename.
- Corrected Music and Notes control hints and removed the outdated M4A suggestion.
- Prevented rename actions from silently replacing an existing file with the same destination name.
- Deferred automatic update checks until Wi-Fi is connected.
- Increased the bounded GitHub release-list response capacity and reject truncated/oversized responses.
- Stable-only checks now use GitHub's latest-stable endpoint; all-build checks inspect the newest ten releases.
- Fixed the updater CIA URL to use the versioned asset filename used by published releases.

## Existing functionality retained

- Eight built-in color presets.
- Regular, List, and Grid launcher layouts, including one-to-three Grid rows.
- Compact, Normal, and Wide icon spacing in Regular layout.
- YACM file and installed-title management.
- WAV playback and optional Ogg Vorbis/MP3 playback when their decoder ports are installed.
- Notes editing and drawing.
- Store and staged updater downloads.
- 3D OBJ Model Viewer with physical slider-controlled stereoscopic rendering.

## Theme-system status

The following larger features are **not implemented in Beta 4**:
- Anemone QR scanning and ZIP importing.
- Conversion of Anemone `body_LZ.bin` artwork into 3DSML backgrounds.
- Custom top/bottom background rendering and positioning.
- BCSTM theme music playback and controls.
- Imported-theme preview, rename, delete, and per-module assignment.

Anemone themes contain HOME Menu-specific binary artwork and BCSTM audio. A QR code alone is not enough to make those assets compatible with 3DSML. The importer must decode and validate the archive, convert supported artwork, and keep the original HOME Menu theme data untouched. See `docs/ANEMONE_THEME_INTEGRATION.md` and `docs/THEME_FORMAT.md`.

## Known limitations and release gates

- Beta 4 source changes have not yet been compiled with devkitPro.
- Physical Original 3DS testing has not been completed.
- Optional Ogg/MP3 decoder ports are not guaranteed to be installed; WAV remains the built-in audio format.
- Anemone import, custom image backgrounds, BCSTM music, and imported-theme management remain future work.
- Do not publish Beta 4 as a stable or hardware-verified release until the build and testing checklist pass.

## QR downloads

Beta 4 download QR codes should be generated only after the Beta 4 GitHub release is published with its exact 3DSX and CIA assets. The Beta 3 QR codes remain the latest published downloads until then.
