# 3DSML — Application Research & Planning

> Status: **Planning / draft**  
> This document consolidates the handwritten concept notes supplied on 2026-12-22 and separates confirmed ideas from unresolved decisions. No implementation decisions are final yet.

## 1. Project concept

A multi-purpose Nintendo 3DS homebrew application with a launcher-style home screen and several built-in tools. The current concept includes:

1. Settings
2. YACM (CIA/title manager)
3. Music
4. Notes
5. Power options

The application name is **3DS Multipurpose Loader**, and the launcher tile uses that same name. The project/repository name is **3DSML**.

The sketch labels the application **“3DS Multipurpose Loader”** in the top launcher tile. The user confirmed that this is both the application name and the launcher tile label.

## 2. Home screen / launcher

### Layout from the sketches

- A top status bar showing signal strength (or another 3DS status indicator), time, and battery level/percentage.
- A large top launcher tile labelled “3DS Multipurpose Loader”.
- A lower area containing app shortcuts, illustrated with YACM, Music, and Notes.
- The hand-drawn launcher bar is explicitly marked as needing improvement.
- General visual direction: a modern 3DS home-menu / DSi-style home-screen blend, with a cleaner and more polished bar.

### Open questions

- Which status indicators should be shown? Which ones can homebrew actually read reliably?
- Should the launcher use the 3DS top screen for status/branding and the bottom screen for navigation, or should both screens show related content?
- Should the app tiles be a fixed grid, a horizontal carousel, or a scrollable list?
- Which status indicators can be read reliably on the original 3DS?

## 3. YACM / CIA manager

The notes describe this as “Yet another CIA manager” and compare it to **NSA**, a modernized FBI-derived 3DS title manager. The user supplied the exact reference: https://gbatemp.net/threads/release-nsa-a-modernized-fbi-send-games-and-saves-to-another-3ds-a-homebrew-store-and-a-web-manager.686795/

The intended direction is a highly customizable alternative inspired by NSA, with an ambition to exceed NSA's feature set where practical. The user confirmed **everything** for customization: dashboard layout, themes and colors, controls, sorting, and configurable menus/actions. The user also selected **more** for feature ambition: investigate and plan capabilities beyond NSA, while keeping O3DS performance, memory, safety, and reliability as hard constraints.

This is a product direction, not a promise that every conceivable feature will ship. The YACM planning document records candidate capabilities, prioritization, and technical gates. Exact first-release scope remains open. No CIA installation, deletion, or system-modification behavior is finalized yet.

## 4. Music player

### Inspirations supplied in the notes

- DSi MP3 player with album-art display: https://gbatemp.net/threads/i-made-an-mp3-music-player-for-the-dsi-with-album-art-display.685137/
- DS Amp: https://gbatemp.net/threads/ds-amp.686719/ — the notes specifically say the skins are liked.
- nTapeDeck 3DS: https://gbatemp.net/threads/ntapedeck-3ds-your-mp3-player-for-the-nintendo-3ds.685572/ — six swappable retro themes, ID3-tag-based library browsing, embedded/sidecar album art, M3U/M3U8 playlists, favorites/recently added, shuffle/repeat/seeking/volume, optional spectrum visualization, touch controls, click-wheel UI, and lid-closed playback.

### Ideas captured

- Music is one of the main home-screen apps.
- Multiple layouts / skins.
- A PSP-inspired style.
- An iPod-style click wheel on the bottom screen.
- Other style ideas are still open.

### Open questions

- Which audio formats are required at launch?
- Where should music files be stored on the SD card?
- Should the player read embedded album art and audio tags?
- Is background playback / playback while the console is closed a requirement, or just a future possibility?
- Should skins be imported, selected from built-in options, or both?
- Which controls should be available on the bottom screen?

The references are inspiration, not a decision to copy their code, assets, or exact interface.

## 5. Notes app

### Main concept

A notes app inspired by Samsung Notes and the 3DS Game Notes feature.

### Interface and behavior ideas

- On the menu, show a list of notes on the bottom screen and a preview on the top screen.
- Make note-taking quickly accessible, similar to Game Notes.
- The notes mention **L + Up + Start** as a possible shortcut. This needs confirmation and a feasibility check because it may conflict with system or other application controls.
- Note styles:
  - Draw
  - Text only
- A toolbar similar to “NoteAbility” (reference/name needs confirmation).
- Default save path: `/3ds/3dsml/notes/`.
- Import/export formats listed:
  - PNG
  - JPEG
  - PDF
  - TXT
  - Markdown (`.md`)
- The drawing canvas is an **infinite vertical canvas**. As the user scrolls, content moves continuously between the physical screens: content leaving the bottom screen continues onto the top screen, and content leaving the top continues onto the bottom. The two screens should behave like adjacent viewports onto one continuous document, rather than separate pages.

### Open questions

- Should notes support multiple pages, or should each note be one canvas/document?
- Should drawing and text be separate note types, or can they be mixed in one note?
- Should the app support stylus pressure (if available), colors, undo/redo, selection, and erasing?
- What scroll gesture and controls should move the continuous canvas (stylus drag, buttons, or both)?
- Should notes be searchable and sortable?
- Should export preserve editable text, or is a flattened image/PDF acceptable for each format?

## 6. Settings

The notes explicitly mark Settings as **“not done”**. Treat this section as a placeholder rather than a settled design.

### Proposed settings navigation from the sketch

Top tabs, accessible by swiping down from the top or up from the bottom:

- General
- Themes
- Console
- Apps

### General tab ideas

- Language
- Idle

“Idle” needs clarification (for example, idle timeout, screen dimming, or another behavior).

### Themes tab ideas

- Custom themes.
- Possibly importing themes from Anemone.
- Music-specific layouts / themes, including PSP-inspired and iPod-click-wheel concepts.
- Other style ideas.

Theme importing and compatibility need technical research before committing to a format or promising Anemone support.

### Open questions

- What belongs in Console and Apps?
- Does “swipe down from top / up from bottom” refer to opening the settings panel, switching tabs, or both?
- Should themes apply to the whole app, individual modules, or both?
- What does “Idle” mean?

## 7. Power options

The notes list these options:

- Options
- Power off
- Restart
- Sleep
- HB Launcher
- Exit (to the 3DSML menu)

The intended distinction between “Sleep” and the console's normal sleep behavior, and what “HB Launcher” should launch, still need to be specified. Some power actions may be limited by what a homebrew application can request from the system.

## 8. Visual direction

- Blend modern 3DS UI ideas with some DSi Home Menu styling.
- Improve the launcher bar beyond the rough sketch.
- Keep the two-screen layout useful: list/navigation on one screen and preview/content on the other where appropriate.
- Support multiple visual styles, especially in the music player.
- Settings and theme architecture are not finalized.

## 9. Technical research notes

The natural baseline for native 3DS homebrew is the devkitPro devkitARM toolchain with libctru. libctru is a low-level ARM11 user-mode library rather than a ready-made UI framework; the app will need its own interface and module architecture.

- libctru project: https://github.com/devkitPro/libctru
- libctru documentation: https://devkitpro.github.io/libctru/
- devkitPro setup guide: https://devkitpro.org/wiki/Getting_Started

The user owns an **original 3DS (O3DS)**. Original 3DS compatibility is the minimum requirement; New 3DS-specific enhancements may be considered only as optional additions that do not break O3DS support. Performance and memory budgets must be designed and tested against O3DS hardware.

## 10. Suggested project structure (proposal only)

This is a planning proposal, not a committed source layout:

```text
3DSML/
├── research/
│   └── README.md
├── source/
│   ├── core/
│   ├── launcher/
│   ├── settings/
│   ├── music/
│   ├── notes/
│   └── yacm/
├── assets/
└── README.md
```

The implementation structure should be adjusted after the toolchain and module boundaries are confirmed.

## 11. Decisions still required before implementation

The following are the main blockers to a stable specification:

1. **YACM scope:** The direction is confirmed: full customization and feature ambition beyond NSA where practical. The exact first-release feature list and feasibility gates still need agreement.
2. **Development environment:** Confirm the intended build machine/OS and whether devkitPro/devkitARM is already installed.
3. **Launcher:** Confirm screen responsibilities, tile arrangement, status indicators, and navigation behavior.
4. **Music:** Choose initial formats, storage location, playback expectations, and first-launch layout(s).
5. **Notes:** Confirm note types, shortcut, scroll gesture/controls, and export expectations.
6. **Settings:** Define Console and Apps tabs, “Idle”, and theme-import expectations.
7. **Power menu:** Define the exact behavior of Sleep and HB Launcher.
8. **Release scope:** Decide what belongs in the first usable version versus later updates.

## 12. Planning workflow

- Keep this document as the evolving source of truth during planning.
- Record confirmed decisions here and move unresolved items out of the open-question lists.
- Do not begin implementation until the requirements and first-release scope are agreed.
- Once the specification is locked, switch to implementation / Work mode, inspect the repository state, build the app incrementally, and test on the intended 3DS hardware.

## Sources

### User-provided concept notes

- `3DS Custom App_261221_190607.pdf` (three pages; supplied 2026-12-22).
  - Page 1: home-screen/status-bar sketch.
  - Page 2: launcher layout, module order, CIA-manager idea, and power options.
  - Page 3: notes feature list, settings sketch, and music inspirations.

### External technical and inspiration references

- NSA GBAtemp release thread: https://gbatemp.net/threads/release-nsa-a-modernized-fbi-send-games-and-saves-to-another-3ds-a-homebrew-store-and-a-web-manager.686795/
- DSi MP3 player thread: https://gbatemp.net/threads/i-made-an-mp3-music-player-for-the-dsi-with-album-art-display.685137/
- DS Amp thread: https://gbatemp.net/threads/ds-amp.686719/
- devkitPro libctru: https://github.com/devkitPro/libctru
- libctru documentation: https://devkitpro.github.io/libctru/
- devkitPro getting started: https://devkitpro.org/wiki/Getting_Started


## 13. Confirmed decisions (2026-12-22)

These decisions were explicitly confirmed by the user and supersede earlier open questions:

- **Application name:** 3DS Multipurpose Loader. This is both the app's name and the launcher tile label. **3DSML** remains the project/repository name.
- **Hardware baseline:** Original 3DS (O3DS) compatibility is mandatory. The owner has an O3DS. New 3DS-only enhancements must remain optional and must not compromise O3DS support.
- **Notes canvas:** The drawing surface is infinitely tall in the vertical direction. The top and bottom physical screens act as adjacent viewports onto the same continuous canvas. Scrolling moves the drawing across the boundary: content moves from the bottom screen into the top screen and vice versa. It is not a set of independent pages.
- **NSA reference:** The exact reference is the GBAtemp thread linked in section 3. NSA is described there as an open-source title manager forked from FBI 2.6.1. Its reference feature set includes local/remote CIA installation, title and save management, transfers between 3DS systems, a homebrew store, a computer-accessible web manager, FTP, SD file management, media/file utilities, and customizable themes/menu layout. 3DSML's YACM should take inspiration from this project, but the exact feature subset and customization controls remain undecided.

### Research observations about NSA

The supplied thread describes NSA v1.0.0 as having a user-arranged main-menu grid, configurable remote-install layout, title lists with search/sort/filter, save-data backup and restore, a Universal-DB-based homebrew store, optional web management, FTP, SD file browsing, several themes, and system utilities. These are observations about the reference project, not commitments for 3DSML. NSA's thread reports testing on New 3DS XL and 2DS; that does not establish 3DSML's compatibility. O3DS must be tested directly.

Source: https://gbatemp.net/threads/release-nsa-a-modernized-fbi-send-games-and-saves-to-another-3ds-a-homebrew-store-and-a-web-manager.686795/


## 14. Additional music-player research (2026-12-22)

The user supplied a third inspiration: **nTapeDeck 3DS** — https://gbatemp.net/threads/ntapedeck-3ds-your-mp3-player-for-the-nintendo-3ds.685572/

The thread describes six switchable retro themes, library browsing by ID3 tags (songs, artists, albums, genres, folders), embedded or sidecar album art, M3U/M3U8 playlists, favorites, recently added, shuffle/repeat/seeking/volume, optional spectrum visualization, touch controls, a click-wheel interface, and lid-closed playback. Its documented default music folder is `sdmc:/MP3/`; settings and theme/favorites data are stored under `sdmc:/3ds/nTapeDeck/`. It uses minimp3 for MP3 decoding and devkitPro/citro2d/citro3d.

Useful reference points for 3DSML include persistent theme selection, distinct interface designs, tag-driven browsing, album-art support, playlists, favorites, a touch-operated click wheel, and investigating lid-closed playback against O3DS constraints. These remain research observations, not confirmed requirements.

Source: https://gbatemp.net/threads/ntapedeck-3ds-your-mp3-player-for-the-nintendo-3ds.685572/


## 15. Confirmed YACM direction (2026-12-22)

The user confirmed two product decisions for YACM:

- **Customization: Everything.** Plan for comprehensive user control over dashboard layout, themes/appearance/colors, controls, sorting/filtering, and configurable menus/actions. Customization should be persistent and discoverable, while preserving sensible defaults and keeping essential actions accessible.
- **Feature ambition: More.** YACM should aim to offer more capability than NSA where practical, rather than deliberately limiting itself to a small essentials-only manager. NSA remains a reference point, not a ceiling or a feature checklist to copy.

These are confirmed design ambitions, not a commitment to ship every candidate feature. O3DS compatibility, memory/performance limits, reliability, and clear user control remain hard constraints. Features that cannot meet those constraints should be redesigned, made optional, or deferred. The first-release scope and individual advanced features still require planning.

See [YACM feature planning](yacm-planning.md) for the expanded candidate feature map and prioritization.


## 16. Expanded user decisions — launcher, settings, music, notes, and release (2026-12-22)

The following records the user's answers to the 79-question planning pass. These are confirmed requirements or preferences; technical feasibility is still subject to validation on original 3DS hardware.

### Product identity and shared UI
- **Product goal:** a polished collection of utilities that makes an original 3DS more useful, rather than a complete alternative operating environment.
- **Visual language:** DSi/3DS Home Menu blend, with one horizontal row of app icons and left/right scrolling. No icon resizing. Icon tint may follow the selected theme, similar to tinted icons in modern mobile operating systems.
- **Main apps:** exactly five launcher apps: Settings, YACM, Music, Notes, and Power. No user-created launcher folders. YACM contains the file explorer.
- **Launcher customization:** reorder apps and hide apps through Settings. Support custom wallpaper/backgrounds through themes. The launcher should remember the last-used app and automatically highlight it on return.
- **Two-screen layout:** bottom screen is the primary navigation/interaction surface. Top screen displays a 3DS-style app banner, contextual content, and status information.
- **Status bar:** show time, wireless/signal status, battery icon and percentage, and other available 3DS-style indicators. The supplied Super Metroid recomp screenshot is a visual reference for the pixel-style status bar; its treatment may become the default or a selectable theme. Actual status data availability and battery percentage access must be verified on O3DS.
- **Navigation:** each module is full-screen, has an on-screen back control, and exits to the launcher with B. Holding B on the launcher exits 3DSML with a circular erase/close animation inspired by the user's Mario Maker 2 reference.
- **Quick access:** a global quick panel is desired, potentially opened with X+Y. Settings may also be reachable from a pull-down panel alongside the main navigation tabs. Exact gesture/shortcut conflicts need testing.
- **Motion:** animations and transitions throughout, with user-configurable duration and a master option to disable them. Both touch and physical-button navigation must work throughout; full touchscreen-free operation is required.
- **Search and state:** global search belongs in Settings and may also appear in the quick/pull-down panel. Remember the last module/screen and restore its highlight on the launcher. A quick-access panel is approved in principle.

### YACM summary
- Retain full-screen module navigation and add a customizable dashboard.
- Installed-title library should support grid and list views, favorites, grouping base titles with updates/DLC, configurable title-card metadata, and a details/description view (possible Y shortcut).
- Include SD file explorer, multi-select, batch CIA installation, and a queued-install workflow. The queue should report progress/completion while the user navigates other 3DSML modules. True execution after leaving 3DSML or while the app is suspended is not assumed.
- Add Checkpoint-like save backup/restore, backup descriptions/timestamps, and multiple named backup slots. These are save-data backups, **not emulator save states**.
- Add storage analysis, repository-based homebrew catalog, user-added repositories, category/source filters, settings/layout export, local-network file receiving, optional browser management, and FTP as desired capabilities subject to staged feasibility testing.
- Theme-pack handling should prefer Anemone compatibility/integration where possible; only create a separate YACM theme-pack system if integration is not practical.
- Commercial game distribution repositories are not a supported source. Catalog/repository support should focus on legitimate homebrew and other legally distributable content; repository entries need clear source attribution and compatibility metadata.
- YACM first-release scope remains to be prioritized despite the user's preference for a larger first release.

### Music summary
- Music root folder: /3ds/3dsml/music/. Recursively browse arbitrarily nested subfolders, but do not scan the entire SD card by default.
- Desired formats: MP3, FLAC, AAC, M4A, and other common formats where a suitable decoder is practical on O3DS. Format support must be tested for CPU/RAM impact; unsupported or too-expensive formats should be clearly identified rather than promised.
- Read tags and embedded album art. Support playlists, playlist import/export, favorites, recently played, shuffle/repeat, seeking, volume, and a playback queue styled after the iOS 8.4 queue.
- Include multiple player designs: PSP-inspired, iPod click wheel, cassette/tape deck, and the referenced DS Amp / DSi / nTapeDeck styles. User likes DS Amp skins; allow custom skins where compatible.
- Top screen shows album art and/or playback visualization/information. Bottom screen carries touch playback controls.
- Playback while the lid is closed is a **required goal**, not merely a nice-to-have; verify feasibility and battery/thermal behavior on O3DS.

### Notes summary
- Drawing and text are separate note types.
- Drawing notes always use the continuous, infinitely tall vertical canvas across the two screens.
- Drawing tools should include configurable colors, sizes, and styles, inspired by Notability, plus undo/redo, eraser, and selection.
- Text notes should support Markdown if practical.
- Include folders, tags, favorites, and search.
- Autosave by default, with a setting to disable it.
- Support importing images.
- Exports should preserve the entire note; offer optional cropping at the top/bottom. Retain PNG, JPEG, PDF, TXT, and Markdown formats, with editable-text preservation where the format permits.
- The proposed L+Up+Start shortcut is intended to open Notes from anywhere on the 3DS, even if 3DSML was not launched. This requires system-level feasibility research and must not be promised as a normal in-app shortcut until verified.

### Settings and themes
- Themes apply individually to modules, with a selection system and an **Apply to all** option.
- Support Anemone theme assets where technically possible, plus DS Amp skins for the Music module. If direct Anemone compatibility is not possible, investigate a separate 3DSML theme format.
- Theme capabilities should be limited to assets/properties that the source format can actually represent; do not assume Anemone HOME Menu themes can automatically theme every 3DSML screen.
- Include multiple settings profiles/configurations so users can save and switch between preferences.
- Add a General-settings **OTA updater** that checks GitHub for official 3DSML releases, displays version/changelog, lets the user choose when to update, verifies downloaded files, and preserves a recovery/rollback path. Network and update failures must not corrupt the installed app.

### Power menu
The finalized visible entries are:
1. Power off
2. Restart
3. Sleep (normal console sleep behavior)
4. HB Launcher
5. Back

“Options” is removed. “Back” returns to the previous 3DSML screen. HB Launcher should launch the Homebrew Launcher if the system environment permits it.

### Development and release
- Development machine: user's M1 MacBook Air, with GitHub as the source repository; exact build workflow/toolchain still to be selected.
- Use the most appropriate native 3DS toolchain; user has no prior 3DS app development experience and delegates the technical choice.
- Keep modules separated during development and testing, then combine/integrate them for the public release.
- Produce development/testing builds before public release.
- Use version numbers, changelogs, and an in-app OTA update checker.
- GitHub is the primary release/documentation home; user may also publish a GBAtemp thread.
- User prefers a larger first release, but stability and O3DS compatibility remain non-negotiable.
- New 3DS enhancements are welcome only when the O3DS build remains fully supported.

### Supplied status-bar visual reference
The uploaded screenshot from Tinaut1986's Super Metroid recomp for 3DS is a visual reference for the top status bar: compact pixel typography, time, signal indicator, and a battery icon with a percentage/charge treatment. It is not a request to reproduce the rest of that game's interface.

### Remaining specification work
1. Verify system-wide hotkey feasibility for Notes and X+Y quick access, including conflicts with Luma3DS and other homebrew.
2. Verify O3DS battery percentage/status APIs and reliable Wi-Fi/signal information.
3. Test background install queue behavior and define what happens on module switching, app suspension, or exit.
4. Determine realistic O3DS audio decoder support, lid-closed playback, and power consumption.
5. Define Anemone/DS Amp asset compatibility boundaries and theme application architecture.
6. Define safe OTA update delivery, verification, installation, and recovery.
7. Set first-release feature boundaries and per-module memory budgets.
8. Finalize the M1 MacBook Air build environment and toolchain.


### DS Amp reference details
The user specifically likes DS Amp's skin system. Its GBAtemp thread describes it as a DS/DSi MP3 player based on a Webamp reimplementation, with support for Winamp .wsz skins, directory browsing, M3U playlist loading/creation, EQ presets, control locking, and touchscreen-selectable visualizations. The thread reports MP3 playback and later mentions M4A support, album-art caching, and decoder loading/unloading. These details inform the 3DSML Music skin and library design, but do not establish that DS Amp skins or its codecs can be used directly in a 3DSML/3DS player.

Source: https://gbatemp.net/threads/ds-amp.686719/
