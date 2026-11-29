// scanner_subghz.h — Sub-GHz scanner wrapper
//
// STATUS: Milestone 8 (stub)
// Listens at 433.92 MHz (most common key fob frequency).
// Any RF pulse sets ScanStatusSuccess on the ScanResult.
#pragma once
#include "../game_state.h"

void scanner_subghz_start(ScanResult* result, void* event_queue);
void scanner_subghz_stop(void);
