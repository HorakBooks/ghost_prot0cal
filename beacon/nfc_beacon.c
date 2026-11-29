// nfc_beacon.c — NFC URL tag emulation (NTAG213 + NDEF URI record)
//
// ============================================================
// HOW A PHONE "OPENS A WEBSITE" FROM AN NFC TAP
// ============================================================
// NFC tags store data in NDEF format (NFC Data Exchange Format).
// A phone that reads a tag whose NDEF holds a "URI record" will
// offer to open that URL. We don't need a real tag — the Flipper
// can EMULATE one. We hand the NFC stack a fully-formed NTAG213
// memory image with our URL baked in, tell it to act as a
// listener (a tag), and any phone that taps it reads the URL.
//
// The memory image is just bytes in pages of 4:
//   page 0-2 : UID + check bytes (set by mf_ultralight_set_uid)
//   page 3   : Capability Container — "this tag holds NDEF"
//   page 4+  : the NDEF message TLV containing the URI record
// ============================================================

#include "nfc_beacon.h"
#include <furi.h>
#include <string.h>
#include <nfc/nfc.h>
#include <nfc/nfc_listener.h>
#include <nfc/protocols/mf_ultralight/mf_ultralight.h>

// ---- CONFIGURE THE DESTINATION HERE ----------------------------
// The URL is split into a one-byte "prefix code" + the rest, which
// is how NDEF compresses common schemes. 0x01 means "http://www.".
//   0x01 = http://www.    0x02 = https://www.
//   0x03 = http://        0x04 = https://
#define BEACON_URI_PREFIX 0x01
#define BEACON_URL_BODY   "horakbooks.com"
#define BEACON_URL_SHOWN  "http://www.horakbooks.com"
// ----------------------------------------------------------------

static Nfc*             beacon_nfc      = NULL;
static NfcListener*     beacon_listener = NULL;
static MfUltralightData* beacon_data    = NULL;

// The listener fires events (e.g. auth attempts) on its own thread.
// We don't need any of them — emulation happens automatically — so
// we just tell it to keep going.
static NfcCommand beacon_listener_callback(NfcGenericEvent event, void* context) {
    UNUSED(event);
    UNUSED(context);
    return NfcCommandContinue;
}

// Write the NDEF URI record into user memory (pages 4+).
static void beacon_write_url(MfUltralightData* data) {
    size_t  url_len     = strlen(BEACON_URL_BODY);
    uint8_t payload_len = (uint8_t)(1 + url_len);      // prefix byte + url text
    uint8_t ndef_len    = (uint8_t)(4 + payload_len);  // D1 01 PL 55 + payload

    // NTAG213 user memory is 144 bytes = 36 pages (pages 4..39).
    uint8_t buf[144];
    memset(buf, 0, sizeof(buf));

    size_t n = 0;
    buf[n++] = 0x03;         // TLV tag: NDEF message
    buf[n++] = ndef_len;     // TLV length
    buf[n++] = 0xD1;         // NDEF header: MB|ME|SR, TNF=NFC Well Known
    buf[n++] = 0x01;         // type length (1 byte: 'U')
    buf[n++] = payload_len;  // payload length
    buf[n++] = 0x55;         // record type 'U' = URI
    buf[n++] = BEACON_URI_PREFIX;
    memcpy(&buf[n], BEACON_URL_BODY, url_len);
    n += url_len;
    buf[n++] = 0xFE;         // TLV terminator

    // Fan the flat buffer out into 4-byte pages, starting at page 4.
    for(size_t i = 0; i < sizeof(buf); i += 4) {
        uint16_t page = (uint16_t)(4 + i / 4);
        if(page >= data->pages_total) break;
        memcpy(data->page[page].data, &buf[i], 4);
    }
}

static MfUltralightData* beacon_build_tag(void) {
    MfUltralightData* data = mf_ultralight_alloc();

    mf_ultralight_reset(data);
    data->type        = MfUltralightTypeNTAG213;
    data->pages_total = mf_ultralight_get_pages_total(MfUltralightTypeNTAG213);
    data->pages_read  = data->pages_total;

    // A 7-byte UID beginning with 0x04 (NXP's manufacturer code) —
    // this writes pages 0-2 including the BCC check bytes for us.
    const uint8_t uid[7] = {0x04, 0x47, 0x48, 0x4f, 0x53, 0x54, 0x21};
    mf_ultralight_set_uid(data, uid, sizeof(uid));

    // Present as a standard NTAG so phones apply the right timing.
    if(data->iso14443_3a_data != NULL) {
        data->iso14443_3a_data->atqa[0] = 0x44;
        data->iso14443_3a_data->atqa[1] = 0x00;
        data->iso14443_3a_data->sak     = 0x00;
    }

    // Page 3: Capability Container — declares NDEF, 144 bytes usable.
    data->page[3].data[0] = 0xE1;  // NDEF magic number
    data->page[3].data[1] = 0x10;  // version 1.0
    data->page[3].data[2] = 0x12;  // memory size / 8  (0x12 * 8 = 144)
    data->page[3].data[3] = 0x00;  // read/write access

    beacon_write_url(data);
    return data;
}

void nfc_beacon_start(void) {
    if(beacon_listener != NULL) return;  // already emulating

    beacon_data = beacon_build_tag();

    beacon_nfc      = nfc_alloc();
    beacon_listener = nfc_listener_alloc(beacon_nfc, NfcProtocolMfUltralight, beacon_data);
    nfc_listener_start(beacon_listener, beacon_listener_callback, NULL);
}

void nfc_beacon_stop(void) {
    if(beacon_listener != NULL) {
        nfc_listener_stop(beacon_listener);
        nfc_listener_free(beacon_listener);
        beacon_listener = NULL;
    }
    if(beacon_nfc != NULL) {
        nfc_free(beacon_nfc);
        beacon_nfc = NULL;
    }
    if(beacon_data != NULL) {
        mf_ultralight_free(beacon_data);
        beacon_data = NULL;
    }
}

const char* nfc_beacon_url(void) {
    return BEACON_URL_SHOWN;
}
