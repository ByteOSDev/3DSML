# Version history

## Unreleased — 0.4.0 Beta 3

### Added
- Added Ocean, Sunset, Monochrome, Lavender, and Forest color presets alongside Warm, Midnight, and Mint.
- Added Regular, List, and Grid launcher layouts; Grid supports one, two, or three visible icon rows.
- Persisted launcher layout and grid-row settings, with migration from the previous settings-file format.
- Added the theme package/manifest specification, including bounded asset validation, safe import staging, attribution, and recovery behavior.
- Added a launcher/theme implementation checklist covering Anemone QR import, backgrounds, BCSTM music, theme management, and additional launcher customization.

### Improved
- Expanded YACM Installed Titles capacity from 32 to 128 entries.
- Replaced opaque title-ID row labels with CTR product codes; title IDs remain available in details.
- Added an installed-title count to the list heading.
- Displayed the full name, Yet Another CIA Manager, on the YACM top-screen header.
- Reset pending delete confirmation when changing title actions.

### Fixed
- Corrected YACM title-action selection state so changing actions cannot carry over a previous delete confirmation.
- Fixed model filename truncation warnings in the OBJ viewer.
- Made OBJ scanning ignore directories, accept uppercase `.OBJ` extensions, and restore the built-in cube after a failed model load.
- Hardened WAV chunk parsing against malformed chunk lengths and integer overflow.
- Added semantic version ordering so the updater does not offer an older stable release over a newer installed beta.

### Changed
- Advanced the project version to `0.4.0-beta.3`.

### Not yet implemented
- Anemone QR scanning/import, custom image backgrounds, BCSTM theme music, and the imported-theme manager remain planned work. See `docs/LAUNCHER_ROADMAP.md` and `docs/ANEMONE_THEME_INTEGRATION.md`.

# Version history

## 0.4.0 Beta 1 — v0.4.0-beta.1

