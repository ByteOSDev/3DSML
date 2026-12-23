# 3DSML Beta 5 — v0.3.0-beta.5

**Release stage:** Beta  
**Target:** Original Nintendo 3DS (O3DS)

Beta 5 focuses on navigation and interface corrections ahead of the planned 0.4.0 3D milestone.

## Launcher icons
- Notes now has a centered document/page icon.
- Help now has a centered question mark.

## Settings and selection
- Removed the shared animated selection underline that caused highlights to drift between controls.
- Settings resets its selected item when changing sections.
- Up/down navigation is limited to the General settings rows.

## YACM Installed Titles
- Corrected title-list row spacing and touch hitboxes.
- Added visible placeholder tiles and replaced raw CTR product-code labels with title-ID labels.
- The placeholder tiles are not original game icons. Localized SMDH names and real title artwork still need to be extracted.

## Notes
- Centered the selected-row highlight vertically within each 16-pixel row.
- Removed the separate underline/bottom-rule styling; selection is now one filled rectangle.
- Matched touchscreen row hitboxes to the same 16-pixel spacing.

## HTTPS diagnostics
- TLS failure messaging now points to the system date/time and the Luma3DS CA bundle at `sdmc:/config/ssl/cacert.pem`.
- This is a diagnostic improvement, not confirmation that the certificate issue is fixed. TLS verification remains enabled.

## Deferred to 0.4.0
- Stereoscopic 3D support using the 3DS top-screen 3D effect.
- 3D model rendering support.

## Testing status
- Source changes have been committed to `main`.
- A local devkitPro build and physical Original 3DS testing are still required.
