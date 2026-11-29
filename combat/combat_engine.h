// combat_engine.h — Combat system API
#pragma once
#include "../game_state.h"

// Get a read-only pointer to an ability by index (0-2)
const Ability* combat_get_ability(uint8_t ability_idx);

// Spawn a fresh enemy from the template table into CombatState
void combat_init(CombatState* cs, EnemyType type);

// Execute the player's chosen ability.
// Returns damage dealt (0 if not enough energy).
int8_t combat_player_attack(CombatState* cs, Player* p, uint8_t ability_idx);

// Execute the enemy's turn.
// Returns damage dealt (0 if stunned).
int8_t combat_enemy_attack(CombatState* cs, Player* p);

// Regenerate 1 energy at the start of the player's turn (max = energy_max)
void combat_regen_energy(Player* p);

// Check HP — sets cs->phase to Victory or Defeat if applicable
void combat_check_result(CombatState* cs, const Player* p);
