/**
 * @file    tft-identification-test.ino
 * @project Smart Shooting Training System (Phase 1: TFT Display Identification)
 * @target  Arduino UNO R3-compatible (ATmega328P, 16 MHz, 5 V)
 * @brief   Reads the TFT LCD controller ID via MCUFRIEND_kbv::readID() over
 *          Serial (115200 baud). Only initializes the display and runs color /
 *          text test screens if the detected ID is confirmed to be 0x9341.
 *
 * NOTE ON SKETCH LOCATION:
 * Placed in its own sibling folder (firmware/tft-identification-test/) instead
 * of inside firmware/tft-controller-test/ because Arduino IDE / arduino-cli
 * concatenate all .ino files in the same folder, which would break the
 * original tft-controller-test.ino diagnostic sketch with duplicate setup()/loop().
 *
 * DEFAULT MCUFRIEND_kbv UNO PIN MAPPING ASSUMPTION (verify against PCB!):
 *   LCD_D0 -> D8   (PB0)     LCD_RD  -> A0 (PC0)
 *   LCD_D1 -> D9   (PB1)     LCD_WR  -> A1 (PC1)
 *   LCD_D2 -> D2   (PD2)     LCD_RS  -> A2 (PC2)
 *   LCD_D3 -> D3   (PD3)     LCD_CS  -> A3 (PC3)
 *   LCD_D4 -> D4   (PD4)     LCD_RST -> A4 (PC4)
 *   LCD_D5 -> D5   (PD5)
 *   LCD_D6 -> D6   (PD6)     SD_SS   -> D10 (kept HIGH / deselected)
 *   LCD_D7 -> D7   (PD7)     SD_DI   -> D11 (MOSI)
 *                            SD_DO   -> D12 (MISO)
 *                            SD_SCK  -> D13 (SCK)
 *
 * SAFETY SCOPE:
 * - Benchtop display-only experiment.
 * - All range-control, firearm, signalling, and safety-control logic disabled.
 *
 * Serial Baud Rate : 115200
 * Dependencies     : MCUFRIEND_kbv (3.0.0-Release), Adafruit GFX Library (2.0.1)
 */

#include <Arduino.h>
#include <MCUFRIEND_kbv.h>

namespace {

constexpr uint32_t SERIAL_BAUD_RATE       = 115200UL;
constexpr uint32_t STEP_INTERVAL_MS       = 2500UL;
constexpr uint32_t HEARTBEAT_INTERVAL_MS  = 5000UL;
constexpr uint8_t  SD_SS_PIN              = 10U;
constexpr uint16_t EXPECTED_ILI9341_ID    = 0x9341U;

// RGB565 color definitions (no dependency on non-standard color macros)
constexpr uint16_t COLOR_BLACK = 0x0000U;
constexpr uint16_t COLOR_WHITE = 0xFFFFU;
constexpr uint16_t COLOR_RED   = 0xF800U;
constexpr uint16_t COLOR_GREEN = 0x07E0U;
constexpr uint16_t COLOR_BLUE  = 0x001FU;

enum class TestPhase : uint8_t {
  INFO_SCREEN = 0,
  FILL_RED,
  FILL_GREEN,
  FILL_BLUE,
  FILL_WHITE,
  FILL_BLACK,
  PHASE_COUNT
};

MCUFRIEND_kbv g_tft;
uint16_t      g_detectedId    = 0x0000U;
bool          g_isIli9341     = false;
TestPhase     g_phase         = TestPhase::INFO_SCREEN;
uint32_t      g_lastStepMs    = 0UL;
uint32_t      g_lastReportMs  = 0UL;

void printHex16(uint16_t value) {
  Serial.print(F("0x"));
  if (value < 0x1000U) Serial.print('0');
  if (value < 0x0100U) Serial.print('0');
  if (value < 0x0010U) Serial.print('0');
  Serial.print(value, HEX);
}

void drawInfoScreen() {
  g_tft.fillScreen(COLOR_BLACK);
  g_tft.setTextWrap(false);

  // Header border
  g_tft.drawRect(4, 4, g_tft.width() - 8, g_tft.height() - 8, COLOR_WHITE);

  g_tft.setTextColor(COLOR_WHITE, COLOR_BLACK);
  g_tft.setTextSize(2);
  g_tft.setCursor(20, 40);
  g_tft.println(F("SMART SHOOTING SYSTEM"));

  g_tft.setTextColor(COLOR_GREEN, COLOR_BLACK);
  g_tft.setTextSize(2);
  g_tft.setCursor(55, 95);
  g_tft.println(F("TFT DISPLAY TEST"));

  g_tft.setTextColor(COLOR_WHITE, COLOR_BLACK);
  g_tft.setTextSize(2);
  g_tft.setCursor(40, 150);
  g_tft.println(F("Controller: ILI9341"));

  g_tft.setTextSize(1);
  g_tft.setCursor(40, 195);
  g_tft.println(F("Mode: Benchtop display-only test"));
}

void runTestPhase(TestPhase phase) {
  switch (phase) {
    case TestPhase::INFO_SCREEN:
      Serial.println(F("[DISPLAY] Showing INFO screen"));
      drawInfoScreen();
      break;
    case TestPhase::FILL_RED:
      Serial.println(F("[DISPLAY] Color test: RED"));
      g_tft.fillScreen(COLOR_RED);
      break;
    case TestPhase::FILL_GREEN:
      Serial.println(F("[DISPLAY] Color test: GREEN"));
      g_tft.fillScreen(COLOR_GREEN);
      break;
    case TestPhase::FILL_BLUE:
      Serial.println(F("[DISPLAY] Color test: BLUE"));
      g_tft.fillScreen(COLOR_BLUE);
      break;
    case TestPhase::FILL_WHITE:
      Serial.println(F("[DISPLAY] Color test: WHITE"));
      g_tft.fillScreen(COLOR_WHITE);
      break;
    case TestPhase::FILL_BLACK:
      Serial.println(F("[DISPLAY] Color test: BLACK"));
      g_tft.fillScreen(COLOR_BLACK);
      break;
    default:
      break;
  }
}

void reportIdSummary() {
  Serial.print(F("Detected Controller ID : "));
  printHex16(g_detectedId);
  Serial.println();

  if (g_isIli9341) {
    Serial.println(F("Result                 : Matched ILI9341 (0x9341)."));
    Serial.println(F("Action                 : Running display & color tests."));
  } else if (g_detectedId == 0xD3D3U) {
    Serial.println(F("Result                 : 0xD3D3 (write-only shield or read failure)."));
    Serial.println(F("Action                 : NOT labelled ILI9341. Verify LCD_RD / seating."));
  } else {
    Serial.println(F("Result                 : Unmatched controller ID (NOT ILI9341)."));
    Serial.println(F("Action                 : Display init skipped to avoid wrong driver."));
  }
}

}  // namespace

void setup() {
  // Keep SD card chip-select deselected (HIGH) to avoid SPI line contention
  // if a card is inserted in the shield slot.
  pinMode(SD_SS_PIN, OUTPUT);
  digitalWrite(SD_SS_PIN, HIGH);

  Serial.begin(SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial if built on a non-UNO board later.
  }

  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System"));
  Serial.println(F("Sketch : tft-identification-test (Phase 1)"));
  Serial.println(F("Mode   : Benchtop display-only ID test"));
  Serial.println(F("Range  : DISABLED (no range/safety hardware IO)"));
  Serial.println(F("--------------------------------------------------"));

  g_detectedId = g_tft.readID();
  g_isIli9341  = (g_detectedId == EXPECTED_ILI9341_ID);

  reportIdSummary();
  Serial.println(F("=================================================="));

  if (g_isIli9341) {
    g_tft.begin(g_detectedId);
    g_tft.setRotation(1);  // Landscape orientation (320 x 240 on ILI9341)
    g_phase = TestPhase::INFO_SCREEN;
    runTestPhase(g_phase);
  }

  const uint32_t nowMs = millis();
  g_lastStepMs   = nowMs;
  g_lastReportMs = nowMs;
}

void loop() {
  const uint32_t nowMs = millis();

  if (g_isIli9341) {
    if (nowMs - g_lastStepMs >= STEP_INTERVAL_MS) {
      g_lastStepMs = nowMs;
      const uint8_t nextIndex =
          (static_cast<uint8_t>(g_phase) + 1U) % static_cast<uint8_t>(TestPhase::PHASE_COUNT);
      g_phase = static_cast<TestPhase>(nextIndex);
      runTestPhase(g_phase);
    }
  } else {
    if (nowMs - g_lastReportMs >= HEARTBEAT_INTERVAL_MS) {
      g_lastReportMs = nowMs;
      Serial.print(F("[HEARTBEAT] Non-ILI9341 ID="));
      printHex16(g_detectedId);
      Serial.println(F(" status=AWAITING_DRIVER_SELECTION"));
    }
  }
}
