// ghost_protocol.c — Main entry point for VOID_SK0LL
//
// ============================================================
// MILESTONE 4 — Dialogue system with branching choices
// ============================================================
// New C concepts in this milestone:
//
//  [M2] Scene dispatch, arrays of strings, scroll math
//  [M4] strchr() — finding a character inside a string
//  [M4] Pointer arithmetic — walking through a string char by char
//  [M4] Inverted selection — drawing a filled box then white text
//  [M4] NULL checks — always verify dialogue_get_node() != NULL
//
// New code is marked [M4]. Milestone 2 code is marked [M2].
// ============================================================

#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <stdlib.h>
#include <string.h>

#include "game_state.h"
#include "dialogue/dialogue_tree.h"   // [M4]
#include "combat/combat_engine.h"     // [M5]
#include "explore/explore_map.h"      // [M6]
#include "scanners/scanner_ir.h"      // [M7] IR hardware scan
#include "beacon/nfc_beacon.h"        // NFC URL beacon (signal chip)
#include "badusb/badusb_inject.h"     // BadUSB clue injection (data card)
#include "ui/text_wrap.h"             // Pixel-accurate word wrap

// ============================================================
// CONSTANTS
// ============================================================
#define TICK_INTERVAL_MS 100   // main timer: 10 redraws/sec (fast enough for static)
#define BLINK_TICKS 5          // cursor toggles every 5 ticks = 500ms, as before
#define STORY_LINES_VISIBLE 4  // [M2] How many lines fit on screen at once (4 at 10px leading)
#define STORY_FIRST_BASELINE 21 // y of the first body line (3px gap below the header rule at y=11)
#define STORY_LINE_PITCH 10     // baseline-to-baseline: 7px FontSecondary caps + 3px leading
#define STORY_TEXT_X     2      // left margin of the body text
#define STORY_TEXT_WIDTH 124    // wrap width: 128px screen minus a 2px margin each side
#define STORY_WRAP_MAX   64     // most wrapped lines the intro can produce

// Dialogue screen layout (see draw_dialogue)
#define DLG_SCREEN_H          64
#define DLG_TEXT_X            2
#define DLG_TEXT_WIDTH        124  // full width when the text fits
#define DLG_TEXT_WIDTH_SCROLL 118  // narrower when scrolling: 6px gutter for the arrows
#define DLG_FIRST_BASELINE    21   // same rhythm as the transmission screen
#define DLG_LINE_PITCH        10   // 7px caps + 3px leading
#define DLG_DESCENDER         2    // FontSecondary hangs 2px below the baseline
#define DLG_CHOICE_ROW_H      9    // one choice row = the 9px selection box
#define DLG_MAX_SHOWN_CHOICES 3
#define DLG_ARROW_X           125  // centre of the scroll arrows (gutter x = 123..127)
#define DLG_WRAP_MAX          8    // 96 chars never wrap past ~6 lines
#define DLG_WRAP_NONE         0xFF // "no dialogue node laid out yet"
#define SPLASH_PHASE_TICKS  20 // 20 ticks x 100ms = 2 seconds per splash card
#define SPLASH_STATIC_TICKS 5  // 0.5 second of TV static between cards
#define SPLASH_TOTAL_TICKS  (SPLASH_PHASE_TICKS * 2 + SPLASH_STATIC_TICKS * 2)
#define SCAN_TIMEOUT_MS 30000  // [M7] scans give up after 30 seconds

// ============================================================
// [M2] C LESSON 12: Scene enum — the state machine
// ============================================================
// The app is always in exactly ONE of these scenes.
// Adding a new scene means adding one entry here, one draw
// function, and one input handler — nothing else changes.
//
// This pattern is called a "finite state machine" (FSM).
// You'll use it everywhere in game and embedded programming.
// ============================================================
typedef enum {
    SceneSplash   = 0,  // boot splash: BUREAU card, then inverted logo
    SceneTitle,
    SceneStory,
    SceneDialogue,   // [M4]
    SceneExplore,    // [M4] placeholder, full version in M6
    SceneCombat,     // [M5] turn-based fight
    SceneResult,     // [M5] victory / defeat screen
    SceneScan,       // [M7] live hardware scan (IR for now)
    SceneScanResult, // [M7] what the scan decoded
    SceneBeacon,     // NFC URL beacon: Flipper emulates a tag for a phone
    SceneBadUsb,     // BadUSB: Flipper types the data-card clue into a computer
    SceneInventory,  // Item bag: what the player is carrying, and use actions
} SceneId;

// ============================================================
// EVENT TYPES (unchanged from Milestone 1)
// ============================================================
typedef enum {
    EventTypeInput,
    EventTypeTick,
} EventType;

typedef struct {
    EventType  type;
    InputEvent input;
} AppEvent;

// ============================================================
// APP STATE STRUCT
// ============================================================
// [M2] Added: current_scene, story_scroll
// Everything else is unchanged from Milestone 1.
// ============================================================
typedef struct {
    // Flipper OS handles
    ViewPort*         view_port;
    Gui*              gui;
    FuriMessageQueue* event_queue;
    FuriTimer*        blink_timer;

    // Animation
    bool    cursor_visible;
    uint8_t blink_div;      // counts ticks; cursor toggles every BLINK_TICKS

    // Splash timing: how many 100ms ticks have elapsed on the splash
    uint8_t splash_ticks;

    // App control
    bool running;

    // [M2] Which screen are we on right now?
    SceneId current_scene;

    // [M2] Story scroll state
    uint8_t story_scroll;

    // [M4] Dialogue state
    uint8_t dialogue_node_id;
    uint8_t dialogue_cursor;

    // Dialogue text scrolling. draw_dialogue wraps the text and fills
    // in the line counts, because only the draw step has a canvas to
    // measure text with; input_dialogue reads them.
    uint8_t dialogue_scroll;       // top visible wrapped line
    uint8_t dialogue_line_total;   // wrapped lines in the current node's text
    uint8_t dialogue_line_visible; // text lines that fit above the choices
    uint8_t dialogue_wrap_node;    // node the three values above belong to

    // [M5] Combat state
    CombatState combat;          // full combat session data

    // [M7] Hardware scan state
    ScanResult scan_result;      // status is written by the scanner's thread
    uint32_t   scan_start_tick;  // for the 30s countdown
    uint8_t    scan_return_node; // dialogue node to resume at on success

    // BadUSB state: has the data card finished typing on the host?
    bool       badusb_done;

    // Inventory state
    uint8_t    inv_cursor;        // which held item is highlighted
    char       inv_msg[24];       // transient line (e.g. a use hint); "" = show footer

    // [M6] Exploration state (telemetry grid movement)
    uint8_t     explore_x;       // player X position (0-20)
    uint8_t     explore_y;       // player Y position (0-6)
    uint8_t     explore_area_id; // current area (0-3)
    char        map_buf[7][22];  // mutable copy of current area tiles (21 + null per row)
    uint8_t     entity_x;        // X of entity that triggered combat (for cleanup after victory)
    uint8_t     entity_y;        // Y of entity that triggered combat
    char        explore_msg[24]; // one-line status message (terminal bumps, hints); "" = show HP/EN

    // Game data
    Player player;
} App;

// ============================================================
// [M2] C LESSON 13: Arrays of strings
// ============================================================
// const char* is a pointer to a string literal.
// An array of them (const char* NAME[]) gives us a list of
// strings we can index with NAME[i].
//
// 'static' here means this array belongs to this file only.
// 'const' means we promise never to modify the strings.
//
// These strings live in flash memory (not RAM) because they're
// constant — exactly what we want on a 256KB RAM device.
//
// WRITING GUIDE: each entry is a PARAGRAPH, not a screen line.
// Paragraphs are word-wrapped to the screen width automatically
// (ui/text_wrap.c measures real pixels, ~29 chars per line), so
// write sentences at any length.
//   ""   = blank line between paragraphs
//   "\n" = force a line break inside a paragraph
//          e.g. "No allegiance.\nNo record." keeps them on two lines
// Terminal-style lines ("> ...") stay one entry each.
// ============================================================
static const char* STORY_LINES[] = {
    "> INCOMING TRANSMISSION",
    "> SOURCE:    UNKNOWN",
    "> DECRYPT:   COMPLETE",
    "",
    "Year 2229. SkyTone corporation owns Nilonz City. The corps own everything.",
    "",
    "You are GHOST -- a rogue netrunner. No allegiance. No record.",
    "",
    "Your handler ZER0-K has a contract. One corp facility. Three security layers.",
    "",
    "Corp Droids patrol the lower floors. Drones sweep the roof. A Sentry guards the vault.",
    "",
    "Break in. Extract data. Don't get flatlined.",
    "",
    "This is your last run. Then you disappear.",
    "",
    "> JACK IN, V0IDER.",
    "> THE AUGNET AWAITS.",
};

// Number of paragraphs — sizeof gives total bytes, divide by the
// size of one element (a pointer) to get the count.
// This automatically updates if you add or remove entries above.
#define STORY_PARAGRAPH_COUNT ((int)(sizeof(STORY_LINES) / sizeof(STORY_LINES[0])))

// The paragraphs are wrapped the first time the story is drawn
// (wrapping needs the canvas to measure text) and cached here.
// Each entry is a slice of one paragraph, so nothing is copied.
static WrapLine story_wrapped[STORY_WRAP_MAX];
static uint16_t story_wrapped_count = 0; // 0 until the first draw

// Highest scroll position: the last full page of wrapped lines
static int story_max_scroll(void) {
    int max_scroll = (int)story_wrapped_count - STORY_LINES_VISIBLE;
    return (max_scroll > 0) ? max_scroll : 0;
}

// ============================================================
// FORWARD DECLARATIONS
// ============================================================
static void draw_callback(Canvas* canvas, void* ctx);
static void input_callback(InputEvent* event, void* ctx);
static void blink_timer_callback(void* ctx);
static void init_player(Player* p);

// Splash screen
static void draw_splash(Canvas* canvas, App* app);
static void input_splash(App* app, InputKey key);

// [M2] Per-scene draw and input helpers
static void draw_title(Canvas* canvas, App* app);
static void draw_story(Canvas* canvas, App* app);
static void input_title(App* app, InputKey key);
static void input_story(App* app, InputKey key);

// [M4] Dialogue
static void draw_dialogue(Canvas* canvas, App* app);
static void input_dialogue(App* app, InputKey key);

// [M6] Exploration (telemetry grid)
static void draw_explore(Canvas* canvas, App* app);
static void input_explore(App* app, InputKey key);
static void load_area(App* app, uint8_t area_id, uint8_t px, uint8_t py);
static void enter_explore(App* app);

// [M7] Hardware scan
static void enter_scan(App* app, const DialogueChoice* choice);
static void draw_scan(Canvas* canvas, App* app);
static void input_scan(App* app, InputKey key);
static void draw_scan_result(Canvas* canvas, App* app);
static void input_scan_result(App* app, InputKey key);

// NFC URL beacon (signal chip)
static void draw_beacon(Canvas* canvas, App* app);
static void input_beacon(App* app, InputKey key);

// BadUSB clue injection (data card)
static void draw_badusb(Canvas* canvas, App* app);
static void input_badusb(App* app, InputKey key);

// Inventory
static void draw_inventory(Canvas* canvas, App* app);
static void input_inventory(App* app, InputKey key);

// [M5] Combat + result
static void draw_combat(Canvas* canvas, App* app);
static void input_combat(App* app, InputKey key);
static void draw_result(Canvas* canvas, App* app);
static void input_result(App* app, InputKey key);
static void draw_hp_bar(Canvas* canvas, int x, int y, int w, int h, int current, int maximum);

// ============================================================
// DRAW CALLBACK — dispatches to the active scene
// ============================================================
// [M2] C LESSON 12 in action: instead of one big draw function,
// we pick the right helper based on current_scene.
// Adding a new scene = adding one 'case' and one function.
// ============================================================
static void draw_callback(Canvas* canvas, void* ctx) {
    App* app = (App*)ctx;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    switch(app->current_scene) {
    case SceneSplash:   draw_splash(canvas, app);     break;
    case SceneTitle:    draw_title(canvas, app);      break;
    case SceneStory:    draw_story(canvas, app);      break;
    case SceneDialogue: draw_dialogue(canvas, app);   break;
    case SceneExplore:  draw_explore(canvas, app);    break;
    case SceneCombat:   draw_combat(canvas, app);     break;  // [M5]
    case SceneResult:   draw_result(canvas, app);     break;  // [M5]
    case SceneScan:       draw_scan(canvas, app);        break;  // [M7]
    case SceneScanResult: draw_scan_result(canvas, app); break;  // [M7]
    case SceneBeacon:     draw_beacon(canvas, app);      break;
    case SceneBadUsb:     draw_badusb(canvas, app);      break;
    case SceneInventory:  draw_inventory(canvas, app);   break;
    default:            draw_title(canvas, app);      break;
    }
}

// ============================================================
// SPLASH SCREEN — 5x7 block font
// ============================================================
// C LESSON: a font is just data. Each glyph is 7 rows of 5 bits;
// bit 4 (0x10) is the leftmost column, bit 0 the rightmost.
// To draw at any size we paint one filled box per set bit,
// 'scale' pixels square. Only the letters we actually need are
// defined — unknown characters render as blank space.
// ============================================================
typedef struct {
    char    ch;
    uint8_t rows[7];  // 5 bits per row, 0x10 = left column
} Glyph;

static const Glyph SPLASH_FONT[] = {
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'_', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}},
};

static const uint8_t* splash_glyph(char ch) {
    for(size_t i = 0; i < sizeof(SPLASH_FONT) / sizeof(SPLASH_FONT[0]); i++) {
        if(SPLASH_FONT[i].ch == ch) return SPLASH_FONT[i].rows;
    }
    return NULL;  // unknown char -> blank space
}

// Each char cell is 5 columns + 1 gap = 6 * scale wide; the last
// char has no trailing gap, hence the -1.
static int block_text_width(const char* text, int scale) {
    int n = (int)strlen(text);
    return (n > 0) ? (n * 6 - 1) * scale : 0;
}

static void draw_block_text(Canvas* canvas, int x, int y, const char* text, int scale) {
    for(const char* c = text; *c != '\0'; c++) {
        const uint8_t* rows = splash_glyph(*c);
        if(rows != NULL) {
            for(int r = 0; r < 7; r++) {
                for(int col = 0; col < 5; col++) {
                    if(rows[r] & (0x10 >> col)) {
                        canvas_draw_box(canvas, x + col * scale, y + r * scale, scale, scale);
                    }
                }
            }
        }
        x += 6 * scale;
    }
}

// ============================================================
// TV STATIC — random noise fill
// ============================================================
// C LESSON: an LCG (linear congruential generator) makes cheap
// pseudo-random numbers with one multiply and one add. Seeding
// from furi_get_tick() gives a different pattern every frame,
// which is exactly what static should look like. Each "grain"
// is a 2x2 box — chunkier than single pixels, reads better on
// the small screen, and needs 4x fewer draw calls.
// ============================================================
static void draw_static_noise(Canvas* canvas) {
    uint32_t r = furi_get_tick() * 2654435761u;  // fresh seed each frame
    for(int y = 0; y < 64; y += 2) {
        for(int x = 0; x < 128; x += 2) {
            r = r * 1103515245u + 12345u;
            if(r & 0x40000000u) {  // ~50% of grains are black
                canvas_draw_box(canvas, x, y, 2, 2);
            }
        }
    }
}

// ============================================================
// DRAW: SPLASH SCENE
// ============================================================
// Timeline (100ms ticks, ~5 seconds total):
//   0.0-2.0s  dark BUREAU on white
//   2.0-2.5s  TV static burst
//   2.5-4.5s  inverted card: BUREAU + GHOST_PROTOCOL on black
//   4.5-5.0s  TV static burst
//   then      title screen
// Any key press skips straight to the title.
// ============================================================
static void draw_splash(Canvas* canvas, App* app) {
    uint8_t t = app->splash_ticks;

    if(t < SPLASH_PHASE_TICKS) {
        // Card 1: black text, white screen (canvas is white after clear)
        int w = block_text_width("BUREAU", 3);
        draw_block_text(canvas, (128 - w) / 2, 21, "BUREAU", 3);
    } else if(t < SPLASH_PHASE_TICKS + SPLASH_STATIC_TICKS) {
        // Static burst between the cards
        draw_static_noise(canvas);
    } else if(t < SPLASH_PHASE_TICKS * 2 + SPLASH_STATIC_TICKS) {
        // Card 2: fill the screen black, then draw in white
        canvas_draw_box(canvas, 0, 0, 128, 64);
        canvas_set_color(canvas, ColorWhite);

        int w = block_text_width("BUREAU", 2);
        draw_block_text(canvas, (128 - w) / 2, 8, "BUREAU", 2);

        canvas_draw_line(canvas, 0, 31, 127, 31);

        w = block_text_width("GHOST_PROTOCOL", 1);
        draw_block_text(canvas, (128 - w) / 2, 42, "GHOST_PROTOCOL", 1);

        canvas_set_color(canvas, ColorBlack);
    } else {
        // Static burst out to the title screen
        draw_static_noise(canvas);
    }
}

// ============================================================
// INPUT: SPLASH SCENE — any key skips straight to the title
// ============================================================
static void input_splash(App* app, InputKey key) {
    UNUSED(key);
    app->current_scene = SceneTitle;
    view_port_update(app->view_port);
}

// ============================================================
// DRAW: TITLE SCENE (unchanged from Milestone 1)
// ============================================================
static void draw_title(Canvas* canvas, App* app) {
    canvas_draw_frame(canvas, 0, 0, 128, 64);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 14, AlignCenter, AlignCenter, "A Bureau Adventure Game");
    canvas_draw_str_aligned(canvas, 64, 24, AlignCenter, AlignCenter, "for the Flipper Zero");

    canvas_set_font(canvas, FontPrimary);
    if(app->cursor_visible) {
        canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignCenter, "> JACK IN_");
    } else {
        canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignCenter, "> JACK IN ");
    }

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 57, AlignCenter, AlignCenter, "[OK] Connect   [Back] Exit");
}

// ============================================================
// DRAW: STORY SCENE
// ============================================================
// [M2] C LESSON 14: Scroll math
//
// The paragraphs wrap into story_wrapped_count display lines, but
// only STORY_LINES_VISIBLE = 4 slots fit on screen.
//
// story_scroll is the index of the TOP visible wrapped line.
// We draw wrapped[scroll], wrapped[scroll+1], ..., wrapped[scroll+3].
//
// Clamping scroll:
//   Minimum: 0 (can't scroll above line 0)
//   Maximum: story_wrapped_count - STORY_LINES_VISIBLE
//            (last window that still shows a full page)
//
// Y positions for FontSecondary (7px caps + 3px leading = 10px/line):
//   Header baseline at y=8 (FontPrimary)
//   Divider at y=11
//   Lines at y=21, 31, 41, 51
//   "[OK] BEGIN RUN" bar at y=55-63 (clear of the last line's descenders)
// ============================================================
static void draw_story(Canvas* canvas, App* app) {
    // ---- HEADER ----
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, "> TRANSMISSION");
    canvas_draw_line(canvas, 0, 11, 127, 11);

    // ---- SCROLLABLE TEXT ----
    canvas_set_font(canvas, FontSecondary);

    // Wrap the paragraphs once, now that we have a canvas to measure
    // with (the font must already be FontSecondary).
    if(story_wrapped_count == 0) {
        story_wrapped_count = text_wrap_paragraphs(
            canvas,
            STORY_LINES,
            (uint16_t)STORY_PARAGRAPH_COUNT,
            STORY_TEXT_WIDTH,
            story_wrapped,
            STORY_WRAP_MAX);
    }

    // Draw STORY_LINES_VISIBLE wrapped lines starting from story_scroll.
    // i is the loop counter (0 to 3).
    // line_idx is the index into story_wrapped[].
    for(int i = 0; i < STORY_LINES_VISIBLE; i++) {
        int line_idx = app->story_scroll + i;

        // Guard: don't read past the end of the wrapped lines
        if(line_idx >= story_wrapped_count) break;

        // Y position: first line at y=21, then +10 for each subsequent line
        int y = STORY_FIRST_BASELINE + (i * STORY_LINE_PITCH);

        text_wrap_draw_line(canvas, STORY_TEXT_X, y, &story_wrapped[line_idx]);
    }

    // ---- SCROLL INDICATOR ----
    // Calculate if there are more lines below the visible window.
    int max_scroll = story_max_scroll();
    bool at_end    = (app->story_scroll >= max_scroll);

    canvas_draw_line(canvas, 0, 62, 127, 62); // bottom border

    if(at_end) {
        // Reached the end — prompt to begin the game
        // Draw inverted box (filled rect) behind text for emphasis
        canvas_draw_box(canvas, 0, 55, 128, 9);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_str_aligned(canvas, 64, 60, AlignCenter, AlignCenter, "[OK] BEGIN RUN");
        canvas_set_color(canvas, ColorBlack);
    } else {
        // More lines below — show a down-arrow hint
        canvas_draw_str_aligned(canvas, 122, 60, AlignCenter, AlignCenter, "v");
    }
}

// ============================================================
// INPUT CALLBACK (unchanged — just queues events)
// ============================================================
static void input_callback(InputEvent* event, void* ctx) {
    App* app = (App*)ctx;
    AppEvent app_event;
    app_event.type  = EventTypeInput;
    app_event.input = *event;
    furi_message_queue_put(app->event_queue, &app_event, 0);
}

// ============================================================
// TIMER CALLBACK (unchanged)
// ============================================================
static void blink_timer_callback(void* ctx) {
    App* app = (App*)ctx;
    AppEvent event;
    event.type = EventTypeTick;
    furi_message_queue_put(app->event_queue, &event, 0);
}

// ============================================================
// INPUT: TITLE SCENE
// ============================================================
static void input_title(App* app, InputKey key) {
    switch(key) {
    case InputKeyOk:
        // [M2] Transition to story scene and reset scroll to top
        app->current_scene = SceneStory;
        app->story_scroll  = 0;
        view_port_update(app->view_port);
        break;
    case InputKeyBack:
        app->running = false;
        break;
    default:
        break;
    }
}

// ============================================================
// INPUT: STORY SCENE
// ============================================================
// [M2] C LESSON 14: Clamped scroll
//
// Down arrow increases scroll (moves text up, revealing lines below).
// Up arrow decreases scroll (moves text down, showing earlier lines).
//
// We clamp with an if-check to prevent scrolling out of bounds.
// An alternative is using min()/max() macros, but the if-check
// is clearer for learning.
// ============================================================
static void input_story(App* app, InputKey key) {
    int max_scroll = story_max_scroll();

    switch(key) {
    case InputKeyDown:
        // Scroll down: show later lines (increase index)
        if(app->story_scroll < max_scroll) {
            app->story_scroll++;
        }
        view_port_update(app->view_port);
        break;

    case InputKeyUp:
        // Scroll up: show earlier lines (decrease index)
        // [M2] uint8_t can't go below 0 — it wraps to 255!
        // Always check > 0 before subtracting from an unsigned type.
        if(app->story_scroll > 0) {
            app->story_scroll--;
        }
        view_port_update(app->view_port);
        break;

    case InputKeyOk:
        // OK at the end of the story starts the first dialogue.
        // (story_wrapped_count > 0 makes sure the text has been wrapped
        // and drawn at least once before OK can skip it.)
        if(story_wrapped_count > 0 && app->story_scroll >= max_scroll) {
            // [M4] Launch ZER0-K briefing
            app->current_scene     = SceneDialogue;
            app->dialogue_node_id  = DIALOGUE_NODE_INTRO;
            app->dialogue_cursor   = 0;
            view_port_update(app->view_port);
        }
        break;

    case InputKeyBack:
        // Back goes to title from story
        app->current_scene = SceneTitle;
        app->story_scroll  = 0;
        view_port_update(app->view_port);
        break;

    default:
        break;
    }
}

// ============================================================
// DIALOGUE LAYOUT HELPERS
// ============================================================
// The dialogue screen is one column: the speaker's text on top,
// the choices anchored to the bottom. The fewer choices a node
// has, the more lines of text fit above them:
//
//   3 choices: text y=21,31        divider y=36  choices y=37-63
//   2 choices: text y=21,31,41     divider y=45  choices y=46-63
//   1 choice:  text y=21,31,41,51  divider y=54  choice  y=55-63
//
// Text uses the same 10px leading as the transmission screen and
// is word-wrapped by ui/text_wrap.c. When it needs more lines than
// fit, Down scrolls it (see input_dialogue) and small arrows appear
// in a 6px gutter on the right.
// ============================================================

// How many choices this node shows right now (flag-gated ones are hidden)
static int dialogue_visible_choices(const DialogueNode* node, uint32_t story_flags) {
    int count = 0;
    for(int i = 0; i < node->choice_count; i++) {
        if(dialogue_choice_available(&node->choices[i], story_flags)) count++;
    }
    return (count > DLG_MAX_SHOWN_CHOICES) ? DLG_MAX_SHOWN_CHOICES : count;
}

// y of the rule between the text and the choices
static int dialogue_divider_y(int choices_shown) {
    return DLG_SCREEN_H - (DLG_CHOICE_ROW_H * choices_shown) - 1;
}

// How many 10px text lines fit above the divider, descenders included
static int dialogue_text_lines_fit(int divider_y) {
    int lines = 0;
    for(int y = DLG_FIRST_BASELINE; y + DLG_DESCENDER < divider_y; y += DLG_LINE_PITCH) {
        lines++;
    }
    return lines;
}

// A tiny 5px-wide triangle in the scroll gutter (x = 123..127).
// Up: tip at tip_y, widening downward. Down: tip at tip_y, widening upward.
static void draw_scroll_arrow(Canvas* canvas, int tip_y, bool up) {
    for(int row = 0; row < 3; row++) {
        int y = up ? (tip_y + row) : (tip_y - row);
        canvas_draw_line(canvas, DLG_ARROW_X - row, y, DLG_ARROW_X + row, y);
    }
}

// ============================================================
// [M4] DRAW: DIALOGUE SCENE
// ============================================================
// Layout (128x64):
//   Y=8:  [SPEAKER NAME]  FontPrimary
//   Y=11: ─────────── rule
//   Y=21+ wrapped text, 10px per line (2-4 lines, see above)
//   ───── divider (moves with the number of choices)
//   9px choice rows at the bottom (selected = inverted box)
// ============================================================
static void draw_dialogue(Canvas* canvas, App* app) {
    // Look up the current node — ALWAYS check for NULL
    const DialogueNode* node = dialogue_get_node(app->dialogue_node_id);
    if(node == NULL) {
        // Safety fallback: node not found, go back to explore
        enter_explore(app);
        return;
    }

    // A new node starts with its text scrolled to the top
    if(app->dialogue_wrap_node != app->dialogue_node_id) {
        app->dialogue_wrap_node = app->dialogue_node_id;
        app->dialogue_scroll    = 0;
    }

    // ---- SPEAKER NAME ----
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, node->speaker_name);
    canvas_draw_line(canvas, 0, 11, 127, 11);

    // ---- LAYOUT ----
    int choices_shown = dialogue_visible_choices(node, app->player.story_flags);
    int divider_y     = dialogue_divider_y(choices_shown);
    int text_fit      = dialogue_text_lines_fit(divider_y);

    // ---- WRAP THE TEXT ----
    // Wrap at full width first. If it needs scrolling, wrap again a
    // little narrower so the scroll arrows get a gutter of their own.
    canvas_set_font(canvas, FontSecondary);
    const char* paragraphs[1] = {node->text};
    WrapLine lines[DLG_WRAP_MAX];
    int total = text_wrap_paragraphs(canvas, paragraphs, 1, DLG_TEXT_WIDTH, lines, DLG_WRAP_MAX);
    if(total > text_fit) {
        total = text_wrap_paragraphs(
            canvas, paragraphs, 1, DLG_TEXT_WIDTH_SCROLL, lines, DLG_WRAP_MAX);
    }

    int max_scroll = total - text_fit;
    if(max_scroll < 0) max_scroll = 0;
    if(app->dialogue_scroll > max_scroll) app->dialogue_scroll = (uint8_t)max_scroll;

    // Hand the line counts to input_dialogue (it has no canvas to measure with)
    app->dialogue_line_total   = (uint8_t)total;
    app->dialogue_line_visible = (uint8_t)text_fit;

    // ---- TEXT ----
    for(int i = 0; i < text_fit; i++) {
        int line_idx = app->dialogue_scroll + i;
        if(line_idx >= total) break;
        text_wrap_draw_line(
            canvas, DLG_TEXT_X, DLG_FIRST_BASELINE + (i * DLG_LINE_PITCH), &lines[line_idx]);
    }

    // ---- SCROLL ARROWS ----
    if(app->dialogue_scroll > 0) {
        // Tip level with the top of the first line's capitals
        draw_scroll_arrow(canvas, DLG_FIRST_BASELINE - 6, true);
    }
    if(app->dialogue_scroll < max_scroll) {
        // Tip on the baseline of the last visible line
        draw_scroll_arrow(canvas, DLG_FIRST_BASELINE + ((text_fit - 1) * DLG_LINE_PITCH), false);
    }

    // ---- CHOICES ----
    if(choices_shown == 0) return;
    canvas_draw_line(canvas, 0, divider_y, 127, divider_y);

    // The selection box only appears once all of the text has been shown
    bool text_done = (app->dialogue_scroll >= max_scroll);

    // Track which visible index the cursor maps to,
    // skipping unavailable choices (flag-gated ones).
    int visible_idx = 0;
    for(int i = 0; i < node->choice_count; i++) {
        if(!dialogue_choice_available(&node->choices[i], app->player.story_flags)) {
            continue;  // skip choices whose required flag isn't set
        }
        if(visible_idx >= choices_shown) break;

        int row_top = divider_y + 1 + (visible_idx * DLG_CHOICE_ROW_H);
        int y       = row_top + 7;  // baseline: 7px caps inside the 9px row

        if(text_done && visible_idx == app->dialogue_cursor) {
            // SELECTED: draw filled black box, then white text on top
            canvas_draw_box(canvas, 0, row_top, 128, DLG_CHOICE_ROW_H);
            canvas_set_color(canvas, ColorWhite);
            canvas_draw_str(canvas, 2, y, node->choices[i].choice_text);
            canvas_set_color(canvas, ColorBlack);
        } else {
            canvas_draw_str(canvas, 2, y, node->choices[i].choice_text);
        }

        visible_idx++;
    }
}

// ============================================================
// [M4] INPUT: DIALOGUE SCENE
// ============================================================
static void input_dialogue(App* app, InputKey key) {
    const DialogueNode* node = dialogue_get_node(app->dialogue_node_id);
    if(node == NULL) {
        enter_explore(app);
        return;
    }

    // Count how many choices are actually available
    int available = 0;
    for(int i = 0; i < node->choice_count; i++) {
        if(dialogue_choice_available(&node->choices[i], app->player.story_flags)) {
            available++;
        }
    }

    // Text scrolling. draw_dialogue records how many wrapped lines the
    // text has. Until it has drawn this node, Up/Down/OK are ignored so
    // a quick press can't skip text nobody has seen yet.
    bool laid_out   = (app->dialogue_wrap_node == app->dialogue_node_id);
    int  max_scroll = (int)app->dialogue_line_total - (int)app->dialogue_line_visible;
    if(max_scroll < 0) max_scroll = 0;
    bool text_done = laid_out && (app->dialogue_scroll >= max_scroll);

    switch(key) {
    case InputKeyUp:
        // One column: walk back up the choices, then up through the text
        if(!laid_out) break;
        if(text_done && app->dialogue_cursor > 0) {
            app->dialogue_cursor--;
        } else if(app->dialogue_scroll > 0) {
            app->dialogue_scroll--;
        }
        view_port_update(app->view_port);
        break;

    case InputKeyDown:
        // Scroll the text first; once it's all shown, move through the choices
        if(!laid_out) break;
        if(!text_done) {
            app->dialogue_scroll++;
        } else if(app->dialogue_cursor < available - 1) {
            app->dialogue_cursor++;
        }
        view_port_update(app->view_port);
        break;

    case InputKeyOk: {
        if(!laid_out) break;
        if(!text_done) {
            // More text below: OK pages down instead of picking a choice blind
            int next_scroll = app->dialogue_scroll + app->dialogue_line_visible;
            app->dialogue_scroll = (uint8_t)((next_scroll > max_scroll) ? max_scroll : next_scroll);
            view_port_update(app->view_port);
            break;
        }
        // Find the nth available choice matching the cursor position
        int visible_idx = 0;
        for(int i = 0; i < node->choice_count; i++) {
            if(!dialogue_choice_available(&node->choices[i], app->player.story_flags)) {
                continue;
            }
            if(visible_idx == app->dialogue_cursor) {
                // This is the chosen option — apply its effects
                dialogue_apply_choice(&node->choices[i], &app->player);

                // [M7] Some choices hand off to a hardware scan.
                // The conversation resumes at next_node_id only if
                // the scan succeeds (see input_scan_result).
                if(node->choices[i].leads_to_scan) {
                    enter_scan(app, &node->choices[i]);
                    view_port_update(app->view_port);
                    break;
                }

                uint8_t next = node->choices[i].next_node_id;
                if(next == 0) {
                    // 0 = end of conversation → back to exploring where we stood
                    enter_explore(app);
                } else {
                    // Advance to the next node, reset cursor
                    app->dialogue_node_id = next;
                    app->dialogue_cursor  = 0;
                }
                view_port_update(app->view_port);
                break;
            }
            visible_idx++;
        }
        break;
    }

    case InputKeyBack:
        // Back exits dialogue and returns to explore
        enter_explore(app);
        view_port_update(app->view_port);
        break;

    default:
        break;
    }
}

// ============================================================
// [M7] HARDWARE SCAN SCENE
// ============================================================
// The player physically points a real IR remote at the Flipper.
// The scanner runs on its own thread (see scanner_ir.c) and
// flips scan_result.status when any signal lands; the main
// loop's 100ms tick polls that status and moves to the result
// scene. Back skips; 30 seconds with no signal times out.
// ============================================================
static void enter_scan(App* app, const DialogueChoice* choice) {
    app->scan_result.type   = choice->scan_type;
    app->scan_result.status = ScanStatusPending;
    app->scan_return_node   = choice->next_node_id;

    switch(choice->scan_type) {
    case ScanTypeIR:
        app->scan_result.grants_flag = FLAG_JOB_INTEL;
        app->scan_result.flavor_text = "Dossier decoded.\n"
                                       "Target: AUGNET core,\n"
                                       "floor 9. Vault code\n"
                                       "7734. Trust no one.";
        scanner_ir_start(&app->scan_result, app->event_queue);
        break;
    default:
        // NFC / Sub-GHz backends come in later milestones.
        // Instant success keeps the dialogue flowing meanwhile.
        app->scan_result.grants_flag = 0;
        app->scan_result.flavor_text = "Signal acquired.";
        app->scan_result.status      = ScanStatusSuccess;
        break;
    }

    app->scan_start_tick = furi_get_tick();
    app->current_scene   = SceneScan;
}

static void draw_scan(Canvas* canvas, App* app) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, "> IR INTERCEPT");
    canvas_draw_line(canvas, 0, 11, 127, 11);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 22, "Point the remote at");
    canvas_draw_str(canvas, 2, 30, "the Flipper and");
    canvas_draw_str(canvas, 2, 38, "press any button.");

    // Pulsing dots — the screen redraws every 100ms tick, so we
    // animate off the system clock. %.*s prints the first N
    // characters of "...", giving 0 to 3 dots.
    char anim[13];
    int dots = (int)((furi_get_tick() / 400) % 4);
    snprintf(anim, sizeof(anim), "SCANNING%.*s", dots, "...");
    canvas_draw_str(canvas, 2, 52, anim);

    // Countdown to timeout, right-aligned
    uint32_t elapsed = furi_get_tick() - app->scan_start_tick;
    uint32_t remain  = (elapsed < SCAN_TIMEOUT_MS) ? (SCAN_TIMEOUT_MS - elapsed + 999) / 1000 : 0;
    char countdown[16];
    snprintf(countdown, sizeof(countdown), "%lus", (unsigned long)remain);
    canvas_draw_str_aligned(canvas, 125, 52, AlignRight, AlignBottom, countdown);

    canvas_draw_line(canvas, 0, 55, 127, 55);
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, "[Back] Skip scan");
}

static void input_scan(App* app, InputKey key) {
    if(key == InputKeyBack) {
        scanner_ir_stop();
        app->scan_result.status = ScanStatusSkipped;
        app->current_scene      = SceneScanResult;
        view_port_update(app->view_port);
    }
}

// ============================================================
// [M7] SCAN RESULT SCENE — what did the scan decode?
// ============================================================
static void draw_scan_result(Canvas* canvas, App* app) {
    bool success = (app->scan_result.status == ScanStatusSuccess);

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, success ? "> SIGNAL DECODED" : "> NO SIGNAL");
    canvas_draw_line(canvas, 0, 11, 127, 11);

    canvas_set_font(canvas, FontSecondary);
    const char* text = success ? app->scan_result.flavor_text :
                                 "Nothing decoded.\n"
                                 "The dossier stays\n"
                                 "locked. Ask ZER0-K\n"
                                 "again to retry.";

    // Split the text at each \n and draw one line per piece.
    // This screen has no choice area so lines can run down to y=52.
    // (Candidate for ui/text_wrap + 10px leading later.)
    char buf[96];
    strncpy(buf, text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char* line = buf;
    int   y    = 22;
    char* newline;
    while((newline = strchr(line, '\n')) != NULL && y <= 52) {
        *newline = '\0';
        canvas_draw_str(canvas, 2, y, line);
        y   += 8;
        line = newline + 1;
    }
    if(*line != '\0' && y <= 52) {
        canvas_draw_str(canvas, 2, y, line);
    }

    // Inverted footer bar
    canvas_draw_box(canvas, 0, 55, 128, 9);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_str_aligned(canvas, 64, 60, AlignCenter, AlignCenter, "[OK] Continue");
    canvas_set_color(canvas, ColorBlack);
}

static void input_scan_result(App* app, InputKey key) {
    if(key != InputKeyOk && key != InputKeyBack) return;

    if(app->scan_result.status == ScanStatusSuccess && app->scan_return_node != 0) {
        // Success: the conversation resumes at the choice's next node
        app->dialogue_node_id = app->scan_return_node;
    }
    // Skip/timeout: dialogue_node_id is untouched, so we land back
    // on the node that offered the scan — the player can retry.
    app->dialogue_cursor = 0;
    app->current_scene   = SceneDialogue;
    view_port_update(app->view_port);
}

// ============================================================
// NFC URL BEACON SCENE — the "signal chip" in action
// ============================================================
// The Flipper stops being a reader and becomes a TAG: it
// emulates a blank NFC sticker carrying one website URL (see
// beacon/nfc_beacon.c). The player holds their phone to the
// Flipper and the phone offers to open the site. Back stops it.
// ============================================================
static void draw_beacon(Canvas* canvas, App* app) {
    UNUSED(app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, "> SIGNAL CHIP LIVE");
    canvas_draw_line(canvas, 0, 11, 127, 11);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 23, "Hold your phone to");
    canvas_draw_str(canvas, 2, 31, "the Flipper's back.");

    // Blinking "((( o )))" broadcast indicator, animated off the clock
    if((furi_get_tick() / 400) % 2 == 0) {
        canvas_draw_str_aligned(canvas, 64, 43, AlignCenter, AlignBottom, "((( o )))");
    }

    canvas_draw_line(canvas, 0, 46, 127, 46);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 55, AlignCenter, AlignBottom, nfc_beacon_url());
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, "[Back] Stow chip");
}

static void input_beacon(App* app, InputKey key) {
    if(key == InputKeyBack) {
        nfc_beacon_stop();
        enter_explore(app);
        view_port_update(app->view_port);
    }
}

// ============================================================
// BADUSB SCENE — the data card types its clue into a computer
// ============================================================
// The Flipper becomes a USB keyboard and types the decrypted
// intel onto the player's real screen. Two states: waiting to
// inject, and injected. [OK] runs the injection (a brief block
// while it types); [Back] returns to exploring.
// ============================================================
static void draw_badusb(Canvas* canvas, App* app) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, "> DATA CARD JACKED");
    canvas_draw_line(canvas, 0, 11, 127, 11);

    canvas_set_font(canvas, FontSecondary);
    if(!app->badusb_done) {
        canvas_draw_str(canvas, 2, 23, "1. USB into computer");
        canvas_draw_str(canvas, 2, 33, "2. Open a text editor");
        canvas_draw_str(canvas, 2, 43, "3. Press [OK] to");
        canvas_draw_str(canvas, 2, 51, "   decrypt & type");
    } else {
        canvas_draw_str(canvas, 2, 25, "Clue typed to your");
        canvas_draw_str(canvas, 2, 35, "computer screen.");
        canvas_draw_str(canvas, 2, 47, "Check the text editor.");
    }

    canvas_draw_line(canvas, 0, 55, 127, 55);
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom,
                            app->badusb_done ? "[Back] Done" : "[OK] Inject  [Back] Stop");
}

static void input_badusb(App* app, InputKey key) {
    if(key == InputKeyOk && !app->badusb_done) {
        // Hijack USB, type the clue, hand USB back. Blocks briefly.
        badusb_inject_begin();
        badusb_inject_type(badusb_inject_clue());
        badusb_inject_end();
        app->badusb_done = true;
        view_port_update(app->view_port);
    } else if(key == InputKeyBack) {
        badusb_inject_end();  // safety: restore USB if OK was never pressed
        enter_explore(app);
        view_port_update(app->view_port);
    }
}

// ============================================================
// INVENTORY SCENE — what the player is carrying
// ============================================================
// Items are not a separate list in RAM: each item simply IS a
// story flag. The catalog below maps a flag to a display name
// and (optionally) an action. The scene shows every catalog
// entry whose flag is set — so picking up the chip or taking a
// data card automatically makes it appear here. Opened with
// [OK] while exploring.
// ============================================================
typedef struct {
    uint32_t    flag;      // player has this item when this flag is set
    const char* name;      // shown in the list
    bool        usable;    // does [OK] do something with it?
    const char* hint;      // status line shown when it can't be used here
} InvItem;

static const InvItem INVENTORY[] = {
    { FLAG_HAS_CHIP,     "Signal Chip",  true,  "" },
    { FLAG_HAS_DATACARD, "Data Card",    false, "Jack in at a terminal" },
    { FLAG_JOB_INTEL,    "Dossier",      false, "AUGNET core, floor 9" },
    { FLAG_STREET_TIP,   "Patrol Intel", false, "North fence drops 3AM" },
};
#define INVENTORY_COUNT ((int)(sizeof(INVENTORY) / sizeof(INVENTORY[0])))

// Fill 'held' with catalog indices the player currently owns.
// Returns how many were found.
static int inventory_held(App* app, int* held) {
    int n = 0;
    for(int i = 0; i < INVENTORY_COUNT; i++) {
        if(app->player.story_flags & INVENTORY[i].flag) held[n++] = i;
    }
    return n;
}

static void draw_inventory(Canvas* canvas, App* app) {
    // ---- HEADER: title + credits ----
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 8, "> INVENTORY");
    char cr[16];
    snprintf(cr, sizeof(cr), "CR:%u", app->player.credits);
    canvas_draw_str_aligned(canvas, 125, 8, AlignRight, AlignBottom, cr);
    canvas_draw_line(canvas, 0, 11, 127, 11);

    canvas_set_font(canvas, FontSecondary);

    int held[INVENTORY_COUNT];
    int n = inventory_held(app, held);

    if(n == 0) {
        canvas_draw_str(canvas, 2, 30, "Bag is empty.");
        canvas_draw_str(canvas, 2, 40, "Find gear in the world.");
    } else {
        // One row per held item (up to 4 fit above the footer).
        int y_positions[] = {21, 30, 39, 48};
        for(int j = 0; j < n && j < 4; j++) {
            int y = y_positions[j];
            const InvItem* it = &INVENTORY[held[j]];
            if(j == app->inv_cursor) {
                canvas_draw_box(canvas, 0, y - 7, 128, 9);
                canvas_set_color(canvas, ColorWhite);
                canvas_draw_str(canvas, 4, y, it->name);
                if(it->usable) canvas_draw_str_aligned(canvas, 124, y, AlignRight, AlignBottom, "USE");
                canvas_set_color(canvas, ColorBlack);
            } else {
                canvas_draw_str(canvas, 4, y, it->name);
            }
        }
    }

    // ---- FOOTER: transient message, or the controls hint ----
    canvas_draw_line(canvas, 0, 54, 127, 54);
    if(app->inv_msg[0] != '\0') {
        canvas_draw_str(canvas, 2, 62, app->inv_msg);
    } else {
        canvas_draw_str_aligned(canvas, 64, 62, AlignCenter, AlignBottom,
                                n > 0 ? "[OK] Use   [Back] Close" : "[Back] Close");
    }
}

static void input_inventory(App* app, InputKey key) {
    int held[INVENTORY_COUNT];
    int n = inventory_held(app, held);

    switch(key) {
    case InputKeyUp:
        if(app->inv_cursor > 0) app->inv_cursor--;
        app->inv_msg[0] = '\0';
        break;
    case InputKeyDown:
        if(app->inv_cursor + 1 < n && app->inv_cursor + 1 < 4) app->inv_cursor++;
        app->inv_msg[0] = '\0';
        break;
    case InputKeyOk:
        if(n > 0) {
            const InvItem* it = &INVENTORY[held[app->inv_cursor]];
            if(it->usable && it->flag == FLAG_HAS_CHIP) {
                nfc_beacon_start();
                app->current_scene = SceneBeacon;
            } else {
                // Not usable from the bag — show its status line instead.
                snprintf(app->inv_msg, sizeof(app->inv_msg), "%s", it->hint);
            }
        }
        break;
    case InputKeyBack:
        enter_explore(app);
        break;
    default:
        break;
    }
    view_port_update(app->view_port);
}

// ============================================================
// [M5] HP/ENERGY BAR HELPER
// ============================================================
// C LESSON 13: HP bar math
// filled_w = (current * total_width) / maximum
// Integer division truncates — no floats needed.
// We draw the filled portion as a solid box, then the
// empty portion as nothing (already cleared).
// A frame around the whole thing shows the total width.
// ============================================================
static void draw_hp_bar(Canvas* canvas, int x, int y, int w, int h,
                        int current, int maximum) {
    if(maximum <= 0) return;
    int filled = (current * w) / maximum;
    if(filled > w) filled = w;
    // Filled portion
    if(filled > 0) {
        canvas_draw_box(canvas, x, y, filled, h);
    }
    // Outline for total bar
    canvas_draw_frame(canvas, x, y, w, h);
}

// ============================================================
// [M5] DRAW: COMBAT SCENE
// ============================================================
// Layout (128 x 64):
//
//   ┌──────────────────────────────────────────┐ y=0
//   │ ┌────────┐  Enemy Name                   │
//   │ │        │  ████████████░░  (HP bar)      │
//   │ │  ???   │  DEF:2  STUN                   │
//   │ │        │  <combat log line>             │ y=31
//   ├──────────────────────────────────────────┤ y=32
//   │ HP ██████░░   EN ████░░                   │ y=33-40
//   ├──────────────────────────────────────────┤ y=41
//   │ > ICE Breaker  [2]                        │ y=48
//   │   EMP Burst    [3]                        │ y=55
//   │   Neural Spike [5]               FL       │ y=62
//   └──────────────────────────────────────────┘ y=63
//
// Portrait box occupies x=0-33, y=0-31.
// Right info column starts at x=36.
// ============================================================
static void draw_combat(Canvas* canvas, App* app) {
    CombatState* cs = &app->combat;
    Player*      p  = &app->player;

    canvas_set_font(canvas, FontSecondary);

    // ---- PORTRAIT BOX (left side, 34x32) ----
    // In M10 this draws a real XBM bitmap; for now a labelled frame.
    canvas_draw_frame(canvas, 0, 0, 34, 32);
    canvas_draw_str(canvas, 5, 19, "???");   // swapped for XBM in M10

    // ---- ENEMY NAME (right column, top) ----
    canvas_draw_str(canvas, 36, 8, cs->enemy.name);

    // ---- ENEMY HP BAR (right column, below name) ----
    // No "HP" label — the bar shape makes it obvious.
    draw_hp_bar(canvas, 36, 10, 91, 5, cs->enemy.hp, cs->enemy.hp_max);

    // ---- DEF + STUN STATUS (right column, mid) ----
    char def_buf[12];
    snprintf(def_buf, sizeof(def_buf), "DEF:%d", cs->enemy.defense);
    canvas_draw_str(canvas, 36, 22, def_buf);
    if(cs->enemy.is_stunned) {
        canvas_draw_str(canvas, 68, 22, "STUN");
    }

    // ---- COMBAT LOG (right column, bottom — clips gracefully if long) ----
    canvas_draw_str(canvas, 36, 30, cs->log_line);

    // ---- DIVIDER 1 ----
    canvas_draw_line(canvas, 0, 32, 127, 32);

    // ---- PLAYER HP + ENERGY ----
    // Labels sit just below their bars (baseline y=39, bar top y=34)
    canvas_draw_str(canvas, 2, 40, "HP");
    draw_hp_bar(canvas, 14, 34, 46, 5, p->hp, p->hp_max);
    canvas_draw_str(canvas, 66, 40, "EN");
    draw_hp_bar(canvas, 78, 34, 48, 5, p->energy, p->energy_max);

    // ---- DIVIDER 2 ----
    canvas_draw_line(canvas, 0, 41, 127, 41);

    // ---- ABILITY MENU (3 rows, 7px per row) ----
    bool player_turn = (cs->phase == CombatPhasePlayerTurn);
    int  ability_ys[] = {48, 55, 62};

    for(int i = 0; i < ABILITY_COUNT; i++) {
        const Ability* ab     = combat_get_ability((uint8_t)i);
        bool           can_use = (p->energy >= ab->energy_cost);

        // Format: "ICE Breaker [2]"
        char ab_buf[22];
        snprintf(ab_buf, sizeof(ab_buf), "%s [%d]", ab->name, ab->energy_cost);

        int row_y   = ability_ys[i];
        int row_top = row_y - 6;   // text is 6px tall; top of glyph row

        if(player_turn && i == (int)cs->selected_ability) {
            // Selected row — filled box, then white text on top
            canvas_draw_box(canvas, 0, row_top, 112, 7);
            canvas_set_color(canvas, ColorWhite);
            canvas_draw_str(canvas, 2, row_y, ab_buf);
            if(!can_use) canvas_draw_str(canvas, 94, row_y, "LOW");
            canvas_set_color(canvas, ColorBlack);
        } else {
            canvas_draw_str(canvas, 2, row_y, ab_buf);
            if(!can_use) canvas_draw_str(canvas, 94, row_y, "LOW");
        }
    }

    // FLEE hint — bottom-right corner, same baseline as ability 2
    if(player_turn) {
        canvas_draw_str(canvas, 116, 62, "FL");
    }
}

// ============================================================
// [M5] INPUT: COMBAT SCENE
// ============================================================
static void input_combat(App* app, InputKey key) {
    CombatState* cs = &app->combat;
    Player*      p  = &app->player;

    // Only accept input during the player's turn
    if(cs->phase == CombatPhaseVictory || cs->phase == CombatPhaseDefeat) {
        // Any button on a finished fight goes to result screen
        app->current_scene = SceneResult;
        view_port_update(app->view_port);
        return;
    }

    if(cs->phase == CombatPhaseEnemyTurn) {
        // Enemy turn: resolve it on any button press
        combat_enemy_attack(cs, p);
        combat_check_result(cs, p);
        if(cs->phase == CombatPhasePlayerTurn) {
            // Still alive — regen energy for next player turn
            combat_regen_energy(p);
        }
        view_port_update(app->view_port);
        return;
    }

    // --- Player turn ---
    switch(key) {
    case InputKeyUp:
        if(cs->selected_ability > 0) cs->selected_ability--;
        view_port_update(app->view_port);
        break;

    case InputKeyDown:
        if(cs->selected_ability < ABILITY_COUNT - 1) cs->selected_ability++;
        view_port_update(app->view_port);
        break;

    case InputKeyOk:
        // Execute selected ability
        combat_player_attack(cs, p, cs->selected_ability);
        combat_check_result(cs, p);
        view_port_update(app->view_port);
        break;

    case InputKeyBack:
        // Flee: 50% chance (rng_range is static to combat_engine.c,
        // so we use a simple tick-based check here instead)
        {
            uint32_t tick = furi_get_tick();
            if((tick % 2) == 0) {
                cs->player_fled = true;
                cs->phase = CombatPhaseDefeat;
                strncpy(cs->log_line, "Fled into the dark.", sizeof(cs->log_line) - 1);
            } else {
                strncpy(cs->log_line, "No escape!", sizeof(cs->log_line) - 1);
            }
        }
        view_port_update(app->view_port);
        break;

    default:
        break;
    }
}

// ============================================================
// [M5] DRAW: RESULT SCREEN (Victory / Defeat)
// ============================================================
static void draw_result(Canvas* canvas, App* app) {
    CombatState* cs = &app->combat;

    canvas_draw_frame(canvas, 0, 0, 128, 64);

    if(cs->phase == CombatPhaseVictory) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 14, AlignCenter, AlignCenter,
                                "FLATLINED.");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 26, AlignCenter, AlignCenter,
                                cs->enemy.name);
        // Show turn count
        char turns[24];
        snprintf(turns, sizeof(turns), "%d turns", cs->turn_count);
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignCenter, turns);

        canvas_draw_line(canvas, 2, 42, 125, 42);

        // Reward: restore 3 HP and 2 energy
        canvas_draw_str_aligned(canvas, 64, 51, AlignCenter, AlignCenter,
                                "+3 HP  +2 EN restored");
        canvas_draw_str_aligned(canvas, 64, 60, AlignCenter, AlignCenter,
                                "[OK] Continue");
    } else {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 14, AlignCenter, AlignCenter,
                                cs->player_fled ? "RETREATED." : "FLATLINED.");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 28, AlignCenter, AlignCenter,
                                cs->player_fled ?
                                "You vanished into" :
                                "Signal lost.");
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignCenter,
                                cs->player_fled ?
                                "Nilonz's dark grid." :
                                "V0IDER is gone.");
        canvas_draw_str_aligned(canvas, 64, 52, AlignCenter, AlignCenter,
                                "[OK] Try again");
    }
}

// ============================================================
// [M5] INPUT: RESULT SCREEN
// ============================================================
static void input_result(App* app, InputKey key) {
    if(key != InputKeyOk && key != InputKeyBack) return;

    CombatState* cs = &app->combat;

    if(cs->phase == CombatPhaseVictory) {
        // Restore some HP and energy as a reward
        app->player.hp     = (uint8_t)(app->player.hp + 3 > app->player.hp_max
                                       ? app->player.hp_max
                                       : app->player.hp + 3);
        app->player.energy = (uint8_t)(app->player.energy + 2 > app->player.energy_max
                                       ? app->player.energy_max
                                       : app->player.energy + 2);
        app->current_scene = SceneExplore;
    } else {
        // Defeat or fled — restore player to full and retry
        app->player.hp     = app->player.hp_max;
        app->player.energy = app->player.energy_max;
        app->current_scene = SceneExplore;
    }

    view_port_update(app->view_port);

    // [M6] After victory, clear the defeated entity from the map
    if(cs->phase == CombatPhaseVictory) {
        app->map_buf[app->entity_y][app->entity_x] = '.';
    }
}

// ============================================================
// [M6] LOAD AREA: Load facility area into mutable map buffer
// ============================================================
// Called when player transitions between areas or starts exploration.
// Copies the static tile data from flash into RAM, allowing us to
// modify tiles (e.g., mark defeated enemies as '.').
// ============================================================
static void load_area(App* app, uint8_t area_id, uint8_t px, uint8_t py) {
    if(area_id >= MAX_AREAS) return;  // Bounds check

    app->explore_area_id = area_id;
    const MapArea* area = &FACILITY_AREAS[area_id];

    // Copy static tiles from flash to RAM buffer
    for(int r = 0; r < MAP_H; r++) {
        memcpy(app->map_buf[r], area->tiles[r], MAP_W);
        app->map_buf[r][MAP_W] = '\0';  // Null-terminate each row
    }

    // Position player in new area
    app->explore_x = px;
    app->explore_y = py;
}

// ============================================================
// [M6] ENTER EXPLORE: switch to the exploration scene
// ============================================================
// Loads Area 0 on the very first visit only. After that the
// map buffer already holds live state (defeated enemies cleared
// to '.'), so reloading would resurrect them — we just switch
// scenes and leave the player exactly where they were.
// ============================================================
static void enter_explore(App* app) {
    if(app->map_buf[0][0] == '\0') {
        // First visit — map buffer never loaded
        load_area(app, 0, FACILITY_AREAS[0].spawn_x, FACILITY_AREAS[0].spawn_y);
    }
    app->explore_msg[0] = '\0';
    app->current_scene  = SceneExplore;
    // Leaving dialogue: the next conversation starts at the top of its
    // text, even if it reopens the same node.
    app->dialogue_wrap_node = DLG_WRAP_NONE;
}

// ============================================================
// [M6] DRAW: EXPLORATION SCENE (Telemetry Grid)
// ============================================================
// Display a 21×7 ASCII map of the current facility area.
// Player (@) moves with arrow keys. Entities (H, A, T, E) occupy
// tiles but are not walkable — bumping into them triggers events.
// Doorways (+) are walkable and auto-transition to adjacent areas.
// ============================================================
static void draw_explore(Canvas* canvas, App* app) {
    canvas_set_font(canvas, FontSecondary);

    // ---- DRAW MAP TILES ----
    // Structural tiles are drawn as GRAPHICS PRIMITIVES, not font
    // characters. The Flipper's built-in fonts have no glyphs for
    // box-drawing characters (█ ║ ═), so canvas_draw_str can't
    // render them — but canvas_draw_box/canvas_draw_line give us
    // the same look pixel-perfectly:
    //   '#' → solid 6×8 box        (full block, like █)
    //   '|' → two vertical lines   (like ║)
    //   '-' → two horizontal lines (like ═)
    //   '.' → single centered dot  (signal-map floor texture)
    // Entities (T H A E S) and the player (@) stay as font glyphs.
    //
    // Coordinates: a tile's top-left corner is (col*TILE_W, row*TILE_H).
    // Font glyphs are drawn at the BASELINE, which sits at the cell's
    // bottom edge (row*TILE_H + TILE_H).
    for(int row = 0; row < MAP_H; row++) {
        for(int col = 0; col < MAP_W; col++) {
            char tile_char = app->map_buf[row][col];

            // Draw player (@) on top of whatever tile is underneath
            if(col == app->explore_x && row == app->explore_y) {
                tile_char = '@';
            }

            int x = col * TILE_W;   // cell top-left
            int y = row * TILE_H;

            switch(tile_char) {
            case '#':  // solid wall — full block
                canvas_draw_box(canvas, x, y, TILE_W, TILE_H);
                break;
            case '|':  // vertical passage — double vertical lines
                canvas_draw_line(canvas, x + 1, y, x + 1, y + TILE_H - 1);
                canvas_draw_line(canvas, x + 4, y, x + 4, y + TILE_H - 1);
                break;
            case '-':  // horizontal passage — double horizontal lines
                canvas_draw_line(canvas, x, y + 2, x + TILE_W - 1, y + 2);
                canvas_draw_line(canvas, x, y + 5, x + TILE_W - 1, y + 5);
                break;
            case '.':  // floor — single centered dot
                canvas_draw_dot(canvas, x + 2, y + 4);
                break;
            case '+':  // doorway — leave the wall visibly open
                break;
            default: { // entities + player — font glyph on the baseline
                char buf[2] = {tile_char, '\0'};
                canvas_draw_str(canvas, x, y + TILE_H, buf);
                break;
            }
            }
        }
    }

    // ---- DIVIDER LINE ----
    canvas_draw_line(canvas, 0, 56, 127, 56);

    // ---- STATUS BAR ----
    // A pending one-line message (terminal bump, quit hint) takes
    // priority; otherwise show HP, EN, and the area name.
    if(app->explore_msg[0] != '\0') {
        canvas_draw_str(canvas, 2, 63, app->explore_msg);
    } else {
        const MapArea* area = &FACILITY_AREAS[app->explore_area_id];
        char status[32];
        snprintf(status, sizeof(status), "HP:%d EN:%d | %s",
                 app->player.hp, app->player.energy, area->name);
        canvas_draw_str(canvas, 2, 63, status);
    }
}

// ============================================================
// [M6] INPUT: EXPLORATION SCENE
// ============================================================
// Handle arrow keys to move the player around the telemetry grid.
// Collision detection distinguishes passable tiles from blocking tiles.
//
// PASSABLE TILES (can walk through):
//   '.' = floor (standard movement)
//   '+' = area transition doorway (triggers area load)
//   '|' = vertical interior passage (movement within area)
//   '-' = horizontal interior passage (movement within area)
//
// BLOCKING TILES (cannot walk through):
//   '#' = solid walls (impassable barrier)
//   'T', 'H', 'A', 'E' = entities (trigger interactions on contact)
//
// RENDERING NOTE:
// Structural tiles render as graphics primitives (solid boxes and
// double lines) — see draw_explore. The map DATA stays plain ASCII.
// ============================================================
static void input_explore(App* app, InputKey key) {
    int dx = 0, dy = 0;

    // Convert arrow key to direction vector
    if(key == InputKeyUp)    dy = -1;
    if(key == InputKeyDown)  dy = +1;
    if(key == InputKeyLeft)  dx = -1;
    if(key == InputKeyRight) dx = +1;

    // Back: short press only shows a hint — a single mispress must
    // not kill the run. Actually quitting requires a LONG press,
    // handled in the main loop (InputTypeLong).
    if(key == InputKeyBack) {
        snprintf(app->explore_msg, sizeof(app->explore_msg), "Hold BACK to quit");
        view_port_update(app->view_port);
        return;
    }

    // OK: open the inventory (items are used from there)
    if(key == InputKeyOk) {
        app->inv_cursor = 0;
        app->inv_msg[0] = '\0';
        app->current_scene = SceneInventory;
        view_port_update(app->view_port);
        return;
    }

    // No movement this frame
    if(dx == 0 && dy == 0) return;

    // Any movement attempt clears the status message
    app->explore_msg[0] = '\0';

    // Calculate destination
    int nx = app->explore_x + dx;
    int ny = app->explore_y + dy;

    // Bounds check (keep player in 0-20, 0-6)
    if(nx < 0 || nx >= MAP_W || ny < 0 || ny >= MAP_H) return;

    const MapArea* area = &FACILITY_AREAS[app->explore_area_id];
    char tile = app->map_buf[ny][nx];

    // Check passability
    // Walls: #, █ (rendered UTF-8)
    if(tile == '#') {
        // Solid wall — blocked
        return;
    } else if(is_entity(tile)) {
        // Entity tile (H, A, T, E) — don't move, but trigger interaction
        app->entity_x = nx;
        app->entity_y = ny;

        switch(tile) {
            case 'H': {  // Human NPC — the area's NPC table says who it is
                uint8_t node = npc_node_at(area, nx, ny);
                app->current_scene    = SceneDialogue;
                app->dialogue_node_id = (node != 0) ? node : DIALOGUE_NODE_GUARD;
                app->dialogue_cursor  = 0;
                break;
            }
            case 'T':  // Terminal — locked until access levels exist (M9)
                snprintf(app->explore_msg, sizeof(app->explore_msg),
                         "TERMINAL: LOCKED LV0");
                break;
            case 'C':  // Signal chip — pick it up, then clear the tile
                app->player.story_flags |= FLAG_HAS_CHIP;
                app->map_buf[ny][nx] = '.';
                snprintf(app->explore_msg, sizeof(app->explore_msg),
                         "Got: Signal Chip [OK]");
                break;
            case 'N':  // Informant NPC — offers the data card
                app->current_scene    = SceneDialogue;
                app->dialogue_node_id = DIALOGUE_NODE_INFORMANT;
                app->dialogue_cursor  = 0;
                break;
            case 'K':  // Apartment terminal — jack in the data card (BadUSB)
                if(app->player.story_flags & FLAG_HAS_DATACARD) {
                    app->badusb_done   = false;
                    app->current_scene = SceneBadUsb;
                } else {
                    snprintf(app->explore_msg, sizeof(app->explore_msg),
                             "TERMINAL: no data card");
                }
                break;
            case 'A':  // Android enemy
                // Start combat with Corp Droid
                app->current_scene = SceneCombat;
                combat_init(&app->combat, EnemyCorpDroid);
                break;
            case 'E':  // Enemy drone
                // Start combat with Surveillance Drone
                app->current_scene = SceneCombat;
                combat_init(&app->combat, EnemySurvDrone);
                break;
            case 'S':  // Security Sentry — the vault boss
                app->current_scene = SceneCombat;
                combat_init(&app->combat, EnemySecSentry);
                break;
            default:
                break;
        }
        view_port_update(app->view_port);
        return;
    } else if(is_passable(tile)) {
        // Passable: move player
        app->explore_x = nx;
        app->explore_y = ny;

        // If stepping on doorway, transition to adjacent area
        if(tile == '+' || is_doorway(tile)) {
            uint8_t next_area = NO_EXIT;
            uint8_t next_x = nx;
            uint8_t next_y = ny;

            // Determine which direction we came from (which doorway was stepped on)
            // This tells us which adjacent area to load
            if(dy == -1) {
                // Moving north (up) → we're exiting through the north wall
                next_area = area->exit_n;
                next_y = MAP_H - 2;  // Spawn one row from bottom (just inside the south wall)
                next_x = area->spawn_x;
            } else if(dy == 1) {
                // Moving south (down) → exiting through south wall
                next_area = area->exit_s;
                next_y = 1;  // Spawn one row from top (just inside the north wall)
                next_x = area->spawn_x;
            } else if(dx == -1) {
                // Moving west (left) → exiting through west wall
                next_area = area->exit_w;
                next_x = MAP_W - 2;  // Spawn one col from right
                next_y = area->spawn_y;
            } else if(dx == 1) {
                // Moving east (right) → exiting through east wall
                next_area = area->exit_e;
                next_x = 1;  // Spawn one col from left
                next_y = area->spawn_y;
            }

            // If there's a valid exit, load that area
            if(next_area != NO_EXIT) {
                load_area(app, next_area, next_x, next_y);
            }
        }

        view_port_update(app->view_port);
    }
}

// ============================================================
// PLAYER INITIALIZATION (unchanged)
// ============================================================
static void init_player(Player* p) {
    memset(p, 0, sizeof(Player));
    strncpy(p->name, "GHOST", sizeof(p->name) - 1);
    p->hp           = 20;
    p->hp_max       = 20;
    p->energy       = 8;
    p->energy_max   = 8;
    p->credits      = 50;
    p->location_id  = 0;
    p->ability_ids[0] = 0; // ICE Breaker
    p->ability_ids[1] = 1; // EMP Burst
    p->ability_ids[2] = 2; // Neural Spike
    p->story_flags    = 0;
}

// ============================================================
// MAIN ENTRY POINT
// ============================================================
int32_t ghost_protocol_main(void* p) {
    UNUSED(p);

    App* app = malloc(sizeof(App));
    furi_assert(app != NULL);

    app->running        = true;
    app->cursor_visible = true;
    app->blink_div      = 0;
    app->splash_ticks   = 0;
    app->current_scene    = SceneSplash;
    app->story_scroll     = 0;
    app->dialogue_node_id = 1;
    app->dialogue_cursor  = 0;
    app->dialogue_scroll       = 0;
    app->dialogue_line_total   = 0;
    app->dialogue_line_visible = 0;
    app->dialogue_wrap_node    = DLG_WRAP_NONE;
    memset(&app->combat, 0, sizeof(CombatState));
    memset(&app->scan_result, 0, sizeof(ScanResult));
    app->scan_start_tick  = 0;
    app->scan_return_node = 0;
    app->badusb_done      = false;
    app->inv_cursor       = 0;
    app->inv_msg[0]       = '\0';

    // [M6] Exploration initialization
    app->explore_area_id = 0;
    app->explore_x = 0;
    app->explore_y = 0;
    app->entity_x = 0;
    app->entity_y = 0;
    memset(app->map_buf, 0, sizeof(app->map_buf));
    app->explore_msg[0] = '\0';

    init_player(&app->player);

    app->gui         = furi_record_open(RECORD_GUI);
    app->event_queue = furi_message_queue_alloc(8, sizeof(AppEvent));

    app->view_port = view_port_alloc();
    view_port_draw_callback_set(app->view_port, draw_callback, app);
    view_port_input_callback_set(app->view_port, input_callback, app);
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);

    app->blink_timer = furi_timer_alloc(blink_timer_callback, FuriTimerTypePeriodic, app);
    furi_timer_start(app->blink_timer, TICK_INTERVAL_MS);

    // ============================================================
    // MAIN LOOP
    // ============================================================
    AppEvent event;
    while(app->running) {
        FuriStatus status = furi_message_queue_get(app->event_queue, &event, FuriWaitForever);
        if(status != FuriStatusOk) continue;

        switch(event.type) {

        case EventTypeTick:
            // Ticks arrive every 100ms; the cursor only toggles every
            // BLINK_TICKS of them so it still blinks at 500ms.
            if(++app->blink_div >= BLINK_TICKS) {
                app->blink_div      = 0;
                app->cursor_visible = !app->cursor_visible;
            }
            // Advance the splash: card, static, card, static, title.
            if(app->current_scene == SceneSplash) {
                app->splash_ticks++;
                if(app->splash_ticks >= SPLASH_TOTAL_TICKS) {
                    app->current_scene = SceneTitle;
                }
            }
            // [M7] Poll the scan: the IR worker thread sets status
            // to Success; we also enforce the 30-second timeout.
            if(app->current_scene == SceneScan) {
                if(app->scan_result.status == ScanStatusSuccess) {
                    scanner_ir_stop();
                    app->player.story_flags |= app->scan_result.grants_flag;
                    app->current_scene = SceneScanResult;
                } else if(furi_get_tick() - app->scan_start_tick >= SCAN_TIMEOUT_MS) {
                    scanner_ir_stop();
                    app->scan_result.status = ScanStatusTimeout;
                    app->current_scene      = SceneScanResult;
                }
            }
            view_port_update(app->view_port);
            break;

        case EventTypeInput:
            if(event.input.type == InputTypePress) {
                // [M2] Dispatch input to the active scene's handler
                switch(app->current_scene) {
                case SceneSplash:   input_splash(app, event.input.key);    break;
                case SceneTitle:    input_title(app, event.input.key);     break;
                case SceneStory:    input_story(app, event.input.key);     break;
                case SceneDialogue: input_dialogue(app, event.input.key);  break;
                case SceneExplore:  input_explore(app, event.input.key);   break;
                case SceneCombat:   input_combat(app, event.input.key);    break;  // [M5]
                case SceneResult:   input_result(app, event.input.key);    break;  // [M5]
                case SceneScan:       input_scan(app, event.input.key);        break;  // [M7]
                case SceneScanResult: input_scan_result(app, event.input.key); break;  // [M7]
                case SceneBeacon:     input_beacon(app, event.input.key);       break;
                case SceneBadUsb:     input_badusb(app, event.input.key);       break;
                case SceneInventory:  input_inventory(app, event.input.key);    break;
                default:            input_title(app, event.input.key);     break;
                }
            } else if(event.input.type == InputTypeLong) {
                // [M6] Long-press Back while exploring = quit the game.
                // (Short press only shows a hint — see input_explore.)
                if(event.input.key == InputKeyBack && app->current_scene == SceneExplore) {
                    app->running = false;
                }
            }
            break;

        default:
            break;
        }
    }

    // CLEANUP (reverse allocation order)
    scanner_ir_stop();   // [M7] safe no-op if no scan is running
    nfc_beacon_stop();   // safe no-op if the chip isn't broadcasting
    badusb_inject_end(); // safety: restore USB if we exit mid-inject
    furi_timer_stop(app->blink_timer);
    furi_timer_free(app->blink_timer);
    view_port_enabled_set(app->view_port, false);
    gui_remove_view_port(app->gui, app->view_port);
    view_port_free(app->view_port);
    furi_message_queue_free(app->event_queue);
    furi_record_close(RECORD_GUI);
    free(app);

    return 0;
}
