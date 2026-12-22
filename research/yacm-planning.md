# YACM — Feature Planning

> Status: **Proposal only**. This document is for deciding the feature set; none of the proposed capabilities are committed implementation requirements yet.

## 1. Purpose

YACM means **Yet Another CIA Manager**. It is the title/content-management module inside **3DS Multipurpose Loader**.

The user wants it to take inspiration from NSA, rather than simply reproduce NSA. Two directions are confirmed:

- **Customization level: Everything.** YACM should provide comprehensive customization of layout, themes/colors, controls, sorting/filtering, and configurable menus/actions.
- **Feature ambition: More.** Aim to exceed NSA's feature set where practical. NSA is a reference point, not a ceiling.

These decisions establish the ambition, not a promise that every proposed feature will be included in the first release.

Reference: https://gbatemp.net/threads/release-nsa-a-modernized-fbi-send-games-and-saves-to-another-3ds-a-homebrew-store-and-a-web-manager.686795/

NSA describes itself as an open-source title manager forked from FBI 2.6.1. Its feature set includes local and remote CIA installation, title export, title and save management, transfers between 3DS systems, a homebrew store, a web manager, FTP, SD file browsing, media/file utilities, themes, and a configurable main-menu grid. It reports testing on New 3DS XL and 2DS, not the original 3DS. Its performance and compatibility cannot be assumed for 3DSML's O3DS baseline.

## 2. Candidate feature groups

### A. Title library
- Browse installed titles.
- Show title name, icon, title identifier, version, category/type, and storage location where available.
- Search, sort, and filter the library.
- Group related updates and DLC with their base title where metadata allows.
- Offer list and grid layouts.

### B. Content actions
- Show details for an item before an action.
- Export supported installed content where the system permits.
- Provide clear progress, success, and error states.
- Use explicit confirmation for destructive or system-changing actions.
- Keep system-critical operations out of the ordinary browsing flow.

### C. Save-data tools
- Browse supported save-data categories.
- Back up and restore supported saves.
- Display backup date and basic metadata.
- Detect compatible existing backup folders where feasible.
- Never silently overwrite an existing backup.

### D. SD card browser
- Browse folders and files.
- Show file name, size, and type.
- Copy, move, rename, and delete ordinary files with confirmation.
- Provide a details/preview panel on the other screen.
- Keep file operations within user-selected paths; do not expose protected system areas as an ordinary file browser.

### E. Remote features (optional / later)
- Receive files from a computer over the local network.
- A browser-based management page, disabled by default and protected by a PIN.
- Clear indication while network access is active, plus a quick way to stop it.
- Local-network use only.
- Investigate memory, Wi-Fi, and O3DS performance costs before committing.

### F. Homebrew catalog (optional / later)
- Browse a curated homebrew catalog.
- Search and view app descriptions/icons.
- Keep catalog metadata separate from the core title manager so it can be updated independently.
- Do not assume every catalog entry is compatible with O3DS.

### G. Comprehensive customization (confirmed direction)
The user selected the highest customization level: **everything**. Plan a coherent customization system covering:

**Layout**
- Reorder, resize, hide, and show dashboard entries/sections where appropriate.
- Choose grid, list, and other useful browsing layouts.
- Configure the placement and visibility of optional panels.

**Appearance**
- Select themes, accent colors, light/dark modes, and display density.
- Support module-specific appearance options as well as shared 3DSML styling.
- Keep theme packs and user preferences separate from core application data.

**Controls and navigation**
- Configure available shortcuts and navigation behavior where technically supported.
- Customize which actions are readily available in context menus and toolbars.
- Offer sensible defaults and a reset-to-defaults option.

**Organization**
- Configure sorting, filters, grouping, and default library views.
- Toggle metadata fields and optional information panels.
- Persist preferences across launches.

Customization should be broad without making essential tasks hard to find. Provide safe defaults, clear previews where useful, and recovery/reset paths if a layout becomes confusing.

## 3. O3DS constraints

O3DS is the minimum supported hardware. Design decisions should prioritize:
- Low memory use and bounded list sizes.
- Avoiding large simultaneous icon loads.
- Incremental directory and title-list loading where practical.
- Simple, responsive transitions.
- Avoiding background services unless explicitly enabled.
- Testing on actual O3DS hardware rather than assuming New 3DS performance.

NSA's feature set is a comparison point, not a guarantee that every feature is practical on O3DS.

## 4. Feature ambition and release strategy

The user selected **more**: YACM should aim to provide more capability than NSA where practical. This means the research plan should look beyond NSA's current feature set, identify useful additions, and evaluate them against actual O3DS limits. It does not mean adding features indiscriminately or sacrificing reliability.

A candidate feature map is:

**Foundation**
1. Installed-title library with search, sorting, filters, grouping, and detailed title information.
2. Clear title/content actions with progress, validation, confirmations, and recoverable error handling.
3. SD card file browser with multi-select and common file operations.
4. Save-data backup/restore for supported categories, with metadata and overwrite protection.
5. Fully customizable dashboard and persistent preferences.
6. Accessibility/usability options such as adjustable density, clear focus states, and consistent controls.

**Expanded capabilities to investigate**
- Batch operations for appropriate file/title tasks.
- Recently used items, favorites, pinned locations, and configurable quick actions.
- Storage analysis and useful summaries of SD-card usage.
- Better title grouping and relationship views for base titles, updates, and DLC.
- Import/export of YACM settings and layouts.
- A guided help/tutorial system.
- Optional local-network file receiving and browser-based management.
- Optional homebrew catalog integration with compatibility information.
- Cross-console transfer workflows, if feasible and safe.
- Additional file/media utilities that fit the 3DSML suite without duplicating its Music and Notes modules.

This list is a research backlog, not a finalized implementation checklist. Each candidate needs a value, complexity, memory/network cost, and O3DS compatibility assessment.

**Release planning**
- First establish a dependable local foundation: title library, core title details/actions, SD browser, save tools, and the customization framework.
- Add advanced features in independently testable modules.
- Keep network services off until explicitly enabled; show a clear active state and provide an obvious stop control.
- Do not expose risky system areas as ordinary file operations.
- Do not let optional features consume memory or slow the core interface when they are unused.

The exact first-release boundary remains open. “More than NSA” is the long-term ambition, not a reason to overload the first release.

## 5. Decisions to make

1. Which foundation features are mandatory for the first public release, and which can follow shortly after?
2. Which expanded capabilities provide the most value beyond NSA, and which should be deferred?
3. Should YACM be a complete app-like module inside 3DSML, or open as a distinct full-screen experience?
4. What exact O3DS memory and performance budgets should each module meet?
5. Which advanced/system actions should be excluded entirely, rather than merely deferred?

## 6. Design principle

YACM should feel like a cohesive 3DSML module, not a direct NSA clone. Reuse the overall 3DSML design language while allowing YACM-specific layout preferences. The O3DS experience takes priority over feature count.


## 7. Confirmed user decisions (2026-12-22)

| Decision | Confirmed direction |
|---|---|
| Customization | **Everything** — comprehensive layout, theme/color, control, sorting/filtering, and configurable menu/action customization. |
| Feature ambition | **More** — aim to exceed NSA's capabilities where practical. |

The decisions above are binding product direction for future planning. They do not finalize the implementation scope or guarantee every proposed feature. The O3DS baseline is mandatory; New 3DS-specific enhancements may be optional only if they do not compromise O3DS. Prefer modular features, bounded memory use, lazy loading, optional services, and direct testing on original hardware.

## 8. Evaluation checklist for every advanced feature

Before adding a feature to a release, record:
- User value and how it improves on the existing YACM/NSA experience.
- O3DS compatibility evidence and real-hardware test status.
- Peak memory use and impact on responsiveness.
- SD storage requirements and data integrity behavior.
- Whether it needs network access or background activity.
- Failure handling, user confirmation, and recovery behavior.
- Whether it belongs in the core, should be optional, or should be deferred.


## 9. Detailed user requirements (2026-12-22)

### Title library and dashboard
- YACM is a full-screen module inside 3DSML.
- The main screen should be a customizable dashboard; users can create their own layouts.
- Installed-title browsing supports **grid and list only**.
- Include favorites, base-title/update/DLC grouping, configurable title-card metadata, and a dedicated title description/details view. A shortcut such as Y may open the description, subject to control mapping.
- Search, sort, filter, and customizable menus/actions are part of the comprehensive customization direction.

### File browser and installs
- Include an SD card file explorer, especially for selecting installable CIA files.
- Support multi-select and batch CIA installation.
- Provide an install queue so several selected items can be processed in sequence.
- Show per-item progress, status, and completion notifications while the user moves around other 3DSML modules. This is an in-app task queue; persistence through application exit/suspension needs technical validation.
- File operations should remain scoped to user-selected files and ordinary storage locations, with confirmations for destructive changes and clear failure reporting.

### Save-data management
- Include save backup and restore with a workflow inspired by Checkpoint.
- Each backup should have a description/name and timestamp.
- The user wants multiple backup slots. These are multiple named copies/backup generations of save data, **not emulator save states**.
- Avoid silent overwrite; allow users to choose or create a backup slot and make restore targets explicit.

### Storage and catalog
- Include an SD storage analyzer.
- Include a homebrew catalog with repository support, an **Add repository** action, and filters for content category (e.g. games/homebrew) and source repository.
- Repository entries must identify their source and provide compatibility information. Catalog support should focus on legitimate homebrew and legally distributable content; do not treat commercial-game CIA distribution repositories as a supported catalog source.
- Settings/layout import and export are desired.
- Local-network file receiving, browser-based management, and FTP are desired capabilities, with network services disabled until explicitly enabled and clearly indicated while active.
- Theme support should first investigate integrating with Anemone. A separate YACM theme-pack system is a fallback only if integration is impractical.

### Customization
The confirmed “everything” scope includes:
- User-created dashboard layouts.
- Reordering and hiding dashboard sections.
- Grid/list library presentation.
- Appearance, themes, colors, and display density.
- Configurable controls, shortcuts, menus, context actions, and toolbars where technically supported.
- Sort orders, filters, grouping, visible metadata, and optional panels.
- Persistent preferences, profiles, previews, and reset-to-defaults/recovery.

Keep essential actions discoverable and provide safe defaults.

### Release principle
The user prefers a larger first release and wants YACM to go beyond NSA where practical. The first release must still be tested on actual O3DS hardware; advanced network/catalog features should be modular and should not degrade the local core experience.
