// explore_map.h — Telemetry grid exploration system
//
// ============================================================
// MILESTONE 6: TELEMETRY GRID + MOVEMENT
// ============================================================
// The Flipper displays a 21×7 ASCII grid representing a low-
// bandwidth signal map of the facility. The player moves their
// possessed android through connected areas using arrow keys.
//
// Tiles:
//   '.' = walkable floor
//   '#' = wall (impassable)
//   '+' = doorway (walkable + triggers area transition)
//   'T' = terminal (entity: player bumps into it for interaction)
//   'H' = human NPC (entity: dialogue trigger)
//   'A' = android enemy (entity: combat trigger)
//   'E' = enemy drone (entity: combat trigger)
//   'S' = security sentry (entity: boss combat trigger)
// ============================================================
#pragma once

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#define MAP_W       21   // Grid width in tiles (fits 128px @ 6px/char)
#define MAP_H        7   // Grid height in tiles (fits 56px @ 8px/char)
#define MAX_AREAS    4   // How many connected areas (room-based layout)
#define TILE_W       6   // Pixel width per tile (FontSecondary glyph)
#define TILE_H       8   // Pixel height per tile (FontSecondary line height)
#define NO_EXIT    255   // Sentinel: no exit in this direction

// ============================================================
// NPC PLACEMENT
// ============================================================
// An NPC is a human tile ('H') the player bumps to start a
// conversation. Instead of hardcoding "this letter = this
// dialogue" in the engine, each area carries a small table
// mapping a tile position to the dialogue node it opens. That
// means you can drop as many distinct people into an area as you
// like — all drawn as 'H' — each with their own conversation,
// without ever touching the input code again.
// ============================================================
#define MAX_NPCS 6

typedef struct {
    uint8_t x;        // Tile column of the NPC (must match an 'H' in tiles[])
    uint8_t y;        // Tile row of the NPC
    uint8_t node_id;  // Dialogue node opened when the player bumps this NPC
} NpcSpawn;

// ============================================================
// MAP AREA DEFINITION
// ============================================================
// One "room" or "section" of the facility. Player can move freely
// within, and transition to adjacent areas via doorway tiles.
typedef struct {
    const char* tiles[MAP_H];   // 7 rows of exactly MAP_W chars (in flash)
    uint8_t     exit_n;         // Area ID to north (NO_EXIT = wall)
    uint8_t     exit_s;         // Area ID to south
    uint8_t     exit_e;         // Area ID to east
    uint8_t     exit_w;         // Area ID to west
    uint8_t     spawn_x;        // Player X when entering this area
    uint8_t     spawn_y;        // Player Y when entering this area
    const char* name;           // Area name (status bar display)
    NpcSpawn    npcs[MAX_NPCS];  // NPCs in this area (position -> dialogue node)
    uint8_t     npc_count;       // How many entries in npcs[] are used
} MapArea;

// All facility areas — defined in explore_map.c
extern const MapArea FACILITY_AREAS[MAX_AREAS];

// ============================================================
// HELPER: Which dialogue node lives at this tile?
// ============================================================
// Returns the dialogue node for the NPC standing at (x, y) in
// this area, or 0 if there's no NPC there. Used by the explore
// input handler when the player bumps an 'H' tile.
// ============================================================
static inline uint8_t npc_node_at(const MapArea* area, uint8_t x, uint8_t y) {
    for(uint8_t i = 0; i < area->npc_count; i++) {
        if(area->npcs[i].x == x && area->npcs[i].y == y) {
            return area->npcs[i].node_id;
        }
    }
    return 0;  // no NPC at this tile
}

// ============================================================
// HELPER: Check if a tile is an interior doorway
// ============================================================
// Interior doors allow passage between chambers without transitioning areas.
// Use ASCII characters that render clearly on Flipper:
//   '|' = vertical passage (will be █ in M10 with custom fonts)
//   '-' = horizontal passage (will be █ in M10 with custom fonts)
// ============================================================
static inline bool is_doorway(char tile) {
    return tile == '|' ||  // Vertical interior passage
           tile == '-';    // Horizontal interior passage
}

// ============================================================
// HELPER: Check if a tile is passable (walkable floor)
// ============================================================
static inline bool is_passable(char tile) {
    return tile == '.' || tile == '+' || is_doorway(tile);
}

// ============================================================
// HELPER: Check if a tile is an entity (requires interaction)
// ============================================================
static inline bool is_entity(char tile) {
    return tile == 'T' || tile == 'H' || tile == 'A' || tile == 'E' ||
           tile == 'S' || tile == 'C' || tile == 'N' || tile == 'K';
}

// ============================================================
// HELPER: Get human-readable name for a tile
// ============================================================
static inline const char* tile_name(char tile) {
    switch(tile) {
        case '.': return "floor";
        case '#': return "wall";
        case '|': return "vpass";  // Vertical passage
        case '-': return "hpass";  // Horizontal passage
        case '+': return "aexit";  // Area exit doorway
        case 'T': return "terminal";
        case 'H': return "human";
        case 'A': return "android";
        case 'E': return "drone";
        case 'S': return "sentry";
        case 'C': return "chip";
        case 'N': return "contact";
        case 'K': return "terminal";
        default: return "?";
    }
}
