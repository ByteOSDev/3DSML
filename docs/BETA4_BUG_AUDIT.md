# Beta 4 source-level bug audit

Status: fixes committed; compilation and physical-console testing are still required.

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

- No physical Original 3DS test has been performed for these changes.
- The CI workflow compiles the 3DSX/ELF. The standard devkitARM container does not include `makerom`, so CIA packaging is skipped there unless that tool is available.
- The Anemone QR importer, Anemone `body_LZ.bin` conversion, custom image backgrounds, BCSTM theme music, and imported-theme manager remain unimplemented. They require dedicated QR/ZIP/container/audio support and separate O3DS memory and compatibility testing.
- The optional Ogg Vorbis/MP3 decoder ports may not be present in every local devkitPro installation.

## Required release checks

1. Pass the Beta 4 CI 3DSX build.
2. Build the CIA locally with the required packaging tools.
3. Test all list scroll windows, touch hitboxes, rename collisions, malformed drawing files, WAV/OGG/MP3 playback, and updater behavior on an Original 3DS.
4. Verify the resulting CIA and 3DSX assets before creating the Beta 4 GitHub release and QR codes.
