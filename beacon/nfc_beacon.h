// nfc_beacon.h — Emulate an NFC tag that opens a URL on a phone
//
// The player's "signal chip" makes the Flipper pretend to be a
// blank NFC sticker (an NTAG213) carrying a single NDEF record:
// a website URL. Tap a phone to the Flipper and the phone offers
// to open that URL — no app, no pairing, just standard NFC.
//
// This is the mirror image of scanner_ir/scanner_nfc: those make
// the Flipper a READER (poller); this makes it a TAG (listener).
#pragma once

// Start emulating the URL tag. Safe to call when already running
// (it does nothing). The URL is configured in nfc_beacon.c.
void nfc_beacon_start(void);

// Stop emulating and release the NFC hardware. Safe to call when
// not running.
void nfc_beacon_stop(void);

// The website the chip broadcasts, for display on screen.
const char* nfc_beacon_url(void);
