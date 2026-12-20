/**
 * @file    smart-shooting-console.ino
 * @project Smart Shooting Training System
 * @target  Arduino UNO R3-compatible (ATmega328P, 5 V)
 * @brief   Initial application skeleton for simulated training-console output.
 *
 * CURRENT SCOPE:
 * - Display identification status placeholder (display driver is TBD).
 * - Non-blocking simulated training-console status emitted over USB Serial.
 * - Zero external library dependencies and zero unverified pin assumptions.
 *
 * EXPLICIT SAFETY BOUNDARY (DO NOT VIOLATE):
 * - No live-fire range controls.
 * - No firearm-related control mechanisms or actuation.
 * - No automatic shooting authorization or interlock logic.
 * - No safety-critical red/green range signals.
 *
 * Serial Baud Rate : 115200
 * Dependencies     : None (Arduino core only)
 */

#include <Arduino.h>

namespace {

constexpr uint32_t SERIAL_BAUD_RATE        = 115200UL;
constexpr uint32_t SIM_TICK_INTERVAL_MS    = 1000UL;
constexpr uint32_t DISPLAY_REFRESH_MS      = 2000UL;
constexpr uint8_t  SIM_LANE_NUMBER         = 1U;
constexpr uint16_t SIM_SESSION_DURATION_S  = 60U;

enum class ConsoleState : uint8_t {
  INIT = 0,
  IDLE_DEMO,
  RUNNING_SIMULATION,
  SUMMARY_SIMULATION
};

struct SimulatedConsoleData {
  ConsoleState state;
  uint8_t      laneId;
  uint16_t     elapsedSeconds;
  uint16_t     demoEventCount;
  bool         displayDirty;
};

SimulatedConsoleData g_console = {
    ConsoleState::INIT,
    SIM_LANE_NUMBER,
    0U,
    0U,
    true
};

uint32_t g_lastSimTickMs       = 0UL;
uint32_t g_lastDisplayRefreshMs = 0UL;

const __FlashStringHelper* stateToString(ConsoleState state) {
  switch (state) {
    case ConsoleState::INIT:
      return F("INIT");
    case ConsoleState::IDLE_DEMO:
      return F("IDLE_DEMO");
    case ConsoleState::RUNNING_SIMULATION:
      return F("RUNNING_SIM");
    case ConsoleState::SUMMARY_SIMULATION:
      return F("SUMMARY_SIM");
    default:
      return F("UNKNOWN");
  }
}

void initDisplayStub() {
  // Display initialization will be implemented in a thin driver adapter
  // once SHD-001 controller IC, resolution, and pinout are verified.
  Serial.println(F("[DISPLAY] Stub initialized (hardware controller: TBD)."));
}

void renderConsoleStub(const SimulatedConsoleData& data) {
  // Replace with partial dirty-region TFT rendering calls in Phase 1.
  Serial.print(F("[SIM-CONSOLE] state="));
  Serial.print(stateToString(data.state));
  Serial.print(F(" lane="));
  Serial.print(data.laneId);
  Serial.print(F(" elapsed_s="));
  Serial.print(data.elapsedSeconds);
  Serial.print(F(" demo_events="));
  Serial.println(data.demoEventCount);
}

void updateSimulation() {
  switch (g_console.state) {
    case ConsoleState::INIT:
      g_console.state = ConsoleState::IDLE_DEMO;
      g_console.elapsedSeconds = 0U;
      g_console.displayDirty = true;
      break;

    case ConsoleState::IDLE_DEMO:
      // Wait briefly in demo idle before starting a simulated cycle.
      g_console.elapsedSeconds++;
      if (g_console.elapsedSeconds >= 5U) {
        g_console.state = ConsoleState::RUNNING_SIMULATION;
        g_console.elapsedSeconds = 0U;
        g_console.demoEventCount = 0U;
        g_console.displayDirty = true;
      }
      break;

    case ConsoleState::RUNNING_SIMULATION:
      g_console.elapsedSeconds++;
      // Pure software counter for UI rendering development only.
      if ((g_console.elapsedSeconds % 10U) == 0U) {
        g_console.demoEventCount++;
        g_console.displayDirty = true;
      }
      if (g_console.elapsedSeconds >= SIM_SESSION_DURATION_S) {
        g_console.state = ConsoleState::SUMMARY_SIMULATION;
        g_console.elapsedSeconds = 0U;
        g_console.displayDirty = true;
      }
      break;

    case ConsoleState::SUMMARY_SIMULATION:
      g_console.elapsedSeconds++;
      if (g_console.elapsedSeconds >= 5U) {
        g_console.state = ConsoleState::IDLE_DEMO;
        g_console.elapsedSeconds = 0U;
        g_console.displayDirty = true;
      }
      break;

    default:
      g_console.state = ConsoleState::IDLE_DEMO;
      g_console.displayDirty = true;
      break;
  }
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial if built on a non-UNO board in the future.
  }

  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System - Console Skeleton"));
  Serial.println(F("Mode    : SIMULATED CONSOLE ONLY (No range I/O)"));
  Serial.println(F("Display : TBD (Serial output stub active)"));
  Serial.println(F("=================================================="));

  initDisplayStub();
  updateSimulation();

  const uint32_t nowMs = millis();
  g_lastSimTickMs        = nowMs;
  g_lastDisplayRefreshMs = nowMs;
}

void loop() {
  const uint32_t nowMs = millis();

  if (nowMs - g_lastSimTickMs >= SIM_TICK_INTERVAL_MS) {
    g_lastSimTickMs = nowMs;
    updateSimulation();
  }

  if (g_console.displayDirty || (nowMs - g_lastDisplayRefreshMs >= DISPLAY_REFRESH_MS)) {
    g_lastDisplayRefreshMs = nowMs;
    g_console.displayDirty = false;
    renderConsoleStub(g_console);
  }
}
