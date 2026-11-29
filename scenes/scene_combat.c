// scene_combat.c — Turn-based combat screen
//
// STATUS: Milestone 5 (stub)
// The most complex single file in the project.
// Handles drawing and input for the full combat loop.
//
// Screen layout (128x64):
//   Left  (0-31):  32x32 enemy portrait (XBM, added Milestone 10)
//   Right (33-127): enemy name, HP bar, last log line
//   Y=32:           horizontal divider
//   Y=33-39:        player HP bar + energy bar
//   Y=40:           horizontal divider
//   Y=41-63:        ability menu (3 abilities + FLEE)
//                   selected row = black filled rect + white text
//
// Input:
//   Up/Down  — move ability cursor
//   OK       — execute selected ability (calls combat_engine.c)
//   Back     — attempt to FLEE (50% chance)
//
// C concepts introduced here:
//   - HP bar drawing: filled_w = (hp * bar_w) / hp_max
//   - Inverted selection highlighting
//   - Drawing XBM bitmaps: canvas_draw_xbm_bitmap()
//   - Calling into combat_engine.c for damage resolution

#include <furi.h>
#include <gui/gui.h>
#include "../game_state.h"

// TODO(Milestone 5): implement combat scene
