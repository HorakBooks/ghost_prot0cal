// text_wrap.h — Pixel-accurate word wrap for the Flipper's fonts
//
// ============================================================
// WHY MEASURE PIXELS INSTEAD OF COUNTING CHARACTERS?
// ============================================================
// FontSecondary is proportional: "i" is 2px wide, "m" is 6px.
// Counting characters ("keep lines under 21 chars") wastes space
// on narrow text and still overflows on wide text. Instead we ask
// the canvas how wide a candidate line really is
// (canvas_string_width) and break at the last word that fits.
//
// The wrapper never copies your text. Each wrapped line is just a
// pointer into the original string plus a length, so the source
// strings can stay in flash.
// ============================================================
#pragma once

#include <gui/gui.h>
#include <stdint.h>

// Longest single display line we ever build, in characters.
// FontSecondary fits ~29 average characters in 124px, so 48 leaves
// plenty of headroom for narrow letters.
#define WRAP_MAX_LINE_CHARS 48u

// One wrapped display line: a slice of a source string.
typedef struct {
    const char* start; // first character of this line inside the source text
    uint8_t len;       // number of characters on the line (0 = blank line)
} WrapLine;

// Wrap `count` paragraphs to fit `max_width` pixels in the canvas's
// CURRENT font, so call canvas_set_font() first. Rules:
//   - lines break at spaces; a single word wider than the line is split
//   - "\n" inside a paragraph forces a line break
//   - an empty paragraph ("") becomes a blank line
// Writes up to `max_lines` entries into `out` and returns how many.
uint16_t text_wrap_paragraphs(
    Canvas* canvas,
    const char* const* paragraphs,
    uint16_t count,
    uint16_t max_width,
    WrapLine* out,
    uint16_t max_lines);

// Draw one wrapped line with its left edge at x and its baseline at y.
void text_wrap_draw_line(Canvas* canvas, int32_t x, int32_t y, const WrapLine* line);
