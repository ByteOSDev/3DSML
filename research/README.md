# 3DSML — Application Research & Planning

> Status: **Planning / draft**  
> This document consolidates the handwritten concept notes supplied on 2026-12-22 and separates confirmed ideas from unresolved decisions. No implementation decisions are final yet.

## 1. Project concept

A multi-purpose Nintendo 3DS homebrew application with a launcher-style home screen and several built-in tools. The current concept includes:

1. Settings
2. YACM (CIA manager; working name/meaning to confirm)
3. Music
4. Notes
5. Power options

The sketch also labels the application **“3DS Multipurpose Loader”** in the top launcher tile. It is not yet clear whether that is the product name, a launcher label, or a separate function.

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
- Is “3DS Multipurpose Loader” the final app name or just placeholder text?

## 3. YACM / CIA manager

The notes describe this as “Yet another CIA manager” and compare it to “NSA” (reference to a GBAtemp project/thread). The remaining handwriting appears to say it should be a more customizable version, possibly with modifiable settings, but that sentence is not clear enough to treat as a requirement.

### Open questions

- What does **YACM** stand for?
- Which exact “NSA” project is the comparison referring to? Please provide its link or full name.
- Which CIA-manager functions are wanted (for example: browsing installed titles, viewing title information, managing installed content, or other functions)?
- What specifically should be customizable?
- Should this module be included in the first release, or planned for a later phase?

No CIA installation, deletion, or system-modification behavior is specified as a final requirement yet.

## 4. Music player

### Inspirations supplied in the notes

- DSi MP3 player with album-art display: https://gbatemp.net/threads/i-made-an-mp3-music-player-for-the-dsi-with-album-art-display.685137/
- DS Amp: https://gbatemp.net/threads/ds-amp.686719/ — the notes specifically say the skins are liked.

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
- A drawing-screen scrolling effect is mentioned, compared to scrolling through long Nintendo Network ID terms and conditions. The exact interaction is unclear.

### Open questions

- Should notes support multiple pages, or should each note be one canvas/document?
- Should drawing and text be separate note types, or can they be mixed in one note?
- Should the app support stylus pressure (if available), colors, undo/redo, selection, and erasing?
- What does the scrolling-effect note mean in practice: an infinitely tall canvas, page-by-page scrolling, or something else?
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

The target hardware has not yet been explicitly locked. The project should establish whether original 3DS compatibility is mandatory before choosing performance budgets, graphics techniques, audio features, and testing requirements.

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

1. **Name and scope:** Is 3DS Multipurpose Loader the app name? What does YACM stand for?
2. **Hardware target:** Original 3DS only, all 3DS models, or New 3DS features where available?
3. **Development environment:** Confirm the intended build machine/OS and whether devkitPro/devkitARM is already installed.
4. **Launcher:** Confirm screen responsibilities, tile arrangement, status indicators, and navigation behavior.
5. **CIA manager:** Identify the NSA reference and list the intended functions/customizations.
6. **Music:** Choose initial formats, storage location, playback expectations, and first-launch layout(s).
7. **Notes:** Confirm note types, shortcut, scrolling behavior, and export expectations.
8. **Settings:** Define Console and Apps tabs, “Idle”, and theme-import expectations.
9. **Power menu:** Define the exact behavior of Sleep and HB Launcher.
10. **Release scope:** Decide what belongs in the first usable version versus later updates.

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

- DSi MP3 player thread: https://gbatemp.net/threads/i-made-an-mp3-music-player-for-the-dsi-with-album-art-display.685137/
- DS Amp thread: https://gbatemp.net/threads/ds-amp.686719/
- devkitPro libctru: https://github.com/devkitPro/libctru
- libctru documentation: https://devkitpro.github.io/libctru/
- devkitPro getting started: https://devkitpro.org/wiki/Getting_Started
