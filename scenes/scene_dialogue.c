// scene_dialogue.c — NPC dialogue with branching choices
//
// STATUS: Milestone 4 (stub)
// Renders a dialogue box: speaker name, wrapped text, and up to
// 3 selectable choices. Choices can trigger combat or a scan.
//
// Layout (128x64):
//   Y=0-7   [SPEAKER NAME] in FontPrimary
//   Y=8     horizontal divider
//   Y=11-31 dialogue text (up to 3 lines, FontSecondary)
//   Y=32    horizontal divider
//   Y=36-54 choices (cursor = inverted box behind selected choice)
//
// C concepts introduced here:
//   - text_wrap(): iterating a char* and inserting line breaks
//   - Inverted selection box: drawing a filled rect then white text
//   - Lookup by ID: dialogue_get_node(uint8_t id)

#include <furi.h>
#include <gui/gui.h>
#include "../game_state.h"

// TODO(Milestone 4): implement dialogue scene
