// scanner_nfc.h — NFC scanner wrapper
//
// STATUS: Milestone 7 (stub)
// Wraps the Flipper NFC API into a simple "start/stop/did_detect" interface.
// Any NFC card tap sets ScanStatusSuccess on the ScanResult.
#pragma once
#include "../game_state.h"

// Allocate NFC scanner and start listening
void scanner_nfc_start(ScanResult* result, void* event_queue);

// Stop and free the NFC scanner
void scanner_nfc_stop(void);
