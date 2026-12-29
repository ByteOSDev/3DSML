## 0.6.0 Beta 9 — v0.6.0-beta.9

### Beta 9 Original 3DS MP3 playback
- Added a bundled minimp3 software decoder for MP3 playback through the Original 3DS DSP dump / NDSP path. MP3 no longer requires OpenDSP on O3DS.
- Decoding is streamed into three queued PCM buffers rather than loading the entire song into memory.
- OpenDSP remains the compressed-audio path on supported New 3DS systems.


### Beta 9 music follow-up
- Centered track names within the selection row.
- Album artwork now uses a square 240×240 conversion, preserves aspect ratio, honors JPEG EXIF rotation, caches converted covers per track, and uses smoother texture filtering.
- On Original 3DS, the OpenDSP-required warning now explains that MP3/Ogg/Opus cannot play through OpenDSP and lists formats supported with a DSP dump.


### Beta 9 music UI and artwork follow-up
- Limited the music list to seven visible rows so it no longer overlaps playback status and control hints.
- Added a larger animated marquee for long track titles on the top screen and centered the cover-art panel within its right-side area.
- Increased bottom-screen music control hint text size.
- Added ID3v2.2 `PIC` frame extraction alongside ID3v2.3/v2.4 `APIC`, supporting older MP3-embedded album art without a separate `cover.png`.
- Replaced the missing-cover filename message with a neutral embedded-artwork label.


### Music audio setup prompts

- Opening Music with no selected audio backend now shows an audio setup popup.
- A enables the built-in OpenDSP backend on supported New 3DS systems; OpenDSP is bundled with 3DSML and does not need a separate download.
- X is offered only in the initial no-audio-setup popup. It opens DSP-dump instructions, or selects an existing DSP dump.
- B dismisses the prompt without changing the audio configuration.
- Attempting MP3, Ogg, Opus, ADTS AAC, OPUZ, or MSU-1 playback while using the DSP-dump backend now displays an OpenDSP-required popup.
- A switches to OpenDSP and retries the selected track when supported; B ignores the prompt.
- Original 3DS currently cannot initialize OpenDSP. On that hardware, the popup explains the limitation and directs users to the DSP-dump option; OpenDSP-only formats remain unavailable.

### Music player and library

- Corrected the selected-song highlight alignment and synchronized touch hitboxes with the displayed rows.
- Added eased vertical list scrolling and a horizontal marquee for long selected filenames.
- Increased Music menu, metadata, queue, and status text sizes.
- Playback failures now display a diagnostic popup instead of silently leaving the track stopped; WAV extension matching is case-insensitive.
- If audio mode is Disabled, pressing Play now opens the audio setup prompt and remembers the requested track. Selecting a working backend retries that track automatically.
- Music library discovery now runs in small per-frame batches and shows a scanning screen with a live track count instead of freezing during a synchronous directory walk.
- Track metadata is loaded only for the selected item, and embedded/folder artwork decoding is deferred until playback is requested to keep browsing responsive.
- Expanded the playback queue to 16 full paths, with queue/recent views, removal, M3U export/import, shuffle, Repeat All/One/Off, persistent favorites, and recently played history.
- Added volume adjustment for WAV and OpenDSP streams, plus 10% seeking for PCM WAV and seek-capable OpenDSP formats. MP3/AAC seeking can restart from the beginning only.
- Added five Music skins: Default, PSP, iPod, Cassette, and DS.
- The library scans `sdmc:/3ds/3DSML/music/` recursively, including subfolders.
- Added a richer metadata view with title, artist, album, album artist, genre, year, track, disc, composer, comment, codec, duration, sample rate, and channel information where the file contains those tags.
- Metadata readers now handle common ID3v2 and ID3v1 fields in MP3, Vorbis comments in FLAC/Ogg Vorbis/Opus, RIFF INFO tags in WAV, and common iTunes metadata in M4A. FLAC/WAV/M4A duration and audio properties are also read where available.
- Added embedded album-art extraction from MP3 APIC, FLAC PICTURE, Ogg/Opus picture comments, and M4A `covr` atoms.
- Added PNG and JPEG album-art display. External folder artwork is searched using `cover`, `folder`, `front`, `album`, `artwork`, and `AlbumArt` PNG/JPG names.
- Added M4A playback for AAC-LC tracks. The app demuxes AAC samples into a temporary ADTS stream; New 3DS uses the OpenDSP stream decoder, while Original 3DS uses the ARM11 AAC decoder with NDSP output in DSP-dump mode. The original M4A file is not modified.
- Retained WAV, BCSTM, MP3, Ogg Vorbis/Opus, ADTS AAC, OPUZ, and MSU-1 playback paths.

### Compatibility notes

- M4A support is for AAC-LC audio tracks; other codecs/profiles and unsupported MP4 variants are rejected with an explanatory error. Original 3DS playback requires the existing DSP-dump audio mode; the app does not install or replace DSP firmware.
- Metadata is limited to common standard tags present in each file. Unsupported/custom tags and formats without a tag reader may show the filename and detected codec instead of full details.
- PNG and JPEG cover images are supported; animated formats and other image formats are not.
- Seeking remains format-dependent: PCM WAV and seek-capable OpenDSP streams support seeking; MP3/AAC restart at frame zero, and BCSTM does not expose seeking.
- Queue and metadata buffers are bounded for Original 3DS memory constraints.
- CI compilation passed. Physical Original 3DS playback, M4A sample compatibility, artwork decoding, audio transitions, and long-session memory behavior still require device testing.

## 0.6.0 Beta 8 — v0.6.0-beta.8

- Removed the version display from Settings and removed generic descriptive subtitles from module landing screens.

### YACM improvements — in progress
- Added continuous, finger-following horizontal scrolling in the Regular launcher layout, with a smooth snap animation after release.
- Improved launcher touch recognition: dragging scrolls the carousel without opening apps; only a stationary tap activates an app.
- Kept vertical swipe navigation in List/Grid layouts and routed module swipes through existing directional navigation.
- Added a visible status when YACM's 128-title in-memory list limit truncates the installed-title list.
- Corrected the CI artifact label to `3DSML-beta8-build`.
- Expand installed-title metadata presentation and validation, including title category, product code, version, size, and exact title ID.
- Improve title-library scanning and refresh behavior; verify known-title lookup and safe fallbacks for unknown/system titles.
- Review browsing behavior for large SD-card directories, listing limits, sorting, navigation, and low-memory failure handling.
- Improve CIA installation management with explicit queue progress, clear success/failure reporting, and preservation of unprocessed items after a failure.

### Stability and compatibility — validation in progress
- Run regression checks across every module, including Settings reset/theme inheritance, YACM, Music, Notes, Power, Store, Help, and Updater.
- Measure memory behavior on Original 3DS-class hardware, especially title enumeration, large directory listings, QR scanning, archive handling, and audio playback.
- Validate Original 3DS startup, module transitions, camera/service cleanup, CIA installation, and recovery after interrupted operations.
- Exercise malformed files, unavailable services, SD write failures, network failures, cancellation, and low-memory paths. CI compilation is not a substitute for physical-console testing.


### Improved
- Increased the updater screen status/subtext font size for better readability beneath the three main options.

### Added
- Added a confirmed Reset to Defaults action in Settings > General. It restores saved 3DSML preferences and audio selection to safe defaults without deleting user files.
- Added a Default option to each per-app theme selector; it follows the current global color preset automatically.


### Changed
- Removed the Luma3DS updater, full Luma backup, and boot.firm restore features from the Updater app.
- Removed the code paths that download, copy, replace, or restore Luma boot files. The Updater now handles 3DSML updates and network diagnostics only.
- Existing files and backup folders already on the SD card are left untouched; 3DSML does not delete them.

### Safety
- 3DSML no longer writes to `sdmc:/luma/` or `sdmc:/boot.firm` for Luma maintenance. The network diagnostic may still read the existing CA bundle for inspection, and HTTPS may read it for certificate verification.

## 0.6.0 Beta 7 — v0.6.0-beta.7

### Added
- Added a live outer-camera preview to YACM's QR scanner, with continuous frame capture and automatic QR detection. Press B to cancel scanning.
- Added a decoded-payload review screen. The scanner displays the complete readable payload and requires A confirmation or B discard; it never opens scanned links automatically.
- Added **Install All** to the Store download queue. Queued items are processed sequentially; successful items are removed, and processing stops on the first failure so remaining items stay queued.
- Increased the font size of Store queue item names, option labels, status text, and button hints for readability.

### Validation
- Live camera capture, QR detection, Store queue installation, and the larger queue text still require physical Original 3DS testing.

## 0.6.0 Beta 6 — v0.6.0-beta.6

### Fixed
- Prevented OpenDSP from initializing on Original 3DS/2DS systems. The crash dump mapped PC 0x001281DC to OpenDSP's find_mailbox() routine, where it dereferenced the converted DSP-RAM address 0x1FF41A00 and triggered an ARM11 data abort.
- Added a runtime New 3DS check before allowing OpenDSP. Existing OpenDSP preferences are automatically migrated to the DSP firmware dump when available, or to disabled audio when no dump exists.
- Updated the startup audio selector and Console settings to identify OpenDSP as unavailable on Original 3DS hardware.

### Compatibility note
- OpenDSP's upstream project currently documents testing on New Nintendo 3DS with Luma3DS, not Original 3DS. The dump confirms an invalid CPU access in its mailbox path on this Original 3DS; the exact underlying mapping incompatibility still needs upstream investigation. OpenDSP remains available on New 3DS, but is blocked on Original 3DS to prevent another boot crash.
- On Original 3DS, use a DSP firmware dump for audio or select no sound. The application can now reach the UI without attempting the failing OpenDSP initialization.

## 0.6.0 Beta 5 — v0.6.0-beta.5

### Added
- Added an Updater action to back up Luma3DS files on demand.
- Full backups copy the entire SD-card `/luma/` directory recursively, the root `/boot.firm`, and `/config/ssl/cacert.pem` when present.
- Backups are stored in timestamped folders under `sdmc:/3ds/3DSML/luma_full_backups/`. Copied regular files are checked against their source sizes, and incomplete backups are marked so they are not mistaken for completed backups.
- Luma3DS updates now show a safety confirmation and must complete a full Luma backup before the updater downloads or replaces `boot.firm`. If the full backup fails, the update is stopped.

### Safety notes
- The existing updater still validates the downloaded FIRM header and creates its own timestamped `boot.firm` rollback copy before replacement.
- The full backup covers SD-card Luma files; it does not back up or modify a CTRNAND copy or NAND contents. Keep a separate copy of the SD card on another device before system-file changes.
- The existing Restore Luma backup action restores the boot.firm rollback file; full-folder backups remain available for manual recovery/copying.
- Physical Original 3DS testing is required before treating backup/restore or updater behavior as validated.

## 0.6.0 Beta 4 — v0.6.0-beta.4

### Added
- Replaced optional system-installed Ogg Vorbis and MP3 decoder ports with the MP3 and Ogg streaming decoders bundled in the pinned OpenDSP library. These formats no longer depend on separate devkitPro decoder packages.
- Added OpenDSP-backed compressed-audio playback with stream lifecycle handling. MP3/Ogg streaming requires the OpenDSP audio mode; WAV/BCSTM remain available with the stock DSP firmware-dump mode.

### Added
- Store parses the current UniStore object-based catalog layout and groups each homebrew item with its available download options.
- Added an option picker for CIA, 3DSX, and additional catalog variants. Removed the old global Y-button CIA/3DSX format toggle.
- Added a Store navigation hub for browsing entries, selecting saved catalogs, reviewing the download queue, and adding catalog URLs.
- Added Help page indicators and expanded offline GodMode9 tutorials for cartridge dumps and NAND backups.
- CIA installation now initializes the AM service for every install flow, including 3DSML updater installation, and reports read/write errors with more detail.

### Changed
- Store download queues now identify a specific catalog option rather than only an app entry.
- Store parses both array-form and object-form UniStore options.
- YACM now gives each first-level menu item its own section, removes the top pane-switching tab strip, and centralizes B navigation through nested screens.
- START now returns from modules before popup handling.
- Each YACM section has its own heading.

### Fixed
- Notes drawing now treats each touch-down as a separate stroke; interpolation no longer searches backward across a stroke separator.
- Settings layout selection no longer draws a second selection bubble over the button label.
- Returning from the Homebrew Launcher handoff now terminates the suspended 3DSML process cleanly and saves Settings as the next launcher selection. This avoids resuming the old process with potentially invalid graphics/service state.
- CIA installation initializes the AM service for each install flow and reports read/write failures.

### UniStore script support
- Added sequential execution for HTTPS `downloadFile`, GitHub `downloadRelease` (latest release with exact/glob asset matching), `extractFile` (ZIP/7z, including anchored-prefix extraction), `installCia`, `deleteFile`, `mkdir`, `copy`, `move`, `rmdir`, `promptMessage` with skip counts, and `exit`.
- Added optional prompts so users can accept or skip optional steps such as extracting ROM folders.
- Added libarchive, LZ4, and Zstandard build dependencies for 7z/archive support.

### Limitations
- `downloadRelease` resolves the latest GitHub release only; asset matching supports exact names and simple glob patterns, not arbitrary regular expressions.
- UniStore actions outside the supported subset (including `bootTitle`) are rejected rather than executed.
- `rmdir` removes empty directories only.
- MP3 support targets MPEG-1 Layer III at 32, 44.1, and 48 kHz.
- M4A/MP4 containers are not supported yet. The bundled AAC decoder accepts ADTS AAC streams, not AAC tracks stored inside an MP4 container.
- CIA installation, Store scripts, and the Homebrew Launcher return path require physical Original 3DS testing.

## 0.5.0 Beta 2 — v0.5.0-beta.2

### Added
- Added a configurable Store download-size limit in Settings > General. The value is entered in MiB, and a separate No limit control disables the size cap and grays out the size field. No limit is the default; toggling it back off restores the last finite value. Actual SD-card capacity and the 3DS file-size/address-space limits still apply.
- Added timestamped Luma3DS boot.firm backups at sdmc:/3ds/3DSML/luma_backups/{YYYY-MM-DD_HH-MM-SS}/boot.firm.
- Added an Updater action to restore the newest timestamped Luma3DS backup. The selected backup is checked for a FIRM header and copied to a temporary file before replacing the current SD root boot.firm.
- Added held-button repeat scrolling in Store lists. D-pad repeat is slower; Circle Pad repeat is faster.
- Replaced the Help question-mark font glyph with a vector-drawn mark to improve sharpness and vertical centering.

### Fixed
- Removed the fixed 32 MiB Store download ceiling and the fixed 4 MiB catalogue file-size ceiling. Store downloads now use the configurable limit; catalogue parsing allocates for the actual file size and remains subject to available memory and the 512-entry display capacity.
- Configured libcurl to prefer IPv4, disable stale DNS caching, and retry temporary host-resolution failures up to three times. HTTPS certificate and hostname verification remain enabled.
- Improved Luma updater safety: it verifies the downloaded FIRM header, creates and verifies a timestamped copy of the existing boot.firm before replacement, avoids overwriting an existing timestamped backup, and keeps the original file available for rollback if replacement fails.

### Important limitations
- A persistent CURL=6 still means the console cannot resolve the requested hostname; retries cannot correct a disconnected Wi-Fi network or broken DNS configuration.
- The No limit option removes the configured transfer-size ceiling, not physical SD-card, filesystem, 32-bit address-space, or available-memory limits.
- Catalogue parsing still stores at most 512 matching entries in the Store list and needs enough free memory to load the catalogue.
- Restore currently selects the newest timestamped backup that passes the FIRM-header check automatically; it does not provide a picker for older backups.
- The Luma updater changes only sdmc:/boot.firm; it does not update CTRNAND or other Luma files. Keep a separate SD-card backup and physically test on a spare/test SD card first.
- Beta 2 requires a clean CI build and physical Original 3DS testing. Compilation alone does not validate network DNS, backup/restore behavior, or button-repeat timing.

## 0.5.0 Beta 1 — v0.5.0-beta.1

### Added
- Expanded the UniStore catalogue parser from 24 to 512 entries and raised the bounded catalogue file limit to 4 MiB. The parser now allocates based on the actual file size instead of reserving the full maximum for every catalogue.
- Added a Store download queue. A adds the selected entry to the queue; L downloads the next queued item. Switching between 3DSX and CIA clears the queue to avoid downloading the wrong format.
- Added transfer-size reporting, smoothed speed estimates, and approximate time remaining to Store and updater download screens whenever the server supplies a usable content length.
- Added hold-B cancellation for Store and updater downloads. Partial files are removed on cancellation.
- Added lid-closed operation support for Store downloads, updater downloads, YACM CIA installs, and YACM nearby transfers.
- Added an official Luma3DS updater that downloads the latest release's SD-card `boot.firm`, checks the FIRM header, preserves the previous SD copy as a backup, and restores it if replacement fails.
- Increased Store list text size and row spacing for readability.

### Fixed
- Increased the HTTP overall timeout to 15 minutes and low-speed timeout to 90 seconds. This addresses long transfers such as the reported 26 MB Store download timing out before completion.
- Enabled HTTP content decoding when supported by libcurl, allowing compressed catalogue/API responses.

### Important limitations
- Lid-closed behavior, cancellation timing, CIA install cancellation, and Luma3DS boot-file replacement require physical Original 3DS testing. Keep a separate SD-card backup before updating Luma3DS.
- The Luma updater updates only `sdmc:/boot.firm`; it does not update a CTRNAND copy or other Luma files.
- ETA is approximate and is unavailable until the server provides a total size and enough speed samples are collected.
- GitHub Actions run `52162981974` successfully compiled and verified the 3DSX and ELF outputs. CIA packaging was skipped because `makerom` is not installed in the CI image.


## 0.4.0 Beta 10 — v0.4.0-beta.10

### Added
- Replaced the Updater and Store HTTPS transport with libcurl built against the devkitPro mbedTLS ports. This gives the 3DS a TLS 1.2-capable client for GitHub API, GitHub release assets, and HTTPS catalogues.
- Added a persistent Settings > General toggle for Extensive errors. When enabled, network failures include curl result, HTTP status, TLS verification result, redirect count, transferred bytes, content length, error text, and effective URL. When disabled, errors remain concise.
- Added a larger scrollable popup message capacity so the expanded diagnostics can be read on the bottom screen.

### Security and compatibility
- TLS peer verification and hostname verification remain enabled. The client explicitly requires HTTPS and follows HTTPS redirects only.
- The existing Luma3DS CA bundle at sdmc:/config/ssl/cacert.pem is used as the trust store. No verification bypass or automatic certificate download is used.
- The local socket service is shared between libcurl and YACM nearby transfers to avoid conflicting SOC initializations.

### Validation
- GitHub Actions run 52158290641 passed with 3ds-curl, 3ds-mbedtls, and 3ds-zlib installed; it compiled and linked the 3DSX and ELF. CIA packaging was skipped because makerom is absent from the CI image.
- Original 3DS testing is still required for GitHub release discovery, redirected CIA downloads, Universal-DB catalogue downloads, CA-bundle compatibility, and nearby transfer after curl initialization.
- The successful cross-build does not establish that the on-console TLS handshake or certificate verification succeeds.

## 0.4.0 Beta 9 — v0.4.0-beta.9

### Added
- Added an offline YACM title-name database with 5,923 unique title IDs combined from the US, GB, JP, KR, and TW 3dsdb lists. Installed titles now resolve to readable names by title ID instead of displaying product codes as their names.
- Added a QR Scanner tab to YACM. It uses the outer camera and existing QR decoder to display printable text payloads, including non-URL QR codes. Theme importing continues to require HTTPS URLs.

### Improved
- YACM title lookup uses a sorted title-ID table and binary search. Product codes remain available in title details; unmatched titles show a category fallback.
- Diagnostic popups can scroll with either the D-pad or Circle Pad in the launcher, Settings, Updater, and Store. A/B dismisses the popup.
- Improved diagnostic popup text sizing, wrapping, scroll indicators, and control hints for the 3DS bottom screen.

### Beta 9 follow-up fixes
- Fix a transfer-chunk sizing bug in both Store and Updater: `sizeof(buffer)` measured the pointer (4 bytes on 3DS) instead of the 16 KiB backing array. Downloads now pass the actual array capacity to `httpcDownloadData`, restoring intended chunked transfer throughput and avoiding pathological tiny reads.
- Correct the certificate-chain model: Sectigo DV E36 is an intermediate CA, not a trust root in the Luma CA bundle. Stop treating its expected absence from `cacert.pem` as a missing root or attempting to add it as one. The server is responsible for sending its intermediate chain.
- Move large certificate-loader scratch buffers and Store/Updater 16 KiB transfer buffers out of the limited 3DS stack to address the symbolicated Store catalogue-download crash path.
- Fix UniStore JSON string escape handling so escaped quotes, backslashes, and common Unicode escapes no longer truncate or corrupt catalogue fields.
- Keep HTTPS certificate verification enabled. These changes require on-console verification and do not claim the TLS issue is fixed until the updater request succeeds.
- Retry updater release-list reads when HTTPC reports DOWNLOADPENDING with zero bytes, using a bounded wait instead of ending the request early.
- Guard Store and Updater HTTP-context cleanup so failed context creation cannot be followed by closing an uninitialized context.
- Preserve the actual TLS/request result in updater package-download errors instead of reporting HTTP status 0 when no response was received.
- Show Store TLS, download, and catalogue-parse failures in the same scrollable popup used by the Updater; remove fragile message-substring detection.
- Rename the S diagnostic's internal fields to identify Sectigo E46 as a root certificate, not an intermediate.

### Networking status
- Added the latest TLS diagnostic interpretation to the network audit. USERTrust ECC (G32) and Sectigo E46 (S94) both register successfully, but updater/Store HTTPS verification still fails with `0xD8A0A03C`.
- The SSL service continues to reject additional certificate registrations with `0xD8A0A001`. The observed 40 accepted certificates suggest a possible service-side capacity/state constraint, but do not establish a documented hard limit.
- HTTPS certificate verification remains enabled. No trust-validation bypass or unverified certificate was added.

### Validation
- The title database and QR scanner require a fresh devkitARM build and testing on an Original 3DS.
- Verify QR scanning with plain text and URL payloads, camera errors, repeated scans, and navigation between YACM tabs.
- Verify known installed titles show readable names and unknown titles use the fallback.
- Verify popup scrolling with D-pad and Circle Pad in the launcher, Settings, Updater, and Store.
- Physical Original 3DS validation remains outstanding. A successful compile alone does not prove camera, UI, title metadata, or TLS behavior.

## 0.4.0 Beta 8 — v0.4.0-beta.8

### Improved
- Fixed a popup string-termination bug that could cause out-of-bounds text reads and crash while displaying updater diagnostics.
- Reworked popup text layout to wrap at spaces/newlines, hard-wrap long diagnostic fields, and keep the full message within the popup instead of drawing one overlong line.
- Expanded popup message storage so the complete TLS diagnostic, including G/S/I priority status and certificate failure samples, is retained.
- Added D-pad scrolling to diagnostic popups, with visible above/below indicators and scroll bounds that prevent blank pages.
- Routed popup input ahead of module-specific navigation so Up/Down scroll diagnostics in Settings, Updater, and Store instead of moving the underlying screen selection.
- Increased diagnostic popup text size and adjusted wrapping to keep lines readable on the 3DS bottom screen; the larger font uses shorter lines and retains nine visible lines.
- Enlarged the scroll indicators and control hint so the navigation instructions are easier to read.
- Prioritize the USERTrust ECC trust anchor and Sectigo Public Server Authentication Root E46 from the existing Luma3DS CA bundle before loading the remaining certificates. This targets GitHub's currently observed Sectigo certificate chain and helps preserve those entries if the 3DS SSL service has a constrained certificate store.
- Skip the prioritized certificates during the normal bundle pass so each certificate is submitted to the SSL service only once.
- Updater and Store TLS diagnostics now report whether the GitHub trust anchor (G) and issuing CA (S) were found and registered, including their PEM positions.
- Increased TLS diagnostic buffers to preserve the expanded chain status and failure samples.

### Safety and limitations
- The prioritized certificates are read only from the user's existing Luma3DS CA bundle; no new trust roots are downloaded or embedded.
- HTTPS certificate verification remains enabled. No certificate-validation bypass was added.
- The 3DS SSL service's exact registration limit and error `0xD8A0A001` remain undocumented; the prioritization is a targeted compatibility improvement, not a confirmed fix.
- Physical Original 3DS testing is required to confirm whether the GitHub updater and Store now connect successfully.


## 0.4.0 Beta 7 — v0.4.0-beta.7

### Added
- Expanded network certificate-loader diagnostics for each HTTP request context.
- Track built-in root additions and failures, PEM certificates encountered, decoded, and successfully registered, Base64 decode failures, encoded/DER size-limit failures, certificate-registration failures, and the first certificate-service error.
- Store and Updater TLS diagnostics now include the first four PEM registration failures, with each certificate's 1-based file position, decoded DER size, and exact service result code.

### Safety and limitations
- HTTPS certificate verification remains enabled; this update does not bypass TLS validation or automatically replace the Luma3DS CA bundle.
- A PEM block count is not a count of valid or trusted certificates. The new counters distinguish parsing from successful registration.
- Physical Original 3DS testing is required to determine which service errors occur with the installed CA bundle.

## 0.4.0 Beta 6 — v0.4.0-beta.6

### Fixed
- Corrected TLS diagnostics so the built-in root count is reset for each HTTP request context instead of accumulating across repeated requests. The previous cumulative counter could misleadingly report values such as 40 or 80.
- Store and Updater TLS errors now explicitly remind users to check the console clock and the Luma3DS CA bundle.

### Added
- Added an Updater → Network repair screen that checks the console's displayed clock and inspects the Luma3DS PEM CA bundle at `sdmc:/config/ssl/cacert.pem` for file presence, size, and basic PEM block structure.
- Added on-device guidance for Luma3DS Rosalina's NTP clock synchronization and safe CA-bundle recovery.

### Safety and limitations
- The CA check validates PEM structure only; it does not cryptographically validate every certificate, establish that the bundle is current, or prove that a remote server's certificate chain is trusted.
- 3DSML does not automatically replace the CA bundle. When the existing TLS trust path is failing, downloading a replacement over that same untrusted connection would not be a safe bootstrap. Back up and replace the file only from a trusted source.
- Clock synchronization is performed through Luma3DS Rosalina's NTP feature; 3DSML provides a guided handoff rather than changing the system clock itself.

### Validation
- The reported `0xD8A0A03C` remains a certificate-verification failure; this change corrects the diagnostic count and adds troubleshooting guidance, but does not claim to repair the underlying certificate rejection.
- TLS verification remains enabled. Original 3DS testing is required with the console's actual date/time and `sdmc:/config/ssl/cacert.pem`.

## 0.4.0 Beta 5 — v0.4.0-beta.5

### Fixed
- Recentered the Help question-mark and Music note launcher artwork.
- Added per-section stereoscopic depth levels to launcher backgrounds, headings, tiles, icons, labels, and navigation details.
- Shut down the selected OpenDSP/NDSP audio backend after module audio streams stop, preventing an audio-service cleanup crash when quitting 3DSML.

### Improved
- Updater and Store certificate failures now report how many trusted roots were loaded and whether the Luma3DS CA bundle was found, making `0xD8A0A03C` failures easier to diagnose.
- Kept HTTPS certificate verification enabled; the TLS error is not considered resolved until the reported trust-store counts and a real-console request are checked.

### Validation
- Beta 5 changes require a fresh devkitARM build and Original 3DS testing, including visual 3D-depth checks and Store/Updater HTTPS requests.
- A successful desktop/CI compile does not establish that the console's clock or CA bundle is current.

## 0.4.0 Beta 4 — v0.4.0-beta.4

## 0.4.0 Beta 4 follow-up — 2026-12-25

### Changed
- Removed the standalone 3D Viewer launcher app, its shader/source files, and sample OBJ assets; the full top-screen 3DSML interface now uses slider-controlled stereoscopic rendering.
- Added distinct vector app icons to List view.
- Added D-pad-only theme settings navigation and direct Left/Right option changes.
- Added loading screens when changing launcher layouts.
- Kept the Grid row-count caption and controls exclusive to Grid layout.
- Switched the default Universal-DB catalog to its raw UniStore file and updated parsing for the current `storeContent` array and nested `script[].file` entries.

### Fixed
- Removed the separate 3D viewer rendering path associated with the white-screen-on-exit issue.
- Rejected HTML error pages before attempting to parse them as UniStore JSON.
- Removed URL query strings from downloaded Store filenames.
- Replaced the incorrect five-bar PTMU-to-percentage conversion with MCUHWC's actual 0–100 battery reading, matching Rosalina's percentage.
- Battery percentage now refreshes periodically, the battery icon fill reflects the measured charge, and charging is indicated separately.
- Failed battery reads display `--%` instead of incorrectly reporting 100%.
- Improved updater TLS diagnostics to include the result code and the Luma3DS CA bundle location; certificate verification remains enabled.

### Validation
- GitHub Actions passed on commit `ab50b6a`; 3DSX and ELF outputs were verified and uploaded. The later launcher cleanup, startup/update stereo-screen changes, and battery-reporting changes are awaiting a final CI run.
- CIA packaging was skipped because `makerom` is not installed in the CI container.
- Physical Original 3DS validation, including stereo rendering, Store networking, and updater TLS, remains outstanding.


### Added
- Completed Anemone QR import with HTTPS-only URL validation, bounded ZIP extraction, archive safety checks, and failed-import cleanup.
- Added static `body_LZ.bin` background conversion, standalone PNG decoding, RGB565 background rendering, and imported-theme previews.
- Added persistent global and per-module imported-theme assignments, palette overrides, and deletion cleanup.
- Added BCSTM CSTM streaming playback for PCM8, PCM16, and DSP ADPCM, including looping, pause/resume, and stop.
- Added automatic playback of an active imported theme's `music.bcstm`.
- Added BCSTM to the Music library and added pause/stop controls.
- Added OpenDSP as an audio backend option alongside a personal DSP firmware dump and no-sound mode.

### Changed
- Updated Anemone theme documentation and theme-format compatibility notes.
- Updated Music format guidance and controls to reflect WAV, BCSTM, and optional OGG/MP3 support.

### Fixed
- Cleaned up partial theme folders after invalid or failed imports.
- Rejected symlink entries before skipping ZIP directory entries.
- Bounded BCSTM section metadata, block sizes, sample counts, and audio reads to the declared file sections.
- Corrected BCSTM loop block boundaries and avoided integer overflow in ADPCM block-size calculations.
- Reset theme-music tracking when entering the Music module so playback can be resumed correctly on exit.

### Validation status
- GitHub Actions clean devkitARM build passed on commit `196cae0`; `.3dsx` and ELF outputs were verified.
- CIA packaging was skipped because `makerom` is unavailable in the CI container. Physical Original 3DS testing remains outstanding.
- Physical Original 3DS testing remains outstanding. See `TESTING.md`.

## 0.4.0 Beta 3



### Added
- Added Ocean, Sunset, Monochrome, Lavender, and Forest color presets alongside Warm, Midnight, and Mint.
- Added Regular, List, and Grid launcher layouts; Grid supports one, two, or three visible icon rows.
- Added Compact, Normal, and Wide Regular-layout icon spacing, persisted in settings with migration from settings-file version 4.
- Persisted launcher layout and grid-row settings, with migration from the previous settings-file format.
- Added the theme package/manifest specification, including bounded asset validation, safe import staging, attribution, and recovery behavior.
- Added a launcher/theme implementation checklist covering Anemone QR import, backgrounds, BCSTM music, theme management, and additional launcher customization.

### Improved
- Expanded YACM Installed Titles capacity from 32 to 128 entries.
- Replaced opaque title-ID row labels with CTR product codes; title IDs remain available in details.
- Added an installed-title count to the list heading.
- Displayed the full name, Yet Another CIA Manager, on the YACM top-screen header.
- Reset pending delete confirmation when changing title actions.

### Fixed
- Corrected YACM title-action selection state so changing actions cannot carry over a previous delete confirmation.
- Fixed model filename truncation warnings in the OBJ viewer.
- Made OBJ scanning ignore directories, accept uppercase `.OBJ` extensions, and restore the built-in cube after a failed model load.
- Hardened WAV chunk parsing against malformed chunk lengths and integer overflow.
- Added semantic version ordering so the updater does not offer an older stable release over a newer installed beta.

### Changed
- Advanced the project version to `0.4.0-beta.3`.

### Not yet implemented
- Anemone QR scanning/import, custom image backgrounds, BCSTM theme music, and the imported-theme manager remain planned work. See `docs/LAUNCHER_ROADMAP.md` and `docs/ANEMONE_THEME_INTEGRATION.md`.

# Version history

## 0.4.0 Beta 1 — v0.4.0-beta.1

### Added
- Added a dedicated 3D Model Viewer launcher app.
- Added Citro3D vertex-shader rendering with separate left-eye and right-eye top-screen passes.
- Connected stereoscopic depth separation to the physical 3D slider; non-3D interface content is duplicated identically to both eyes.
- Added an SD-card model folder at `sdmc:/3ds/3DSML/models/` and a built-in cube for immediate testing.
- Added bounded Wavefront OBJ loading with polygon fan triangulation, negative vertex indices, vertex normals, and basic MTL diffuse-color (`Kd`) support.
- Added model selection and rotation controls.
- Bundled a sample OBJ/MTL cube under `docs/models/` and capped imported OBJ files at 512 KiB.

### Limitations
- OBJ texture coordinates are read but texture images/material maps are not rendered. The initial MTL support applies a diffuse color rather than full material definitions.
- The model loader is intentionally bounded for Original 3DS memory; large OBJ files may exceed its vertex limits.
- Local devkitPro compilation and physical Original 3DS stereoscopic testing are still required.

### Changed
- Advanced the project version to `0.4.0-beta.1`.

## [0.3.0-beta.5] — 2026-12-23

### Fixed
- Corrected the launcher icons: Notes now uses a centered page symbol, and Help now uses a centered question mark.
- Removed the shared animated selection underline that caused highlights to drift between controls.
- Reset Settings item navigation when switching sections, preventing stale row positions from carrying between tabs.
- Aligned YACM Installed Titles touch hitboxes with the visible rows.
- Centered Notes list highlights and aligned their touch hitboxes with the displayed rows.
- Removed the extra Notes-list underline styling; each selected row now uses one clean filled highlight.

### Improved
- YACM Installed Titles now shows a visible placeholder tile and a readable title-ID label instead of displaying raw CTR product-code strings as the main title.
- HTTPS failure diagnostics now point to the console clock and Luma3DS CA bundle location.

### Limitations
- Actual localized title names and original SMDH artwork are not yet extracted for installed titles; the visible tile is a placeholder, not the title's real icon.
- The certificate diagnostic is improved, but the remaining TLS error still needs the exact on-console error code and physical-console testing. TLS verification remains enabled.
- Stereoscopic 3D and 3D-model rendering are deferred to the 0.4.0 milestone.

## [0.3.0-beta.3] — 2026-12-23

Battery, loading-state, power-menu, and updater usability update.

### Added
- Optional automatic 3DSML-only update checks when Wi-Fi is connected, with an enable/disable setting in General settings.
- Shared HTTPS certificate setup that also loads certificates from the Luma3DS CA bundle at `sdmc:/config/ssl/cacert.pem` when present.
- Loading screens when opening Store, Updater, and Power, and before catalog, update-check, download, and power operations.

### Improved
- Increased the status-bar battery percentage size and contrast.
- Increased the updater action hints for better readability.
- Kept tab labels stationary while the selection highlight animates between tabs.

### Fixed
- Updated Power menu touch selection before processing an A-button action to avoid acting on a previously selected row.
- Simplified the Music launcher icon.
- Corrected compact beta-tag parsing so tags such as `b0.3_2` normalize correctly.

### Changed
- L/R shoulder buttons now mirror left/right navigation across the launcher and tabbed views.
- The Updater now checks only 3DSML releases; the release channel remains configurable.


## [0.3.0-beta.2] — 2026-12-23

### Fixed
- Added support for compact beta tags such as `b0.3_2`.
- Retained compatibility with SemVer-style tags such as `v0.3.0-beta.2`.
- Normalized both tag formats before comparing the installed version with the latest release, preventing the updater from repeatedly reporting the same build as an update.
- Kept the raw GitHub tag when constructing the release asset download URL.

### Changed
- Advanced the build version to `0.3.0-beta.2`.

## [0.3.0] — 2026-12-23

Minor-version milestone combining the previous beta.14 launcher, updater, YACM, networking, and power-menu work.

### Added
- Dedicated Updater app with confirmation and download progress.
- Centered status-bar clock and battery percentage.
- Launcher page dots, smooth app-strip scrolling, shared selection animation, and screen fades.
- Context-sensitive YACM File actions for non-CIA files.

### Fixed
- Initialized AM before querying installed SD titles.
- Initialized PTM system service before shutdown/restart requests.
- Corrected the Homebrew Launcher handoff title ID.
- Improved GitHub release parsing, redirect handling, streamed downloads, and incomplete-transfer cleanup.
- Added additional trusted certificate roots without disabling TLS verification.

### Changed
- Renamed the YACM Send tab to Receive.
- Moved SD storage and queue content to the top of their views.
- CIA action sheets show the filename; non-CIA files no longer show CIA installation actions.
- Removed Sleep and the IDLE status label; Help navigation no longer wraps.

### Testing
- This exact 0.3.0 revision still requires a local build and physical Original 3DS validation. Localized Installed Titles names and artwork extraction remain unfinished.


Notable project changes are recorded here. Dates use ISO 8601 format.

## [0.2.0-beta.14] — 2026-12-23

Launcher, YACM, status bar, and power-menu refinement.

### Added
- Centered clock and battery percentage in the top status bar.
- Smooth launcher strip scrolling and shared selection animation across modules.
- Context-sensitive YACM File actions for non-CIA files.
- A confirmation prompt and live progress display for 3DSML updater downloads.

### Fixed
- Initialized the AM service before querying installed SD titles.
- Disabled the default numeric-title filter so installed-title metadata is visible by default.
- Initialized the PTM system service before shutdown/restart requests.
- Corrected the Homebrew Launcher handoff title ID.
- Added extra built-in trusted certificate roots for Store and GitHub HTTPS requests without disabling verification.
- Removed wrap-around from the launcher and Help navigation.

### Changed
- Renamed the YACM Send tab to Receive.
- Moved SD storage and queue content to the top of their views.
- CIA action sheets show the selected filename; non-CIA files no longer show CIA install actions.
- Removed Sleep from the Power menu and removed the confusing IDLE status label.
- Console and Apps settings tabs now show a short coming-soon message.

### Testing
- This revision still requires a local build and physical Original 3DS validation. Installed-title localized names and artwork extraction remain unfinished.

## [0.2.0-beta.13] — 2026-12-23

Release candidate refresh.

### Changed
- Advanced the project version to `0.2.0-beta.13` for this release build.
- Updated the README download links and release notes for the beta.13 assets.
- Carried forward the beta.12 updater diagnostics, certificate-root support, Store catalog browsing, and 3DS-style status bar.

### Testing
- The beta.13 release still requires physical Original 3DS validation. A successful local compile and CIA package do not establish runtime compatibility.

## [0.2.0-beta.12] — 2026-12-22

Updater diagnostics and 3DS-style status bar.

### Fixed
- Added a 20-second response timeout and GitHub `Accept` header to updater requests.
- Updater failures now distinguish unavailable HTTP service, request result codes, HTTP status codes, and empty responses.
- Added DigiCert root support while retaining HTTPS certificate verification for GitHub and Store requests.

### Changed
- Replaced the ambiguous `READY` label with `IDLE`, meaning no install/download operation is currently active.
- Added Wi-Fi strength bars and PTMU battery bars to the top status bar in a compact HOME-menu-inspired layout.

## [0.2.0-beta.11] — 2026-12-22

Store catalog browsing and downloads.

### Added
- Store now parses UniStore JSON catalogs using a bounded 2 MiB memory budget.
- Added selectable 3DSX/CIA filtering, D-pad/touch navigation, entry titles, and versions.
- Selected files download over HTTPS into `sdmc:/3ds/3DSML/downloads/` without automatic installation.
- Catalog failures, oversized catalogs, missing entries, and failed downloads have explicit status messages.

### NSA/YACM status
- The practical NSA-inspired YACM slice now includes file action menus, CIA queue/install/delete/rename/send workflows, installed-title metadata/details/delete, numeric-title filtering, and local CIA transfer.
- Full installed-title-to-CIA export is still not claimed because the available AM interface does not provide a general export operation for ordinary installed titles.

## [0.2.0-beta.10] — 2026-12-22

Store and beginner Help apps.

### Added
- Added Store to the launcher with Universal-DB as the built-in UniStore catalog.
- Added an HTTPS UniStore URL entry flow for additional repositories selected by the user.
- Store downloads are bounded, certificate-checked, and saved under `sdmc:/3ds/3DSML/store/`.
- Added Help with offline topics for getting started, Rosalina, GodMode9, installing apps, themes, and safety.
- Added Store and Help icons, descriptions, and persistent launcher selection support.

### Safety and limitations
- Store downloads catalog files only; it does not silently install anything.
- hShop is not bundled as a default repository. Users must only add sources they are authorized to use.
- Store, Help, networking, and all new launcher paths still require physical Original 3DS testing.

## [0.2.0-beta.9] — 2026-12-22

Settings version display and release QR synchronization.

### Added
- Settings General now displays the running build version.
- The C++ build receives its version from the repository `VERSION` file, keeping the UI and release metadata aligned.
- QR assets were regenerated for the beta.9 release URLs.

## [0.2.0-beta.8] — 2026-12-22

Updater channel messaging fix.

### Fixed
- Stable-only checks now report `No stable release found` when the project has only beta releases, instead of incorrectly reporting a GitHub/network failure.
- All-builds checks continue to report the current beta as `Latest: ... (current)`.

## [0.2.0-beta.7] — 2026-12-22

GitHub updater reliability fix.

### Fixed
- Updated GitHub HTTPS requests to the libctru-compatible proxy and USERTrust certificate flow used by the installed devkitPro toolchain.
- Added response-status handling and release-asset redirect support.
- Changed the current-version result to show `Latest: <tag> (current)`.
- Improved the failure message so it points to Wi-Fi when the request cannot complete.

## [0.2.0-beta.6] — 2026-12-22

YACM title discovery, nearby CIA transfer, and release QR downloads.

### Added
- Installed Titles view backed by libctru AM metadata with a default numeric/unnamed-title filter and a toggle to show all entries.
- Local-network CIA sender and receiver on port 5050 with a bounded 16 MiB transfer limit.
- CIA transfer action in the YACM file menu and an inbox receiver at `sdmc:/3ds/3DSML/inbox/`.
- QR code SVGs for the beta.6 `.3dsx` and `.cia` downloads in the README and release documentation.

### Safety and limitations
- Nearby transfer accepts only `.cia` filenames and writes to the dedicated inbox; it does not install automatically.
- Installed titles currently expose metadata only. General installed-title-to-CIA export is not available through this libctru AM target.
- Network transfer, title enumeration, and QR scanning still require physical Original 3DS testing.

## [0.2.0-beta.5] — 2026-12-22

Input and CIA-install safety update.

### Changed
- START now exits from the launcher and open modules.
- X now exits from the launcher as a second HOME-style quit shortcut.
- Holding B during an active CIA transfer cancels the transfer and calls the AM cancellation path.
- HOME is blocked only while a CIA install is active and is restored on success, cancellation, failure, and shutdown.
- Updated on-screen controls to show START/X quit behavior.

## [0.2.0-beta.4] — 2026-12-22

UI and workflow stabilization based on Original 3DS photographs and code review. Physical validation remains incomplete.

### Added
- Theme-aware launcher icons and refreshed SMDH metadata for the HOME Menu banner/icon.
- Note action menu: Open, Edit, Rename, and Delete, with a second-step delete confirmation.
- CIA action menu: Add to queue, Install, Install and delete, Rename, and Delete.
- Stable-only or all-builds GitHub release channel selection in Settings.
- GitHub release checking and bounded CIA update staging under `sdmc:/3ds/3DSML/updates/`.
- Interpolated drawing strokes and stroke separators for continuous lines rather than dotted samples.

### Fixed
- Increased YACM row spacing and locked its tabs/path header to the top of the screen.
- Rejected non-CIA files before opening the CIA action menu or queue.
- Added path/name validation and clear failure messages for rename/delete actions.
- Expanded Settings navigation to General, Themes, Console, and Apps.

## [0.2.0-beta.3] — 2026-12-22

Decoder-enabled build promotion. The decoder ports must be installed in the build environment for compressed playback to be linked.

### Changed
- Promoted the optional Ogg Vorbis and MP3 streaming integration to the next beta milestone.
- Kept the Makefile's automatic decoder detection and WAV-only fallback behavior.
- Added a release-specific reminder to verify the linked artifact size and physical playback behavior.

## [0.2.0-beta.2] — 2026-12-22

Decoder integration update. The release is hardware-unvalidated, and compressed backends are conditional on local devkitPro ports.

### Added
- Streaming Ogg Vorbis playback through `libvorbisidec` when installed.
- Streaming MP3 playback through `mpg123` when installed.
- Automatic Makefile detection of optional decoder pkg-config metadata.
- Bounded three-buffer NDSP streaming that avoids loading decoded tracks entirely into O3DS memory.
- Clear runtime messages when a decoder backend is not installed or a file is invalid.

### Verification
- The base checkout builds `.3dsx` and CIA successfully without optional decoder packages.
- The decoder-enabled code path requires building on a devkitPro installation with the packages listed in README; it could not be linked in this environment because package installation requires administrator access.

## [0.2.0-beta.1] — 2026-12-22

Major beta milestone for the integrated module workflows. Physical Original 3DS validation is still required.

### Added
- Real CIA installation through AM with a bounded static transfer buffer, explicit two-step queue confirmation, cancellation on write failure, and post-install queue removal.
- Touch drawing notes saved as compact `.draw` files with up to 256 points and redraw-on-open behavior.
- Native text-note editing through the 3DS software keyboard.
- Bounded 16-bit PCM WAV playback through NDSP, with RIFF/WAVE validation, mono/stereo support, and cleanup on stop/exit.
- Homebrew Launcher loader application handoff using the standard loader title ID, with failure feedback.

### Safety and compatibility limits
- MP3, OGG, and M4A are discovered and queued but do not decode in this build because the local devkitPro environment does not provide the optional decoder ports.
- CIA installation, power calls, audio playback, drawing persistence, and Homebrew Launcher handoff all require physical-console validation.
- The installer changes system title state; use only on a console and content you own and understand.

## [0.2.0-dev.5] — 2026-12-22

Functionality pass over the module foundations. This is not a hardware-validated release.

### Added
- Native 3DS software-keyboard editing for text notes, with save/cancel behavior and preview refresh.
- Bounded 16-bit PCM WAV playback through NDSP, including format validation and audio cleanup.
- Actual libctru-backed Power off, Restart, and Sleep calls with returned error feedback.
- Clearer UI boundaries for unsupported Music playback and system-specific Homebrew Launcher handoff.

### Not yet included
- Physical validation of power actions, audio decoding/playback, title installation, drawing notes, or Homebrew Launcher handoff.

## [0.2.0-dev.4] — 2026-12-22

All-module foundation release. This is not a hardware-validated release.

### Added
- Music foundation: supported-audio discovery in `sdmc:/music`, selection, refresh, and bounded in-memory playback queue state.
- Notes foundation: SD-backed note directory creation, blank text-note creation, note list navigation, and text preview.
- Power foundation: navigable Power off, Restart, Sleep, HB Launcher, and Back action menu with guarded status feedback.
- Contextual top-screen descriptions for Music, Notes, and Power.
- Explicit documentation of each module's current safety boundary and missing hardware-sensitive behavior.

### Safety boundaries
- Music does not initialize a decoder or claim playback support until codec and lid-closed behavior are benchmarked on O3DS.
- Notes does not claim text editing or drawing support yet; it only creates and previews text files.
- Power does not invoke shutdown, reboot, sleep, or Homebrew Launcher system calls until physical-console behavior is verified.

### Not yet included
- Physical-console validation and the planned full Music, Notes, Power, and YACM operations.

## [0.2.0-dev.3] — 2026-12-22

Bug-fix release focused on shared code paths and regression resistance. This is not a hardware-validated release.

### Fixed
- Restored the persisted launcher selection after startup and after returning from modules.
- Stopped clearing the shared Citro2D text buffer between individual draw calls; text is now cleared once per frame so earlier labels remain valid for rendering.
- Increased the shared text buffer budget for the expanded dual-screen UI.
- Added versioned settings-file validation with backward compatibility for the earlier three-byte format.
- Checked settings writes for failure instead of silently reporting success.
- Avoided reading uninitialized file sizes when SD-card `stat()` fails.
- Centralized bounded path copying in YACM and kept path buffers NUL-terminated.
- Fixed the module back-touch boundary so the final visible YACM row is not intercepted.

### Verification
- Clean devkitPro build produces `.3dsx`, ELF, and CIA artifacts.
- `git diff --check` passes.
- No C++ compiler warnings remain in the application build; makerom's existing stack-size notice remains non-fatal.

## [0.2.0-dev.2] — 2026-12-22

Large development update focused on the launcher experience, Settings, and YACM foundations. This is not a hardware-validated release.

### Added
- Three-section Settings navigation: General, Themes, and Launcher.
- Settings touch controls, shoulder theme cycling, and clearer reset/animation controls.
- YACM Browser, Storage, and Queue views with touch/D-pad navigation.
- CIA-only filtering, directory-first sorting, file-size display, and refresh controls.
- SD-card total/free-space overview using filesystem metadata only.
- A bounded in-memory CIA staging queue with visible status feedback; installation is intentionally not performed.
- Contextual top-screen information for YACM path, view, and queue status.

### Fixed
- Returning from a module now restores a valid launcher selection.
- YACM bottom-row touch actions no longer collide with the back affordance.
- Safe child-path construction avoids compiler truncation warnings.

### Not yet included
- Physical-console validation, title installation, save management, file deletion/rename, or persistent install queues.
- Functional Music, Notes, and Power modules.
- Launcher reordering/hiding, OTA updates, imported theme formats, profiles, and network services.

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
\n## Theme-system work in progress\n\n- Added per-module built-in palette assignment controls in Settings.\n- Added bounded LZ11 decoding and static RGB565 background extraction for standalone `body_LZ.bin` files from YACM.\n- Converted background assets are saved under `sdmc:/3ds/3DSML/themes/`; renderer integration, theme management, QR/ZIP import, and BCSTM playback remain pending.\n\n## Theme import foundation\n\n- Added outer-camera QR capture and quirc decoding for HTTPS theme URLs.\n- Added miniz-backed ZIP inspection and bounded extraction of allowlisted Anemone theme assets.\n- Added a basic imported-theme manager with listing, details, QR import, and deletion.\n- Added quirc and miniz third-party license notices.\n- Imported-theme activation, artwork rendering, and BCSTM playback remain unfinished.\n

## Beta 8 network diagnostics follow-up

- Recorded the latest updater/Store TLS report. Both prioritized GitHub-chain certificates register successfully, but HTTPS certificate verification still fails; the remaining SSL service registration error is undocumented. No verification bypass or unverified trust-root workaround was added.

## Beta 8 YACM improvements

- Added an offline multi-region 3DS title-name database keyed by title ID. Installed-title rows now show readable game/application names instead of raw CTR product codes when a match exists; details retain the product code and title ID for identification. Unknown entries display a title category rather than pretending the product code is a name.
- Added a QR Scanner tab to YACM. It uses the outer camera and the existing quirc decoder to display printable QR text, including non-URL payloads. Theme import remains HTTPS-only.
- The bundled title list is metadata-only and may not include every region, homebrew title, or newly released entry; unmatched titles use category fallback.

## Beta 8 popup navigation follow-up

- Diagnostic popups can now be scrolled with either the D-pad or Circle Pad, in the launcher and inside modules.


## 0.5.0 Beta 3

- Added a post-download installation step in the Store instead of stopping at a generic download-complete status.
- CIA downloads can be installed immediately through the system AM title-install service, with the existing cancellation and result handling.
- 3DSX downloads can be placed into a title-named folder under `sdmc:/3ds/` for Homebrew Launcher discovery.
- Added a choice to install the downloaded item now or keep the downloaded file without installing.
- The Store continues to let users switch between CIA and 3DSX catalogue entries with the format control.
- This release does not yet install arbitrary companion assets or optional add-ons from catalogue metadata; only the selected CIA or 3DSX file is processed. Physical console validation is still required.


### Beta 8 touchscreen completion pass
- Module taps now activate on touch release, allowing the shared gesture layer to distinguish taps from drags and preventing a scroll gesture from also selecting its starting row.
- Vertical and horizontal swipes navigate module lists and tabs through their existing directional controls. The Notes drawing canvas keeps exclusive ownership of touch input so drawing strokes are not converted into navigation.
- Added touchscreen controls to Updater and Network repair actions, including update prompts and the repair help pages.
- Added swipe scrolling for launcher diagnostic popups.
- GitHub Actions clean build, 3DSX build, CIA packaging, output verification, and artifact upload all passed for source commit `7b4afeea6dd45df40c8dc271e7f977b1893a88ac` (run [52435023949](https://github.com/ByteOSDev/3DSML/actions/runs/52435023949)). Physical Original 3DS touch testing is still required.


### Beta 8 Settings and utility touchscreen pass
- Added direct touch actions for General settings toggles, Store/YACM limits, reset confirmation, Console audio options, and per-app theme assignments.
- Reworked General settings spacing to separate the YACM limit and Reset controls and prevent their hit areas from overlapping.
- Added visible Imported Themes, Apply, Import QR, Delete/Confirm, and Back buttons; tapping the assignment target cycles Global and individual modules.
- Theme preset and launcher layout/grid-row/spacing controls now use narrower hit regions aligned with their visible controls.
- Power menu taps now activate the selected row, matching the on-screen tap behavior.
- Build and physical Original 3DS touch validation are pending for this pass.
