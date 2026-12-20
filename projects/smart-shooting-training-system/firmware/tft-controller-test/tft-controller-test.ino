/**
 * @file    tft-controller-test.ino
 * @project Smart Shooting Training System (Phase 0: Hardware Identification)
 * @target  Arduino UNO R3-compatible (ATmega328P, 5 V)
 * @brief   Isolated, controller-agnostic hardware diagnostic and gated
 *          TFT controller-identification harness.
 *
 * IMPORTANT HARDWARE SAFETY NOTE:
 * - The TFT LCD shield (SHD-001) controller IC, bus topology (8-bit parallel
 *   vs. SPI), voltage level shifting, SD CS pin, and pin mapping are NOT YET
 *   IDENTIFIED OR VERIFIED from PCB markings/photos.
 * - By default (TFT_BUS_MODE == TFT_BUS_UNVERIFIED), this sketch does NOT
 *   assume a display controller and does NOT drive ANY shield GPIO pins as
 *   outputs. This prevents bus contention or electrical stress on unknown
 *   3.3 V / shared SD-LCD lines.
 * - The gated bus probe branches below intentionally fail compilation unless
 *   TFT_PINOUT_VERIFIED is explicitly defined after physical inspection.
 *
 * SAFETY SCOPE:
 * - Non-safety-critical benchtop hardware bring-up diagnostics only.
 * - Does NOT activate external range equipment.
 * - Does NOT implement firearm control, range authorization, or
 *   safety-critical red/green range signals.
 *
 * Serial Baud Rate : 115200
 * Serial Commands  : 'i' = info, 'c' = conflict checklist, 'p' = probe status,
 *                    'h' or '?' = help
 * Dependencies     : None (Arduino AVR core only)
 */

#include <Arduino.h>

// -----------------------------------------------------------------------------
// Phase 0 Bus Selection Gate (DO NOT CHANGE UNTIL PCB INSPECTION IS COMPLETE)
// -----------------------------------------------------------------------------
#define TFT_BUS_UNVERIFIED     0
#define TFT_BUS_8BIT_PARALLEL  1  // Candidate A: UNO parallel TFT shield (TBD)
#define TFT_BUS_SPI            2  // Candidate B: UNO SPI TFT shield (TBD)

#ifndef TFT_BUS_MODE
#define TFT_BUS_MODE TFT_BUS_UNVERIFIED
#endif

// Uncomment ONLY after verifying SHD-001 PCB silkscreen, level shifting,
// and pin mapping in hardware/components.md and hardware/pin-mapping.md:
// #define TFT_PINOUT_VERIFIED

#if (TFT_BUS_MODE != TFT_BUS_UNVERIFIED) && !defined(TFT_PINOUT_VERIFIED)
#error "Refusing to drive TFT pins: verify SHD-001 pinout/level shifting first and define TFT_PINOUT_VERIFIED."
#endif

#if defined(__AVR__)
extern "C" {
extern int __heap_start;
extern int* __brkval;
}
#endif

namespace {

constexpr uint32_t SERIAL_BAUD_RATE      = 115200UL;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000UL;

uint32_t g_lastHeartbeatMs = 0UL;
uint32_t g_heartbeatCount  = 0UL;

int16_t getFreeSramBytes() {
#if defined(__AVR__)
  int stackTop;
  const int heapEnd = (__brkval == nullptr)
                          ? reinterpret_cast<int>(&__heap_start)
                          : reinterpret_cast<int>(__brkval);
  return static_cast<int16_t>(reinterpret_cast<int>(&stackTop) - heapEnd);
#else
  return -1;
#endif
}

const __FlashStringHelper* getBusModeName() {
#if TFT_BUS_MODE == TFT_BUS_UNVERIFIED
  return F("UNVERIFIED (GPIO locked, safe mode)");
#elif TFT_BUS_MODE == TFT_BUS_8BIT_PARALLEL
  return F("8-BIT PARALLEL (pending verified probe code)");
#elif TFT_BUS_MODE == TFT_BUS_SPI
  return F("SPI (pending verified probe code)");
#else
  return F("INVALID");
#endif
}

void printBoardMetadata() {
  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System"));
  Serial.println(F("Sketch   : tft-controller-test (Phase 0)"));
  Serial.println(F("Mode     : Diagnostics & Gated ID Harness"));
  Serial.println(F("--------------------------------------------------"));

#if defined(__AVR_ATmega328P__)
  Serial.println(F("MCU      : ATmega328P (AVR)"));
#else
  Serial.println(F("MCU      : Non-ATmega328P / Unverified target"));
#endif

  Serial.print(F("F_CPU    : "));
  Serial.print(F_CPU / 1000000UL);
  Serial.println(F(" MHz"));

#if defined(ARDUINO)
  Serial.print(F("Arduino  : "));
  Serial.println(ARDUINO);
#endif

#if defined(__AVR__)
  Serial.print(F("FreeSRAM : "));
  Serial.print(getFreeSramBytes());
  Serial.println(F(" bytes"));
#endif

  Serial.print(F("Bus Mode : "));
  Serial.println(getBusModeName());
  Serial.println(F("Display  : TBD (not yet confirmed by hardware test)"));
  Serial.println(F("SD Slot  : TBD (verify card format, CS pin & voltage)"));
  Serial.println(F("Range IO : DISABLED (benchtop diagnostics only)"));
  Serial.println(F("=================================================="));
}

void printHelp() {
  Serial.println();
  Serial.println(F("Serial Commands:"));
  Serial.println(F("  i     - Print board & firmware identification"));
  Serial.println(F("  p     - Print controller probe gate status"));
  Serial.println(F("  c     - Print LCD/SD conflict-check checklist"));
  Serial.println(F("  h / ? - Show this help"));
  Serial.println();
}

void printConflictChecklist() {
  Serial.println();
  Serial.println(F("SHD-001 Pre-Probe Verification & Conflict Checklist:"));
  Serial.println(F("  [ ] Top & bottom PCB photos saved in wiring-diagrams/"));
  Serial.println(F("  [ ] Silkscreen / model / controller markings recorded"));
  Serial.println(F("  [ ] Bus confirmed: 8-bit parallel vs. SPI"));
  Serial.println(F("  [ ] 5V->3.3V level shifting confirmed (e.g. 74HC245/LVC245)"));
  Serial.println(F("  [ ] Verify LCD pins vs. SD pins (D10-D13 / ICSP overlap)"));
  Serial.println(F("  [ ] Verify A4/A5 (I2C) and D0/D1 (UART) are not shorted"));
  Serial.println(F("  [ ] Confirm touch panel pins (if present)"));
  Serial.println(F("  [ ] Update hardware/components.md & pin-mapping.md"));
  Serial.println();
}

void printProbeGateStatus() {
  Serial.println();
#if TFT_BUS_MODE == TFT_BUS_UNVERIFIED
  Serial.println(F("[PROBE] LOCKED: TFT_BUS_MODE is TFT_BUS_UNVERIFIED."));
  Serial.println(F("[PROBE] No shield GPIO pins are configured or driven."));
  Serial.println(F("[PROBE] Controller ID remains TBD until verified test."));
#elif TFT_BUS_MODE == TFT_BUS_8BIT_PARALLEL
  Serial.println(F("[PROBE] 8-bit parallel mode selected."));
  Serial.println(F("[PROBE] Read-ID implementation pending verified pin map."));
#elif TFT_BUS_MODE == TFT_BUS_SPI
  Serial.println(F("[PROBE] SPI mode selected."));
  Serial.println(F("[PROBE] Read-ID implementation pending verified pin map."));
#endif
  Serial.println();
}

void runControllerIdProbe() {
#if TFT_BUS_MODE == TFT_BUS_UNVERIFIED
  Serial.println(F("[PROBE] Skipped (safe mode): bus & pinout are TBD."));
#elif TFT_BUS_MODE == TFT_BUS_8BIT_PARALLEL
  // Implement read-only register ID probe (or delegate to verified library
  // such as MCUFRIEND_kbv::readID()) ONLY after SHD-001 pinout, level
  // shifters, and SD CS isolation are confirmed.
  Serial.println(F("[PROBE] 8-bit parallel probe stub not yet populated."));
#elif TFT_BUS_MODE == TFT_BUS_SPI
  // Implement read-only SPI RDID (e.g., 0x04 / 0xD3) probe with SD_CS kept
  // deasserted (HIGH) ONLY after SHD-001 CS/DC/RST pins and 3.3 V level
  // shifting are confirmed.
  Serial.println(F("[PROBE] SPI probe stub not yet populated."));
#endif
}

void handleSerialCommand(char cmd) {
  switch (cmd) {
    case '\r':
    case '\n':
      break;
    case 'i':
    case 'I':
      printBoardMetadata();
      break;
    case 'p':
    case 'P':
      printProbeGateStatus();
      break;
    case 'c':
    case 'C':
      printConflictChecklist();
      break;
    case 'h':
    case 'H':
    case '?':
      printHelp();
      break;
    default:
      Serial.print(F("[CMD] Unknown command: '"));
      Serial.print(cmd);
      Serial.println(F("' (send '?' for help)"));
      break;
  }
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial if compiled on a non-UNO board later.
  }

  printBoardMetadata();
  printConflictChecklist();
  runControllerIdProbe();
  printHelp();

  g_lastHeartbeatMs = millis();
}

void loop() {
  while (Serial.available() > 0) {
    handleSerialCommand(static_cast<char>(Serial.read()));
  }

  const uint32_t nowMs = millis();
  if (nowMs - g_lastHeartbeatMs >= HEARTBEAT_INTERVAL_MS) {
    g_lastHeartbeatMs = nowMs;
    g_heartbeatCount++;

    Serial.print(F("[HEARTBEAT #"));
    Serial.print(g_heartbeatCount);
    Serial.print(F("] uptime_ms="));
    Serial.print(nowMs);
    Serial.print(F(" free_sram="));
    Serial.print(getFreeSramBytes());
    Serial.println(F(" bus=TBD controller=TBD status=WAITING_FOR_HW_ID"));
  }
}
