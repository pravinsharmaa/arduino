/**
 * @file    touch-controller-test.ino
 * @project Smart Shooting Training System (Phase 2: Resistive Touch Diagnostics)
 * @target  Arduino UNO R3-compatible (ATmega328P, 16 MHz, 5 V)
 * @brief   Auto-detects resistive touch-panel pins, runs a 4-corner calibration
 *          routine in landscape orientation (320x240), reports exact pin wiring
 *          and calibration constants over Serial (115200 baud), and enters a
 *          live crosshair diagnostic showing raw + calibrated coordinates.
 *
 * WHY AUTO-DETECTION:
 * - Red mcufriend-style UNO shields ship with multiple touch wirings
 *   (e.g. 6/7/A1/A2, 7/6/A2/A1, 8/9/A2/A3, etc.). This sketch does NOT assume
 *   XP=8, XM=A2, YP=A3, YM=9 blindly; it measures resistive continuity across
 *   A0..A4 and D2..D9 (same method as MCUFRIEND_kbv's diagnose_Touchpins).
 *
 * BUNDLED LOCAL HELPER:
 * - TouchScreen_kbv.h / TouchScreen_kbv.cpp copied unmodified from
 *   MCUFRIEND_kbv 3.0.0-Release examples/TouchScreen_Calibr_native (MIT License).
 *   No extra external library installation required.
 *
 * SAFETY SCOPE:
 * - Benchtop display + touch diagnostic only.
 * - All range-control, firearm, authorization, and safety-signal logic disabled.
 *
 * Serial Baud Rate : 115200
 * Serial Commands  : 'r' = restart calibration
 * Dependencies     : MCUFRIEND_kbv (3.0.0-Release), Adafruit GFX Library (2.0.1)
 */

#include <Arduino.h>
#include <MCUFRIEND_kbv.h>
#include "TouchScreen_kbv.h"

// -----------------------------------------------------------------------------
// Display & Touch Configuration
// -----------------------------------------------------------------------------
namespace Config {
constexpr uint32_t SERIAL_BAUD_RATE     = 115200UL;
constexpr uint8_t  SD_SS_PIN            = 10U;
constexpr uint16_t WRITE_ONLY_SENTINEL  = 0xD3D3U;
constexpr uint16_t FALLBACK_DRV_ID      = 0x9341U;
constexpr uint8_t  ROTATION             = 1U;       // Landscape (320 x 240)
constexpr int16_t  SCREEN_W             = 320;
constexpr int16_t  SCREEN_H             = 240;
constexpr int16_t  CAL_MARGIN           = 20;       // Crosshair inset from edges
constexpr int16_t  MIN_PRESSURE         = 150;      // Adjust if too/not sensitive
constexpr int16_t  MAX_PRESSURE         = 1000;
constexpr uint8_t  CAL_SAMPLE_COUNT     = 16U;
constexpr uint16_t RX_PLATE_OHMS        = 300U;
constexpr uint32_t SERIAL_LOG_PERIOD_MS = 120UL;
}  // namespace Config

// Theme palette (RGB565 — dark instrument theme, no red/green range signals)
namespace Color {
constexpr uint16_t BG      = 0x0841U;
constexpr uint16_t HEADER  = 0x08C4U;
constexpr uint16_t BORDER  = 0x328AU;
constexpr uint16_t ACCENT  = 0x05FFU;
constexpr uint16_t AMBER   = 0xFD20U;
constexpr uint16_t WHITE   = 0xFFFFU;
constexpr uint16_t MUTED   = 0xBDF7U;
constexpr uint16_t CROSS_ACTIVE = 0xFFE0U;
}  // namespace Color

namespace {

enum class Mode : uint8_t {
  ERROR_NO_TOUCH = 0,
  CALIBRATING,
  LIVE_TEST
};

struct CalPoint {
  int16_t screenX;
  int16_t screenY;
  int32_t rawX;
  int32_t rawY;
};

MCUFRIEND_kbv g_tft;
uint16_t      g_rawId      = 0x0000U;
uint16_t      g_activeDrv  = 0x0000U;

// Detected resistive touch pins (populated by diagnoseTouchPins)
uint8_t g_xp = 0U, g_xm = 0U, g_yp = 0U, g_ym = 0U;
uint8_t g_pairCount = 0U;
bool    g_pinsValid = false;

TouchScreen_kbv g_ts(0, 0, 0, 0, Config::RX_PLATE_OHMS);

// Calibration parameters computed in landscape (ROTATION = 1)
bool    g_calSwapXY = false;
int16_t g_tsLeft    = 0;
int16_t g_tsRight   = 0;
int16_t g_tsTop     = 0;
int16_t g_tsBottom  = 0;

CalPoint g_corners[4] = {
    {Config::CAL_MARGIN, Config::CAL_MARGIN, 0, 0},
    {Config::SCREEN_W - Config::CAL_MARGIN, Config::CAL_MARGIN, 0, 0},
    {Config::SCREEN_W - Config::CAL_MARGIN, Config::SCREEN_H - Config::CAL_MARGIN, 0, 0},
    {Config::CAL_MARGIN, Config::SCREEN_H - Config::CAL_MARGIN, 0, 0}
};

Mode     g_mode          = Mode::ERROR_NO_TOUCH;
uint8_t  g_calStep       = 0U;
bool     g_touchActive   = false;
int16_t  g_lastCrossX    = -1;
int16_t  g_lastCrossY    = -1;
uint32_t g_lastLogMs     = 0UL;

void printHex16(uint16_t v) {
  Serial.print(F("0x"));
  if (v < 0x1000U) Serial.print('0');
  if (v < 0x0100U) Serial.print('0');
  if (v < 0x0010U) Serial.print('0');
  Serial.print(v, HEX);
}

void printAnalogPin(uint8_t pin) {
  if (pin >= A0 && pin <= A5) {
    Serial.print('A');
    Serial.print(pin - A0);
  } else {
    Serial.print('D');
    Serial.print(pin);
  }
}

void initTft() {
  pinMode(Config::SD_SS_PIN, OUTPUT);
  digitalWrite(Config::SD_SS_PIN, HIGH);

  g_rawId     = g_tft.readID();
  g_activeDrv = (g_rawId == Config::WRITE_ONLY_SENTINEL) ? Config::FALLBACK_DRV_ID : g_rawId;

  g_tft.begin(g_activeDrv);
  g_tft.setRotation(Config::ROTATION);
  g_tft.setTextWrap(false);
}

// Restores TFT control pins shared with the resistive touch overlay.
void restoreTftPins() {
  pinMode(g_yp, OUTPUT);
  pinMode(g_xm, OUTPUT);
  digitalWrite(g_yp, HIGH);
  digitalWrite(g_xm, HIGH);
}

TSPoint_kbv sampleTouchRaw() {
  TSPoint_kbv p = g_ts.getPoint();
  restoreTftPins();
  return p;
}

bool isTouchPressed(TSPoint_kbv& outPoint) {
  outPoint = sampleTouchRaw();
  return (outPoint.z >= Config::MIN_PRESSURE && outPoint.z <= Config::MAX_PRESSURE);
}

// Measures resistive continuity across A0..A4 and D2..D9 (excluding UART D0/D1
// and SD SPI D10..D13) to locate the X and Y plate pin pairs without guessing.
bool diagnoseTouchPins() {
  uint8_t  aPins[2] = {0, 0};
  uint8_t  dPins[2] = {0, 0};
  uint16_t vals[2]  = {0, 0};
  g_pairCount = 0U;

  Serial.println(F("[TOUCH-DIAG] Scanning A0..A4 x D2..D9 with INPUT_PULLUP..."));

  for (uint8_t p = A0; p <= A4; p++) pinMode(p, INPUT_PULLUP);
  for (uint8_t p = 2; p <= 9; p++) pinMode(p, INPUT_PULLUP);

  for (uint8_t a = A0; a <= A4; a++) {
    pinMode(a, INPUT_PULLUP);
    for (uint8_t d = 2; d <= 9; d++) {
      pinMode(d, OUTPUT);
      digitalWrite(d, LOW);
      (void)analogRead(a);  // Discard first reading for ADC settling
      const uint16_t val = analogRead(a);
      pinMode(d, INPUT_PULLUP);

      if (val > 0U && val < 120U) {
        Serial.print(F("  Pair detected: ("));
        printAnalogPin(a);
        Serial.print(F(", D"));
        Serial.print(d);
        Serial.print(F(") adc="));
        Serial.println(val);

        if (g_pairCount < 2U) {
          aPins[g_pairCount] = a;
          dPins[g_pairCount] = d;
          vals[g_pairCount]  = val;
        }
        g_pairCount++;
      }
    }
    pinMode(a, INPUT_PULLUP);
  }

  if (g_pairCount == 2U) {
    // Lower resistance axis (typically lower ADC reading) assigned to X pair.
    const uint8_t yIdx = (vals[0] < vals[1]) ? 1U : 0U;
    const uint8_t xIdx = (yIdx == 0U) ? 1U : 0U;

    g_xm = aPins[xIdx];
    g_xp = dPins[xIdx];
    g_yp = aPins[yIdx];
    g_ym = dPins[yIdx];

    g_ts = TouchScreen_kbv(g_xp, g_yp, g_xm, g_ym, Config::RX_PLATE_OHMS);

    Serial.print(F("[TOUCH-DIAG] Assigned: XP=D"));
    Serial.print(g_xp);
    Serial.print(F(" XM="));
    printAnalogPin(g_xm);
    Serial.print(F(" YP="));
    printAnalogPin(g_yp);
    Serial.print(F(" YM=D"));
    Serial.println(g_ym);
    return true;
  }

  Serial.print(F("[TOUCH-DIAG] FAILED: Expected 2 pairs, found "));
  Serial.println(g_pairCount);
  return false;
}

void drawCrosshair(int16_t x, int16_t y, uint16_t color) {
  g_tft.drawRect(x - 10, y - 10, 21, 21, color);
  g_tft.drawFastHLine(x - 14, y, 29, color);
  g_tft.drawFastVLine(x, y - 14, 29, color);
}

void drawErrorScreen() {
  g_tft.fillScreen(Color::BG);
  g_tft.fillRect(0, 0, Config::SCREEN_W, 38, Color::HEADER);
  g_tft.drawFastHLine(0, 38, Config::SCREEN_W, Color::AMBER);

  g_tft.setTextColor(Color::AMBER);
  g_tft.setTextSize(2);
  g_tft.setCursor(16, 11);
  g_tft.print(F("TOUCH PIN DETECT FAIL"));

  g_tft.setTextColor(Color::WHITE);
  g_tft.setTextSize(1);
  g_tft.setCursor(16, 62);
  g_tft.print(F("Detected resistive pairs: "));
  g_tft.print(g_pairCount);
  g_tft.print(F(" (expected 2)"));

  g_tft.setTextColor(Color::MUTED);
  g_tft.setCursor(16, 90);
  g_tft.print(F("Check Serial Monitor at 115200 baud."));
  g_tft.setCursor(16, 110);
  g_tft.print(F("Verify shield has a 4-wire resistive touch overlay"));
  g_tft.setCursor(16, 126);
  g_tft.print(F("and that headers are firmly seated on the UNO."));
}

void drawCalibrationPrompt() {
  g_tft.fillScreen(Color::BG);
  g_tft.fillRect(0, 0, Config::SCREEN_W, 34, Color::HEADER);
  g_tft.drawFastHLine(0, 34, Config::SCREEN_W, Color::ACCENT);

  g_tft.setTextColor(Color::WHITE);
  g_tft.setTextSize(2);
  g_tft.setCursor(14, 9);
  g_tft.print(F("TOUCH CALIBRATION"));

  g_tft.setTextColor(Color::MUTED);
  g_tft.setTextSize(1);
  g_tft.setCursor(14, 52);
  g_tft.print(F("Step "));
  g_tft.print(g_calStep + 1U);
  g_tft.print(F(" of 4: Hold stylus on crosshair"));

  g_tft.setCursor(14, 72);
  g_tft.print(F("Pins: XP=D"));
  g_tft.print(g_xp);
  g_tft.print(F(" XM=A"));
  g_tft.print(g_xm - A0);
  g_tft.print(F(" YP=A"));
  g_tft.print(g_yp - A0);
  g_tft.print(F(" YM=D"));
  g_tft.print(g_ym);

  // Show target marker for the active corner
  const CalPoint& target = g_corners[g_calStep];
  drawCrosshair(target.screenX, target.screenY, Color::WHITE);
}

void computeAndReportCalibration() {
  // Compare raw movement between Top-Left (0) and Top-Right (1).
  const int32_t dx = abs(g_corners[1].rawX - g_corners[0].rawX);
  const int32_t dy = abs(g_corners[1].rawY - g_corners[0].rawY);
  g_calSwapXY = (dy > dx);

  int32_t rawLeft, rawRight, rawTop, rawBottom;
  if (g_calSwapXY) {
    rawLeft   = (g_corners[0].rawY + g_corners[3].rawY) / 2L;
    rawRight  = (g_corners[1].rawY + g_corners[2].rawY) / 2L;
    rawTop    = (g_corners[0].rawX + g_corners[1].rawX) / 2L;
    rawBottom = (g_corners[2].rawX + g_corners[3].rawX) / 2L;
  } else {
    rawLeft   = (g_corners[0].rawX + g_corners[3].rawX) / 2L;
    rawRight  = (g_corners[1].rawX + g_corners[2].rawX) / 2L;
    rawTop    = (g_corners[0].rawY + g_corners[1].rawY) / 2L;
    rawBottom = (g_corners[2].rawY + g_corners[3].rawY) / 2L;
  }

  // Extrapolate from CAL_MARGIN pixels inward out to edges [0 .. W-1 / H-1]
  const float spanX = static_cast<float>(Config::SCREEN_W - 2 * Config::CAL_MARGIN);
  const float spanY = static_cast<float>(Config::SCREEN_H - 2 * Config::CAL_MARGIN);
  const float stepX = static_cast<float>(rawRight - rawLeft) / spanX;
  const float stepY = static_cast<float>(rawBottom - rawTop) / spanY;

  g_tsLeft   = static_cast<int16_t>(rawLeft   - stepX * Config::CAL_MARGIN);
  g_tsRight  = static_cast<int16_t>(rawRight  + stepX * (Config::CAL_MARGIN - 1));
  g_tsTop    = static_cast<int16_t>(rawTop    - stepY * Config::CAL_MARGIN);
  g_tsBottom = static_cast<int16_t>(rawBottom + stepY * (Config::CAL_MARGIN - 1));

  Serial.println();
  Serial.println(F("=================================================="));
  Serial.println(F("CALIBRATION COMPLETE (ROTATION = 1, 320x240)"));
  Serial.println(F("Copy these values into your console sketch & docs:"));
  Serial.println(F("--------------------------------------------------"));
  Serial.print(F("#define TOUCH_PIN_XP     "));
  Serial.println(g_xp);
  Serial.print(F("#define TOUCH_PIN_XM     "));
  printAnalogPin(g_xm);
  Serial.println();
  Serial.print(F("#define TOUCH_PIN_YP     "));
  printAnalogPin(g_yp);
  Serial.println();
  Serial.print(F("#define TOUCH_PIN_YM     "));
  Serial.println(g_ym);
  Serial.print(F("#define TOUCH_SWAP_XY    "));
  Serial.println(g_calSwapXY ? 1 : 0);
  Serial.print(F("#define TOUCH_TS_LEFT    "));
  Serial.println(g_tsLeft);
  Serial.print(F("#define TOUCH_TS_RIGHT   "));
  Serial.println(g_tsRight);
  Serial.print(F("#define TOUCH_TS_TOP     "));
  Serial.println(g_tsTop);
  Serial.print(F("#define TOUCH_TS_BOTTOM  "));
  Serial.println(g_tsBottom);
  Serial.println(F("=================================================="));
  Serial.println(F("Entering LIVE TEST mode. Send 'r' to recalibrate."));
}

int16_t mapClamped(int16_t val, int16_t inMin, int16_t inMax, int16_t outMin, int16_t outMax) {
  const int32_t mapped = map(val, inMin, inMax, outMin, outMax);
  if (mapped < outMin) return outMin;
  if (mapped > outMax) return outMax;
  return static_cast<int16_t>(mapped);
}

void mapRawToScreen(const TSPoint_kbv& raw, int16_t& px, int16_t& py) {
  const int16_t xSrc = g_calSwapXY ? raw.y : raw.x;
  const int16_t ySrc = g_calSwapXY ? raw.x : raw.y;
  px = mapClamped(xSrc, g_tsLeft, g_tsRight, 0, Config::SCREEN_W - 1);
  py = mapClamped(ySrc, g_tsTop, g_tsBottom, 0, Config::SCREEN_H - 1);
}

void drawLiveTestHeader() {
  g_tft.fillScreen(Color::BG);
  g_tft.fillRect(0, 0, Config::SCREEN_W, 44, Color::HEADER);
  g_tft.drawFastHLine(0, 44, Config::SCREEN_W, Color::ACCENT);

  g_tft.setTextColor(Color::WHITE);
  g_tft.setTextSize(1);
  g_tft.setCursor(10, 6);
  g_tft.print(F("LIVE TOUCH TEST (ROT=1) | XP=D"));
  g_tft.print(g_xp);
  g_tft.print(F(" XM=A"));
  g_tft.print(g_xm - A0);
  g_tft.print(F(" YP=A"));
  g_tft.print(g_yp - A0);
  g_tft.print(F(" YM=D"));
  g_tft.print(g_ym);

  g_tft.setTextColor(Color::MUTED);
  g_tft.setCursor(10, 19);
  g_tft.print(F("CAL: L="));
  g_tft.print(g_tsLeft);
  g_tft.print(F(" R="));
  g_tft.print(g_tsRight);
  g_tft.print(F(" T="));
  g_tft.print(g_tsTop);
  g_tft.print(F(" B="));
  g_tft.print(g_tsBottom);
  g_tft.print(F(" SW="));
  g_tft.print(g_calSwapXY ? 1 : 0);

  g_tft.setTextColor(Color::ACCENT);
  g_tft.setCursor(10, 32);
  g_tft.print(F("Touch anywhere to inspect raw + calibrated XY"));
}

void updateLiveReadout(const TSPoint_kbv& raw, int16_t px, int16_t py) {
  // Erase previous crosshair (simple fill around old marker)
  if (g_lastCrossX >= 0 && g_lastCrossY >= 45) {
    drawCrosshair(g_lastCrossX, g_lastCrossY, Color::BG);
  }
  if (py > 58) {
    drawCrosshair(px, py, Color::CROSS_ACTIVE);
    g_lastCrossX = px;
    g_lastCrossY = py;
  }

  // Update bottom telemetry strip cleanly
  g_tft.fillRect(0, Config::SCREEN_H - 18, Config::SCREEN_W, 18, Color::HEADER);
  g_tft.drawFastHLine(0, Config::SCREEN_H - 18, Config::SCREEN_W, Color::BORDER);
  g_tft.setTextColor(Color::WHITE);
  g_tft.setTextSize(1);
  g_tft.setCursor(8, Config::SCREEN_H - 12);
  char buf[54];
  snprintf(buf, sizeof(buf), "RAW(%4d,%4d) Z=%4d  CAL(%3d,%3d)",
           raw.x, raw.y, raw.z, px, py);
  g_tft.print(buf);
}

void startCalibration() {
  if (!g_pinsValid) return;
  g_calStep     = 0U;
  g_lastCrossX  = -1;
  g_lastCrossY  = -1;
  g_touchActive = false;
  g_mode        = Mode::CALIBRATING;
  drawCalibrationPrompt();
}

void stepCalibration() {
  TSPoint_kbv p;
  if (!isTouchPressed(p)) {
    return;
  }

  // Wait briefly for touch stability, then average samples
  delay(60);
  int32_t sumX = 0, sumY = 0, sumZ = 0;
  uint8_t valid = 0U;
  for (uint8_t i = 0; i < Config::CAL_SAMPLE_COUNT; i++) {
    TSPoint_kbv s;
    if (isTouchPressed(s)) {
      sumX += s.x;
      sumY += s.y;
      sumZ += s.z;
      valid++;
    }
    delay(8);
  }
  if (valid < (Config::CAL_SAMPLE_COUNT / 2U)) {
    return;
  }

  g_corners[g_calStep].rawX = sumX / valid;
  g_corners[g_calStep].rawY = sumY / valid;

  Serial.print(F("[CAL "));
  Serial.print(g_calStep + 1U);
  Serial.print(F("/4] screen=("));
  Serial.print(g_corners[g_calStep].screenX);
  Serial.print(',');
  Serial.print(g_corners[g_calStep].screenY);
  Serial.print(F(") raw=("));
  Serial.print(g_corners[g_calStep].rawX);
  Serial.print(',');
  Serial.print(g_corners[g_calStep].rawY);
  Serial.print(F(") z="));
  Serial.println(sumZ / valid);

  drawCrosshair(g_corners[g_calStep].screenX, g_corners[g_calStep].screenY, Color::ACCENT);

  // Wait for finger/stylus release before moving to next crosshair
  while (isTouchPressed(p)) {
    delay(20);
  }
  delay(120);

  g_calStep++;
  if (g_calStep >= 4U) {
    computeAndReportCalibration();
    g_mode = Mode::LIVE_TEST;
    drawLiveTestHeader();
  } else {
    drawCalibrationPrompt();
  }
}

void stepLiveTest() {
  TSPoint_kbv raw;
  const bool pressed = isTouchPressed(raw);
  const uint32_t nowMs = millis();

  if (pressed) {
    if (!g_touchActive || (nowMs - g_lastLogMs >= Config::SERIAL_LOG_PERIOD_MS)) {
      g_lastLogMs = nowMs;
      int16_t px = 0, py = 0;
      mapRawToScreen(raw, px, py);

      updateLiveReadout(raw, px, py);

      Serial.print(F("[TOUCH] raw=("));
      Serial.print(raw.x);
      Serial.print(',');
      Serial.print(raw.y);
      Serial.print(F(") z="));
      Serial.print(raw.z);
      Serial.print(F("  cal=("));
      Serial.print(px);
      Serial.print(',');
      Serial.print(py);
      Serial.println(')');
    }
    g_touchActive = true;
  } else if (g_touchActive) {
    g_touchActive = false;
    Serial.println(F("[TOUCH] released"));
  }
}

}  // namespace

void setup() {
  Serial.begin(Config::SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial on future boards if applicable.
  }

  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System"));
  Serial.println(F("Sketch : touch-controller-test (Phase 2)"));
  Serial.println(F("Mode   : Resistive touch pin ID & calibration"));
  Serial.println(F("Range  : DISABLED"));
  Serial.println(F("=================================================="));

  // Initial TFT check, then probe resistive touch pins, then re-init TFT
  // because probing alters shared LCD/touch pin modes.
  initTft();
  g_pinsValid = diagnoseTouchPins();
  initTft();

  Serial.print(F("TFT readID()  : "));
  printHex16(g_rawId);
  Serial.println();
  Serial.print(F("TFT activeDrv : "));
  printHex16(g_activeDrv);
  if (g_rawId == Config::WRITE_ONLY_SENTINEL) {
    Serial.println(F(" (fallback from 0xD3D3)"));
  } else {
    Serial.println();
  }

  if (g_pinsValid) {
    startCalibration();
  } else {
    g_mode = Mode::ERROR_NO_TOUCH;
    drawErrorScreen();
  }
}

void loop() {
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if ((c == 'r' || c == 'R') && g_pinsValid) {
      Serial.println(F("[CMD] Restarting calibration..."));
      startCalibration();
    }
  }

  switch (g_mode) {
    case Mode::CALIBRATING:
      stepCalibration();
      break;
    case Mode::LIVE_TEST:
      stepLiveTest();
      break;
    case Mode::ERROR_NO_TOUCH:
    default:
      break;
  }
}
