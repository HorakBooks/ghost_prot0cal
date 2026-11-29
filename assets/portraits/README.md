# Pixel Art Portraits

Added in Milestone 10. All portraits are 32x32 pixels, monochrome (1-bit), XBM format.

## Files needed

| File | Character | Notes |
|------|-----------|-------|
| portrait_player.xbm | Player netrunner | Hoodie, neural jack, typing posture |
| portrait_corp_droid.xbm | Corporate Droid | Rectangular, two glowing eyes, geometric |
| portrait_drone.xbm | Surveillance Drone | Circular body, dual cameras, rotor blades |
| portrait_sentry.xbm | Security Sentry | Wide stance, heavy shoulders, visor, weapon arm |

## How to create

1. Draw 32x32 pixel art in Aseprite, GIMP, or any pixel art tool
2. Export as 32x32 PNG in 1-bit (black and white only — no grays)
3. Convert to XBM: `convert portrait.png portrait.xbm`  (requires ImageMagick)
4. Include in your scene file: `#include "../assets/portraits/portrait_corp_droid.xbm"`
5. Draw it: `canvas_draw_xbm_bitmap(canvas, 0, 0, corp_droid_width, corp_droid_height, corp_droid_bits);`

## Tips for monochrome dithering

Since the display has no grayscale, use dithering patterns for shading:
- Dense fill (checkerboard) = dark gray
- Sparse dots = light gray
- Solid = black shadow/outline
- Empty = highlight / bright area
