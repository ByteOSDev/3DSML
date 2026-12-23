# 3DSML Beta 4 — v0.3.0-beta.4

**Release stage:** Beta  
**Target:** Original Nintendo 3DS (O3DS)

Beta 4 focuses on launcher icon polish, more frequent automatic update checks, and improved HTTPS certificate handling.

## What's new

- Automatic 3DSML update checks run when 3DSML starts and repeat every five minutes.
- Automatic checking remains configurable in Settings. When disabled, scheduled checks do not run.
- Failed or offline checks are retried on the next five-minute interval.

## Launcher improvements

- Replaced the Settings symbol with a gear.
- Updated the Music symbol to a recognizable music note.
- Changed the Notes symbol to a question mark.
- Redesigned the Store symbol as a shopping bag.
- Reworked the Updater symbol into a connected downward arrow.

## HTTPS and updater fixes

- Built-in root certificates are now attempted independently, so one unavailable certificate does not prevent the remaining roots from being added.
- Improved handling of the optional Luma3DS certificate bundle.
- HTTPS certificate verification remains enabled.

## Notes and limitations

- Automatic checks are limited to 3DSML releases.
- The Luma3DS and GodMode9 updater options are not included in this Beta 4 change set.
- The HTTPS changes need testing on physical 3DS hardware; they are not yet confirmed to resolve every certificate-chain error.
- This is a beta build and should be tested on an Original Nintendo 3DS before being treated as hardware-validated.

