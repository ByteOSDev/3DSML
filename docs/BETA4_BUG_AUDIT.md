# Beta 4 source-level bug audit

Status: source fixes committed; final CI compilation and physical-console testing are still required.

## Battery status

- The status bar previously treated PTMU's five-level battery indicator as a percentage, multiplying it by 20. This could report 100% whenever the coarse five-bar level was full, even when Rosalina showed a lower charge such as 84%.
- The status bar now reads the actual 0–100 battery percentage through MCUHWC, matching the system's battery reading.
- The battery fill now scales with the reported percentage; the charging marker is shown only while charging.
- A failed or unavailable battery read displays `--%` rather than a misleading 100%.
- Readings are cached and refreshed periodically to avoid repeated MCU service calls during stereo rendering.

## Confirmed issues corrected

### Launcher and Settings
- Regular-layout touch selection now follows the animated tile positions and rejects gaps between tiles.
- Wide spacing no longer clips the final visible tile's touch region.
- Settings spacing controls now fit on the bottom screen and appear only in Regular layout.
- Settings touch regions match the visible buttons; margin taps no longer change an option.
- D-pad focus now follows the touched Settings control.
- Grid row and Regular spacing options use the correct conditional keyboard-navigation indices.

### YACM, Music, and Notes lists
- YACM's file browser now has a ten-row scrolling window with aligned touch selection.
- Music now has a nine-row scrolling window; its status text no longer covers later tracks.
- Notes now has an eight-row scrolling window; later entries remain visible and touch-selectable.
- Music and Notes directory scans skip directories and non-regular files.
- Music no longer advertises M4A support when no M4A decoder is available.
- Music and Notes help/status text now matches their actual controls.

### File safety and media parsing
- CIA, general-file, and note rename actions reject existing destinations instead of silently replacing them.
- Note renaming preserves the original extension.
- Drawing-note loading validates the stored point count and exact file size before reading point data.
- WAV playback validates sample rate, mono/stereo block alignment, and complete sample frames.
- Compressed audio playback rejects invalid sample rates, unsupported channel counts, and null/empty paths.
- OBJ face indices are range-checked before conversion; negative-index handling is safe on ARM32.
- OBJ geometry rejects non-finite and extreme position/normal values.

### Updater
- Stable-only checks use GitHub's latest-stable endpoint; prerelease checks inspect the newest ten releases.
- Release-list responses are bounded and truncated/oversized JSON is rejected.
- Automatic update checks wait until Wi-Fi is connected.
- CIA download URLs use the versioned asset naming convention used by the published Beta 3 release.

## Not verified yet

- No physical Original 3DS test has been performed for these changes, including checking battery percentage against Rosalina.
- The CI workflow compiles the 3DSX/ELF. The standard devkitARM container does not include `makerom`, so CIA packaging is skipped there unless that tool is available.
- The Anemone QR importer, Anemone `body_LZ.bin` conversion, custom image backgrounds, BCSTM theme music, and imported-theme manager remain unimplemented. They require dedicated QR/ZIP/container/audio support and separate O3DS memory and compatibility testing.
- The optional Ogg Vorbis/MP3 decoder ports may not be present in every local devkitPro installation.

## Required release checks

1. Pass the Beta 4 CI 3DSX build.
2. Build the CIA locally with the required packaging tools.
3. Test all list scroll windows, touch hitboxes, rename collisions, malformed drawing files, WAV/OGG/MP3 playback, and updater behavior on an Original 3DS.
4. Verify the resulting CIA and 3DSX assets before creating the Beta 4 GitHub release and QR codes.


## Beta 4 follow-up — 2026-12-25

- The launcher now has eight entries; the separate 3D Viewer app has been removed.
- Stereoscopic separation is applied to the full top-screen UI, including the launcher, modules, status bar, transitions, and loading screens. The lower touchscreen remains 2D.
- List view draws app-specific vector icons. Theme settings support D-pad navigation and Left/Right option changes without touchscreen input.
- Layout changes show a loading screen. Grid row controls/caption are restricted to Grid layout.
- Leaving the old 3D viewer can no longer leave the app in its 3D rendering path; physical confirmation is still required.
- Store now fetches the raw Universal-DB catalog and parses its current nested script-file structure. HTML responses are rejected explicitly.
- Updater TLS diagnostics include the failing result code and the Luma3DS CA-bundle path. A certificate-verification failure still requires a correct console clock/current CA bundle and physical testing; TLS verification remains enabled.
- CI compiled and verified 3DSX/ELF on `ab50b6a`. CIA packaging and Original 3DS runtime tests remain pending.
