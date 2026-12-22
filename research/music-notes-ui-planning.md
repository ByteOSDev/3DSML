# 3DSML — Music, Notes, and Shared UI Specification

> Status: Planning specification based on the user's answers on 2026-12-22. Requirements are recorded; platform and performance feasibility remain to be validated on original 3DS hardware.

## 1. Music

### Library and file handling
- Root folder: /3ds/3dsml/music/.
- Recursively scan this folder, including deeply nested subfolders.
- Do not scan the entire SD card by default.
- Read audio metadata/tags and embedded album art.
- Desired formats: MP3, FLAC, AAC, M4A, and other commonly used formats where a suitable decoder is practical on O3DS.
- Format support is conditional on decoder availability and O3DS CPU/RAM performance. Do not claim a format is supported until tested.

### Player features
- Playlist creation and playback.
- Import and export playlists (M3U/M3U8 are candidates).
- Favorites and recently played, with an iTunes-like library organization.
- Shuffle, repeat, seeking, volume, and a playback queue.
- Queue interface inspired by the iOS 8.4 Music app.
- Top screen: album art and/or visualizer and playback information.
- Bottom screen: touch-friendly playback controls; physical-button controls must also work.
- Playback with the lid closed is a required design goal and needs direct O3DS testing.

### Themes and player designs
Include several selectable designs:
- PSP-inspired player.
- iPod click-wheel player.
- Cassette/tape-deck design.
- Designs inspired by the supplied DSi MP3 player and nTapeDeck references.
- DS Amp-inspired skin support.

Allow custom skins where format compatibility permits. Do not copy third-party code, artwork, or proprietary assets without permission. The user's supplied references are design inspiration, not permission to reuse their assets.



### DS Amp compatibility research
The referenced DS Amp player is described by its author as a Webamp-based DS/DSi MP3 player with full Winamp .wsz skin support, directory browsing, M3U playlist loading/creation, EQ presets, control locking, and touchscreen-toggleable visualizations. Follow-up posts mention album-art caching and M4A support. Treat these as inspiration and investigate whether the .wsz format can be parsed/rendered efficiently on 3DS; do not assume direct compatibility. Skin rendering and codec support need separate O3DS benchmarks.

### Feasibility gates
- Benchmark each decoder on O3DS with realistic files and album art.
- Test deep directory traversal and large libraries without loading all metadata/artwork into RAM at once.
- Verify lid-closed playback, audio focus, and battery impact.
- Establish a clear fallback for unsupported codecs.

## 2. Notes

### Note types and organization
- Drawing notes and text notes are separate types.
- Drawing notes use a continuous infinitely tall vertical canvas by default; it is not paginated.
- Text notes support Markdown if practical.
- Support folders, tags, favorites, and search.

### Drawing
- The top and bottom screens are adjacent viewports into one continuous vertical canvas.
- Include configurable pen colors, sizes, and styles, inspired by Notability.
- Include eraser, selection, undo, and redo.
- Support image insertion/import.
- Autosave continuously by default; a setting can disable autosave.

### Text
- Markdown support is desired, subject to implementation feasibility.
- Keep text notes separate from drawing notes rather than mixing both content types.

### Import/export
- Preserve the full note in exports.
- Support PNG, JPEG, PDF, TXT, and Markdown where applicable.
- For long drawings, provide an optional crop-at-top-and-bottom setting in addition to full-length export.
- Preserve editable text for text-oriented formats where possible; raster formats are inherently flattened.

### Quick launch
- Desired shortcut: L + Up + Start, opening Notes from anywhere on the 3DS, including when 3DSML was not already running.
- This is a system-level requirement, not merely an in-app hotkey. It needs research into what is possible without conflicts with Luma3DS/system shortcuts or other homebrew. Do not assume a normal user application can register a global hotkey.

## 3. Shared UI and launcher
- Overall goal: a polished collection of utilities that makes an original 3DS more useful.
- Visual direction: blend DSi and 3DS Home Menu styling.
- Launcher contains five apps only: Settings, YACM, Music, Notes, and Power.
- App icons appear in one horizontal row, scrolling left/right.
- Users can reorder and hide icons in Settings; no icon resizing. Icon tint may be derived from the active theme.
- No launcher folders. YACM itself contains the file explorer.
- Theme-controlled background/wallpaper.
- Top screen shows an app banner/contextual information; bottom screen is focused on app navigation.
- Show a 3DS-style status bar with time, signal/Wi-Fi, battery icon and percentage, plus other indicators that can reliably be read.
- The user's supplied Super Metroid recomp screenshot is a visual reference for the pixel-styled status bar. The design may be a selectable theme or inform the default theme; do not reproduce unrelated game UI.
- Modules open full-screen, with an on-screen back button and B-to-back behavior.
- Holding B on the launcher should exit 3DSML, with a circular close animation inspired by the user's Mario Maker 2 reference.
- Animate transitions throughout; animation duration is configurable and animations can be disabled.
- Full touch and physical-button navigation; every screen must remain usable without touch.
- Remember last-used module/screen and restore the launcher highlight to that module.
- A global quick-access panel is desired, possibly bound to X+Y. The exact combo must be tested for conflicts.
- Global search should be accessible in Settings and may also appear in a pull-down/quick panel.

## 4. Theme architecture
- Themes apply per module, with a selection system and an **Apply to all** option.
- Support importing compatible Anemone theme assets and DS Amp skins where possible.
- Anemone HOME Menu themes and DS Amp player skins are different formats and should not be assumed to be interchangeable with a custom 3DSML UI theme. Investigate direct import, asset extraction, or a documented conversion workflow; preserve attribution and respect licenses.
- Theme support may need a 3DSML-native manifest/format for assets and properties that the external formats cannot express.
- Theme profiles/configurations should be saveable and switchable.

## 5. Settings and OTA updater
- Settings includes General, Themes, Console, and Apps areas, with navigation/pull-down access to be designed.
- General includes a GitHub-based OTA updater.
- OTA flow should check official 3DSML releases, show installed/latest version and changelog, let the user choose when to install, validate the downloaded release (checksums/signature or another robust integrity mechanism), install safely, and retain a rollback/recovery route.
- Do not overwrite the working installation until the new build is verified and ready.
- Provide clear network/error states and allow manual update checking.
- Animation settings include duration and a disable option.
- Include global search and launcher icon order/visibility settings.
- Support multiple settings profiles.
- New 3DS-only enhancements may be optional; O3DS support remains mandatory.

## 6. Power menu
Visible entries:
1. Power off
2. Restart
3. Sleep (normal console sleep behavior)
4. HB Launcher
5. Back

The former “Options” entry is removed. Back returns to the previous 3DSML screen. HB Launcher should open the Homebrew Launcher if the system setup supports it.

## 7. Development and release
- Build host: M1 MacBook Air, with GitHub as source control/release hosting.
- User delegates selection of the appropriate native 3DS toolchain and build workflow.
- Keep modules separated during development and testing; integrate them into the unified public release.
- Provide development/test builds before public release.
- Use version numbers, changelogs, and in-app OTA update checking.
- GitHub is the primary project/release home; a GBAtemp announcement may be posted later.
- User prefers a larger first release, with reliability and O3DS compatibility as hard constraints.
- New 3DS enhancements are acceptable only if they do not compromise the O3DS build.

## 8. Open technical decisions
1. Exact global hotkey support and conflict handling.
2. O3DS status/battery percentage APIs.
3. Supported audio codecs after real-hardware benchmarks.
4. Lid-closed playback behavior and battery impact.
5. Direct Anemone theme import versus asset conversion/native 3DSML theme format.
6. DS Amp skin format and compatibility.
7. OTA integrity verification, installation strategy, and rollback mechanism.
8. Exact Settings tab/pull-down interaction.
9. Background install queue behavior during app suspension or exit.
10. Build toolchain and M1 MacBook Air setup.
