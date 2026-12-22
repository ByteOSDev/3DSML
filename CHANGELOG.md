# Version history

Notable project changes are recorded here. Dates use ISO 8601 format.

## [0.2.0-dev.1] — 2026-12-22

Development work after the completed beta foundation. This is not a hardware-validated release.

### Added
- Persistent SD-backed settings for theme, animation preference, and last launcher app.
- Three low-memory palettes: Warm, Midnight, and Mint.
- Settings screen controls for theme cycling, animation toggle, reset, and touch access.
- YACM foundation with bounded SD-card directory browsing, refresh, and parent navigation.
- Explicit physical Original 3DS testing checklist.

### Fixed
- Default `make` now builds the documented `.3dsx` target instead of stopping after the ELF.
- CIA metadata version is advanced to the 0.2 development line.
- Launcher and module rendering now consume the active palette instead of fixed colors.

### Not yet included
- Physical-console validation, title APIs, CIA installation, save management, or destructive file operations in YACM.
- Functional Music, Notes, and Power modules.
- OTA updates, imported theme formats, profiles, and network services.

## [0.1.0-beta.1] — 2026-12-22

First development beta milestone. This is a launcher and rendering foundation, not a feature-complete application.

### Added
- Initial two-screen rendering foundation using libctru, Citro2D, and Citro3D.
- Five launcher entries: Settings, YACM, Music, Notes, and Power.
- Horizontal launcher selection using the D-pad.
- Touchscreen tile selection and activation.
- Top-screen selected-app title and description.
- Placeholder module views and B-button return navigation.
- Initial O3DS-first project architecture and planning documentation.

### Fixed
- Added explicit devkitPro library include paths to the app Makefile, resolving the missing `3ds.h` compiler error.
- Corrected launcher hit-testing so tapping outside a tile does not activate the selected app.

### Not yet included
- Functional Settings, YACM, Music, Notes, or Power modules.
- Persistent settings, themes, or profiles.
- CIA packaging and installation.
- OTA updates.
- Physical-console validation.

---

## Earlier development milestones

### 2026-12-22 — Build and launcher foundation
- Established the devkitPro/devkitARM build environment on an Apple Silicon Mac.
- Produced a valid `.3dsx` file and ELF executable.
- Added the initial launcher and module placeholder structure.
- Confirmed the project’s O3DS compatibility requirement and documented the intended module scope.

This section records the initial development history; it is not a list of separate downloadable releases.
