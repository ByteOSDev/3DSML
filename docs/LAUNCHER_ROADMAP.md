# Launcher and theme-system implementation roadmap

This document tracks the requested feature set. It is a development checklist, not a claim that unchecked features are implemented.

## Existing launcher foundation

- [x] Regular layout (default).
- [x] List layout.
- [x] Grid layout with one, two, or three rows.
- [x] D-pad and touchscreen selection.
- [x] Eight built-in color presets.
- [x] Persistent launcher layout and grid-row settings.
- [x] Animated horizontal launcher scrolling and page indicator.
- [x] Persistent icon-spacing preference with settings-file v4 migration.
- [x] Compact, Normal, and Wide icon spacing for the Regular launcher layout.
- [ ] Adjustable icon tile sizing.
- [ ] Remember selection independently for each layout.
- [ ] Optional page-indicator visibility and layout-specific position.
- [ ] Per-app visibility and ordering controls.

## Theme manager

- [ ] Browse built-in and imported themes.
- [ ] Preview before applying.
- [ ] Rename and delete imported themes.
- [ ] Apply globally or per module.
- [ ] Restore defaults and recover gracefully from invalid themes.

## Backgrounds

- [ ] PNG decoding with strict dimensions and memory limits.
- [ ] Separate top and bottom screen backgrounds.
- [ ] Cropping/position options.
- [ ] Fallback to palette-only rendering when an image is missing or invalid.

## Anemone QR import

- [ ] CAMU camera capture and permissions/error handling.
- [ ] QR decoder integration with license notice.
- [ ] HTTPS URL validation, bounded redirects, and download progress.
- [ ] ZIP parser/extractor with traversal and decompression-bomb protections.
- [ ] Anemone archive inspection and explicit supported-asset conversion.
- [ ] Temporary import, validation, atomic activation, and cleanup.
- [ ] Clear unsupported-format errors; never alter HOME Menu extdata.

## Music

- [ ] BCSTM header and block validation.
- [ ] O3DS-safe streaming playback.
- [ ] Loop, mute, and volume controls.
- [ ] Stop and release audio resources on theme change, app exit, and error.

## Release gates

- [ ] Clean devkitPro build with warnings reviewed.
- [ ] O3DS memory profiling with maximum supported background dimensions.
- [ ] Test malformed QR payloads, URLs, ZIP paths, archive sizes, PNGs, and BCSTM files.
- [ ] Confirm failed imports never replace the active theme.
- [ ] Test launcher navigation in every layout with touch and D-pad.
- [ ] Physical O3DS test before describing any feature as hardware-validated.
