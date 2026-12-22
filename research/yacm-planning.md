# YACM — Feature Planning

> Status: **Proposal only**. This document is for deciding the feature set; none of the proposed capabilities are committed implementation requirements yet.

## 1. Purpose

YACM means **Yet Another CIA Manager**. It is the title/content-management module inside **3DS Multipurpose Loader**.

The user wants it to take inspiration from NSA, rather than simply reproduce NSA. The intended differentiator is customizability.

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

### G. Customization (proposed differentiator)
Potential controls:
- Reorder, hide, and show dashboard sections.
- Choose grid or list view.
- Change sort order and default filters.
- Select compact or detailed title cards.
- Choose accent color and light/dark appearance.
- Toggle optional panels and metadata fields.
- Configure which actions appear in context menus.
- Save preferences persistently.

Customization should not make essential actions difficult to find.

## 3. O3DS constraints

O3DS is the minimum supported hardware. Design decisions should prioritize:
- Low memory use and bounded list sizes.
- Avoiding large simultaneous icon loads.
- Incremental directory and title-list loading where practical.
- Simple, responsive transitions.
- Avoiding background services unless explicitly enabled.
- Testing on actual O3DS hardware rather than assuming New 3DS performance.

NSA's feature set is a comparison point, not a guarantee that every feature is practical on O3DS.

## 4. Suggested first-release scope

A reasonable starting proposal is:

**Core**
1. Installed-title browser with search and sorting.
2. Title details view.
3. SD card file browser.
4. Save-data backup/restore for supported categories.
5. Customizable dashboard (reorder/hide sections, list/grid, appearance).
6. Clear confirmation and error handling.

**Later, after core stability**
- Local-network file receiving.
- Browser-based local management.
- Homebrew catalog integration.
- Cross-console transfer features.
- Additional advanced/system utilities.

This is a recommendation for discussion, not a finalized scope.

## 5. Decisions to make

1. Which groups are essential for the first release: title library, content actions, save tools, SD browser, remote features, homebrew catalog, customization?
2. What does “more customizable” mean most: dashboard layout, appearance/themes, configurable actions, or all of these?
3. Should YACM be a complete separate app-like module inside 3DSML, or open as a distinct full-screen experience?
4. Should remote management and a homebrew catalog be postponed until the local O3DS experience is stable?
5. Which actions should be excluded from the first release to keep the app simple and reliable?

## 6. Design principle

YACM should feel like a cohesive 3DSML module, not a direct NSA clone. Reuse the overall 3DSML design language while allowing YACM-specific layout preferences. The O3DS experience takes priority over feature count.
