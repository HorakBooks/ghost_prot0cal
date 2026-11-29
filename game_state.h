// game_state.h — All game data structures for Ghost Protocol
//
// ============================================================
// C LESSON: HEADER FILES (.h) vs SOURCE FILES (.c)
// ============================================================
// A .h file contains DECLARATIONS: "here is what exists."
// A .c file contains DEFINITIONS:  "here is how it works."
//
// When multiple .c files all need the same struct, they all
// #include the same .h file. That way the struct is defined
// once but usable everywhere.
//
// The #pragma once at the top is a "header guard" — it tells
// the compiler to only include this file once per compilation,
// even if multiple files include it. Without this, you'd get
// "struct already defined" errors.
// ============================================================
#pragma once

#include <stdint.h>   // uint8_t, uint16_t, uint32_t, int8_t
#include <stdbool.h>  // bool, true, false

// ============================================================
// C LESSON: typedef enum
// ============================================================
// An enum is a named set of integer constants. Instead of
// writing magic numbers like 0, 1, 2, you write meaningful
// names. The compiler replaces the names with numbers for you.
//
// typedef lets us use the name directly without writing
// "enum ScanType" every time — just "ScanType".
// ============================================================

// -------------------------------------------------------
// SCANNER TYPES
// Which hardware scanner is being used in a scan scene.
// -------------------------------------------------------
typedef enum {
    ScanTypeNFC    = 0,  // 13.56 MHz contactless cards (tap a card)
    ScanTypeSubGHz = 1,  // Radio frequency (press a key fob)
    ScanTypeIR     = 2,  // Infrared (point a TV remote at Flipper)
} ScanType;

// -------------------------------------------------------
// SCAN STATUS
// What happened during a scan attempt?
// -------------------------------------------------------
typedef enum {
    ScanStatusPending = 0,  // Waiting — scanner is running, no signal yet
    ScanStatusSuccess = 1,  // A signal was detected
    ScanStatusSkipped = 2,  // Player pressed Back to skip the scan
    ScanStatusTimeout = 3,  // 30 seconds elapsed without a signal
} ScanStatus;

// -------------------------------------------------------
// SCAN RESULT
// Everything we need to know after a scan attempt completes.
// -------------------------------------------------------
// C LESSON: typedef struct
// A struct bundles related variables together. Think of it
// like a form with multiple fields — one "object" holds all
// the information about one scan.
typedef struct {
    ScanType    type;         // Which scanner was used
    ScanStatus  status;       // What happened
    uint32_t    grants_flag;  // Story flag to set on success (0 = none)
    const char* flavor_text;  // Narrative message shown to the player
} ScanResult;

// -------------------------------------------------------
// COMBAT PHASE
// The turn-based combat loop is a state machine.
// At any given moment, combat is in exactly one of these states.
// -------------------------------------------------------
typedef enum {
    CombatPhasePlayerTurn = 0,  // Player selects an ability
    CombatPhaseEnemyTurn  = 1,  // Enemy attacks (resolved automatically)
    CombatPhaseVictory    = 2,  // Enemy HP reached 0 — player won
    CombatPhaseDefeat     = 3,  // Player HP reached 0 — game over
    CombatPhaseAnimating  = 4,  // Brief pause to show the damage number
} CombatPhase;

// -------------------------------------------------------
// ABILITY
// One of the player's three hacking tools.
// The actual ability data is stored as a constant array
// in combat_engine.c — this struct is the template.
// -------------------------------------------------------
#define ABILITY_COUNT 3

typedef struct {
    const char* name;         // "ICE Breaker", "EMP Burst", "Neural Spike"
    const char* desc;         // Short description for the combat menu
    uint8_t     damage_min;   // Minimum damage per use
    uint8_t     damage_max;   // Maximum damage per use
    uint8_t     energy_cost;  // How much energy is consumed
    bool        applies_stun; // Does this ability skip the enemy's next turn?
    bool        bypasses_def; // Does this ignore enemy defense? (ICE Breaker)
} Ability;

// -------------------------------------------------------
// PLAYER
// Everything about the player character.
//
// C LESSON: Fixed-size arrays in structs
//   char name[16] reserves exactly 16 bytes for the name string.
//   Strings in C end with a null terminator '\0', so the actual
//   visible name can be at most 15 characters.
//
// C LESSON: uint32_t story_flags (bitmask)
//   Instead of storing 32 separate booleans (32 bytes), we use
//   one 32-bit integer where each bit represents one true/false flag.
//   FLAG_DATA_CHIP = (1u << 3) means bit 3 of story_flags.
//   To set:   player.story_flags |= FLAG_DATA_CHIP;
//   To check: if (player.story_flags & FLAG_DATA_CHIP) { ... }
//   To clear: player.story_flags &= ~FLAG_DATA_CHIP;
// -------------------------------------------------------
typedef struct {
    char     name[16];            // Player callsign, e.g. "GHOST"
    uint8_t  hp;                  // Current hit points
    uint8_t  hp_max;              // Maximum hit points
    uint8_t  energy;              // Current energy (used for abilities)
    uint8_t  energy_max;          // Maximum energy
    uint8_t  ability_ids[ABILITY_COUNT]; // Indices into the ability table
    uint32_t story_flags;         // Bitmask of story decisions
    uint8_t  location_id;         // Current in-world location
    uint8_t  credits;             // In-game currency
} Player;

// Story flag definitions — each is a single bit in story_flags
// (1u << N) means "1, shifted left N positions" = bit N set, all others 0
#define FLAG_ALLIED_ZERO     (1u << 0)  // Agreed to help Zero-K
#define FLAG_PAID_GUARD      (1u << 1)  // Bribed the checkpoint guard
#define FLAG_TRIGGERED_ALARM (1u << 2)  // Set off a security alarm
#define FLAG_DATA_CHIP       (1u << 3)  // NFC scan success: got the data chip
#define FLAG_ACCESS_CREDS    (1u << 4)  // Sub-GHz scan: intercepted credentials
#define FLAG_CORP_BROADCAST  (1u << 5)  // IR scan: intercepted corporate signal
#define FLAG_HACKED_TERMINAL (1u << 6)  // Hacked the corp terminal
#define FLAG_BOSS_WARNED     (1u << 7)  // The boss AI was warned about the player
#define FLAG_JOB_INTEL       (1u << 8)  // IR scan: decoded ZER0-K's hidden dossier
#define FLAG_HAS_CHIP        (1u << 9)  // Picked up the signal chip (NFC URL beacon)
#define FLAG_HAS_DATACARD    (1u << 10) // Informant gave a data card (BadUSB clue)
#define FLAG_STREET_TIP      (1u << 11) // Sample NPC (DASH) shared a patrol-gap tip

// -------------------------------------------------------
// ENEMY TYPE
// An enum identifying which enemy template to load.
// -------------------------------------------------------
typedef enum {
    EnemyCorpDroid = 0,  // Medium HP, 2 defense — teaches ICE Breaker use
    EnemySurvDrone = 1,  // Low HP, high attack, 0 defense — glass cannon
    EnemySecSentry = 2,  // High HP, 5 defense — ICE Breaker mandatory
    EnemyCount           // Sentinel: how many enemy types exist (= 3)
                         // Placing it at the end means EnemyCount always
                         // equals the number of real entries above it.
} EnemyType;

// -------------------------------------------------------
// ENEMY
// The LIVE state of one enemy during an active combat fight.
// This is created fresh from a const template at fight start.
// -------------------------------------------------------
typedef struct {
    const char*    name;           // Display name
    uint8_t        hp;             // Current HP (decreases as player attacks)
    uint8_t        hp_max;         // Starting HP (for drawing the HP bar)
    uint8_t        attack_min;     // Minimum damage per enemy attack
    uint8_t        attack_max;     // Maximum damage per enemy attack
    uint8_t        defense;        // Flat damage reduction (bypassed by ICE Breaker)
    bool           is_stunned;     // If true, enemy skips its next attack turn
    // Portrait pixel art (XBM format) — added in Milestone 7
    const uint8_t* portrait_data;  // Pointer to XBM bitmap bytes (NULL until M7)
    uint16_t       portrait_w;     // Portrait width in pixels
    uint16_t       portrait_h;     // Portrait height in pixels
} Enemy;

// -------------------------------------------------------
// COMBAT STATE
// Everything needed to run one combat encounter.
// Kept separate from Player so we can reset it cleanly
// without wiping out persistent player data.
// -------------------------------------------------------
typedef struct {
    Enemy    enemy;               // Live copy of the enemy for this fight
    CombatPhase phase;            // Whose turn is it?
    uint8_t  selected_ability;   // Which ability the cursor is on (0, 1, or 2)
    int8_t   last_player_dmg;    // Damage shown in this turn's log (player dealt)
    int8_t   last_enemy_dmg;     // Damage shown in this turn's log (enemy dealt)
    char     log_line[32];       // One-line message: "ICE Breaker hits for 11 DMG"
    uint8_t  turn_count;         // How many turns have elapsed
    bool     player_fled;        // Did the player successfully flee?
} CombatState;

// -------------------------------------------------------
// DIALOGUE CHOICE
// One selectable option within a dialogue node.
// Players navigate choices with Up/Down and confirm with OK.
// -------------------------------------------------------
#define MAX_CHOICES       3
#define DIALOGUE_TEXT_LEN 96  // Max characters of spoken dialogue text

typedef struct {
    uint8_t     next_node_id;     // Which DialogueNode to load next (0 = end)
    const char* choice_text;      // What the player reads as their option
    uint32_t    required_flag;    // 0 = always shown; otherwise must be set
    uint32_t    grants_flag;      // Story flag to set when this choice is made
    bool        leads_to_combat;  // Does choosing this start a fight?
    EnemyType   enemy_type;       // Which enemy, if leads_to_combat is true
    bool        leads_to_scan;    // Does choosing this start a hardware scan?
    ScanType    scan_type;        // Which scanner, if leads_to_scan is true
} DialogueChoice;

// -------------------------------------------------------
// DIALOGUE NODE
// One "page" of dialogue: a speaker says something,
// and the player picks from 1-3 responses.
// All nodes are stored in a static const array in
// dialogue_tree.c (in flash memory, not RAM).
// -------------------------------------------------------
typedef struct {
    uint8_t        id;            // Unique identifier, used to look up nodes
    const char*    speaker_name;  // NPC name shown above the text box
    char           text[DIALOGUE_TEXT_LEN]; // What the NPC says
    uint8_t        choice_count;  // How many choices (1-3)
    DialogueChoice choices[MAX_CHOICES];
} DialogueNode;

// NOTE: The master app state struct ("App") lives in ghost_protocol.c,
// where the Flipper SDK types it needs (ViewPort, Gui, etc.) are
// included. This header only holds pure game-data structs so every
// module can include it without pulling in the full SDK.
