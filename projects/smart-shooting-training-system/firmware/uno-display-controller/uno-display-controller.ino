/**
 * @file    uno-display-controller.ino
 * @project Smart Shooting Training System — UNO Display Controller
 * @target  Arduino UNO R3-compatible (ATmega328P, 16 MHz, 5 V)
 * @brief   Integrated UNO-side prototype: 6-screen dark-themed 320x240 TFT UI,
 *          debounced resistive touch input (gated until calibrated), and
 *          non-blocking NRF24L01 telemetry transmitter (TX-only).
 *
 * MODULES:
 *   app_config.h       : Pins, RF24 settings, telemetry packet, theme, state
 *   display_ui.{h,cpp} : 6 screens, partial live redraws, press feedback
 *   touch_input.{h,cpp}: Auto-detect touch pins, safe pin restore, debouncing
 *   rf_tx.{h,cpp}      : RF24 TX-only wrapper, Auto-ACK tracking, non-fatal init
 *   TouchScreen_kbv.*  : Local helper from MCUFRIEND_kbv example (MIT)
 *
 * SAFETY SCOPE:
 * - UNO-side display + touch + demo wireless telemetry transmitter ONLY.
 * - No receiver, relay, firearm control, shooting authorization, or
 *   safety-critical range lighting logic is implemented.
 *
 * Serial Baud Rate : 115200
 * Dependencies     : MCUFRIEND_kbv (3.0.0-Release), Adafruit GFX (2.0.1),
 *                    RF24 (1.6.2), SPI (built-in)
 */

#include <Arduino.h>
#include "app_config.h"
#include "display_ui.h"
#include "touch_input.h"
#include "rf_tx.h"

namespace {

AppState g_state = {
    ScreenId::HOME,          // screen
    ScreenId::HOME,          // prevScreen
    0U,                      // rawDisplayId
    0U,                      // activeDisplayId
    0U,                      // errorCount
    true,                    // screenDirty
    false,                   // statsDirty
    {false, 0UL, 0UL, 0UL, 0U, RfLastResult::NONE},
    {0U, 1U, SessionState::IDLE, 0UL, 0UL},
    {false, false, 0U, 0U, 0U, 0U, 0, 0, 0, -1, -1}
};

void updateDemoSessionTimer(uint32_t nowMs) {
  if (g_state.session.state != SessionState::RUNNING) {
    return;
  }
  if (nowMs - g_state.session.lastTickMs >= 1000UL) {
    g_state.session.lastTickMs += 1000UL;
    g_state.session.elapsedSec++;
  }
}

void printBootBanner() {
  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System"));
  Serial.println(F("App   : " CONTROLLER_NAME_STR " (" FW_VERSION_STR ")"));
  Serial.println(F("Scope : UNO TFT + Touch + NRF24L01 TX ONLY"));
  Serial.println(F("Safety: DEMO ONLY - no firearm or range control"));
  Serial.println(F("=================================================="));
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial if built on a non-UNO target later.
  }

  printBootBanner();

  // 1. Initialize TFT display (verified readID + 0x9341 fallback)
  DisplayUi::beginTft(g_state);

  // 2. Detect/init resistive touch pins, then re-init TFT because probing
  //    alters shared LCD/touch pin modes.
  TouchInput::begin(g_state);
#if TOUCH_AUTO_DETECT_PINS
  DisplayUi::beginTft(g_state);
#endif

  // 3. Initialize NRF24L01 transmitter independently (non-fatal on failure)
  RfTx::begin(g_state);

  // 4. Render initial Home Dashboard
  g_state.screenDirty = true;
  DisplayUi::renderIfDirty(g_state);
}

void loop() {
  const uint32_t nowMs = millis();

  // Poll touch input (non-blocking, debounced one-shot tap)
  bool down = false;
  bool tap  = false;
  int16_t px = -1;
  int16_t py = -1;
  TouchInput::poll(g_state, nowMs, down, tap, px, py);

  if (down) {
    DisplayUi::handleHold(g_state, px, py);
  }
  if (tap) {
    if (DisplayUi::handleTap(g_state, px, py)) {
      // User tapped RETRY on Wireless screen
      RfTx::begin(g_state);
      g_state.screenDirty = true;
    }
  }

  // Advance local demo session timer & periodic NRF24L01 TX
  updateDemoSessionTimer(nowMs);
  RfTx::update(g_state, nowMs);

  // Draw full screen on navigation or partial live field updates
  DisplayUi::renderIfDirty(g_state);
  DisplayUi::refreshLiveFields(g_state, nowMs);
}
