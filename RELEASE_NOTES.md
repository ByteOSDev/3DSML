# 3DSML 0.2.0-beta.14

**Release stage:** Development snapshot  
**Date:** 2026-12-23  
**Target:** Original Nintendo 3DS (O3DS)

## Launcher and interface
- Expanded the launcher to eight apps, including a named Updater tile.
- Removed left/right wrap-around from the home launcher and Help topics.
- Added smooth horizontal scrolling through the launcher app strip and an eased selection indicator.
- Extended the shared sliding selection highlight across module buttons and lists.
- Refined the Music and Power launcher icons.
- Reworked the top status bar: centered clock, Wi-Fi indicator, and battery percentage inside the battery icon. Removed the confusing IDLE label.

## YACM
- Added AM service initialization before Installed Titles queries, fixing the missing-title enumeration path.
- Disabled the default numeric-only title filter so the SD title list is not hidden by default.
- Added a title-ID fallback for entries without a product code.
- Changed the Nearby tab label to Receive.
- Moved SD-card information and queue content to the top of their views.
- Aligned file-row text with the selection highlight.
- Action sheets now hide the five YACM tabs and the browser footer while open.
- CIA action sheets show the selected filename and retain CIA-specific actions.
- Non-CIA files now use a separate File actions sheet with Rename and Delete only.
- Moved the action-sheet hint lower to avoid overlapping the action list.

## Power
- Removed Sleep from the Power menu.
- Corrected the Homebrew Launcher target title ID.
- Initialize the PTM system service before requesting shutdown or restart, addressing the previous uninitialized-service failure path.

## Store and networking
- Added the console's additional built-in trusted root certificates to Store requests while keeping certificate verification enabled.
- Added clearer messaging for HTTPS certificate failures matching the updater's reported network error.
- Applied the additional trusted roots to GitHub updater requests as well.

## Updater and beta.14 foundations
- Dedicated Updater app with selectable 3DSML, Homebrew apps, Luma3DS/Rosalina, GodMode9, and Switch build entries.
- A checks the 3DSML feed; X checks all currently supported feeds.
- Added an update confirmation prompt and live download progress.
- Fixed release JSON parsing, streamed update downloads to temporary files, followed up to three HTTPS redirects, and cleaned up incomplete transfers.
- Store downloads follow one HTTPS redirect, stream to a temporary file, enforce a 32 MiB cap, and validate transfer completion.
- Store catalog and Installed Titles lists can scroll beyond their initial visible rows.
- Nearby CIA transfers validate filenames and byte counts and remove partial transfers.

## Settings
- Console and Apps tabs display “Nothing yet, updates soon to come!”

## Known limitations
- Installed Titles currently enumerates SD title metadata and displays product codes or title IDs. Localized SMDH title names and per-title artwork are not yet extracted from installed content.
- The additional trusted roots may resolve some certificate chains, but the Store and updater still require physical Wi-Fi testing. Certificate verification remains enabled; the app does not bypass TLS validation.
- The Store currently follows one redirect. Some catalogs may use more.
- Automatic third-party app updates, Luma3DS/Rosalina installation, and GodMode9 archive extraction are not implemented.
- The updater currently has a working 3DSML release feed only. The “Check all” control is a placeholder for additional component feeds.
- Store downloads are staged, not installed. CIA files still require a CIA installer; 3DSX files must be placed where Homebrew Launcher can browse them.
- No trusted SHA-256 manifest verification is implemented.
- The Original 3DS build and all power, network, file, and title paths require physical hardware testing.

## Validation
Source changes are pushed to the beta.14 development branch. A successful build is not yet confirmed for this exact revision, and the new behavior has not been tested on an Original 3DS. Build with the project Makefile and complete the beta.14 checklist in `TESTING.md` before publishing.
