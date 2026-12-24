# Anemone theme integration plan

## Goal

Allow 3DSML to import themes from the same QR codes used by Anemone3DS and use compatible assets inside 3DSML. Keep original HOME Menu theme files intact; 3DSML must not install or modify HOME Menu theme extdata.

## What an Anemone theme contains

Anemone QR codes point to downloadable ZIP archives. A theme archive commonly contains `body_LZ.bin` and may also contain `bgm.bcstm`, preview images, and metadata. HOME Menu artwork/layout data is packed into `body_LZ.bin`; BCSTM is the HOME Menu music format.

References:
- [Anemone3DS usage guide](https://github.com/astronautlevel2/Anemone3DS/wiki/Usage)
- [Anemone3DS source and releases](https://github.com/astronautlevel2/Anemone3DS)
- [Themezer project discussion](https://gbatemp.net/threads/a-new-theme-website-themezer-now-supports-3ds-2ds-themes-splashes-and-badge-packs.682511/)

## Required import pipeline

1. Capture a camera frame with libctru CAMU.
2. Decode the QR payload with a small QR decoder carrying its required license notice. Accept only validated HTTP(S) URLs.
3. Download the ZIP over verified HTTPS, with strict response-size, redirect-count, and timeout limits.
4. Inspect the archive before extraction. Reject path traversal, absolute paths, duplicate normalized names, symlinks, encrypted entries, and decompressed-size overflows. Extract only into a temporary directory.
5. Parse the theme container and convert supported assets into 3DSML's own theme representation. Never treat arbitrary HOME Menu binary data as a ready-to-render texture.
6. Import `bgm.bcstm` only after a BCSTM playback path is implemented and tested on O3DS. Music remains optional.
7. Validate dimensions, decompressed sizes, and audio metadata before making the imported theme selectable. Preserve the previous active theme if validation fails.

## Theme model

The target model supports:
- Separate top/bottom background artwork.
- Palette colors for background, panel, text, muted text, accent, selected text, and separators.
- Optional interface music with volume, mute, and looping controls.
- Theme name, author, preview image, and source attribution.
- Global or per-module theme assignment.
- Built-in presets as recovery fallbacks.

Anemone's HOME Menu colors/layout are not a one-to-one match for 3DSML. Map only properties that can be represented accurately; do not claim unsupported HOME Menu effects are preserved.

The package/manifest specification is in [THEME_FORMAT.md](THEME_FORMAT.md). The full launcher/theme checklist is in [LAUNCHER_ROADMAP.md](LAUNCHER_ROADMAP.md).

## Current implementation status

- [x] Eight built-in color presets: Warm, Midnight, Mint, Ocean, Sunset, Monochrome, Lavender, and Forest.
- [x] Regular, List, and Grid launcher layouts.
- [x] Grid row count setting (1, 2, or 3).
- [x] Persistent settings with migration from settings-file versions 3 and 4.
- [x] Compact, Normal, and Wide Regular-layout icon spacing.
- [x] Theme package format and validation requirements documented.
- [x] Imported-theme folder storage and basic manager list/details/delete.
- [x] Rendering of converted static RGB565 backgrounds from `body_LZ.bin`.\n- [ ] PNG decoding for standalone backgrounds and previews.
- [x] CAMU outer-camera capture and quirc QR decoding for HTTPS URLs.
- [x] Bounded HTTPS ZIP download and allowlisted miniz extraction with path, symlink, encryption, duplicate, and decompressed-size checks.
- [x] Bounded LZ11 decompression and static RGB565 top/bottom background extraction from `body_LZ.bin` (via YACM file actions).
- [ ] Theme-specific color extraction/mapping.
- [ ] BCSTM parsing/playback and theme music controls.
- [x] Per-module built-in palette assignment storage, UI, and rendering selection.
- [x] Imported-theme manager list, metadata details, QR import, and deletion.\n- [x] Imported-theme activation and persistent global/per-module assignment.\n- [ ] Visual preview artwork in the manager.

The current code persists and exposes a built-in palette assignment for each of the nine modules. YACM can convert a selected `body_LZ.bin` into bounded row-major RGB565 background assets under `sdmc:/3ds/3DSML/themes/`. The conversion path validates LZ11 lengths, body version, texture offsets, and texture bounds. Those converted images are not yet loaded into the renderer, and the converted folders are not yet managed or selectable as themes. QR camera capture/decoding, ZIP extraction, background rendering, and BCSTM playback remain unimplemented. These documents define the implementation contract; they are not feature-completion claims.


## Audio firmware choice at startup

3DSML checks for `sdmc:/3ds/dspfirm.cdc` at each launch and asks the user to choose:
- **OpenDSP** — use the pinned open-source DSP implementation; no Nintendo firmware dump is needed.
- **Use DSP firmware dump** — available when the expected dump file exists. If it is missing, the app explains how to make a personal dump with the DSP1 homebrew utility and re-checks when the user returns.
- **No sound** — disables 3DSML audio for the current session.

The app does not extract, copy, or redistribute Nintendo firmware. WAV, Ogg, and MP3 playback all use the selected backend. This selection is currently per-launch rather than persisted.


## Audio method preferences

The startup audio chooser labels OpenDSP **EASY**, a personal DSP firmware dump **RECOMMENDED**, and no sound **NOT RECOMMENDED**. The dump is not created by 3DSML: if `sdmc:/3ds/dspfirm.cdc` is missing, the chooser explains the Luma3DS Rosalina route (**Miscellaneous options → Dump DSP firmware**). The preference is stored in `sdmc:/3ds/3dsml_audio.cfg`. A successfully initialized OpenDSP choice is reused without showing the chooser; a firmware-dump preference continues to show the chooser until the file is detected, then uses the dump automatically. No-sound shows the chooser on each boot unless **Don't show again** is enabled. Users can change the preferred method and prompt behavior under Settings → Console.
