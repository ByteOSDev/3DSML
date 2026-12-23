# 3DSML 0.3.0-beta.3

**Release stage:** Development snapshot  
**Date:** 2026-12-23  
**Target:** Original Nintendo 3DS (O3DS)

Beta 3 builds on the 0.3.0 development milestone with updater automation, improved battery readability, loading screens, and power-menu input fixes.


## Beta 3 changes

- Added an optional automatic update check for 3DSML only, controlled from General settings and attempted when Wi-Fi is connected.
- Improved battery percentage size and contrast in the status bar.
- Added loading screens before Store, Updater, and Power operations. Synchronous network requests may still hold on the final loading frame.
- Improved Power menu touch-selection ordering to prevent an action from using a stale selection.
- Added shared certificate loading, including the optional Luma3DS CA bundle, without disabling TLS verification.
- Improved tab navigation, updater hints, and compact beta-tag parsing.

## Launcher and interface
- Expanded the launcher to eight apps, including a dedicated Updater tile.
- Added launcher page dots, smooth horizontal scrolling, eased selection movement, and short screen fades.
- Refined the Music and Power launcher icons.
- Updated the status bar with a centered clock, Wi-Fi indicator, and battery percentage inside the battery icon; removed the IDLE label.
- Removed left/right wrap-around from launcher and Help topic navigation.

## YACM
- Initialize the AM service before querying installed SD titles and show product-code/title-ID fallback labels.
- Changed the Nearby tab label to Receive.
- Moved SD-card information and queue content to the top of their views.
- Aligned file-row text with the selection highlight.
- CIA action sheets show the selected filename and retain CIA-specific actions.
- Non-CIA files use a separate File actions sheet with Rename and Delete only.
- Hide YACM tabs and the browser footer while an action sheet is open; reposition the action hint to avoid overlap.

## Power
- Removed Sleep from the Power menu.
- Corrected the Homebrew Launcher target title ID.
- Initialize the PTM system service before requesting shutdown or restart.

## Store and updater
- Added additional built-in trusted root certificates to Store and updater HTTPS requests while keeping certificate verification enabled.
- Improved messaging for HTTPS certificate failures.
- Added the dedicated Updater app, update confirmation, and download progress.
- Improved GitHub release JSON parsing, redirect handling, streamed downloads, temporary-file staging, transfer checks, and cleanup.
- Improved Store catalog parsing, scrolling, download limits, redirect handling, and partial-download cleanup.
- Hardened nearby CIA transfer filename and byte-count validation.

## Settings and documentation
- Console and Apps settings tabs display a short coming-soon message.
- Updated build/version and testing documentation for the 0.3.0 milestone.

## Known limitations
- Installed Titles currently enumerates SD title metadata and displays product codes or title IDs. Localized SMDH title names and per-title artwork are not extracted.
- The additional trusted roots may resolve some certificate chains, but Store and updater networking still require physical Wi-Fi testing. TLS verification remains enabled.
- Store follows one redirect; some catalogs may use more.
- Automatic third-party app updates, Luma3DS/Rosalina installation, and GodMode9 archive extraction are not implemented.
- The updater has a working 3DSML release feed only; other component entries remain placeholders.
- Store downloads are staged, not installed. CIA files require a CIA installer; 3DSX files must be placed where Homebrew Launcher can browse them.
- No trusted SHA-256 manifest verification is implemented.
- The exact 0.3.0 source revision has not been confirmed to build or tested on a physical Original 3DS.

## Validation
Build from the repository Makefile and complete the checklist in `TESTING.md` before treating this as a hardware-validated release.

## Beta 3 QR downloads

Scan the matching QR code to download the Beta 3 build directly.

### Homebrew Launcher (`.3dsx`)

![3DSML Beta 3 3DSX download QR](https://api.qrserver.com/v1/create-qr-code/?size=300x300&data=https%3A%2F%2Fgithub.com%2FByteOSDev%2F3DSML%2Freleases%2Fdownload%2Fv0.3.0-beta.3%2F3DSML.3dsx)

[Download 3DSML Beta 3 (.3dsx)](https://github.com/ByteOSDev/3DSML/releases/download/v0.3.0-beta.2/3DSML.3dsx)

### Installable title (`.cia`)

![3DSML Beta 3 CIA download QR](https://api.qrserver.com/v1/create-qr-code/?size=300x300&data=https%3A%2F%2Fgithub.com%2FByteOSDev%2F3DSML%2Freleases%2Fdownload%2Fv0.3.0-beta.2%2F3DSML.cia)

[Download 3DSML Beta 3 (.cia)](https://github.com/ByteOSDev/3DSML/releases/download/v0.3.0-beta.2/3DSML.cia)
