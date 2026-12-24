# 3DSML Beta 3 — v0.4.0-beta.3

**Release stage:** Stability beta  
**Target:** Original Nintendo 3DS (O3DS)

Beta 3 focuses on stabilizing the 3D Model Viewer, improving YACM's Installed Titles section, and expanding launcher customization.

## Launcher themes and layouts
- Adds eight built-in color presets: Warm, Midnight, Mint, Ocean, Sunset, Monochrome, Lavender, and Forest.
- Adds Regular (default), List, and Grid launcher layouts.
- Grid supports one, two, or three visible rows of icons, with touch and D-pad navigation.
- Preset, layout, and grid-row choices are saved across launches.
- Anemone QR import, custom background assets, and BCSTM theme music are not included yet; they require a QR decoder, archive handling, and dedicated asset/audio support. See `docs/ANEMONE_THEME_INTEGRATION.md` for the implementation plan.

## 3D Model Viewer
- Retains stereoscopic left-eye and right-eye rendering controlled by the physical 3D slider.
- Supports the built-in cube and custom Wavefront OBJ models from `sdmc:/3ds/3DSML/models/`.
- Supports polygon triangulation, negative vertex indices, vertex normals, and basic MTL diffuse colors.
- Keeps model parsing bounded for Original 3DS memory limits.

## YACM — Yet Another CIA Manager
- Displays the full application name on the top screen.
- Expands the installed-title metadata list capacity from 32 to 128 entries.
- Uses product codes as the primary installed-title labels instead of opaque title IDs.
- Shows the installed-title count and retains the full title ID in the details view.
- Resets pending delete confirmation when changing the selected title action.

## Stability and compatibility
- Includes fixes for model filename truncation warnings, uppercase OBJ extensions, and failed-model fallback.
- Hardens WAV chunk bounds checks against malformed file lengths.
- Prevents the updater from presenting an older stable release as an available update when a newer beta is installed.
- Includes YACM installed-title selection and display improvements.
- This build still requires physical Original 3DS testing. A successful compile alone does not verify CIA installation, title enumeration, or stereoscopic rendering.

## Known limitations
- Localized installed-title names and original SMDH icons are not yet extracted; product codes are shown instead.
- OBJ texture images and MTL texture maps are not rendered.
- The OBJ loader has fixed vertex limits and rejects files larger than 512 KiB.

## YACM title controls
- Up/Down: select an installed title.
- A: open title actions.
- Details: view title ID, product code, version, and size.
- Y: toggle numeric-only title filtering.
- X: refresh the installed-title list.
- B: close details or return.

## Model Viewer controls
- Up/Down: select a model.
- A: load the selected model.
- Left/Right: rotate the current model.
- X: rescan the models folder.
- B: return to the launcher.
- Use the physical 3D slider to adjust stereoscopic depth.

## SD-card models
Place `.obj` files in:

`sdmc:/3ds/3DSML/models/`

Place any referenced `.mtl` files in the same folder.

## QR downloads

The Beta 3 release is published. The 3DSX and CIA QR codes below point to the exact uploaded asset filenames. Use FBI's QR installer for the CIA; download the 3DSX separately and place it on the SD card for Homebrew Launcher.

### Homebrew Launcher (.3dsx)

![3DSML beta 3 3DSX QR code](https://api.qrserver.com/v1/create-qr-code/?size=600x600&color=000000&bgcolor=FFFFFF&qzone=4&ecc=M&data=https%3A%2F%2Fgithub.com%2FByteOSDev%2F3DSML%2Freleases%2Fdownload%2Fb0.4_3%2F3DSML_b0.4-3.3dsx)

[Download 3DSML_b0.4-3.3dsx](https://github.com/ByteOSDev/3DSML/releases/download/b0.4_3/3DSML_b0.4-3.3dsx)

### Installable title (.cia)

![3DSML beta 3 CIA QR code](https://api.qrserver.com/v1/create-qr-code/?size=600x600&color=000000&bgcolor=FFFFFF&qzone=4&ecc=M&data=https%3A%2F%2Fgithub.com%2FByteOSDev%2F3DSML%2Freleases%2Fdownload%2Fb0.4_3%2F3DSML_b0.4-3.cia)

[Download 3DSML_b0.4-3.cia](https://github.com/ByteOSDev/3DSML/releases/download/b0.4_3/3DSML_b0.4-3.cia)
