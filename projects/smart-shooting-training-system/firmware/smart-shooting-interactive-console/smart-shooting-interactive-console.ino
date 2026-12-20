/**
 * @file    smart-shooting-interactive-console.ino
 * @project Smart Shooting Training System (Phase 2: Interactive Home Screen)
 * @target  Arduino UNO R3-compatible (ATmega328P, 16 MHz, 5 V)
 * @brief   Touch-interactive dark-themed console prototype with 4 menu panels
 *          (10m AIR RIFLE, 10m AIR PISTOL, TRAINING HISTORY, SYSTEM STATUS).
 *          Each panel opens a clean placeholder view with a BACK button.
 *
 * TOUCH PIN & CALIBRATION GATE:
 * - Does NOT blindly assume XP=8, XM=A2, YP=A3, YM=9.
 * - With TOUCH_AUTO_DETECT_PINS == 1, detects resistive touch pins on boot
 *   (same continuity scan as touch-controller-test.ino).
 * - Replace the placeholder calibration constants below with verified output
 *   from firmware/touch-controller-test/touch-controller-test.ino and set
 *   TOUCH_CALIBRATION_VERIFIED to 1.
 *
 * BUNDLED LOCAL HELPER:
 * - TouchScreen_kbv.h / TouchScreen_kbv.cpp copied unmodified from
 *   MCUFRIEND_kbv 3.0.0-Release examples/TouchScreen_Calibr_native (MIT License).
 *
 * SAFETY SCOPE:
 * - Benchtop UI/navigation prototype only.
 * - No firearm control, range authorization, live-fire logic, or
 *   safety-critical red/green range signals are implemented.
 *
 * Serial Baud Rate : 115200
 * Dependencies     : MCUFRIEND_kbv (3.0.0-Release), Adafruit GFX Library (2.0.1)
 */

#include <Arduino.h>
#include <MCUFRIEND_kbv.h>
#include "TouchScreen_kbv.h"

// -----------------------------------------------------------------------------
// Touch Pin & Calibration Configuration (UPDATE AFTER RUNNING touch-controller-test)
// -----------------------------------------------------------------------------
#define TOUCH_AUTO_DETECT_PINS      1   // 1 = scan pins on boot, 0 = use defines below
#define TOUCH_CALIBRATION_VERIFIED  0   // Set to 1 after pasting verified values

// Used only when TOUCH_AUTO_DETECT_PINS == 0 (TBD until verified on hardware)
#define TOUCH_PIN_XP     8
#define TOUCH_PIN_XM     A2
#define TOUCH_PIN_YP     A3
#define TOUCH_PIN_YM     9

// PLACEHOLDER calibration values for ROTATION=1 (320x240) — MUST be replaced
// with real output from firmware/touch-controller-test/touch-controller-test.ino
#define TOUCH_SWAP_XY    1
#define TOUCH_TS_LEFT    150
#define TOUCH_TS_RIGHT   920
#define TOUCH_TS_TOP     150
#define TOUCH_TS_BOTTOM  920

// -----------------------------------------------------------------------------
// Theme & Display Layout (320 x 240 Landscape, no red/green range signals)
// -----------------------------------------------------------------------------
namespace Theme {
constexpr uint16_t BG          = 0x0841U;
constexpr uint16_t HEADER_BG   = 0x08C4U;
constexpr uint16_t PANEL_BG    = 0x10E5U;
constexpr uint16_t PANEL_BDR   = 0x328AU;
constexpr uint16_t ACCENT_MAIN = 0x05FFU;
constexpr uint16_t ACCENT_ALT  = 0x4C9FU;
constexpr uint16_t AMBER       = 0xFD20U;
constexpr uint16_t TEXT_MAIN   = 0xFFFFU;
constexpr uint16_t TEXT_SUB    = 0xBDF7U;
constexpr uint16_t TEXT_MUTED  = 0x7BEFU;
}  // namespace Theme

namespace Layout {
constexpr uint8_t ROTATION      = 1U;
constexpr int16_t SCREEN_W      = 320;
constexpr int16_t SCREEN_H      = 240;

constexpr int16_t HEADER_H      = 56;
constexpr int16_t HEADER_LINE_H = 2;

constexpr int16_t MARGIN_X      = 12;
constexpr int16_t GAP_X         = 12;
constexpr int16_t GAP_Y         = 12;
constexpr int16_t GRID_TOP_Y    = 70;
constexpr int16_t PANEL_W       = (SCREEN_W - (2 * MARGIN_X) - GAP_X) / 2;  // 142
constexpr int16_t PANEL_H       = 64;
constexpr int16_t PANEL_RADIUS  = 6;
constexpr int16_t ACCENT_BAR_W  = 5;

constexpr int16_t FOOTER_Y      = 218;
constexpr int16_t FOOTER_H      = SCREEN_H - FOOTER_Y;

// BACK button geometry on placeholder pages
constexpr int16_t BACK_X        = 12;
constexpr int16_t BACK_Y        = 170;
constexpr int16_t BACK_W        = 120;
constexpr int16_t BACK_H        = 40;
}  // namespace Layout

namespace Hardware {
constexpr uint32_t SERIAL_BAUD_RATE    = 115200UL;
constexpr uint8_t  SD_SS_PIN           = 10U;
constexpr uint16_t WRITE_ONLY_SENTINEL = 0xD3D3U;
constexpr uint16_t FALLBACK_DRV_ID     = 0x9341U;
constexpr int16_t  MIN_PRESSURE        = 150;
constexpr int16_t  MAX_PRESSURE        = 1000;
constexpr uint16_t RX_PLATE_OHMS       = 300U;
constexpr uint32_t TOUCH_DEBOUNCE_MS   = 45UL;
}  // namespace Hardware

#if defined(__AVR__)
extern "C" {
extern int __heap_start;
extern int* __brkval;
}
#endif

namespace {

enum class ScreenId : uint8_t {
  HOME = 0,
  AIR_RIFLE,
  AIR_PISTOL,
  TRAINING_HISTORY,
  SYSTEM_STATUS
};

struct HitRect {
  int16_t x;
  int16_t y;
  int16_t w;
  int16_t h;
};

MCUFRIEND_kbv   g_tft;
uint16_t        g_rawId      = 0x0000U;
uint16_t        g_activeDrv  = 0x0000U;

uint8_t         g_xp         = TOUCH_PIN_XP;
uint8_t         g_xm         = TOUCH_PIN_XM;
uint8_t         g_yp         = TOUCH_PIN_YP;
uint8_t         g_ym         = TOUCH_PIN_YM;
bool            g_touchReady = false;
TouchScreen_kbv g_ts(TOUCH_PIN_XP, TOUCH_PIN_YP, TOUCH_PIN_XM, TOUCH_PIN_YM,
                     Hardware::RX_PLATE_OHMS);

ScreenId        g_screen     = ScreenId::HOME;
bool            g_wasPressed = false;
uint32_t        g_pressStart = 0UL;
bool            g_tapHandled = false;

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

void printHex16(uint16_t v) {
  Serial.print(F("0x"));
  if (v < 0x1000U) Serial.print('0');
  if (v < 0x0100U) Serial.print('0');
  if (v < 0x0010U) Serial.print('0');
  Serial.print(v, HEX);
}

void initTft() {
  pinMode(Hardware::SD_SS_PIN, OUTPUT);
  digitalWrite(Hardware::SD_SS_PIN, HIGH);

  g_rawId     = g_tft.readID();
  g_activeDrv = (g_rawId == Hardware::WRITE_ONLY_SENTINEL) ? Hardware::FALLBACK_DRV_ID : g_rawId;

  g_tft.begin(g_activeDrv);
  g_tft.setRotation(Layout::ROTATION);
  g_tft.setTextWrap(false);
}

void restoreTftPins() {
  pinMode(g_yp, OUTPUT);
  pinMode(g_xm, OUTPUT);
  digitalWrite(g_yp, HIGH);
  digitalWrite(g_xm, HIGH);
}

#if TOUCH_AUTO_DETECT_PINS
bool detectTouchPins() {
  uint8_t  aPins[2] = {0, 0};
  uint8_t  dPins[2] = {0, 0};
  uint16_t vals[2]  = {0, 0};
  uint8_t  found    = 0U;

  for (uint8_t p = A0; p <= A4; p++) pinMode(p, INPUT_PULLUP);
  for (uint8_t p = 2; p <= 9; p++) pinMode(p, INPUT_PULLUP);

  for (uint8_t a = A0; a <= A4; a++) {
    pinMode(a, INPUT_PULLUP);
    for (uint8_t d = 2; d <= 9; d++) {
      pinMode(d, OUTPUT);
      digitalWrite(d, LOW);
      (void)analogRead(a);
      const uint16_t val = analogRead(a);
      pinMode(d, INPUT_PULLUP);

      if (val > 0U && val < 120U) {
        if (found < 2U) {
          aPins[found] = a;
          dPins[found] = d;
          vals[found]  = val;
        }
        found++;
      }
    }
    pinMode(a, INPUT_PULLUP);
  }

  if (found == 2U) {
    const uint8_t yIdx = (vals[0] < vals[1]) ? 1U : 0U;
    const uint8_t xIdx = (yIdx == 0U) ? 1U : 0U;
    g_xm = aPins[xIdx];
    g_xp = dPins[xIdx];
    g_yp = aPins[yIdx];
    g_ym = dPins[yIdx];
    g_ts = TouchScreen_kbv(g_xp, g_yp, g_xm, g_ym, Hardware::RX_PLATE_OHMS);
    return true;
  }
  return false;
}
#endif

void initTouch() {
#if TOUCH_AUTO_DETECT_PINS
  g_touchReady = detectTouchPins();
  // Re-init TFT because resistive pin probing alters shared pin modes.
  initTft();
#else
  g_ts = TouchScreen_kbv(g_xp, g_yp, g_xm, g_ym, Hardware::RX_PLATE_OHMS);
  g_touchReady = true;
#endif
}

int16_t mapClamped(int16_t val, int16_t inMin, int16_t inMax, int16_t outMin, int16_t outMax) {
  const int32_t mapped = map(val, inMin, inMax, outMin, outMax);
  if (mapped < outMin) return outMin;
  if (mapped > outMax) return outMax;
  return static_cast<int16_t>(mapped);
}

bool readTouchPixel(int16_t& outX, int16_t& outY) {
  if (!g_touchReady) {
    return false;
  }
  TSPoint_kbv p = g_ts.getPoint();
  restoreTftPins();

  if (p.z < Hardware::MIN_PRESSURE || p.z > Hardware::MAX_PRESSURE) {
    return false;
  }

  const int16_t xSrc = (TOUCH_SWAP_XY != 0) ? p.y : p.x;
  const int16_t ySrc = (TOUCH_SWAP_XY != 0) ? p.x : p.y;
  outX = mapClamped(xSrc, TOUCH_TS_LEFT, TOUCH_TS_RIGHT, 0, Layout::SCREEN_W - 1);
  outY = mapClamped(ySrc, TOUCH_TS_TOP, TOUCH_TS_BOTTOM, 0, Layout::SCREEN_H - 1);
  return true;
}

bool pointInRect(int16_t px, int16_t py, const HitRect& r) {
  return (px >= r.x && px < (r.x + r.w) && py >= r.y && py < (r.y + r.h));
}

HitRect getPanelRect(int16_t col, int16_t row) {
  return {
      static_cast<int16_t>(Layout::MARGIN_X + col * (Layout::PANEL_W + Layout::GAP_X)),
      static_cast<int16_t>(Layout::GRID_TOP_Y + row * (Layout::PANEL_H + Layout::GAP_Y)),
      Layout::PANEL_W,
      Layout::PANEL_H
  };
}

constexpr HitRect kBackBtnRect = {
    Layout::BACK_X, Layout::BACK_Y, Layout::BACK_W, Layout::BACK_H
};

void drawFooter() {
  g_tft.fillRect(0, Layout::FOOTER_Y, Layout::SCREEN_W, Layout::FOOTER_H, Theme::HEADER_BG);
  g_tft.drawFastHLine(0, Layout::FOOTER_Y, Layout::SCREEN_W, Theme::PANEL_BDR);

  g_tft.setTextColor(Theme::TEXT_MUTED);
  g_tft.setTextSize(1);
  g_tft.setCursor(Layout::MARGIN_X, 225);
  g_tft.print(F("DRV: 0x"));
  if (g_activeDrv < 0x1000U) g_tft.print('0');
  if (g_activeDrv < 0x0100U) g_tft.print('0');
  if (g_activeDrv < 0x0010U) g_tft.print('0');
  g_tft.print(g_activeDrv, HEX);
  g_tft.print(F(" | 320x240"));

  g_tft.setCursor(Layout::SCREEN_W - Layout::MARGIN_X - (12 * 6), 225);
  if (!g_touchReady) {
    g_tft.setTextColor(Theme::AMBER);
    g_tft.print(F("TOUCH: ERROR"));
  } else if (TOUCH_CALIBRATION_VERIFIED) {
    g_tft.setTextColor(Theme::ACCENT_MAIN);
    g_tft.print(F("TOUCH: READY"));
  } else {
    g_tft.setTextColor(Theme::AMBER);
    g_tft.print(F("TOUCH: UNCAL"));
  }
}

void drawMenuPanel(int16_t col,
                   int16_t row,
                   const __FlashStringHelper* line1,
                   const __FlashStringHelper* line2,
                   uint16_t accent) {
  const HitRect r = getPanelRect(col, row);

  g_tft.fillRoundRect(r.x, r.y, r.w, r.h, Layout::PANEL_RADIUS, Theme::PANEL_BG);
  g_tft.drawRoundRect(r.x, r.y, r.w, r.h, Layout::PANEL_RADIUS, Theme::PANEL_BDR);
  g_tft.fillRect(r.x + 2, r.y + 6, Layout::ACCENT_BAR_W, r.h - 12, accent);

  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(r.x + 14, r.y + 13);
  g_tft.print(line1);
  g_tft.setCursor(r.x + 14, r.y + 35);
  g_tft.print(line2);

  g_tft.setTextColor(accent);
  g_tft.setTextSize(1);
  g_tft.setCursor(r.x + r.w - 14, r.y + (r.h / 2) - 4);
  g_tft.print('>');
}

void drawHomeScreen() {
  g_tft.fillScreen(Theme::BG);

  // Header
  g_tft.fillRect(0, 0, Layout::SCREEN_W, Layout::HEADER_H, Theme::HEADER_BG);
  g_tft.fillRect(0, Layout::HEADER_H, Layout::SCREEN_W, Layout::HEADER_LINE_H, Theme::ACCENT_MAIN);

  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(34, 12);
  g_tft.print(F("SMART SHOOTING SYSTEM"));

  g_tft.drawFastHLine(34, 39, 68, Theme::PANEL_BDR);
  g_tft.drawFastHLine(218, 39, 68, Theme::PANEL_BDR);
  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setTextSize(1);
  g_tft.setCursor(112, 36);
  g_tft.print(F("TRAINING CONSOLE"));

  // 2x2 Interactive menu grid
  drawMenuPanel(0, 0, F("10m AIR"), F("RIFLE"), Theme::ACCENT_MAIN);
  drawMenuPanel(1, 0, F("10m AIR"), F("PISTOL"), Theme::ACCENT_MAIN);
  drawMenuPanel(0, 1, F("TRAINING"), F("HISTORY"), Theme::ACCENT_ALT);
  drawMenuPanel(1, 1, F("SYSTEM"), F("STATUS"), Theme::ACCENT_ALT);

  drawFooter();
}

void drawBackButton() {
  g_tft.fillRoundRect(kBackBtnRect.x, kBackBtnRect.y, kBackBtnRect.w, kBackBtnRect.h, 6, Theme::PANEL_BG);
  g_tft.drawRoundRect(kBackBtnRect.x, kBackBtnRect.y, kBackBtnRect.w, kBackBtnRect.h, 6, Theme::ACCENT_MAIN);
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(kBackBtnRect.x + 24, kBackBtnRect.y + 12);
  g_tft.print(F("< BACK"));
}

void drawPlaceholderHeader(const __FlashStringHelper* title, uint16_t accent) {
  g_tft.fillScreen(Theme::BG);
  g_tft.fillRect(0, 0, Layout::SCREEN_W, 44, Theme::HEADER_BG);
  g_tft.fillRect(0, 44, Layout::SCREEN_W, 2, accent);

  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(14, 14);
  g_tft.print(title);
}

void drawPlaceholderCard(const __FlashStringHelper* line1,
                         const __FlashStringHelper* line2,
                         const __FlashStringHelper* line3) {
  g_tft.fillRoundRect(12, 60, 296, 94, 6, Theme::PANEL_BG);
  g_tft.drawRoundRect(12, 60, 296, 94, 6, Theme::PANEL_BDR);

  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(26, 76);
  g_tft.print(line1);

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setTextSize(1);
  g_tft.setCursor(26, 108);
  g_tft.print(line2);
  g_tft.setCursor(26, 128);
  g_tft.print(line3);
}

void drawSystemStatusPage() {
  drawPlaceholderHeader(F("SYSTEM STATUS"), Theme::ACCENT_ALT);

  g_tft.fillRoundRect(12, 58, 296, 100, 6, Theme::PANEL_BG);
  g_tft.drawRoundRect(12, 58, 296, 100, 6, Theme::PANEL_BDR);

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setTextSize(1);

  g_tft.setCursor(24, 70);
  g_tft.print(F("Display Drv : 0x"));
  if (g_activeDrv < 0x1000U) g_tft.print('0');
  if (g_activeDrv < 0x0100U) g_tft.print('0');
  if (g_activeDrv < 0x0010U) g_tft.print('0');
  g_tft.print(g_activeDrv, HEX);
  g_tft.print(F(" (raw readID: 0x"));
  if (g_rawId < 0x1000U) g_tft.print('0');
  if (g_rawId < 0x0100U) g_tft.print('0');
  if (g_rawId < 0x0010U) g_tft.print('0');
  g_tft.print(g_rawId, HEX);
  g_tft.print(')');

  g_tft.setCursor(24, 88);
  g_tft.print(F("Touch Pins  : XP=D"));
  g_tft.print(g_xp);
  g_tft.print(F(" XM=A"));
  g_tft.print(g_xm - A0);
  g_tft.print(F(" YP=A"));
  g_tft.print(g_yp - A0);
  g_tft.print(F(" YM=D"));
  g_tft.print(g_ym);

  g_tft.setCursor(24, 106);
  g_tft.print(F("Touch Cal   : "));
  g_tft.print(TOUCH_CALIBRATION_VERIFIED ? F("VERIFIED") : F("PENDING CALIBRATION"));

  g_tft.setCursor(24, 124);
  g_tft.print(F("Free SRAM   : "));
  g_tft.print(getFreeSramBytes());
  g_tft.print(F(" bytes (ATmega328P)"));

  g_tft.setCursor(24, 142);
  g_tft.print(F("Range IO    : DISABLED (benchtop UI prototype)"));

  drawBackButton();
  drawFooter();
}

void renderScreen(ScreenId screen) {
  g_screen = screen;
  switch (screen) {
    case ScreenId::HOME:
      drawHomeScreen();
      break;
    case ScreenId::AIR_RIFLE:
      drawPlaceholderHeader(F("10m AIR RIFLE"), Theme::ACCENT_MAIN);
      drawPlaceholderCard(F("PLACEHOLDER VIEW"),
                          F("Discipline module not yet implemented."),
                          F("Benchtop UI only - no range or live-fire IO."));
      drawBackButton();
      drawFooter();
      break;
    case ScreenId::AIR_PISTOL:
      drawPlaceholderHeader(F("10m AIR PISTOL"), Theme::ACCENT_MAIN);
      drawPlaceholderCard(F("PLACEHOLDER VIEW"),
                          F("Discipline module not yet implemented."),
                          F("Benchtop UI only - no range or live-fire IO."));
      drawBackButton();
      drawFooter();
      break;
    case ScreenId::TRAINING_HISTORY:
      drawPlaceholderHeader(F("TRAINING HISTORY"), Theme::ACCENT_ALT);
      drawPlaceholderCard(F("PLACEHOLDER VIEW"),
                          F("Session logging / SD storage is TBD."),
                          F("No recorded sessions available yet."));
      drawBackButton();
      drawFooter();
      break;
    case ScreenId::SYSTEM_STATUS:
      drawSystemStatusPage();
      break;
    default:
      drawHomeScreen();
      break;
  }
}

void handleTap(int16_t px, int16_t py) {
  Serial.print(F("[TAP] x="));
  Serial.print(px);
  Serial.print(F(" y="));
  Serial.print(py);

  if (g_screen == ScreenId::HOME) {
    if (pointInRect(px, py, getPanelRect(0, 0))) {
      Serial.println(F(" -> 10m AIR RIFLE"));
      renderScreen(ScreenId::AIR_RIFLE);
    } else if (pointInRect(px, py, getPanelRect(1, 0))) {
      Serial.println(F(" -> 10m AIR PISTOL"));
      renderScreen(ScreenId::AIR_PISTOL);
    } else if (pointInRect(px, py, getPanelRect(0, 1))) {
      Serial.println(F(" -> TRAINING HISTORY"));
      renderScreen(ScreenId::TRAINING_HISTORY);
    } else if (pointInRect(px, py, getPanelRect(1, 1))) {
      Serial.println(F(" -> SYSTEM STATUS"));
      renderScreen(ScreenId::SYSTEM_STATUS);
    } else {
      Serial.println(F(" -> (no target)"));
    }
  } else {
    if (pointInRect(px, py, kBackBtnRect)) {
      Serial.println(F(" -> BACK (HOME)"));
      renderScreen(ScreenId::HOME);
    } else {
      Serial.println(F(" -> (ignored)"));
    }
  }
}

void pollTouch() {
  int16_t px = 0, py = 0;
  const bool pressed = readTouchPixel(px, py);
  const uint32_t nowMs = millis();

  if (pressed) {
    if (!g_wasPressed) {
      g_wasPressed = true;
      g_pressStart = nowMs;
      g_tapHandled = false;
    } else if (!g_tapHandled && (nowMs - g_pressStart >= Hardware::TOUCH_DEBOUNCE_MS)) {
      g_tapHandled = true;
      handleTap(px, py);
    }
  } else {
    g_wasPressed = false;
    g_tapHandled = false;
  }
}

void printStartupInfo() {
  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System"));
  Serial.println(F("Sketch      : smart-shooting-interactive-console"));
  Serial.println(F("Mode        : Interactive UI prototype (no range IO)"));
  Serial.print(F("readID()    : "));
  printHex16(g_rawId);
  Serial.println();
  Serial.print(F("Active Drv  : "));
  printHex16(g_activeDrv);
  Serial.println();
  Serial.print(F("Touch Init  : "));
  if (g_touchReady) {
    Serial.print(F("OK (XP=D"));
    Serial.print(g_xp);
    Serial.print(F(" XM=A"));
    Serial.print(g_xm - A0);
    Serial.print(F(" YP=A"));
    Serial.print(g_yp - A0);
    Serial.print(F(" YM=D"));
    Serial.print(g_ym);
    Serial.println(')');
  } else {
    Serial.println(F("FAILED (check touch-controller-test)"));
  }
  Serial.print(F("Touch Cal   : "));
  Serial.println(TOUCH_CALIBRATION_VERIFIED ? F("VERIFIED") : F("PENDING (placeholders active)"));
  Serial.println(F("=================================================="));
}

}  // namespace

void setup() {
  Serial.begin(Hardware::SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial on future boards if applicable.
  }

  initTft();
  initTouch();
  renderScreen(ScreenId::HOME);
  printStartupInfo();
}

void loop() {
  pollTouch();
}
