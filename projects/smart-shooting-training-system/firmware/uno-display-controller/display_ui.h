/**
 * @file    display_ui.h
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   6-screen dark-themed 320x240 TFT UI renderer and touch hit-testing.
 */

#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H

#include "app_config.h"

namespace DisplayUi {

// Initializes MCUFRIEND_kbv TFT with the verified readID() + 0x9341 fallback.
void beginTft(AppState& state);

// Draws the currently selected screen completely when state.screenDirty is true.
void renderIfDirty(AppState& state);

// Redraws only live counters (uptime, session timer, TX/ACK stats) when changed.
void refreshLiveFields(AppState& state, uint32_t nowMs);

// Handles a debounced tap coordinate (triggers action + brief visual highlight).
// Returns true if a retry of NRF24L01 init was requested from the Wireless screen.
bool handleTap(AppState& state, int16_t px, int16_t py);

// Updates interactive crosshair box on the Diagnostics screen while held down.
void handleHold(AppState& state, int16_t px, int16_t py);

}  // namespace DisplayUi

#endif  // DISPLAY_UI_H
