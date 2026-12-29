# Beta 8 code audit and performance notes

Audit date: 2026-12-28  
Scope: current `main` branch source review. This is a static review; hardware-only findings are marked as requiring confirmation.

## Changes made during this audit

- Launcher supports touch-drag selection: horizontal swipes in Regular layout and vertical swipes in List/Grid layouts. A swipe no longer launches the app at the release point; a tap selects and opens an app.
- Module touch drags are translated into the existing D-pad navigation events. Vertical drags scroll lists that already implement Up/Down; horizontal drags navigate screens that already implement Left/Right.
- YACM now reports when its fixed 128-title buffer truncates the installed SD title list instead of silently presenting a partial list.
- CI artifact name corrected from `3DSML-beta4-build` to `3DSML-beta8-build`.

## Findings and remaining risks

### High priority

1. **YACM installed-title capacity is fixed at 128.** The app previously showed a partial list with no indication that additional SD titles existed. It now displays a truncation status, but pagination or a dynamically sized allocation is still needed for complete coverage.
2. **Touchscreen coverage is not yet uniform.** Swipe navigation now feeds existing directional controls, and the launcher supports swipe gestures. Some individual screens still only respond to buttons or have screen-specific tap targets. In particular, modal prompts, settings rows, and some YACM submenus need a systematic hit-target pass. Do not describe touchscreen support as complete until every visible control has a tested touch target.
3. **Store and updater network operations are synchronous.** Catalog downloads, update checks, and some parsing/installation steps execute on the UI thread. Slow servers or poor Wi-Fi can make the interface appear frozen. Move long operations into a cooperative task/state machine with progress, cancellation, and bounded work per frame; avoid introducing unsafe background-thread access to 3DS services.
4. **YACM title scanning does multiple AM service calls in one operation.** It obtains count, IDs, metadata, and product codes synchronously. This can block on large title libraries. Consider paginating enumeration and caching metadata until an explicit refresh or install/delete invalidates it.

### Performance opportunities

1. **Text rendering repeats parsing and optimization.** `UI::DrawText` and `UI::DrawCenteredText` call `C2D_TextParse` and `C2D_TextOptimize` for every draw. Modules contain hundreds of draw calls, many with constant labels. Cache prepared text for static labels (with a bounded cache and explicit lifetime) or pre-parse constant strings. Avoid an unbounded cache on Original 3DS.
2. **Repeated SD directory scans.** Refresh and navigation should avoid rescanning unchanged folders. Keep the existing listing until a refresh or successful file operation invalidates it; sort once after enumeration rather than during drawing.
3. **Large catalog parsing.** Parse UniStore/catalog data incrementally where practical, cap input sizes, and keep UI rendering responsive. Measure peak memory on O3DS before increasing catalogue/title limits.
4. **Theme backgrounds and previews.** Imported textures should remain cached while the same theme is active; release only when the assigned theme changes or the module exits. Avoid decoding/reloading images from the SD card every frame.
5. **Per-frame UI work.** Avoid filesystem access, title enumeration, string formatting of large structures, or network calls from draw functions. Keep draw functions limited to prepared state and rendering.

### Correctness and reliability checks

- Confirm all service init/exit pairs are balanced on every failure path (AM, camera, SOC, DSP/NDSP, HTTP).
- Confirm CIA queue failure preserves the failing item and all remaining items, and that success removes exactly one item.
- Confirm YACM list selection and scroll offsets remain in bounds after refresh, deletion, filtering, and directory changes.
- Confirm touch drag does not accidentally activate the item underneath the finger, especially in screens whose current tap handlers act on touch-down. Some legacy screen-specific tap handlers may still activate on touch-down; this needs testing and a follow-up release-based input pass.
- Check all fixed-size strings and paths for truncation before using them as filesystem paths or URLs.
- Test empty directories, long filenames, malformed archives, truncated downloads, full/read-only SD cards, and allocation failures.
- Verify all visual controls are operable with buttons and touch, and that touch-only scrolling does not conflict with drawing surfaces in Notes.

## Beta 8 hardware test matrix

- Original 3DS: cold boot, every module, repeated module transitions, low free memory, and long-running use.
- Launcher: tap each app; swipe left/right in Regular; swipe vertically in List/Grid; tap after a swipe; verify no unintended launch.
- Module navigation: vertical swipe through lists; horizontal swipe through tabbed sections; test boundaries and modal overlays.
- YACM: 0, 1, 128, and more than 128 installed titles; refresh; title details; delete confirmation; large and nested directories; queue success/failure/cancel.
- Store/Updater: fast, slow, disconnected, DNS failure, TLS failure, cancellation, and retry.
- Music: WAV/BCSTM and MP3/Ogg where supported; repeated play/stop/pause; audio backend unavailable; exit module while playing.
- Notes: draw/touch interaction must not be interpreted as a scroll gesture.
- Record model, firmware, commit SHA, test steps, and diagnostics for every failure.

## Release gate

A successful CI compile only proves that the source builds. Beta 8 stability and compatibility remain unverified until the Original 3DS hardware matrix has been run. Touchscreen support should be called complete only after every interactive control has a working tap/drag/scroll behavior and the Notes drawing surface remains unaffected.


## Touch-input implementation follow-up
- Module tap actions are dispatched on touch release. A drag crossing the gesture threshold suppresses the release tap, preventing swipe-to-scroll from activating the row where the gesture began.
- Shared module swipes map to existing directional navigation; Notes drawing mode is explicitly excluded from gesture-to-navigation conversion.
- Updater and Network repair now have touch hit regions for primary rows, update prompts, scan/help controls, and help-page Back.
- Launcher diagnostic popups support vertical touch scrolling. Physical-console verification remains required, especially for gesture thresholds and edge hitboxes.


## Settings touch coverage follow-up
- General settings now have separate hit regions for three toggles, Store/YACM limit editors and no-limit switches, and the two-step reset control. The General page was vertically compacted to prevent the reset button and YACM limit row from overlapping.
- Themes, Console, and Apps now expose direct touch actions aligned with their visible controls. Imported Themes has visible Apply, Import QR, Delete/Confirm, and Back controls, plus a touchable assignment target.
- Power menu taps now activate the tapped action rather than only moving focus.
- These are source-level changes; compile validation and physical O3DS interaction tests are still required.
