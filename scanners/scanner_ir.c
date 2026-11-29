// scanner_ir.c — Infrared scanner implementation
//
// ============================================================
// C LESSON: ASYNC HARDWARE + SHARED STATE
// ============================================================
// The Flipper firmware provides InfraredWorker: a background
// thread that listens on the IR receiver and calls US back when
// a signal arrives — any protocol (NEC, RC5, Samsung32...) or
// even unrecognized raw pulses. Any household remote works.
//
// The callback runs on the WORKER'S thread, not ours. Touching
// game state from another thread is dangerous — so the callback
// does the smallest possible thing: it flips one status field.
// The main loop polls that field on its 100ms tick and reacts
// from the safety of its own thread.
//
// This "flag from the interrupt, act in the loop" pattern is
// everywhere in embedded programming.
// ============================================================

#include "scanner_ir.h"
#include <furi.h>
#include <infrared_worker.h>

// One scanner instance for the whole app. 'static' = private to
// this file; nobody outside can touch the worker directly.
static InfraredWorker* ir_worker = NULL;

// Called by the worker thread whenever ANY IR signal is decoded.
static void ir_received_callback(void* context, InfraredWorkerSignal* signal) {
    UNUSED(signal);  // we don't care WHAT was pressed, only THAT it was
    ScanResult* result = (ScanResult*)context;
    if(result != NULL && result->status == ScanStatusPending) {
        result->status = ScanStatusSuccess;
    }
}

void scanner_ir_start(ScanResult* result, void* event_queue) {
    UNUSED(event_queue);  // main loop polls result->status instead
    if(ir_worker != NULL) return;  // already running — don't double-start

    result->status = ScanStatusPending;

    ir_worker = infrared_worker_alloc();
    infrared_worker_rx_set_received_signal_callback(ir_worker, ir_received_callback, result);
    infrared_worker_rx_start(ir_worker);
}

void scanner_ir_stop(void) {
    if(ir_worker == NULL) return;  // never started / already stopped

    infrared_worker_rx_stop(ir_worker);
    infrared_worker_free(ir_worker);
    ir_worker = NULL;
}
