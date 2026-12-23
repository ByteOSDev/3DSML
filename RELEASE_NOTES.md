# 3DSML Beta 2 — v0.4.0-beta.2

**Release stage:** Stability beta  
**Target:** Original Nintendo 3DS (O3DS)

Beta 2 focuses on stabilizing the 3D Model Viewer and improving YACM's Installed Titles section.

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
- Includes fixes for model filename truncation warnings.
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
QR codes will be added once the beta 2 `.3dsx` and `.cia` release assets have been uploaded.
