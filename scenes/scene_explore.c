// scene_explore.c — Location hub and action menu
//
// STATUS: Milestone 6 (stub)
// This scene shows the player's current location, a description,
// and a menu of actions (Talk, Hack, Move, Status).
// Choosing "Talk" loads scene_dialogue.c.
// Choosing "Hack" or "Move" may trigger scene_scan.c or combat.
//
// C concepts introduced here:
//   - Menu cursor: uint8_t tracking which item is selected
//   - Location table: const array of location structs
//   - Flag-gated menu items: only show if story_flags match

#include <furi.h>
#include <gui/gui.h>
#include "../game_state.h"

// TODO(Milestone 6): implement explore scene
