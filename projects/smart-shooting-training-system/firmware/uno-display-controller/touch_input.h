/**
 * @file    touch_input.h
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   Resistive touch pin detection, pin restoration, and debounced
 *          press/release tracking.
 */

#ifndef TOUCH_INPUT_H
#define TOUCH_INPUT_H

#include "app_config.h"

namespace TouchInput {

// Detects/configures touch pins and populates state.touch metadata.
// Caller must re-initialize the TFT afterward when TOUCH_AUTO_DETECT_PINS == 1.
bool begin(AppState& state);

// Non-blocking poll. Sets outTap=true exactly once per debounced press edge.
// Sets outDown=true while finger/stylus is currently held down.
void poll(AppState& state, uint32_t nowMs, bool& outDown, bool& outTap,
          int16_t& outX, int16_t& outY);

}  // namespace TouchInput

#endif  // TOUCH_INPUT_H
