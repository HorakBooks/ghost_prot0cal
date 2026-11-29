// scanner_ir.h — Infrared scanner wrapper
//
// STATUS: Milestone 9 (stub)
// Captures any IR signal received by the Flipper's IR receiver.
// Detects any protocol (NEC, RC5, Samsung32, etc.) or raw pulse.
#pragma once
#include "../game_state.h"

void scanner_ir_start(ScanResult* result, void* event_queue);
void scanner_ir_stop(void);
