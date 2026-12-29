## Beta 9 Music player regression

- [ ] Verify the selected-song highlight is centered on its row and touch selection uses the same row boundaries.
- [ ] Verify D-pad and touch scrolling animate smoothly without skipping entries.
- [ ] Verify long selected filenames marquee horizontally and remain readable.
- [ ] Verify music text and metadata are readable at the increased font sizes on both screens.
- [ ] Test playback with WAV, BCSTM, M4A/AAC-LC, MP3, Ogg, and Opus under the correct backend; confirm failed playback displays the exact reason.
- [ ] If audio mode is Disabled, pressing Play must reopen audio setup and retain the requested track; verify A/OpenDSP and X/DSP-dump paths retry playback when setup succeeds.
- [ ] Verify opening Music immediately displays a scanning screen rather than blocking while the SD card is searched.
- [ ] Verify recursive scanning is incremental, the found-track count updates, and the menu remains responsive during large-library scans.
- [ ] Cancel a scan with B, confirm Music returns to the launcher, then reopen Music and verify scanning restarts cleanly without stale directory handles.
- [ ] Confirm metadata is read only for the selected track and album-art extraction happens only after playback is requested; moving through the list should remain responsive.
- [ ] Test empty, missing, deeply nested, and large music folders, including the 64-track library cap.
- [ ] Confirm the Music library scans `sdmc:/3ds/3DSML/music/` and nested folders, and ignores playlist/history files as playable audio.
- [ ] Add/remove queue entries, verify duplicate prevention and the 16-entry limit, and test queue playback and automatic advance.
- [ ] Test WAV, MP3, Ogg Vorbis/Opus, standalone Opus, OPUZ, MSU-1, BCSTM, ADTS AAC, and AAC-LC M4A with the appropriate audio mode; confirm unsupported M4A codecs/profiles fail with a clear message.
- [ ] Verify Shuffle, Repeat Off/All/One, pause/resume, stop, and queue behavior at the end of a track.
- [ ] Add/remove favorites, restart 3DSML, and verify `favorites.m3u` persists correctly.
- [ ] Play tracks in different orders, restart 3DSML, and verify the recent list is ordered and persisted in `recent.m3u`.
- [ ] Export a queue to `playlist.m3u`, clear the saved queue, restart, and verify the playlist loads. Test malformed lines, relative paths, missing files, and over-limit playlists.
- [ ] Adjust volume at minimum/maximum for WAV and OpenDSP streams. Test 10% seek steps on PCM WAV and Vorbis/Opus; verify MP3/AAC only restart from the beginning and BCSTM does not claim seeking.
- [ ] Cycle Default, PSP, iPod, Cassette, and DS skins by tapping the Music heading area; verify text contrast and touch controls remain usable.
- [ ] Verify MP3 ID3v2.2/2.3/2.4 and ID3v1 fields: title, artist, album, album artist, genre, year, track, disc, composer, comment, and duration. Test missing tags, short/large tags, UTF-8, and UTF-16.
- [ ] Verify FLAC and Ogg Vorbis/Opus common comments: title, artist, album, album artist, genre, date, track number, disc number, composer, and comment.
- [ ] Verify WAV RIFF INFO title, artist, album, genre, and date; verify duration, sample rate, channels, and bit depth.
- [ ] Verify M4A title, artist, album, year, genre, comment, duration, sample rate, and channel metadata. Test AAC-LC, unsupported profiles/codecs, multiple tracks, malformed atoms, large files, and temporary-file cleanup.
- [ ] On Original 3DS with the existing DSP-dump audio mode, test ARM11 AAC decoding, NDSP buffering/refill, pause/resume, volume, end-of-file drain, track advance, restart-from-beginning seek, and stopping during playback. On New 3DS, test the OpenDSP streaming path.
- [ ] With no audio backend selected, open Music and verify the setup popup: A enables bundled OpenDSP on supported New 3DS, X opens DSP-dump instructions or selects an existing dump, and B ignores without changing preferences.
- [ ] With DSP-dump mode selected, attempt MP3, Ogg, Opus, ADTS AAC, OPUZ, and MSU-1. Verify the OpenDSP-required popup; A switches backend and retries on supported New 3DS, while B dismisses without changing the backend.
- [ ] On Original 3DS, verify A reports that OpenDSP is unavailable and does not attempt to initialize it; verify the X DSP-dump path and that WAV, BCSTM, and AAC-LC M4A remain usable with a valid dump.
- [ ] Verify switching backends stops the previous stream cleanly and does not leave NDSP/OpenDSP initialized twice.
- [ ] Test embedded APIC, FLAC PICTURE, Ogg/Opus METADATA_BLOCK_PICTURE/COVERART, and M4A `covr` images in PNG and JPEG. Include M4A metadata near the end of a large file.
- [ ] Test external `cover`, `folder`, `front`, `album`, `artwork`, and `AlbumArt` PNG/JPG/JPEG images, missing files, invalid images, large dimensions, and folder changes.
- [ ] Verify metadata fields with no source tag remain blank/fall back to the filename rather than displaying invented values.
- [ ] On Original 3DS, test long playback sessions, repeated track transitions, queue changes during playback, low memory, and returning to the launcher.
- [ ] Record physical-device results separately from CI compilation; test album-art decode memory use and cleanup on Original 3DS.

## Beta 8 launcher scrolling and touch regression

- [ ] In Regular layout, drag slowly and quickly in both directions; confirm the carousel follows the finger continuously rather than stepping one app at a time.
- [ ] Release after a short and long drag; confirm the carousel smoothly settles on the nearest app position without jumping or stopping between tiles.
- [ ] Drag across several app tiles and release over a different tile; confirm no app opens from a drag.
- [ ] Tap an app without moving; confirm it becomes selected and opens once on release.
- [ ] Start a drag at the edge of the carousel and verify scrolling clamps cleanly at the first and last apps.
- [ ] Repeat with animations enabled and disabled; confirm no stuck touch state and expected snap behavior.
- [ ] Verify List and Grid layouts retain vertical swipe navigation and touch taps still activate only the intended app.

## Beta 8 YACM improvements

- [ ] Enumerate installed SD titles repeatedly; confirm AM service initialization and cleanup on success and every failure path.
- [ ] Verify known title IDs resolve to the correct database names and unknown/system titles use a safe category fallback.
- [ ] Verify each title's category, exact 64-bit title ID, product code, version, and installed size are internally consistent.
- [ ] Refresh the title list after install/delete and confirm selection and scroll positions remain in bounds.
- [ ] Test title lists with zero, one, maximum-capacity, and more-than-capacity installed titles.
- [ ] Test title filtering and sorting with numeric-only product codes, missing product codes, duplicate display names, updates, DLC, system titles, and homebrew titles.
- [ ] Test QR camera start, repeated detection, confirm/discard, B cancellation, camera unavailable, malformed payloads, long payloads, and camera cleanup after leaving YACM.
- [ ] Browse empty folders, deeply nested folders, very large folders, long filenames, inaccessible paths, and directories near the configured listing limit.
- [ ] Confirm allocation failures leave the previous directory state safe and do not leak or double-free the listing buffer.
- [ ] Test CIA queue add/remove/clear, duplicate entries, missing files, invalid CIA headers, successful installation, failed installation, cancellation, and retry.
- [ ] Confirm successful queue entries are removed and unprocessed entries remain after a failure; verify status/progress is accurate.
- [ ] Confirm no CIA is installed or deleted without an explicit user action and confirmation.

## Beta 8 cross-module stability and Original 3DS compatibility

- [ ] Perform a clean CI build and review compiler warnings; verify 3DSX and CIA packaging where the toolchain supports it.
- [ ] On an Original 3DS, cold-boot repeatedly and enter/exit every module: Settings, YACM, Music, Notes, Power, Store, Help, and Updater.
- [ ] Check memory use and allocation behavior during large YACM listings, title enumeration, QR camera operation, Store catalog parsing, archive extraction, and audio playback.
- [ ] Exercise allocation failure and low-memory paths; confirm the app reports failure without crashing or corrupting persistent settings/files.
- [ ] Test SD-card read-only/full conditions, failed writes, rename failures, interrupted transfers, and partial-file cleanup.
- [ ] Test network unavailable, DNS failure, TLS failure, timeout, cancellation, and recovery after Wi-Fi returns.
- [ ] Test camera, AM, FS, SOC, DSP/NDSP, and other service initialization failures; confirm services are closed only when successfully initialized.
- [ ] Verify OpenDSP remains blocked on Original 3DS and the selected safe audio fallback works.
- [ ] Verify app exit/relaunch and recovery after returning from the Homebrew Launcher.
- [ ] Confirm Settings reset and per-app Default theme inheritance persist correctly across restart.
- [ ] Record device model, firmware/Luma environment, build commit, exact reproduction steps, and diagnostics for every failure.
- [ ] Mark physical-console checks complete only after they have been run on hardware; successful compilation alone does not establish compatibility.

# 3DSML testing status

## Beta 2 Store, DNS, and navigation checks

- [ ] Confirm Settings > General displays the Store size field and adjacent No limit control.
- [ ] Confirm No limit is selected by default, the size field is grayed out while enabled, and selecting it again restores the last finite value.
- [ ] Enter finite limits in MiB and verify downloads below the limit complete while downloads exceeding it fail cleanly and remove their partial files.
- [ ] Enable No limit and test a large legitimate homebrew repository/file download; confirm the transfer is constrained only by available SD space and platform limits.
- [ ] Load a catalogue larger than 4 MiB and confirm parsing succeeds when memory is available; confirm the UI still reports the 512-entry display cap when reached.
- [ ] Test Store scrolling by holding D-pad Down and Circle Pad Down. Confirm both repeat and Circle Pad scrolling is faster; confirm selection and scroll bounds remain correct.
- [ ] Test updater and Store DNS requests with working Wi-Fi. Confirm IPv4 preference and retry handling do not interfere with HTTPS certificate/hostname verification.
- [ ] With Wi-Fi disabled or DNS unavailable, confirm a failed request reports CURL 6 with a clear DNS diagnostic and leaves no partial download.
- [ ] Confirm the Help launcher icon is centered and visually sharp in Regular, List, and Grid layouts.
- [ ] Confirm finite Store limits and No limit state persist after closing and reopening 3DSML.
- [ ] Physical Original 3DS testing is required; CI compilation alone cannot validate Wi-Fi DNS, SD-card rename semantics, or boot behavior.

## Beta 1 build verification

- [x] GitHub Actions build run 52162981974 completed successfully for commit `d2edd5812e857f6cc03122c22515f39308207f71`.
- [x] devkitPro installed `3ds-curl`, `3ds-mbedtls`, and `3ds-zlib`; clean build and 3DSX/ELF linking passed.
- [x] Output verification and artifact upload passed. Artifact ID: `17996634506` (`3DSML-beta10-build`, workflow's existing artifact label).
- [ ] CIA packaging was skipped because `makerom` is unavailable in the CI container; build a CIA locally if needed.
- [ ] Physical Original 3DS testing remains outstanding.

## Beta 1 Store, transfer, and 3DSML updater work

- [ ] Confirm Universal-DB catalogue displays more than 24 entries and can navigate the full parsed list.
- [ ] Confirm Store A queues entries, L downloads them in order, and changing 3DSX/CIA clears the queue.
- [ ] Confirm content length, transfer rate, and approximate remaining time update during Store and updater downloads.
- [ ] Confirm hold B cancels Store/updater downloads and removes the partial file.
- [ ] Confirm a slow 26 MB download completes without the previous 120-second timeout.
- [ ] Confirm closing the lid during Store/updater downloads, YACM CIA installation, and nearby transfer does not suspend the operation; reopen and verify completion.
- [ ] Confirm hold B cancels YACM CIA installation and nearby transfers cleanly.
- [ ] Physical Original 3DS testing is required; CI compilation alone does not verify sleep/lid behavior, AM install behavior, or boot.firm compatibility.


## Beta 10 libcurl/mbedTLS networking

- [x] CI build with devkitPro packages 3ds-curl, 3ds-mbedtls, and 3ds-zlib; 3DSX and ELF compiled and linked successfully (run 52158290641). CIA packaging was skipped because makerom is unavailable in the CI image.
- [ ] Confirm Settings > General contains Extensive errors, defaults to On for migrated/new settings, toggles with A, and persists after restarting 3DSML.
- [ ] With Extensive errors On, force a network failure and confirm the scrollable popup includes CURL, HTTP, TLS_VERIFY, REDIRECTS, BYTES, CONTENT_LENGTH, ABORTED, ERROR, and URL fields.
- [ ] Turn Extensive errors Off and repeat; confirm the popup shows a concise error without the expanded diagnostic block.
- [ ] Confirm Updater release discovery reaches the GitHub Releases API using libcurl and reports the selected release tag correctly.
- [ ] Confirm a release CIA download follows GitHub's HTTPS redirect to release-assets.githubusercontent.com and completes with the expected byte count.
- [ ] Confirm the default Universal-DB catalogue downloads from raw.githubusercontent.com and parses in Store.
- [ ] Confirm Store CIA/3DSX downloads follow HTTPS redirects and reject non-HTTPS redirects.
- [ ] Confirm missing or unreadable sdmc:/config/ssl/cacert.pem produces a clear failure and never falls back to disabled certificate verification.
- [ ] Confirm certificate validation and hostname validation remain enabled in all Updater and Store requests; no verification-disabled curl option exists.
- [ ] Test an invalid certificate/hostname and confirm the request fails with curl/TLS diagnostics.
- [ ] Test HTTP 404/403, redirect limit, timeout, interrupted download, SD write failure, and size-limit failure; confirm .part files are removed.
- [ ] After a curl request, test YACM nearby send and receive to confirm the shared SOC service remains usable and sockets close cleanly.
- [ ] Test on an Original 3DS. CI compilation alone does not validate mbedTLS memory use, certificate parsing, or the TLS handshake.

## Beta 9 networking and Store crash regression (historical; superseded by Beta 10 transport)

Beta 10 uses libcurl/mbedTLS for Updater and Store requests. The checks below document the earlier libctru httpc implementation and are retained as historical regression notes.

- [ ] Confirm Store and Updater download calls use the full 16 KiB backing-buffer capacity (not `sizeof` a pointer) and complete multi-megabyte downloads in bounded chunks.

- [ ] Confirm the diagnostic includes `G` (USERTrust ECC) and `S` (Sectigo E46 root) positions/statuses; E36 is an intermediate expected from the server, not a root-bundle entry.
- [ ] Confirm USERTrust ECC and Sectigo E46 are read from the existing Luma3DS CA bundle and submitted before the remaining PEM entries.
- [ ] Confirm the normal PEM pass does not register either priority root a second time.
- [ ] Re-run the Updater request. Record the complete TLS diagnostic and confirm whether HTTPS verification succeeds; do not infer success from certificate registration counters alone.
- [ ] Download the default Universal-DB catalogue in Store; confirm the transfer completes, the catalogue parses, and no crash dump is produced.
- [ ] Repeat a Store download and an Updater download to check that the static scratch buffers are reset correctly between requests.
- [ ] Confirm the Store and Updater download paths remain stable with a large transfer and with an interrupted/failed transfer.
- [ ] Confirm a zero-byte DOWNLOADPENDING read is retried and eventually completes or times out cleanly.
- [ ] Force HTTP context creation to fail and confirm cleanup does not close an uninitialized context.
- [ ] Confirm Store TLS and catalogue-parse failures open the same scrollable popup as Updater failures.
- [ ] Load a UniStore containing escaped quotes, escaped backslashes, newline escapes, and ASCII/non-ASCII `\\uXXXX` values in titles/authors; confirm strings remain bounded and the catalogue does not crash.
- [ ] Confirm HTTPS certificate verification remains enabled.

## Beta 9 YACM and popup checks

- [ ] Confirm known installed titles resolve to readable names from the bundled title-ID database, including Majora's Mask 3D Update, Sonic the Hedgehog 2, and Captain Toad: Treasure Tracker where installed.
- [ ] Confirm title names are matched by exact 64-bit title ID; product codes remain in details and are not used as display names.
- [ ] Confirm unknown/system/homebrew titles display the category fallback without crashing or showing an unrelated title name.
- [ ] Check title list scrolling, filtering, sorting, and detail selection after name lookup.
- [ ] Open YACM > QR and scan a plain-text QR payload; confirm the decoded text is displayed.
- [ ] Scan an HTTPS URL and a non-URL text payload; confirm both are displayed by the scanner while theme import remains HTTPS-only.
- [ ] Test camera unavailable, no QR found, malformed/unsupported QR, low light, long payload, and repeated scans; confirm useful errors and camera/service cleanup.
- [ ] Navigate between all YACM tabs using touch, D-pad, and L/R without losing scanner or title-list state unexpectedly.
- [ ] In the launcher, Settings, Updater, and Store, scroll long diagnostic popups with D-pad Up/Down and Circle Pad Up/Down.
- [ ] Confirm scroll indicators, top/bottom bounds, A/B dismissal, and normal module navigation after closing the popup.
- [ ] Re-run updater and Store HTTPS checks; record the complete TLS report. Do not treat the TLS issue as fixed unless certificate verification succeeds on the console.

## Beta 8 popup and updater regression checks

- [ ] Trigger an updater failure with a long TLS diagnostic; confirm the message wraps across multiple readable lines and stays inside the popup.
- [ ] Confirm long unbroken diagnostic fields hard-wrap without clipping or drawing beyond the screen.
- [ ] Confirm popup rendering safely handles empty messages, embedded newlines, spaces, and messages longer than the available line count.
- [ ] Repeat updater checks and close the popup; confirm no crash dump is produced when the diagnostic popup is drawn or dismissed.
- [ ] Confirm the full diagnostic, including G/S/I priority status and F failure samples, is retained in the popup buffer.
- [ ] Use D-pad Up/Down to scroll by several lines; verify above/below indicators, correct top/bottom bounds, and no blank pages.
- [ ] Confirm a short diagnostic does not show scroll indicators and remains fully visible.

## Beta 8 prioritized certificate-loader diagnostics

- [ ] Confirm USERTrust ECC and Sectigo E46 are found in the Luma bundle and added before other PEM certificates.
- [ ] Confirm the normal pass counts all PEM blocks but does not submit either prioritized DER certificate twice.
- [ ] Confirm G, S, and I positions/status appear in Updater and Store TLS diagnostics.
- [ ] With a bundle containing neither target label, confirm normal loading still works and diagnostics show G0? S0? I0?.
- [ ] Confirm registration failures still show the earliest four PEM positions in sorted order.
- [ ] Test the Updater against the current GitHub certificate chain; HTTPS verification must remain enabled.

## Beta 7 certificate-loader diagnostics

- [ ] Build with the current devkitPro toolchain and confirm the new CertificateLoadStats interface compiles.
- [ ] Trigger an Updater TLS failure and record the full diagnostic string.
- [ ] Trigger a Store catalogue TLS failure and record the full diagnostic string.
- [ ] Confirm built-in added/failed counts are per HTTP context and do not accumulate between requests.
- [ ] Confirm PEM seen, decoded, and added counts are internally consistent.
- [ ] Test malformed/empty PEM blocks and confirm they increment decode failures.
- [ ] Test encoded and decoded certificate size limits and confirm they increment the oversized counter without writing beyond buffers.
- [ ] Confirm certificate-service failures increment the registration-failure counter and preserve the first service error.
- [ ] Confirm the first four registration failures report their 1-based PEM position, decoded DER byte length, and exact service result in the Updater/Store TLS popup.
- [ ] Confirm the diagnostic sample list is bounded and does not overflow the message buffer when all four samples are present.
- [ ] Confirm successful certificates continue loading after an individual PEM certificate fails.
- [ ] Confirm HTTPS certificate verification remains enabled.

## Beta 4 regression checks


The earlier devkitARM CI build passed on commit `ab50b6a`; the final Beta 4 follow-up build is pending. CIA packaging was skipped because `makerom` is not installed in the CI container. Physical Original 3DS validation remains pending.

- [ ] Build cleanly with the current devkitPro toolchain; review all warnings.
- [ ] In Regular layout with Wide spacing, touch-select the full last visible tile, including its right edge.
- [ ] Confirm spacing controls fit entirely on the bottom screen and do not overlap Grid row controls.
- [ ] Confirm theme settings can be fully navigated and changed with D-pad only (Up/Down focus; Left/Right change; A activate).
- [ ] Confirm the selected theme/layout/grid-row/spacing option remains visibly identifiable while navigating without touch.
- [ ] Confirm the Grid row-count caption is visible only when Grid is selected.
- [ ] Confirm List view shows an icon glyph beside every app name.
- [ ] Confirm a short loading screen appears when switching Regular/List/Grid layouts.
- [ ] Compare the 3DSML battery percentage with Rosalina at several charge levels; both should agree within the integer rounding of the displayed percentage.
- [ ] Confirm the battery fill width matches the measured percentage and is not always full.
- [ ] Confirm charging is indicated only while charging, and that a failed MCUHWC read displays `--%` rather than a fabricated value.
- [ ] Confirm battery and charging readings update periodically without excessive service calls.
- [ ] Confirm Music top-screen status reports the selected track/playback result accurately.
- [ ] Confirm Notes top-screen status no longer describes implemented editing/drawing as future work.
- [ ] Confirm M4A files are not listed as playable tracks.
- [ ] Test Ogg/MP3 files with supported and unsupported sample rates/channel counts; malformed metadata must fail cleanly without large allocation.
- [ ] Test WAV files with out-of-range sample rates, invalid block alignment, and partial sample frames; playback must reject them.
- [ ] Confirm directories named with audio/note extensions are not shown as library files.
- [ ] Confirm automatic update checks do not run while Wi-Fi is disconnected and run after Wi-Fi becomes available.
- [ ] Refresh the default Universal-DB catalog from the raw UniStore URL and confirm current `storeContent` entries with nested `script[].file` links are parsed.
- [ ] Confirm HTML responses are rejected with a clear catalog error rather than parsed as UniStore JSON.
- [ ] Test 3DSX/CIA selection against catalog entries that contain multiple script file URLs or query strings.
- [ ] Test updater GitHub TLS verification with a correct system clock and current Luma3DS CA bundle; confirm verification remains enabled and the error includes the returned code when validation fails.

## Beta 4 theme and audio checks

- [ ] Build with devkitPro and confirm the new BCSTM and PNG decoder sources compile without warnings.
- [ ] Import a valid Anemone QR code; confirm HTTPS-only validation and a successful ZIP import.
- [ ] Import themes containing only `body_LZ.bin`, only standalone PNGs, only BCSTM music, and mixed assets.
- [ ] Confirm RGB/RGBA, indexed, grayscale, and grayscale-alpha 8-bit PNGs convert; malformed CRCs, interlaced images, unsupported bit depths, and oversized dimensions are rejected.
- [ ] Confirm top and bottom backgrounds render at the expected dimensions and do not obscure interface text.
- [ ] Confirm the theme manager uses `preview.png` when present and falls back to converted top-screen artwork.
- [ ] Apply an imported theme globally and to each module; restart and confirm assignments persist.
- [ ] Delete an imported theme and confirm its generated textures and all assignments are cleared.
- [ ] Attempt invalid ZIPs with traversal paths, symlinks, duplicate assets, encrypted entries, and oversized expanded data; confirm no partial theme folder remains.
- [ ] Test BCSTM PCM8, PCM16, and DSP ADPCM files with one and two channels.
- [ ] Test BCSTM looping, block-aligned loop points, non-block-aligned loop starts, end-of-stream, pause/resume, stop, and switching tracks.
- [ ] Test malformed BCSTM section references, invalid block sizes, unsupported encodings, invalid sample rates, and truncated audio data; confirm clean rejection.
- [ ] Confirm a module's assigned theme music starts automatically, switches when the active module/theme changes, and stops when entering the Music library.
- [ ] Test OpenDSP and personal firmware-dump audio modes independently; confirm no-sound mode stays silent.
- [ ] Verify all new theme rendering and music paths on a physical Original 3DS, including memory use and suspend/resume.

## Beta 3 regression checks

- [ ] Cycle through all eight color presets and verify readable text, selection, and status-bar contrast.
- [ ] Switch between Regular, List, and Grid layouts using touch and buttons; confirm the selection remains on the same app.
- [ ] In Grid, test one, two, and three icon rows; verify paging, touch hitboxes, and D-pad navigation at the first and last apps.
- [ ] Save settings, restart 3DSML, and confirm the selected preset/layout/row count/icon spacing persists.
- [ ] Test Compact, Normal, and Wide spacing in Regular layout; confirm touch hitboxes still select the intended app.
- [ ] Load settings files from v3 and v4; confirm both migrate to the v5 format, preserve existing preferences, and default icon spacing to Normal.

- [ ] Confirm YACM displays the full name, Yet Another CIA Manager, on the top screen.
- [ ] Open Installed Titles and verify the displayed count matches the loaded list (up to the 128-entry cap).
- [ ] Verify product codes are readable, numeric-only filtering works, and title IDs/version/size appear in Details.
- [ ] Scroll and touch-select titles near the beginning, middle, and end of the list.
- [ ] Open Title actions, switch between Details and Delete title, and verify a previous delete confirmation never carries to a different action. Do not test deletion on important titles.
- [ ] Refresh the title list and verify selection and scrolling remain in range.
- [ ] Confirm the 3D slider changes stereo depth smoothly from minimum to maximum, with no visible split when disabled.
- [ ] Test WAV files with malformed or truncated RIFF chunks and confirm playback rejects them cleanly.
- [ ] With a newer beta installed and Stable only selected, confirm the updater does not offer an older stable release as an update.



This project does not claim Nintendo 3DS hardware compatibility until the build has been exercised on a physical console.

## Stereoscopic interface and launcher settings (Beta 4 follow-up)

- [ ] Set the physical 3D slider to minimum, middle, and maximum; confirm the top-screen UI separation follows the slider.
- [ ] Check the launcher, Settings, YACM, Music, Notes, Power, Store, Help, and Updater top screens at each slider setting.
- [ ] Confirm the top-screen background, text, status bar, transitions, and loading screens remain aligned and readable in both eyes.
- [ ] Confirm the bottom touchscreen remains 2D and its touch targets do not shift.
- [ ] Verify the startup audio setup and updater download-progress screens also render in both top-screen eyes.
- [ ] Verify the startup audio setup and updater download-progress screens also render in both top-screen eyes.
- [ ] Open and close modules repeatedly; confirm no white screen or stale 3D render state appears.
- [ ] In List view, verify all eight apps show distinct colored glyph icons.
- [ ] Navigate Theme settings using only Up/Down, Left/Right, and A; change the preset, layout, Grid row count, and Regular spacing.
- [ ] Confirm switching layouts shows the loading screen and returns to the selected app.
- [ ] Confirm the Grid row-count caption is absent in Regular and List layouts.

## Previously verified on the development Mac (before 0.4.0)

The checks below describe the earlier 0.3.x code. They do not verify the current stereoscopic interface, current UniStore parser, or hardware network behavior.


- `make -C app clean && make -C app` completes with the installed devkitPro toolchain.
- The build emits `app/3DSML.3dsx` and `app/3DSML.elf`.
- `make -C app cia` emits a development CIA package.
- The source uses the O3DS ARMv6K target flags and bounded lists rather than large asset caches.

## Observed in user-provided Original 3DS photos

- The launcher, YACM browser, and drawing-note screens were visibly launched on a physical console.
- The photos exposed the exact usability issues addressed in beta.4: crowded YACM rows, faint launcher text, and dotted drawing strokes.
- Beta.5 still needs direct testing for START/X exit behavior, HOME blocking during CIA install, and hold-B cancellation.
- Beta.6 needs testing for Installed Titles enumeration, numeric-title filter toggling, local-network CIA send/receive on port 5050, inbox file integrity, and QR download links.
- Beta.7 needs testing with Wi-Fi enabled: updater check on the Stable-only and All-builds channels, current-version `Latest` text, and redirected CIA staging.
- Version 0.3.0 needs confirmation that the top bar clock and battery percentage render correctly, the IDLE label is gone, and all eight launcher labels and transitions work.
- This evidence does not replace the full checklist below; the exact console model, build hash, decoder state, and action results were not recorded for every path.

## Still requires physical Original 3DS testing

- Launching the `.3dsx` through Homebrew Launcher.
- Launching/installing the CIA and returning to HOME Menu.
- Both-screen rendering, text legibility, and frame pacing.
- D-pad, A/B, shoulder, X, and touchscreen navigation.
- Launcher hold-B exit behavior.
- Settings persistence under `sdmc:/3ds/3DSML/settings.cfg`.
- Theme switching and reset behavior.
- Restart/return launcher selection restoration.
- Dense dual-screen text rendering with all labels visible in one frame.
- Settings-file migration from the legacy three-byte format and recovery from malformed data.
- Settings section navigation and shoulder/touch theme controls.
- YACM directory browsing on a real SD card, including long names and empty folders.
- YACM CIA-only filtering, sorting toggle, storage overview, and queue status.
- Music scan of `sdmc:/music`, supported-extension filtering, selection, refresh, and bounded queue behavior.
- Physical WAV playback tests for mono/stereo 16-bit PCM, short/long files, stop-on-exit, and audio cleanup.
- Decoder-enabled build tests with `3ds-libvorbisidec` and `3ds-mpg123`: OGG/MP3 streaming, malformed files, end-of-stream refill, stop/restart, and memory behavior.
- Physical CIA installation tests using a legally owned/test CIA, including cancel, write failure, successful commit, duplicate install, and queue removal.
- Touch drawing creation, continuous strokes, clear, save, reopen, and corrupted-file handling.
- Homebrew Launcher handoff on systems with the standard loader title installed.
- Notes folder creation, blank-note creation, list navigation, preview, and return-to-list behavior.
- Power menu selection and guarded status messages; no action should alter system power before validation.
- Physical validation of Power off and Restart after PTM service initialization, and Homebrew Launcher handoff. Sleep was removed from the Power menu.
- Native keyboard note editing, cancellation, saving, reopening, and UTF-8 text behavior.
- Suspend/resume, lid close, and clean exit behavior.
- Memory use and responsiveness on an Original 3DS.
- Store Wi-Fi download, certificate validation, bounded catalog write, failed-request cleanup, and custom HTTPS UniStore entry.
- Version 0.3.0: confirm GitHub release JSON parsing with whitespace, 3DSML updater redirects, streamed .part downloads, SD write failures, and correct cleanup after disconnects.
- Version 0.3.0: confirm Store redirects, files larger than 4 MiB, the 32 MiB limit, unknown Content-Length, catalog scrolling beyond ten entries, and 3DSX/CIA format switching.
- Version 0.3.0: confirm the new Updater launcher entry, saved last-app value of 7, update-channel controls moved out of Settings, and Store navigation from Updater.
- Version 0.3.0: confirm launcher dots for all eight apps, indicator/tile motion, shared button highlights, and app open/close fade transitions with animations enabled and disabled.
- Version 0.3.0: confirm nearby CIA transfers reject unsafe filenames, send the exact original file size, and remove partial .part files after disconnects.
- Version 0.3.0: confirm Installed Titles list scrolling beyond the first ten entries and correct touch selection after scrolling.
- Help topic navigation with D-pad, touchscreen, no wrap-around, and clear text on the Original 3DS.
- YACM: confirm AM service initialization lists SD titles; numeric-only entries are visible by default; product codes/title IDs display; localized names and per-title icons remain a known limitation.
- YACM: confirm Receive tab, CIA and non-CIA action sheets, filename label, hidden tabs/footer, touch selection, and no overlap with the bottom hint.
- YACM: confirm SD storage and queue views start at the top of the screen.
- Store and Updater: test HTTPS with the additional built-in root certificates and confirm TLS verification remains enabled.
- Power: confirm Sleep is absent, HB Launcher opens the Homebrew Launcher rather than another title, and shutdown/restart no longer return the prior uninitialized PTM service error.
- Store catalog parsing for Universal-DB and a second trusted UniStore, including catalogs near the 2 MiB bound.
- Store selected 3DSX/CIA download integrity, failed-download cleanup, and no automatic installation.
- Updater GitHub API access, timeout behavior, HTTP error messaging, certificate validation, and release-asset redirect handling.
- Top status bar clock, Wi-Fi, and battery percentage on an Original 3DS.

New Nintendo 3DS behavior has not been separately tested either. No hardware compatibility claim is made until these checks are recorded with console model, build format, and result.


## Planned theme-system and launcher validation

These checks become applicable as the corresponding features are implemented; they are not claims that the features are available in Beta 3.

- [ ] Import an Anemone QR code using the 3DS camera; reject malformed payloads and non-HTTP(S) URLs.
- [ ] Verify HTTPS certificate validation and redirect/response-size limits during theme downloads.
- [ ] Test ZIP traversal names, duplicate entries, symlinks, encrypted entries, oversized archives, and decompression limits.
- [ ] Confirm an invalid or unsupported theme never replaces the currently active theme.
- [ ] Import a supported theme package and verify author/source metadata and preview.
- [ ] Render separate top/bottom backgrounds within O3DS texture and memory limits.
- [ ] Test BCSTM metadata validation, looping, mute/volume, stop behavior, and memory use on O3DS.
- [ ] Apply a theme globally and per module; restart and verify assignments persist.
- [ ] Preview, rename, delete, and restore imported themes; built-in themes must not be deletable.
- [ ] Verify deleting the active imported theme returns to a built-in fallback.
- [ ] Test adjustable launcher icon spacing, selection restoration, and page indicators in Regular/List/Grid modes.


## Theme import validation

The Beta 4 feature checklist above covers current PNG conversion, theme previews, BCSTM playback, and import cleanup. This section is retained for the original QR-import workflow.

- Scan an Anemone QR code with the outer camera in Settings > Themes > Imported themes.
- Confirm non-HTTPS QR payloads are rejected.
- Confirm a valid HTTPS theme ZIP downloads and appears in the manager.
- Confirm malformed ZIPs, encrypted entries, symlinks, duplicate asset names, traversal paths, oversized archives, invalid PNG signatures, and invalid BCSTM signatures are rejected.
- Confirm failed imports remove their staging folder and partial files.
- Confirm imported theme deletion removes generated RGB565 textures and clears all assignments that refer to the deleted theme.


## Beta 5 verification

- [ ] Confirm Help question-mark and Music note launcher artwork are visually centered in Regular, List, and Grid layouts.
- [ ] With the 3D slider enabled, verify that launcher background, heading, app tile, icon, label, and navigation layers have distinct but comfortable depth; confirm no clipping or eye strain and that 2D mode remains aligned.
- [ ] Trigger an updater HTTPS request and record the TLS result, trusted-root count, Luma3DS CA-bundle presence, and parsed Luma certificate count.
- [ ] Trigger the Store catalog HTTPS request and record the same trust-store diagnostics.
- [ ] Confirm `0xD8A0A03C` is reported as certificate verification failure, not network-offline or HTTP-status failure.
- [ ] Test with the console date/time correct and the current Luma3DS `sdmc:/config/ssl/cacert.pem` bundle installed. TLS verification must remain enabled.
- [ ] Confirm successful HTTPS requests to both GitHub and the Universal-DB raw catalog on an Original 3DS; if they still fail, retain the exact diagnostics rather than bypassing verification.



## Beta 5 exit / audio cleanup verification

- [ ] Launch Beta 5 with OpenDSP selected, then quit with START and confirm the HOME Menu returns without a crash dump.
- [ ] Repeat with the personal DSP firmware backend selected.
- [ ] Repeat with audio disabled; confirm shutdown remains clean.
- [ ] Enter and leave Music or a theme with BCSTM playback active, then quit; confirm module streams stop before the DSP backend exits.
- [ ] Confirm startup cancellation from the audio setup screen also exits cleanly.


## Beta 6 TLS diagnostics verification

- [ ] Trigger the Updater request repeatedly. The built-in root count must describe one request context and must not climb by five on each retry (for example, it should not become 40, 80, or higher merely from repeated checks).
- [ ] Trigger the Store catalog request and confirm its root count is likewise per-request.
- [ ] Record the exact result code, built-in root count, Luma bundle count, and whether `sdmc:/config/ssl/cacert.pem` exists.
- [ ] Confirm the console date, time, and time zone are correct using the system/Rosalina clock controls.
- [ ] If `0xD8A0A03C` persists with roots loaded, verify the installed Luma3DS CA bundle is current and valid. Do not disable TLS certificate verification as a workaround.
- [ ] Test GitHub updater HTTPS and the Universal-DB raw catalog separately on an Original 3DS. A successful request to one host does not prove the other host's certificate chain works.


## Beta 8 Updater safety checks

- [ ] Confirm the Updater contains only 3DSML updates, update channel, and Network repair.
- [ ] Confirm Updater navigation has no Luma update, backup, or restore actions.
- [ ] Confirm opening and using Updater does not create, modify, or delete anything in `sdmc:/luma/` or `sdmc:/boot.firm`.
- [ ] Confirm the Network repair screen only reads the existing CA bundle and does not replace it.

## Beta 8 YACM title-name and QR scanner checks

- [ ] Confirm installed regional titles with known entries display names rather than CTR product codes (including Majora's Mask 3D update, Sonic the Hedgehog 2, and Captain Toad: Treasure Tracker where installed).
- [ ] Confirm unmatched titles display a category fallback and the details view still shows product code, title ID, version, and size.
- [ ] Confirm the title-name database lookup matches by title ID only; product codes remain visible in details, and refresh/filter operations preserve correct names.
- [ ] Open YACM > QR and scan a printable text QR code; confirm the decoded payload appears without requiring an HTTPS URL.
- [ ] Scan a URL and a non-URL text payload; confirm both are displayed, while Settings theme import still rejects non-HTTPS payloads.
- [ ] Test no QR found, malformed QR, low light, camera unavailable, and repeated scans; confirm clean error messages and camera/service cleanup.
- [ ] Verify tab navigation with L/R, D-pad, and touch across all six YACM tabs.

## Beta 8 popup Circle Pad checks

- [ ] Open a diagnostic popup from the launcher and scroll up/down with the Circle Pad; confirm it behaves like D-pad scrolling and stops at the first/last page.
- [ ] Repeat inside Settings, Updater, and Store; confirm module navigation does not consume Circle Pad popup input.
- [ ] Confirm A/B still dismisses the popup and ordinary Circle Pad navigation is unchanged when no popup is open.


## Beta 3 Store installation checks

- Download a CIA from the Store and verify that the follow-up prompt offers installation or keeping the downloaded CIA.
- Install the CIA and confirm the title appears in the HOME Menu / installed-title list; verify failure messages if the system title service rejects it.
- Download a 3DSX and choose Install; verify it is placed under `sdmc:/3ds/<title>/` and is visible in Homebrew Launcher.
- Choose Keep download and verify the original file remains under `sdmc:/3ds/3DSML/downloads/`.
- Test both formats, cancellation during download, insufficient SD space, existing destination folders/files, and a second download of the same title.
- Confirm that Store format switching continues to filter CIA and 3DSX catalogue files independently.
- Companion assets and optional add-ons are not yet installed by Beta 3; verify the app still launches with the main 3DSX where applicable.


## Beta 8 touchscreen regression tests
- Tap each launcher layout (Regular, List, Grid) and verify the selected app opens only after release.
- Swipe horizontally in Regular layout; swipe vertically in List/Grid; confirm selection changes without launching an app.
- In every module, tap a row/control and verify it activates once on release; swipe a list and verify it scrolls without activating the starting row.
- Test horizontal swipes across tabs and settings selectors; verify D-pad and Circle Pad controls still work.
- In Notes drawing mode, draw slow and fast strokes; confirm strokes remain continuous and do not navigate the list.
- Test Updater main rows, update prompt choices, Network repair scan, both help pages, and touch Back.
- Open long diagnostic popups from both launcher and modules; swipe up/down and verify scrolling, then dismiss normally.
- Test touches at screen edges and near Back controls to check for accidental activation.


## Beta 8 Settings and utility touchscreen tests
- General: tap Animations, Auto update check, and Debug mode; confirm each toggles exactly once.
- General: tap Store download limit and YACM listing limit value areas; confirm their editors open. Tap each No Limit button and confirm only its matching limit changes.
- General: tap Reset once, verify confirmation appears; tap again to reset. Verify B cancels and the reset control does not overlap YACM settings.
- Themes: tap each color preset control, layout button, Grid row button, and Regular spacing button; verify only the tapped setting changes.
- Themes: open Imported Themes by tapping its button, tap the assignment target, select a theme, and test Apply, Import QR, Delete confirmation, and Back.
- Console: tap audio method and audio setup prompt preference; verify O3DS does not select unavailable OpenDSP.
- Apps: tap a module row to focus it and tap its theme value to cycle; verify the global Default option remains available.
- Power: tap each row and verify the selected action matches its label; cancel by tapping Back.
