// badusb_inject.h — Type text into a real computer over USB (BadUSB)
//
// When the player jacks the "data card" into their apartment
// terminal, the Flipper stops being a normal USB device and
// pretends to be a USB KEYBOARD. It then types the decrypted
// clue text into whatever text field the computer has focused —
// the intel appears on the player's real screen, hands-free.
//
// This is keystroke injection, NOT file transfer: the Flipper
// "types," it does not copy a file. So the fiction is "the card
// decrypts and the terminal fills with data," which is exactly
// what typing looks like.
#pragma once

// Switch USB into HID-keyboard mode. Remembers the previous USB
// mode so badusb_inject_end() can restore it. Safe to call twice.
void badusb_inject_begin(void);

// Type a string on the host as if on a keyboard. Newlines become
// Enter. Characters with no US-keyboard key are skipped. Blocks
// for roughly (length * 8ms). Call badusb_inject_begin() first.
void badusb_inject_type(const char* text);

// Restore the USB mode that was active before begin(). Safe to
// call even if begin() was never called.
void badusb_inject_end(void);

// The clue text the data card carries, for on-screen preview.
const char* badusb_inject_clue(void);
