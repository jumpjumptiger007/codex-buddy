<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Assets

This directory stores reusable fonts, images, music, and sound effects, organized by asset type.

Keep each asset in the matching subdirectory and document its destination, naming, integration method, and source/license. Do not mix binary assets with Markdown documentation.

## Fonts

Store reusable font files and generated font sources in `fonts/`.

- Use descriptive names that include the family, weight, size, and format when relevant.
- Document the source, license, character range, conversion command, and expected destination.
- Check Flash and internal-RAM impact before adding a font; the ESP32-C3 has no PSRAM.
- Do not commit fonts whose license does not permit redistribution.

## Images

Store reusable source images and generated display assets in `images/`.

| File | Dimensions and format | Use and source |
| --- | --- | --- |
| [`images/home.jpg`](images/home.jpg) | 3840 × 2160, JPEG | Product hero image embedded in both project README files to foreground AI Passport and its open, maker-oriented identity. |
| [`images/readme-hardware-specs.png`](images/readme-hardware-specs.png) | 2172 × 724, PNG RGBA | Optional technical infographic retained as a reference asset; it is no longer used as the homepage hero. Generated for this repository with the built-in image generation tool on 2026-09-17; the six labels and values were checked against the documented hardware contract. |
| [`images/logo-wordmark.png`](images/logo-wordmark.png) | 1648 × 336, PNG RGBA | Transparent black wordmark extracted from the repository's original `images/logo.png`; embedded in both project README files for light backgrounds. |
| [`images/logo-wordmark-dark.png`](images/logo-wordmark-dark.png) | 1648 × 336, PNG RGBA | White version of the extracted wordmark, used by the README `<picture>` element when GitHub is in dark mode. |
| [`images/codex-body/offline.png`](images/codex-body/offline.png), `idle.png`, `working.png`, `attention.png`, `done.png` | Each 240 × 320, PNG RGB | Frozen Codex Body product artwork supplied by the user and explicitly authorized for this repository. It is user-provided product artwork; no third-party license is asserted. Lifecycle mapping is OFFLINE→offline, IDLE→idle (the baked label says “Ready”), WORKING→working, ATTENTION→attention, DONE→done. |

- Use descriptive names and document dimensions, pixel format, conversion steps, and destination.
- Prefer formats suitable for the 240 × 320 RGB565 display and account for Flash and internal RAM.
- Preserve editable sources where licensing permits, and record the source and license.
- Never commit device QR secrets, credentials, or personal data in images.

The five 240 × 320 source PNGs are user-provided Codex Body product artwork,
explicitly authorized for this repository; no third-party license is asserted.
They preserve the five frozen lifecycle scenes. Only the battery status region
`(x=192, y=8, 33×21)` and footer instruction region `(x=71, y=300, 98×12)` have
bounded microcopy edits: the footer now says
“VIEW ONLY,” and the header status area is clear so it does not imply a live
battery reading.

Reproduce the bounded artwork edits with:

```bash
python3 tools/edit_codex_body_microcopy.py
```

Then convert the source PNGs for production with:

```bash
python3 tools/generate_codex_body_assets.py
```

The dependency-free deterministic converter validates 240 × 320, 8-bit RGB,
non-interlaced PNG input and writes `main/generated/codex_body_*.rgb565` as
little-endian RGB565 bytes for LVGL 9.5 `LV_COLOR_FORMAT_RGB565`. Each immutable
frame is 153,600 bytes; all five consume 768,000 bytes (750 KiB) of Flash when
embedded. The UI points LVGL directly at embedded Flash data and keeps no
full-screen mutable frame in RAM. Its six retained LVGL objects are the root,
background image, two quota bars, and two compact quota readouts. Readouts use
the 8 px UNSCII pixel font and show only source-provided remaining percentages
(`--` when unavailable or invalid). Their two fixed text buffers use 32 bytes
total; bars draw in the normal LVGL path without a screen-sized canvas.

## Music and sound effects

Store reusable music and sound-effect sources in `music/`.

- Document the source, license, sample rate, bit depth, channels, conversion command, and destination.
- Prefer 16 kHz, 16-bit mono PCM when it matches the current BSP audio path.
- Check Flash and internal-RAM cost before embedding audio; stream or chunk long recordings.
- Do not commit media without redistribution permission.
