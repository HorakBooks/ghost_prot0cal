// explore_map.c — Facility area definitions (telemetry grids)
//
// Each area is a 21×7 ASCII grid representing one "room" or
// "section" of the facility as seen through the Flipper's
// signal telemetry.
//
// TILE CHARACTER REFERENCE:
//   '#' = solid wall (impassable barrier)
//   '.' = floor (passable walkable space)
//   '+' = area transition doorway (passable, loads adjacent area)
//   '|' = vertical interior passage (passable, within-area door)
//   '-' = horizontal interior passage (passable, within-area door)
//   'T' = terminal entity (interaction/dialogue)
//   'H' = human NPC (interaction/dialogue)
//   'A' = android enemy (triggers combat)
//   'E' = enemy drone (triggers combat)
//   '@' = player character (rendered during draw_explore)
//
// DESIGN NOTES:
// ============================================================
// Interior passages ('|' and '-') create chamber subdivisions within
// a single area, allowing more complex level design. They are passable
// like floors but visually distinct for navigation clarity.
//
// Area transition doorways ('+') mark boundaries where moving across
// them loads the adjacent area and repositions the player.
//
// RENDERING:
// Map DATA is plain ASCII (easy to edit by hand), but draw_explore
// renders structural tiles as graphics primitives — walls as solid
// 6×8 blocks, passages as double lines, floors as centered dots.
// The Flipper fonts have no box-drawing glyphs, so drawing shapes
// directly is how we get the █ ║ ═ aesthetic on this hardware.
// ============================================================

#include "explore_map.h"
#include "../dialogue/dialogue_tree.h"  // DIALOGUE_NODE_* ids for NPC tables


// ============================================================
// FACILITY AREAS TABLE
// ============================================================
// IMPORTANT: every row must be EXACTLY MAP_W (21) characters.
// load_area() copies MAP_W bytes per row — a short row would make
// it read past the end of the string literal in flash.
const MapArea FACILITY_AREAS[MAX_AREAS] = {
    // Area 0: Entry Vestibule
    // Using ASCII for tile data (rendered as UTF-8 blocks on display)
    {
        .tiles = {
            "#####################",
            "#...................#",
            "#....T..............#",
            "#.............C.....#",
            "#.......H...........#",
            "#...............K...#",
            "##########+##########",
        },
        .exit_n = NO_EXIT,          // North: wall (facility boundary)
        .exit_s = 1,                // South: Area 1 (security corridor)
        .exit_e = NO_EXIT,          // East: wall
        .exit_w = NO_EXIT,          // West: wall
        .spawn_x = 10,              // Player spawns at column 10 when entering
        .spawn_y = 1,               // Player spawns at row 1 when entering from north
        .name = "ENTRY VESTIBULE",
        // The 'H' at column 8, row 4 is DASH, the sample NPC.
        .npc_count = 1,
        .npcs = {
            { .x = 8, .y = 4, .node_id = DIALOGUE_NODE_DASH },
        },
    },

    // Area 1: Security Corridor (redesigned with interior doors)
    // Interior layout with passages:
    //   '|' = vertical passage (interior door)
    //   '-' = horizontal passage (interior door)
    //   '+' = area transition doorway (north back to 0, south to 2)
    // [M10] Will render as blocks (█) with custom font glyphs
    {
        .tiles = {
            "##########+##########",
            "#..|.....H..#.......#",
            "#..#........####-####",
            "#..#..A........N....#",
            "#..#####....####-####",
            "#..#.T.|....#.......#",
            "##########+##########",
        },
        .exit_n = 0,                // North: Area 0 (return to entry)
        .exit_s = 2,                // South: Area 2 (vault approach)
        .exit_e = NO_EXIT,          // East: wall
        .exit_w = NO_EXIT,          // West: wall
        .spawn_x = 10,              // Player spawns at column 10 (via north doorway)
        .spawn_y = 1,               // Player spawns at row 1 (just inside the door)
        .name = "SECURITY CORRIDOR",
    },

    // Area 2: Vault Approach
    {
        .tiles = {
            "##########+##########",
            "#...................#",
            "#....T.....E........#",
            "#...................+",
            "#...................#",
            "#...................#",
            "#####################",
        },
        .exit_n = 1,                // North: Area 1 (security corridor)
        .exit_s = NO_EXIT,          // South: wall (future expansion)
        .exit_e = 3,                // East: Area 3 (security station)
        .exit_w = NO_EXIT,          // West: wall
        .spawn_x = 10,              // Player spawns at north doorway
        .spawn_y = 1,
        .name = "VAULT APPROACH",
    },

    // Area 3: Security Station (boss room)
    // The vault terminal 'T' sits in a walled nook with a single
    // one-tile gap at the bottom. The Sec. Sentry 'S' stands directly
    // below the gap — the only way to the terminal is through it.
    {
        .tiles = {
            "#####################",
            "+...................#",
            "#.......#####.......#",
            "#.......#.T.#.......#",
            "#.......##.##.......#",
            "#.........S.........#",
            "#####################",
        },
        .exit_n = NO_EXIT,          // North: wall
        .exit_s = NO_EXIT,          // South: wall
        .exit_e = NO_EXIT,          // East: wall
        .exit_w = 2,                // West: Area 2 (vault approach)
        .spawn_x = 1,               // Player spawns at west doorway
        .spawn_y = 1,
        .name = "SECURITY STATION",
    },
};
