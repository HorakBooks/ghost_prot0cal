// badusb_inject.c — USB HID keyboard injection (BadUSB)
//
// ============================================================
// HOW "TYPING BY ITSELF" WORKS
// ============================================================
// A USB keyboard tells the computer "key X is down" then "key X
// is up." That's all typing is. The Flipper can speak that same
// USB language: we switch its USB personality to a keyboard
// (usb_hid), then press/release keycodes for each character.
//
// The firmware ships a ready-made ASCII->keycode table,
// hid_asciimap[], where each entry is a keycode in the low byte
// plus modifier bits (like Shift) in the high byte — exactly the
// format furi_hal_hid_kb_press() wants. So typing 'A' is just:
// look up hid_asciimap['A'], press it, release it.
// ============================================================

#include "badusb_inject.h"
#include <furi.h>
#include <furi_hal_usb.h>
#include <furi_hal_usb_hid.h>

// ---- THE INTEL THE DATA CARD CARRIES (edit freely) -------------
#define BADUSB_CLUE                        \
    "DECRYPTING DATA CARD...\n"            \
    "> Subject: AUGNET core, floor 9\n"    \
    "> Vault cipher rotates hourly\n"      \
    "> Insider contact: \"MERIDIAN\"\n"    \
    "> Do not trust ZER0-K's timeline\n"
// ----------------------------------------------------------------

// Remember what the USB was doing before we hijacked it (normally
// the CDC serial link) so we can hand it back on exit.
static FuriHalUsbInterface* usb_mode_prev = NULL;

void badusb_inject_begin(void) {
    if(usb_mode_prev != NULL) return;  // already in keyboard mode

    usb_mode_prev = furi_hal_usb_get_config();
    furi_hal_usb_unlock();
    furi_hal_usb_set_config(&usb_hid, NULL);

    // Give the host a moment to enumerate the new "keyboard"
    // before we start hammering keys at it.
    furi_delay_ms(500);
}

void badusb_inject_type(const char* text) {
    for(const char* c = text; *c != '\0'; c++) {
        uint16_t keycode = hid_asciimap[(uint8_t)*c & 0x7F];
        if((keycode & 0xFF) == HID_KEYBOARD_NONE) continue;  // no key for this char

        furi_hal_hid_kb_press(keycode);
        furi_delay_ms(4);
        furi_hal_hid_kb_release(keycode);
        furi_delay_ms(4);
    }
    furi_hal_hid_kb_release_all();
}

void badusb_inject_end(void) {
    if(usb_mode_prev == NULL) return;  // never started

    furi_hal_usb_set_config(usb_mode_prev, NULL);
    usb_mode_prev = NULL;
}

const char* badusb_inject_clue(void) {
    return BADUSB_CLUE;
}
