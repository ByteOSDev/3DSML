# 3DS Multipurpose Loader (3DSML)

**Current version:** `0.1.0-beta.1`  
**Status:** Early development / pre-hardware beta  
**Target hardware:** Original Nintendo 3DS (O3DS), with New Nintendo 3DS compatibility where practical.

3DS Multipurpose Loader is a planned collection of utilities for Nintendo 3DS. It is designed around a two-screen interface inspired by the Nintendo 3DS and DSi menus. It is not intended to replace the system HOME Menu.

## Current build status

The current development build contains:

- A two-screen Citro2D/Citro3D rendering foundation.
- A five-item launcher: Settings, YACM, Music, Notes, and Power.
- D-pad navigation and touchscreen tile selection.
- A selected-app information area on the top screen.
- Placeholder module screens with B-button navigation back to the launcher.
- A working devkitPro/devkitARM build that produces a `.3dsx` executable.

**Important:** This is an early development build. The five modules are placeholders; their planned features are not implemented yet. The app has not yet been verified on physical 3DS hardware. Do not treat this beta as a finished title manager, music player, notes app, or power utility.

## Project goals

- Maintain original 3DS compatibility as the baseline.
- Provide a polished, configurable launcher and shared interface.
- Build five integrated modules:
  1. **Settings** — app preferences, themes, profiles, and updates.
  2. **YACM** — a customizable title and file manager, focused on legitimate homebrew and user-owned content.
  3. **Music** — a library-based music player with playlists, skins, and playback controls.
  4. **Notes** — text notes and a continuous vertical drawing canvas spanning both screens.
  5. **Power** — supported console power and navigation options.
- Support both touchscreen and physical-button navigation.
- Keep New 3DS-only enhancements optional so they do not compromise O3DS support.

These are project goals, not claims about features in the current beta.

## Building from source

### Requirements

- macOS, Linux, or another supported devkitPro environment.
- devkitPro with the `3ds-dev` package installed.
- devkitARM, libctru, Citro2D, and Citro3D.
- GNU Make.

On the development Mac, the expected environment variables are:

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM="$DEVKITPRO/devkitARM"
```

### Build

From the repository root:

```sh
cd app
make clean
make
```

The Homebrew Launcher executable is generated at:

```
app/3DSML.3dsx
```

The ELF debug executable is generated at `app/3DSML.elf`.

### CIA packaging

A CIA package is a separate packaging step; successfully compiling a `.3dsx` does not automatically produce a CIA. CIA packaging requires additional packaging metadata and tools (including makerom and banner/icon generation). A verified CIA will be linked here when the packaging configuration has been tested.

## Installation and testing

The current beta is intended for development testing only. Physical-console testing has not yet been completed. Back up important SD-card data before testing homebrew generally, and only test software on a console you own and are authorized to modify.

For now, use the `.3dsx` build through your existing homebrew setup. Do not install an unverified CIA or assume that a successful compile proves runtime compatibility.

## Repository layout

```
3DSML/
├── app/
│   ├── Makefile
│   └── source/
├── research/
│   ├── README.md
│   ├── yacm-planning.md
│   └── music-notes-ui-planning.md
├── CHANGELOG.md
└── VERSION
```

## Versioning

The project uses semantic-version-style version numbers with prerelease labels while development is underway. See [CHANGELOG.md](CHANGELOG.md) for the recorded history.

## Contributing and feedback

Bug reports should include:

- Console model (O3DS or N3DS).
- Whether the issue occurs in the Homebrew Launcher build or an installed build.
- The exact steps to reproduce it.
- Any error text or screenshots that help explain the issue.

## License

No project-wide open-source license has been declared yet. Until a license is added, the source is available for review, but reuse and redistribution permissions should not be assumed.
