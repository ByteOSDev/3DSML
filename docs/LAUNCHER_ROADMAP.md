# Launcher and theme-system implementation roadmap

This document tracks the requested feature set. Checked source features are implemented but still require physical Original 3DS validation.

## Existing launcher foundation

- [x] Regular layout (default).
- [x] List layout.
- [x] Grid layout with one, two, or three rows.
- [x] D-pad and touchscreen selection.
- [x] Eight built-in color presets.
- [x] Persistent launcher layout and grid-row settings.
- [x] Animated horizontal launcher scrolling and page indicator.
- [x] Persistent icon-spacing preference with settings-file migration.
- [x] Compact, Normal, and Wide icon spacing for the Regular launcher layout.
- [ ] Adjustable icon tile sizing.
- [ ] Remember selection independently for each layout.
- [ ] Optional page-indicator visibility and layout-specific position.
- [ ] Per-app visibility and ordering controls.

## Theme manager

- [x] List imported themes.
- [x] Preview converted artwork before applying.
- [x] Delete imported themes after confirmation and clear assignments.
- [x] Apply imported themes globally or per module.
- [x] Restore the built-in palette fallback when an imported theme is removed.
- [ ] Rename imported themes.
- [ ] Dedicated built-in theme browser and preview page.

## Backgrounds

- [x] Bounded PNG decoding with CRC and dimension checks.
- [x] Separate top and bottom screen backgrounds.
- [x] RGB565 conversion and Citro3D rendering.
- [ ] User-adjustable cropping/position options.
- [x] Palette fallback when image artwork is absent.

## Anemone QR import

- [x] Outer-camera capture and quirc QR decoder integration.
- [x] HTTPS-only URL validation and bounded download.
- [x] ZIP parser/extractor with traversal, symlink, duplicate, and decompression-size protections.
- [x] Anemone archive inspection and supported asset conversion.
- [x] Staged import visibility and cleanup after failed imports.
- [x] Clear unsupported-format errors; HOME Menu extdata is never modified.

## Music

- [x] BCSTM header, section, block, and size validation.
- [x] O3DS-bounded streaming playback for PCM8, PCM16, and DSP ADPCM.
- [x] Loop handling when loop points are block-aligned.
- [x] Pause/resume and stop controls.
- [x] Stop and release audio resources on theme changes, module exit, and errors.
- [ ] Mute and volume controls.
- [ ] Physical O3DS codec and performance validation.

## Release gates

- [ ] Clean devkitPro build with warnings reviewed.
- [ ] O3DS memory profiling with maximum supported background dimensions.
- [ ] Test malformed QR payloads, URLs, ZIP paths, archive sizes, PNGs, and BCSTM files.
- [ ] Confirm failed imports never replace or expose a partial active theme.
- [ ] Test launcher navigation in every layout with touch and D-pad.
- [ ] Physical O3DS test before describing any feature as hardware-validated.
