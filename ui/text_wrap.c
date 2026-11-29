// text_wrap.c — Pixel-accurate word wrap (see text_wrap.h)

#include "text_wrap.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

// Width in pixels of the first n characters of s, in the current font.
// canvas_string_width() needs a NUL-terminated string, so we copy the
// slice into a small stack buffer first.
static uint16_t slice_width(Canvas* canvas, const char* s, size_t n) {
    char buf[WRAP_MAX_LINE_CHARS + 1];
    if(n > WRAP_MAX_LINE_CHARS) n = WRAP_MAX_LINE_CHARS;
    memcpy(buf, s, n);
    buf[n] = '\0';
    return canvas_string_width(canvas, buf);
}

// Does the slice fit on one line?
static bool slice_fits(Canvas* canvas, const char* s, size_t n, uint16_t max_width) {
    if(n > WRAP_MAX_LINE_CHARS) return false; // too long to even measure: treat as overflow
    return slice_width(canvas, s, n) <= max_width;
}

// Wrap one segment of text that contains no '\n'.
// Greedy: keep adding whole words while the line still fits.
static uint16_t wrap_segment(
    Canvas* canvas,
    const char* s,
    size_t len,
    uint16_t max_width,
    WrapLine* out,
    uint16_t room) {
    if(room == 0) return 0;

    uint16_t n = 0;
    size_t i = 0;

    while(i < len && n < room) {
        // A wrapped line never starts with spaces
        while(i < len && s[i] == ' ')
            i++;
        if(i >= len) break;

        size_t start = i;
        size_t best = 0; // length of the longest prefix that fits and ends on a word
        size_t j = start;

        while(j < len) {
            size_t k = j;
            while(k < len && s[k] != ' ')
                k++; // k = end of the next word

            if(!slice_fits(canvas, s + start, k - start, max_width)) break;
            best = k - start;

            j = k;
            while(j < len && s[j] == ' ')
                j++; // skip the spaces before the following word
        }

        if(best == 0) {
            // One word is wider than the whole line (a long URL, say):
            // split it at the last character that fits. Always take at
            // least one character so the loop keeps moving.
            best = 1;
            while(start + best < len && s[start + best] != ' ' &&
                  slice_fits(canvas, s + start, best + 1, max_width)) {
                best++;
            }
        }

        out[n].start = s + start;
        out[n].len = (uint8_t)best;
        n++;
        i = start + best;
    }

    // An empty segment ("" or only spaces) still takes up one line
    if(n == 0) {
        out[0].start = s;
        out[0].len = 0;
        n = 1;
    }
    return n;
}

uint16_t text_wrap_paragraphs(
    Canvas* canvas,
    const char* const* paragraphs,
    uint16_t count,
    uint16_t max_width,
    WrapLine* out,
    uint16_t max_lines) {
    uint16_t n = 0;

    for(uint16_t p = 0; p < count && n < max_lines; p++) {
        const char* seg = paragraphs[p];

        // Split the paragraph at each '\n' and wrap the pieces separately
        while(n < max_lines) {
            const char* nl = strchr(seg, '\n');
            size_t seg_len = (nl != NULL) ? (size_t)(nl - seg) : strlen(seg);

            uint16_t made =
                wrap_segment(canvas, seg, seg_len, max_width, out + n, (uint16_t)(max_lines - n));
            n = (uint16_t)(n + made);

            if(nl == NULL) break;
            seg = nl + 1;
        }
    }
    return n;
}

void text_wrap_draw_line(Canvas* canvas, int32_t x, int32_t y, const WrapLine* line) {
    if(line->len == 0) return; // blank line: nothing to draw

    char buf[WRAP_MAX_LINE_CHARS + 1];
    size_t n = line->len;
    if(n > WRAP_MAX_LINE_CHARS) n = WRAP_MAX_LINE_CHARS;
    memcpy(buf, line->start, n);
    buf[n] = '\0';
    canvas_draw_str(canvas, x, y, buf);
}
