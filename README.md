# 3DS Multipurpose Loader (3DSML)

**Current version:** `0.6.0-beta.9`
**Status:** Beta 0.6-9 development build; Music player expansion; physical Original 3DS validation pending
**Target hardware:** Original Nintendo 3DS (O3DS), with New Nintendo 3DS compatibility where practical.

3DS Multipurpose Loader is a planned collection of utilities for Nintendo 3DS. It is designed around a two-screen interface inspired by the Nintendo 3DS and DSi menus. It is not intended to replace the system HOME Menu.

## Current build status

### Beta 9 — Music player expansion

- Added a 16-entry path-based playback queue with a dedicated queue/recent panel, removal, M3U export, and automatic track advance for WAV and compressed streams.
- Added Shuffle, Repeat Off/All/One, persistent favorites, and a recently played list. Music skins include Default, PSP, iPod, Cassette, and DS.
- Added M3U playlist loading/export. A saved `playlist.m3u` in the Music folder is loaded when the saved queue is empty; entries must be absolute SD paths.
- Added volume adjustment for WAV and OpenDSP streams, plus 10% seeking for PCM WAV and seek-capable OpenDSP formats.
- Added a richer metadata view for common ID3, Vorbis-comment, RIFF INFO, and M4A tags, including track/disc, composer, comment, codec, duration, and audio properties where available.
- Added embedded PNG/JPEG album art for MP3, FLAC, Ogg/Opus, and M4A, plus external folder artwork lookup.
- Added AAC-LC M4A playback by demuxing its audio samples into a temporary ADTS stream; New 3DS uses OpenDSP, while Original 3DS uses the ARM11 AAC decoder with DSP-dump audio output. The source file is unchanged.
- Retained ADTS AAC, Ogg Opus, OPUZ, and MSU-1 playback alongside WAV, BCSTM, and MP3.
- Music files are scanned from `sdmc:/3ds/3DSML/music/`, including subfolders.

### Beta 8 focus

- Improve YACM title metadata, title scanning/refresh, large-directory browsing, and CIA installation queue management.
- Run a cross-module stability pass covering memory usage, Original 3DS compatibility, and recovery from interrupted or failed operations.
- These are active Beta 8 work items; they are not considered validated until the corresponding checks in [TESTING.md](TESTING.md) pass on hardware.

### Beta 7 updates

- Added sequential **Install All** processing to the Store download queue. Completed entries are removed; if one fails, the remaining entries stay queued.
- Increased Store queue text sizes for item names, option labels, status, and controls.
- Added a live outer-camera QR preview with continuous automatic detection and B-button cancellation.
- Added a decoded-payload review screen with explicit confirm/discard controls. Scanned links are never opened automatically.

### Beta 6 updates

- Fixed the immediate startup crash on Original 3DS by blocking OpenDSP initialization on that hardware. The crash dump pinpointed an invalid DSP-RAM mailbox dereference inside OpenDSP; existing audio preferences are migrated to a safe DSP-dump or no-sound choice.


### Beta 4 updates

- CIA installation now initializes the AM service for each install path, including the updater, and reports file-read/write failures with more detail.
- Store entries expose available direct CIA and 3DSX variants in an option picker instead of a global Y-button format switch.
- Added a Store hub for browsing catalog entries, switching between saved catalogs, viewing the download queue, and adding a catalog URL.
- Help now has page dots and expanded offline GodMode9 walkthroughs for cartridge dumps and NAND backups.
- Store executes UniStore multi-step scripts, including HTTPS downloads, GitHub latest-release asset lookup, ZIP/7z extraction, CIA installation, cleanup, and optional prompts. Supports the action subset used by Universal-DB; bootTitle and arbitrary script execution are not supported.
- Notes drawing now keeps separate touch strokes independent. Settings layout labels remain visible on the selected button.
- YACM now uses separate sections without the old top tab strip; B navigates back through nested views, and START exits modules before popups.
- Power > Homebrew Launcher now ends the suspended 3DSML process after the title jump returns, avoiding reuse of stale graphics/service state.

The current development build contains:

- A two-screen Citro2D/Citro3D rendering foundation, with the physical 3D slider controlling stereoscopic depth across the entire top-screen interface.
- An accurate status-bar battery percentage from MCUHWC, a proportional battery icon, and a charging indicator.
- An eight-item launcher: Settings, Yet Another CIA Manager (YACM), Music, Notes, Power, Store, Help, and Updater, with persistent last-app selection.
- D-pad navigation and touchscreen selection in all launcher layouts; List view displays distinct app glyphs.
- Regular, List, and Grid launcher layouts; Grid supports one, two, or three visible rows, and Regular supports Compact, Normal, and Wide icon spacing.
- A selected-app information area on the top screen.
- A Settings foundation with eight built-in color presets, Regular/List/Grid launcher layouts, one-to-three-row Grid configuration, adjustable Regular-layout icon spacing, D-pad theme/layout/row/spacing controls, animation preference, reset, update-channel selection, and SD-backed persistence.
- A four-section Settings screen covering General, Themes, Console, and Apps, with Reset to Defaults and per-app Default theme inheritance, plus a dedicated Updater app for 3DSML release checks, CIA download and installation, and network diagnostics.
- A functional YACM foundation with dynamically allocated directory browsing, a configurable listing limit (zero means unlimited), a startup tool selector, CIA filtering, scalable sorting, storage overview, a visible install queue, CIA context actions, and a QR Scanner tab for printable QR payloads.
- YACM (Yet Another CIA Manager) Installed Titles view using initialized AM title metadata, a 128-title display capacity, details, and a toggle to filter numeric-only entries. An offline 5,923-entry regional title-ID database displays readable names for matched titles; unmatched titles use a category fallback.
- Bounded nearby CIA transfer over the local network: send a selected CIA by IPv4 address or receive one into the 3DSML inbox. The YACM tab is labeled Receive.
- A devkitPro/devkitARM build that produces `.3dsx`, ELF, and CIA artifacts.
- A bug-fix pass covering launcher state restoration, frame text rendering, settings-file validation, and filesystem edge cases.
- Foundations for all five apps: Settings, YACM, Music, Notes, and Power now have distinct navigation and state instead of placeholder-only pages.
- A major module pass: WAV playback, text editing, drawing notes, CIA installation, and a Homebrew Launcher loader handoff path.
- A boot-time audio setup screen with OpenDSP, personal DSP firmware dump, and no-sound options. If the firmware dump is missing, it explains how to create one through Luma3DS Rosalina; 3DSML does not dump Nintendo firmware itself.
- Theme-aware launcher icons, clearer spacing, and a regenerated SMDH Home Menu banner/icon.
- Note and CIA action menus with open/edit/delete/rename and install/queue/delete workflows.
- Interpolated drawing strokes with stroke separators instead of isolated touch dots.
- START exits the app, and X exits from the launcher as an additional HOME-style quit shortcut.
- HOME is blocked only during CIA installation; holding B cancels the active transfer safely.
- Updater and Store HTTPS requests use libcurl with the devkitPro mbedTLS ports, TLS 1.2, certificate and hostname verification, and HTTPS-only redirects. The existing system CA bundle is used when present; certificate and hostname verification are never disabled.
- Settings displays the build version directly from `VERSION`.
- Settings > General includes an Extensive errors toggle for detailed curl, HTTP, TLS verification, redirect, and transfer diagnostics.
- Beta 9 moves large certificate-loader and Store/Updater transfer buffers out of the limited application stack to address a catalogue-download crash path. UniStore JSON escape handling is also corrected.
- The top bar shows a centered clock, Wi-Fi strength, and battery percentage inside the battery icon.
- Store fetches Universal-DB's raw UniStore file, parses up to 512 matching entries from the full catalogue file subject to available memory, filters 3DSX/CIA entries, and queues selected downloads. Progress includes transfer size and approximate remaining time when available; hold B cancels a download. After a completed download, the Store now offers a follow-up step: install a CIA through the system title service, or place a 3DSX in its own `/3ds/` Homebrew Launcher folder. Users can keep the downloaded file without installing. HTML error pages are rejected with a clear message.
- Help provides an offline beginner guide for launcher controls, Rosalina, GodMode9, installations, themes, and safety. Its topic navigation does not wrap around.
- Power menu includes Power off, Restart, and Homebrew Launcher; Sleep was removed.
- The full top-screen interface uses the physical 3D slider for stereoscopic depth, including startup audio setup, launcher screens, modules, updater progress, status bar, and loading screens; the bottom touchscreen remains 2D.

#### Installation

QR codes and links for current and previous builds are indexed in [the archive](docs/qr/downloads.md).

**Important:** This is a hardware-unvalidated development release. YACM can install queued CIA files through the system AM service after explicit confirmation, and file actions are limited to explicitly selected entries. The 3DSML updater downloads and installs the selected official GitHub CIA through the system title service. After installation, close and reopen 3DSML to run the updated version; the app does not force a reboot. 3DSML does not update Luma3DS, modify `sdmc:/boot.firm`, or create/restore Luma backups. Lid-closed operation is enabled for supported downloads, installs, and YACM transfers. Music scans `sdmc:/3ds/3DSML/music/` recursively. WAV and BCSTM work with either supported audio mode; MP3, Ogg Vorbis/Opus, ADTS AAC, OPUZ, and MSU-1 use OpenDSP mode. AAC-LC M4A playback is supported: New 3DS uses OpenDSP, while Original 3DS uses the ARM11 AAC decoder with an existing DSP firmware dump. MP3/Ogg/Opus and other OpenDSP-dependent formats are not available in DSP-dump mode. OpenDSP is bundled and currently initializes only on New 3DS; Original 3DS uses the personal dump path. The Music app prompts for audio setup when no backend is selected, and explains the OpenDSP requirement if an unsupported format is selected in DSP-dump mode. The dump path is `sdmc:/3ds/dspfirm.cdc`; if missing, 3DSML explains how to create a personal dump through Luma3DS Rosalina. 3DSML does not copy or generate Nintendo firmware. Imported Anemone theme music starts automatically for the active assigned theme. Notes creates, edits, previews text files, and stores interpolated touch drawings. YACM allocates directory entries dynamically; the optional Settings limit can cap the number of listed entries, with zero meaning unlimited. The updater startup prompt offers Update now, Remind me later, and Ignore this update. Physical Original 3DS validation remains incomplete.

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
- `git` (used to fetch the pinned OpenDSP source during the build).
- For CIA packaging: `makerom` and `smdhtool` on your PATH.

Required networking ports for the current Beta 9 build and newer:

```sh
sudo dkp-pacman -S --needed 3ds-curl 3ds-mbedtls 3ds-zlib 3ds-libarchive 3ds-lz4
```

These packages provide the libcurl, mbedTLS, and zlib libraries used by the
Updater and Store, plus libarchive for UniStore ZIP/7z extraction. The build
checks for the required headers and libraries and stops with an installation
message if any are missing.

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

## Themes and launcher customization

The current build includes eight built-in color presets and three launcher layouts. Anemone QR importing, bounded ZIP validation, static `body_LZ.bin` conversion, standalone PNG decoding, imported-theme previews, global/per-module assignment, RGB565 background rendering, palette derivation, and BCSTM theme music are implemented. Physical Original 3DS validation remains pending. Their package format, security requirements, and implementation checklist are documented in [docs/THEME_FORMAT.md](docs/THEME_FORMAT.md), [docs/ANEMONE_THEME_INTEGRATION.md](docs/ANEMONE_THEME_INTEGRATION.md), and [docs/LAUNCHER_ROADMAP.md](docs/LAUNCHER_ROADMAP.md). Imported themes are intended to remain inside 3DSML's own SD-card directory; the importer will not modify HOME Menu theme extdata.

## Stereoscopic interface

The physical 3D slider controls stereoscopic separation across the entire top-screen interface. The launcher uses separate depth levels for its background, headings, tiles, artwork, labels, and navigation details, while module screens, status bar, transitions, and loading screens retain the shared stereo effect. The bottom touchscreen remains 2D. The separate 3D Viewer launcher app was removed; stereoscopic rendering is
now part of the main 3DSML interface.

## Network repair

Updater → Network repair displays the console clock and checks the Luma3DS CA bundle at `sdmc:/config/ssl/cacert.pem` for presence, file size, and basic PEM structure. It provides guided steps for clock synchronization through Rosalina's NTP feature and for recovering a CA bundle. It does not change the clock or automatically replace certificates. The PEM scan is structural only, not a full certificate-chain validation. TLS verification remains enabled.

## Installation and testing

Version 0.6.0-beta.9 is intended for development testing only. Physical-console testing has not yet been completed. The Store's No limit option removes the configured transfer-size ceiling, but available SD-card space, addressable file size, and memory needed to parse a catalogue still apply. DNS retries cannot repair a console that has no working Wi-Fi/DNS connection. 3DSML does not update Luma3DS or create/restore Luma backups. Back up important SD-card data before testing homebrew generally, and only test software on a console you own and are authorized to modify.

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


The boot audio setup now offers **OpenDSP [EASY]**, **DSP firmware dump [RECOMMENDED]**, and **Ignore / no sound [NOT RECOMMENDED]**. It checks for `sdmc:/3ds/dspfirm.cdc`. 3DSML cannot safely create Nintendo's firmware dump automatically; when it is missing, the screen explains how to use Luma3DS Rosalina's **Miscellaneous options → Dump DSP firmware**. The selected preference is stored in `sdmc:/3ds/3dsml_audio.cfg`. OpenDSP is automatically reused after it initializes successfully; a firmware-dump choice keeps prompting until the dump exists; no-sound keeps prompting unless **Don't show again** is checked. The preferred method and prompt setting can be changed later under Settings → Console.
