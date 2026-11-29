// scene_scan.c — Hardware scan prompt (NFC / Sub-GHz / IR)
//
// STATUS: Milestone 7 (stub)
// This is one of the most unique scenes in the game.
// The player physically uses the Flipper's hardware to scan
// a real-world object. Any signal = story event triggered.
//
// Flow:
//   1. Enter: start the appropriate hardware scanner
//   2. Draw: show pulsing "Scanning..." animation + countdown
//   3. On signal detected: stop scanner, set story flag, go to scan_result
//   4. On Back / timeout: stop scanner, set ScanStatusSkipped/Timeout
//
// Each scanner uses a different API:
//   NFC    → nfc_scanner_start() callback (simplest)
//   SubGHz → furi_hal_subghz_start_async_rx() callback
//   IR     → infrared raw capture (most complex)
//
// C concepts introduced here:
//   - Async callbacks from hardware ISRs
//   - Countdown timer: (furi_get_tick() - scan_start_tick) / 1000
//   - Multiple scanner backends behind one scene interface

#include <furi.h>
#include <gui/gui.h>
#include "../game_state.h"

// TODO(Milestone 7): implement NFC scan
// TODO(Milestone 8): implement Sub-GHz scan
// TODO(Milestone 9): implement IR scan
