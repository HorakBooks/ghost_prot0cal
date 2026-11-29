// scanner_nfc.c — NFC scanner implementation
//
// STATUS: Milestone 7 (stub)
//
// Uses: #include <nfc/nfc_scanner.h>
// requires=["gui", "nfc"] in application.fam
//
// Pattern:
//   nfc_scanner_alloc() → nfc_scanner_start(scanner, nfc_cb, ctx)
//   In nfc_cb: if event.type == NfcScannerEventTypeDetected → queue success event
//   nfc_scanner_stop() → nfc_scanner_free()
//
// The scene_scan.c reads pending_scan.status each frame.
// When it sees ScanStatusSuccess, it stops the scanner and
// transitions to scene_scan_result.c.

#include "scanner_nfc.h"

// TODO(Milestone 7): implement NFC scanner
