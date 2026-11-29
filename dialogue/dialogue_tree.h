// dialogue_tree.h — Dialogue system API
#pragma once
#include "../game_state.h"

// -------------------------------------------------------
// PUBLIC NODE IDs — conversation entry points that other
// files (ghost_protocol.c) jump to directly. Node IDs used
// only inside dialogue_tree.c stay private in that file.
// -------------------------------------------------------
#define DIALOGUE_NODE_INTRO     1   // ZER0-K briefing (after story intro)
#define DIALOGUE_NODE_GUARD     8   // Facility guard checkpoint ('H' bump in explore)
#define DIALOGUE_NODE_INFORMANT 13  // Informant MERIDIAN ('N' bump) — hands a data card
#define DIALOGUE_NODE_DASH      15  // Sample NPC DASH — binary-choice dialogue demo

// Look up a dialogue node by its ID.
// Returns a pointer to the node, or NULL if not found.
// We return const because the table lives in flash — never modify it.
const DialogueNode* dialogue_get_node(uint8_t node_id);

// Check if a choice should be shown to the player.
// Returns false if the choice requires a story flag that isn't set yet.
bool dialogue_choice_available(const DialogueChoice* choice, uint32_t story_flags);

// Apply a choice's effects to the player (set grants_flag, etc.)
void dialogue_apply_choice(const DialogueChoice* choice, Player* player);
