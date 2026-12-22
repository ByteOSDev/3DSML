# Version history

Notable project changes are recorded here. Dates use ISO 8601 format.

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
