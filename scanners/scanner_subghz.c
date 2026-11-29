// scanner_subghz.c — Sub-GHz scanner implementation
//
// STATUS: Milestone 8 (stub)
//
// Uses: #include <furi_hal_subghz.h>
// requires=["gui", "subghz"] in application.fam
//
// Pattern:
//   furi_hal_subghz_set_frequency(433920000)
//   furi_hal_subghz_start_async_rx(subghz_rx_cb, ctx)
//   In subghz_rx_cb: LevelDuration received → queue success event
//   furi_hal_subghz_stop_async_rx()

#include "scanner_subghz.h"

// TODO(Milestone 8): implement Sub-GHz scanner
