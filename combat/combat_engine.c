// combat_engine.c — Combat logic for VOID_SK0LL
//
// ============================================================
// KEY DESIGN: NO FLIPPER OS CALLS IN THIS FILE
// ============================================================
// This file is pure C logic — no canvas, no furi, no GUI.
// That means you can reason about it without thinking about
// the screen. If a bug appears in combat, look here first.
//
// ============================================================
// C LESSON 12: LCG Random Number Generator
// ============================================================
// A Linear Congruential Generator produces pseudo-random
// numbers using only integer multiplication and addition:
//
//   state = state * A + C
//
// The constants A=1664525 and C=1013904223 are well-known
// values that produce a good distribution across all 32 bits.
//
// We use (state >> 16) to take the upper 16 bits — they have
// better randomness than the lower bits in an LCG.
// Then % (max - min + 1) maps it to our desired range.
//
// ============================================================
// C LESSON 13: Static const data tables
// ============================================================
// ABILITY_TABLE and ENEMY_TEMPLATES are 'static const' —
// they live in flash memory, cost zero RAM, and can never
// be accidentally modified. We index into them by position.
//
// The [0] = {...} initializer syntax assigns the struct to
// a specific array index explicitly — safer than relying on
// position when you have meaningful names.
// ============================================================

#include "combat_engine.h"
#include <string.h>   // memset, strncpy
#include <stdio.h>    // snprintf

// -------------------------------------------------------
// LCG RANDOM NUMBER GENERATOR
// 'static' means this variable belongs to this file only.
// It keeps its value between function calls (persistent).
// -------------------------------------------------------
static uint32_t rng_state = 12345;

static uint8_t rng_range(uint8_t min, uint8_t max) {
    // Advance the LCG state
    rng_state = rng_state * 1664525u + 1013904223u;
    // Take upper 16 bits, map to [min, max]
    return min + (uint8_t)((rng_state >> 16) % (max - min + 1));
}

// -------------------------------------------------------
// ABILITY TABLE
// The three hacking tools available to V0IDER.
// -------------------------------------------------------
static const Ability ABILITY_TABLE[ABILITY_COUNT] = {
    [0] = {
        .name         = "ICE Breaker",
        .desc         = "Bypass defense",
        .damage_min   = 8,
        .damage_max   = 14,
        .energy_cost  = 2,
        .applies_stun = false,
        .bypasses_def = true,    // ignores enemy.defense completely
    },
    [1] = {
        .name         = "EMP Burst",
        .desc         = "Stun 1 turn",
        .damage_min   = 4,
        .damage_max   = 8,
        .energy_cost  = 3,
        .applies_stun = true,    // enemy skips their next attack
        .bypasses_def = false,
    },
    [2] = {
        .name         = "Neural Spike",
        .desc         = "Max damage",
        .damage_min   = 12,
        .damage_max   = 20,
        .energy_cost  = 5,
        .applies_stun = false,
        .bypasses_def = false,
    },
};

// -------------------------------------------------------
// ENEMY TEMPLATES
// Base stats for each enemy type.
// combat_init() copies the right template into CombatState.
// portrait_data = NULL until Milestone 10 (XBM pixel art).
// -------------------------------------------------------
static const Enemy ENEMY_TEMPLATES[EnemyCount] = {
    [EnemyCorpDroid] = {
        .name        = "Corp Droid",
        .hp          = 40,
        .hp_max      = 40,
        .attack_min  = 5,
        .attack_max  = 9,
        .defense     = 2,    // blocks 2 damage per non-ICE hit
        .portrait_data = NULL,
        .portrait_w    = 0,
        .portrait_h    = 0,
    },
    [EnemySurvDrone] = {
        .name        = "Surv. Drone",
        .hp          = 25,
        .hp_max      = 25,
        .attack_min  = 7,
        .attack_max  = 12,
        .defense     = 0,    // glass cannon — no armor
        .portrait_data = NULL,
        .portrait_w    = 0,
        .portrait_h    = 0,
    },
    [EnemySecSentry] = {
        .name        = "Sec. Sentry",
        .hp          = 60,
        .hp_max      = 60,
        .attack_min  = 4,
        .attack_max  = 7,
        .defense     = 5,    // heavy armor — ICE Breaker mandatory
        .portrait_data = NULL,
        .portrait_w    = 0,
        .portrait_h    = 0,
    },
};

// ============================================================
// PUBLIC API
// ============================================================

const Ability* combat_get_ability(uint8_t idx) {
    if(idx >= ABILITY_COUNT) return &ABILITY_TABLE[0];
    return &ABILITY_TABLE[idx];
}

// -------------------------------------------------------
// COMBAT INIT
// Copies the enemy template into the live CombatState
// and resets all per-fight state.
// -------------------------------------------------------
void combat_init(CombatState* cs, EnemyType type) {
    // Safety clamp
    if(type >= EnemyCount) type = EnemyCorpDroid;

    // Zero out the entire combat state first
    memset(cs, 0, sizeof(CombatState));

    // Copy the template into the live enemy slot
    // C LESSON: struct assignment — you can copy entire structs
    // with a single = just like copying an int
    cs->enemy           = ENEMY_TEMPLATES[type];
    cs->phase           = CombatPhasePlayerTurn;
    cs->selected_ability = 0;
    cs->turn_count       = 0;
    cs->player_fled      = false;

    // Set the opening log line
    strncpy(cs->log_line, "Choose your attack!", sizeof(cs->log_line) - 1);
}

// -------------------------------------------------------
// PLAYER ATTACK
// -------------------------------------------------------
// C LESSON 13: Integer arithmetic for damage
// We subtract defense AFTER rolling damage.
// We use a max(1, ...) pattern to guarantee at least 1 damage
// so the fight always progresses.
// -------------------------------------------------------
int8_t combat_player_attack(CombatState* cs, Player* p, uint8_t ability_idx) {
    if(ability_idx >= ABILITY_COUNT) return 0;

    const Ability* ability = &ABILITY_TABLE[ability_idx];

    // Check energy
    if(p->energy < ability->energy_cost) {
        strncpy(cs->log_line, "NOT ENOUGH ENERGY!", sizeof(cs->log_line) - 1);
        return 0;
    }

    // Deduct energy cost
    p->energy -= ability->energy_cost;

    // Roll damage
    int8_t dmg = (int8_t)rng_range(ability->damage_min, ability->damage_max);

    // Apply defense reduction (unless ability bypasses it)
    if(!ability->bypasses_def && cs->enemy.defense > 0) {
        dmg -= (int8_t)cs->enemy.defense;
        if(dmg < 1) dmg = 1;  // always deal at least 1
    }

    // Apply stun
    if(ability->applies_stun) {
        cs->enemy.is_stunned = true;
    }

    // Apply damage to enemy HP
    if(dmg >= cs->enemy.hp) {
        cs->enemy.hp = 0;
    } else {
        cs->enemy.hp -= (uint8_t)dmg;
    }

    cs->last_player_dmg = dmg;

    // Build log line: "ICE Breaker: 11 DMG"
    // snprintf writes a formatted string into a fixed buffer safely.
    // %s = string, %d = integer
    if(ability->applies_stun) {
        snprintf(cs->log_line, sizeof(cs->log_line),
                 "%s: %d DMG+STUN", ability->name, (int)dmg);
    } else {
        snprintf(cs->log_line, sizeof(cs->log_line),
                 "%s: %d DMG", ability->name, (int)dmg);
    }

    cs->turn_count++;
    cs->phase = CombatPhaseEnemyTurn;
    return dmg;
}

// -------------------------------------------------------
// ENEMY ATTACK
// -------------------------------------------------------
int8_t combat_enemy_attack(CombatState* cs, Player* p) {
    // Check stun — stunned enemies skip their turn
    if(cs->enemy.is_stunned) {
        cs->enemy.is_stunned = false;
        strncpy(cs->log_line, "Enemy is STUNNED!", sizeof(cs->log_line) - 1);
        cs->last_enemy_dmg = 0;
        cs->phase = CombatPhasePlayerTurn;
        return 0;
    }

    // Roll damage
    int8_t dmg = (int8_t)rng_range(cs->enemy.attack_min, cs->enemy.attack_max);

    // Apply to player HP
    if(dmg >= p->hp) {
        p->hp = 0;
    } else {
        p->hp -= (uint8_t)dmg;
    }

    cs->last_enemy_dmg = dmg;

    snprintf(cs->log_line, sizeof(cs->log_line),
             "%s: %d DMG", cs->enemy.name, (int)dmg);

    cs->phase = CombatPhasePlayerTurn;
    return dmg;
}

// -------------------------------------------------------
// ENERGY REGENERATION
// Called at the start of every player turn.
// -------------------------------------------------------
void combat_regen_energy(Player* p) {
    if(p->energy < p->energy_max) {
        p->energy++;
    }
}

// -------------------------------------------------------
// CHECK WIN / LOSS CONDITIONS
// -------------------------------------------------------
void combat_check_result(CombatState* cs, const Player* p) {
    if(cs->enemy.hp == 0) {
        cs->phase = CombatPhaseVictory;
        strncpy(cs->log_line, "ENEMY FLATLINED!", sizeof(cs->log_line) - 1);
    } else if(p->hp == 0) {
        cs->phase = CombatPhaseDefeat;
        strncpy(cs->log_line, "YOU ARE FLATLINED!", sizeof(cs->log_line) - 1);
    }
}
