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
- A devkitPro/devkitARM build that produces a `.3dsx` executable.
- Initial CIA packaging configuration; the generated CIA still requires a successful local build and console testing.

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
- GNU Make and Python 3.
- For CIA packaging: `makerom` and `smdhtool` on your PATH.

On the development Mac, the expected environment variables are:

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM="$DEVKITPRO/devkitARM"
```

### Build the Homebrew Launcher version

From the repository root:

```sh
cd app
make clean
make
```

Output: `app/3DSML.3dsx` and `app/3DSML.elf`.

### Build the CIA

After installing `makerom` and confirming `smdhtool` is available:

```sh
cd app
make cia
```

This generates `app/3DSML.cia`. The build creates a basic original 48x48 icon at `app/icon.png` if one does not already exist; replace that PNG with a custom 48x48 icon to personalize it.

The CIA uses a development/homebrew packaging configuration and a fixed project title ID. Do not change that ID between updates, or the console may treat later builds as a separate application. The CIA has not yet been validated on a physical console.

## Installation and testing

The current beta is intended for development testing only. Physical-console testing has not yet been completed. Back up important SD-card data before testing homebrew generally, and only test software on a console you own and are authorized to modify.

Do not install an unverified CIA or assume that a successful compile proves runtime compatibility.

## Repository layout

```
3DSML/
├── app/
│   ├── Makefile
│   ├── cia.rsf
│   ├── tools/
│   │   └── generate_icon.py
│   └── source/
├── research/
├── CHANGELOG.md
└── VERSION
```

## Versioning

The project uses semantic-version-style version numbers with prerelease labels while development is underway. See [CHANGELOG.md](CHANGELOG.md) for the recorded history.

## Contributing and feedback

Bug reports should include the console model (O3DS or N3DS), the build format, exact reproduction steps, and any error text or screenshots.

## License

No project-wide open-source license has been declared yet. Until a license is added, the source is available for review, but reuse and redistribution permissions should not be assumed.
