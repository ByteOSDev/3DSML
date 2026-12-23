# 3DS Multipurpose Loader (3DSML)

**Current version:** `0.2.0-beta.12`
**Status:** Active development / pre-hardware validation
**Target hardware:** Original Nintendo 3DS (O3DS), with New Nintendo 3DS compatibility where practical.

3DS Multipurpose Loader is a planned collection of utilities for Nintendo 3DS. It is designed around a two-screen interface inspired by the Nintendo 3DS and DSi menus. It is not intended to replace the system HOME Menu.

## Current build status

The current development build contains:

- A two-screen Citro2D/Citro3D rendering foundation.
- A seven-item launcher: Settings, YACM, Music, Notes, Power, Store, and Help, with persistent last-app selection.
- D-pad navigation and touchscreen tile selection.
- A selected-app information area on the top screen.
- A functional Settings foundation with three low-memory palettes, animation preference, reset, update-channel selection, and SD-backed persistence.
- A four-section Settings screen covering General, Themes, Console, and Apps, with a GitHub release check and staged CIA update download.
- A functional YACM foundation with bounded directory browsing, CIA filtering, sorting, storage overview, a visible install queue, and CIA context actions.
- YACM Installed Titles view using AM title metadata, with a default filter that hides unnamed/numeric-only entries and a toggle to show all titles.
- Bounded nearby CIA transfer over the local network: send a selected CIA by IPv4 address or receive one into the 3DSML inbox.
- A devkitPro/devkitARM build that produces `.3dsx`, ELF, and CIA artifacts.
- A bug-fix pass covering launcher state restoration, frame text rendering, settings-file validation, and filesystem edge cases.
- Foundations for all five apps: Settings, YACM, Music, Notes, and Power now have distinct navigation and state instead of placeholder-only pages.
- A major module pass: WAV playback, text editing, drawing notes, CIA installation, and a Homebrew Launcher loader handoff path.
- Optional streaming decoder integration for Ogg Vorbis and MP3 when the matching devkitPro 3DS ports are installed.
- Theme-aware launcher icons, clearer spacing, and a regenerated SMDH Home Menu banner/icon.
- Note and CIA action menus with open/edit/delete/rename and install/queue/delete workflows.
- Interpolated drawing strokes with stroke separators instead of isolated touch dots.
- START exits the app, and X exits from the launcher as an additional HOME-style quit shortcut.
- HOME is blocked only during CIA installation; holding B cancels the active transfer safely.
- GitHub updater requests use the libctru-compatible proxy/TLS flow and follow release-asset redirects.
- Settings displays the build version directly from `VERSION`.
- The updater uses libctru HTTP/HTTPS with certificate validation, GitHub API status diagnostics, and release redirect handling.
- The top bar shows 3DSML, an idle-operation label, Wi-Fi strength, and battery level; `IDLE` does not mean that Wi-Fi is connected.
- Store parses UniStore catalogs, filters 3DSX/CIA entries, and downloads selected files into a controlled 3DSML folder.
- Help provides an offline beginner guide for launcher controls, Rosalina, GodMode9, installations, themes, and safety.

### Download QR codes

Scan the specific code for the file you want.

#### Homebrew Launcher — `3DSML.3dsx`

<a href="https://github.com/ByteOSDev/3DSML/releases/download/v0.2.0-beta.12/3DSML.3dsx"><img src="docs/qr/3DSML-3dsx.svg" alt="3DSML 3DSX download QR" width="180"></a>

[Direct `.3dsx` download](https://github.com/ByteOSDev/3DSML/releases/download/v0.2.0-beta.12/3DSML.3dsx)

---

#### Installable title — `3DSML.cia`

<a href="https://github.com/ByteOSDev/3DSML/releases/download/v0.2.0-beta.12/3DSML.cia"><img src="docs/qr/3DSML-cia.svg" alt="3DSML CIA download QR" width="180"></a>

[Direct `.cia` download](https://github.com/ByteOSDev/3DSML/releases/download/v0.2.0-beta.12/3DSML.cia)

The QR images are versioned in `docs/qr/` and point to the beta.12 GitHub release assets. Every published release also includes its own release-specific QR pair; see [the complete QR index](docs/qr/RELEASE_QR_CODES.md).

**Important:** This is a hardware-unvalidated beta. YACM can install queued CIA files through the system AM service after explicit confirmation, and file actions are limited to explicitly selected entries. The updater downloads a selected official GitHub CIA into `sdmc:/3ds/3DSML/updates/`; it does not replace the running title automatically. Music plays bounded 16-bit PCM WAV files and has streaming Ogg Vorbis/MP3 backends when their optional ports are installed. Notes creates, edits, previews text files, and stores interpolated touch drawings. The app has not completed the physical Original 3DS checklist.

## Project goals

- Maintain original 3DS compatibility as the baseline.
- Provide a polished, configurable launcher and shared interface.
- Build five integrated modules:
  1. **Settings** — app preferences, themes, profiles, and updates.
  2. **YACM** — a customizable title and file manager, focused on legitimate homebrew and user-owned content.
  3. **Music** — a library-based music player with playlists, skins, and playback controls.
  4. **Notes** — text notes and a continuous vertical drawing canvas spanning both screens.
  5. **Power** — supported console power and navigation options.
  6. **Store** — trusted UniStore catalog downloads, starting with Universal-DB.
  7. **Help** — offline guidance for common 3DS homebrew tasks and controls.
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

Optional compressed-audio support:

```sh
sudo dkp-pacman -S 3ds-libogg 3ds-libvorbisidec 3ds-mpg123
```

The Makefile detects these ports automatically. Without them, WAV playback
still builds and compressed files remain visible but report that their decoder
is unavailable.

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

Output: `app/3DSML.3dsx` and `app/3DSML.elf`. The default target now builds the `.3dsx` explicitly.

### Build the CIA

After installing `makerom` and confirming `smdhtool` is available:

```sh
cd app
make cia
```

This generates `app/3DSML.cia`. The build creates the project 48x48 icon at `app/icon.png` if it does not already exist.

The CIA uses a development/homebrew packaging configuration and a fixed project title ID. Do not change that ID between updates, or the console may treat later builds as a separate application. The CIA has not yet been validated on a physical console.

## Installation and testing

The current beta is intended for development testing only. Physical-console testing has not yet been completed. Back up important SD-card data before testing homebrew generally, and only test software on a console you own and are authorized to modify.

Do not install an unverified CIA or assume that a successful compile proves runtime compatibility. See [TESTING.md](TESTING.md) for the explicit physical-test checklist and remaining claims.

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

Third-party source and attribution rules are documented in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). NSA/FBI code is not copied
wholesale; compatible YACM behavior is ported selectively with its required
license notices.

## Versioning

The project uses semantic-version-style version numbers with prerelease labels while development is underway. See [CHANGELOG.md](CHANGELOG.md) for the recorded history.

## Contributing and feedback

Bug reports should include the console model (O3DS or N3DS), the build format, exact reproduction steps, and any error text or screenshots.

## License

3DSML is released under the [MIT License](LICENSE). Third-party assets and
toolchain components remain subject to their own licenses.
