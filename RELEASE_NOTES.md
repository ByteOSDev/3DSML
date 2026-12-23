# 3DSML Beta 1 — v0.4.0-beta.1

**Release stage:** Beta  
**Target:** Original Nintendo 3DS (O3DS)

This milestone introduces the first stereoscopic 3D rendering and custom model-viewing support.

## 3D Model Viewer
- Added a dedicated 3D Viewer app to the launcher.
- Added Citro3D rendering with separate left-eye and right-eye passes on the top screen.
- Stereo depth separation follows the physical 3D slider.
- Added a built-in cube so the viewer can be tested without downloading a model.
- Added Wavefront OBJ model loading from `sdmc:/3ds/3DSML/models/`.
- Added polygon triangulation, negative vertex-index handling, vertex-normal lighting, and basic MTL diffuse-color support.
- Added model selection and rotation controls.\n- Included a sample OBJ/MTL cube in `docs/models/` for testing the importer.

## Limitations
- Texture coordinates are parsed but texture images and MTL texture maps are not rendered.
- MTL support currently reads a diffuse `Kd` color; advanced material properties are not supported.
- The OBJ loader rejects files larger than 512 KiB and has fixed vertex limits intended for Original 3DS hardware.
- This source revision has not yet been compiled locally or tested on a physical console.

## Controls
- Up/Down: select a model.
- A: load the selected model.
- Left/Right: rotate the current model.
- X: rescan the models folder.
- B: return to the launcher.
- Use the physical 3D slider to adjust the top-screen stereoscopic effect.

## SD-card models
Place `.obj` files in:

`sdmc:/3ds/3DSML/models/`

The viewer also reads a referenced `.mtl` file in the same folder for its first diffuse `Kd` color. Keep models modest in size for the Original 3DS.

## Testing status
- Source changes are committed directly to `main`.
- A local devkitPro build and physical Original 3DS test are required before publishing release binaries.
