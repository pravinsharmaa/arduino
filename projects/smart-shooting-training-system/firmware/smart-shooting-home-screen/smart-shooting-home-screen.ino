/**
 * @file    smart-shooting-home-screen.ino
 * @project Smart Shooting Training System (Phase 1: Home-Screen Prototype)
 * @target  Arduino UNO R3-compatible (ATmega328P, 16 MHz, 5 V)
 * @brief   Renders a clean, dark-themed home-screen prototype on the
 *          ILI9341-compatible 320x240 TFT LCD shield using MCUFRIEND_kbv
 *          and Adafruit GFX.
 *
 * INITIALIZATION NOTE:
 * - Follows the verified MCUFRIEND_kbv initialization flow: calls readID()
 *   first, and if the shield returns 0xD3D3 (write-only / unreadable bus
 *   observed on COM5 earlier), initializes with the confirmed ILI9341-
 *   compatible driver ID (0x9341).
 * - Keeps SD_SS (D10) HIGH (deselected) to avoid SPI bus contention.
 *
 * DEFAULT MCUFRIEND_kbv UNO PIN MAPPING (see hardware/pin-mapping.md):
 *   LCD_D0..D1 -> D8, D9       LCD_RD  -> A0
 *   LCD_D2..D7 -> D2..D7       LCD_WR  -> A1
 *   SD_SS      -> D10 (HIGH)   LCD_RS  -> A2
 *   SD_DI..SCK -> D11..D13     LCD_CS  -> A3
 *                              LCD_RST -> A4
 *
 * DISPLAY LAYOUT (320 x 240 Landscape, setRotation(1)):
 *   +----------------------------------------------------------+
 *   | Header (y: 0..56)   SMART SHOOTING SYSTEM                |
 *   |                     --- TRAINING CONSOLE ---             |
 *   +----------------------------------------------------------+
 *   | +------------------------+  +--------------------------+ |
 *   | | | 10m AIR          >   |  | | 10m AIR            >   | |
 *   | | | RIFLE                |  | | PISTOL                 | |
 *   | +------------------------+  +--------------------------+ |
 *   | +------------------------+  +--------------------------+ |
 *   | | | TRAINING         >   |  | | SYSTEM             >   | |
 *   | | | HISTORY              |  | | STATUS                 | |
 *   | +------------------------+  +--------------------------+ |
 *   +----------------------------------------------------------+
 *   | Footer (y: 218..239) DRV: 0x9341 | 320x240  BENCHTOP DEMO|
 *   +----------------------------------------------------------+
 *
 * SAFETY SCOPE:
 * - Static display-only prototype. No touch input yet.
 * - No firearm control, range signals, safety authorization, or live-fire
 *   functionality is implemented.
 *
 * Serial Baud Rate : 115200
 * Dependencies     : MCUFRIEND_kbv (3.0.0-Release), Adafruit GFX Library (2.0.1)
 */

#include <Arduino.h>
#include <MCUFRIEND_kbv.h>

// -----------------------------------------------------------------------------
// Theme Palette (RGB565 — dark instrument theme, no red/green range signals)
// -----------------------------------------------------------------------------
namespace Theme {
constexpr uint16_t BG          = 0x0841U;  // Deep charcoal-navy canvas
constexpr uint16_t HEADER_BG   = 0x08C4U;  // Dark slate header/footer fill
constexpr uint16_t PANEL_BG    = 0x10E5U;  // Elevated menu card surface
constexpr uint16_t PANEL_BDR   = 0x328AU;  // Steel blue-gray border
constexpr uint16_t ACCENT_MAIN = 0x05FFU;  // Cyan-blue primary accent
constexpr uint16_t ACCENT_ALT  = 0x4C9FU;  // Soft sky-blue secondary accent
constexpr uint16_t TEXT_MAIN   = 0xFFFFU;  // White primary text
constexpr uint16_t TEXT_SUB    = 0xBDF7U;  // Cool light-gray subtitle text
constexpr uint16_t TEXT_MUTED  = 0x7BEFU;  // Muted gray footer text
}  // namespace Theme

// -----------------------------------------------------------------------------
// Screen Layout Geometry (320 x 240 Landscape)
// -----------------------------------------------------------------------------
namespace Layout {
constexpr uint8_t ROTATION      = 1U;     // Landscape (320 px W x 240 px H)
constexpr int16_t SCREEN_W      = 320;
constexpr int16_t SCREEN_H      = 240;

// Header region
constexpr int16_t HEADER_H      = 56;
constexpr int16_t HEADER_LINE_H = 2;
constexpr int16_t TITLE_X       = 34;     // 21 chars * 12 px = 252 px -> centered
constexpr int16_t TITLE_Y       = 12;
constexpr int16_t SUBTITLE_X    = 112;    // 16 chars * 6 px  = 96 px  -> centered
constexpr int16_t SUBTITLE_Y    = 36;

// 2x2 Menu panel grid
constexpr int16_t MARGIN_X      = 12;
constexpr int16_t GAP_X         = 12;
constexpr int16_t GAP_Y         = 12;
constexpr int16_t GRID_TOP_Y    = 70;
constexpr int16_t PANEL_W       = (SCREEN_W - (2 * MARGIN_X) - GAP_X) / 2;  // 142 px
constexpr int16_t PANEL_H       = 64;
constexpr int16_t PANEL_RADIUS  = 6;
constexpr int16_t ACCENT_BAR_W  = 5;
constexpr int16_t PANEL_TEXT_DX = 14;
constexpr int16_t PANEL_LINE1_Y = 13;
constexpr int16_t PANEL_LINE2_Y = 35;

// Footer region
constexpr int16_t FOOTER_Y      = 218;
constexpr int16_t FOOTER_H      = SCREEN_H - FOOTER_Y;  // 22 px
constexpr int16_t FOOTER_TEXT_Y = 225;
}  // namespace Layout

namespace {

constexpr uint32_t SERIAL_BAUD_RATE  = 115200UL;
constexpr uint8_t  SD_SS_PIN         = 10U;
constexpr uint16_t FALLBACK_DRV_ID   = 0x9341U;
constexpr uint16_t WRITE_ONLY_SENTINEL = 0xD3D3U;

MCUFRIEND_kbv g_tft;
uint16_t      g_rawReadId   = 0x0000U;
uint16_t      g_activeDrvId = 0x0000U;

void printHex16(uint16_t value) {
  Serial.print(F("0x"));
  if (value < 0x1000U) Serial.print('0');
  if (value < 0x0100U) Serial.print('0');
  if (value < 0x0010U) Serial.print('0');
  Serial.print(value, HEX);
}

void initDisplay() {
  // Keep SD chip-select deselected (HIGH) to prevent SPI contention.
  pinMode(SD_SS_PIN, OUTPUT);
  digitalWrite(SD_SS_PIN, HIGH);

  g_rawReadId = g_tft.readID();

  // Match verified ILI9341-compatible bring-up: if the shield cannot be
  // read back (0xD3D3), use the confirmed 0x9341-compatible driver.
  if (g_rawReadId == WRITE_ONLY_SENTINEL) {
    g_activeDrvId = FALLBACK_DRV_ID;
  } else {
    g_activeDrvId = g_rawReadId;
  }

  g_tft.begin(g_activeDrvId);
  g_tft.setRotation(Layout::ROTATION);
  g_tft.setTextWrap(false);
}

void drawHeader() {
  g_tft.fillRect(0, 0, Layout::SCREEN_W, Layout::HEADER_H, Theme::HEADER_BG);
  g_tft.fillRect(0, Layout::HEADER_H, Layout::SCREEN_W, Layout::HEADER_LINE_H, Theme::ACCENT_MAIN);

  // Main title (size 2: 12x16 px per char)
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(Layout::TITLE_X, Layout::TITLE_Y);
  g_tft.print(F("SMART SHOOTING SYSTEM"));

  // Subtitle with subtle horizontal flanking rules (size 1: 6x8 px per char)
  const int16_t ruleY = Layout::SUBTITLE_Y + 3;
  g_tft.drawFastHLine(Layout::TITLE_X, ruleY, 68, Theme::PANEL_BDR);
  g_tft.drawFastHLine(Layout::SUBTITLE_X + 106, ruleY, 68, Theme::PANEL_BDR);

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setTextSize(1);
  g_tft.setCursor(Layout::SUBTITLE_X, Layout::SUBTITLE_Y);
  g_tft.print(F("TRAINING CONSOLE"));
}

void drawMenuPanel(int16_t col,
                   int16_t row,
                   const __FlashStringHelper* line1,
                   const __FlashStringHelper* line2,
                   uint16_t accentColor) {
  const int16_t x = Layout::MARGIN_X + col * (Layout::PANEL_W + Layout::GAP_X);
  const int16_t y = Layout::GRID_TOP_Y + row * (Layout::PANEL_H + Layout::GAP_Y);

  // Card background and subtle border
  g_tft.fillRoundRect(x, y, Layout::PANEL_W, Layout::PANEL_H, Layout::PANEL_RADIUS, Theme::PANEL_BG);
  g_tft.drawRoundRect(x, y, Layout::PANEL_W, Layout::PANEL_H, Layout::PANEL_RADIUS, Theme::PANEL_BDR);

  // Left vertical accent stripe (inset inside rounded border)
  g_tft.fillRect(x + 2, y + 6, Layout::ACCENT_BAR_W, Layout::PANEL_H - 12, accentColor);

  // Two-line label (size 2 for readability at arm's length)
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(x + Layout::PANEL_TEXT_DX, y + Layout::PANEL_LINE1_Y);
  g_tft.print(line1);

  g_tft.setCursor(x + Layout::PANEL_TEXT_DX, y + Layout::PANEL_LINE2_Y);
  g_tft.print(line2);

  // Subtle right chevron visual cue (no touch handler attached)
  g_tft.setTextColor(accentColor);
  g_tft.setTextSize(1);
  g_tft.setCursor(x + Layout::PANEL_W - 14, y + (Layout::PANEL_H / 2) - 4);
  g_tft.print('>');
}

void drawMenuGrid() {
  // Row 0: Training disciplines
  drawMenuPanel(0, 0, F("10m AIR"), F("RIFLE"), Theme::ACCENT_MAIN);
  drawMenuPanel(1, 0, F("10m AIR"), F("PISTOL"), Theme::ACCENT_MAIN);

  // Row 1: Console views
  drawMenuPanel(0, 1, F("TRAINING"), F("HISTORY"), Theme::ACCENT_ALT);
  drawMenuPanel(1, 1, F("SYSTEM"), F("STATUS"), Theme::ACCENT_ALT);
}

void drawFooter() {
  g_tft.fillRect(0, Layout::FOOTER_Y, Layout::SCREEN_W, Layout::FOOTER_H, Theme::HEADER_BG);
  g_tft.drawFastHLine(0, Layout::FOOTER_Y, Layout::SCREEN_W, Theme::PANEL_BDR);

  g_tft.setTextColor(Theme::TEXT_MUTED);
  g_tft.setTextSize(1);

  // Left: active driver ID & resolution
  g_tft.setCursor(Layout::MARGIN_X, Layout::FOOTER_TEXT_Y);
  g_tft.print(F("DRV: 0x"));
  if (g_activeDrvId < 0x1000U) g_tft.print('0');
  if (g_activeDrvId < 0x0100U) g_tft.print('0');
  if (g_activeDrvId < 0x0010U) g_tft.print('0');
  g_tft.print(g_activeDrvId, HEX);
  g_tft.print(F(" | "));
  g_tft.print(g_tft.width());
  g_tft.print('x');
  g_tft.print(g_tft.height());

  // Right: explicit prototype scope indicator
  g_tft.setCursor(Layout::SCREEN_W - Layout::MARGIN_X - (13 * 6), Layout::FOOTER_TEXT_Y);
  g_tft.print(F("BENCHTOP DEMO"));
}

void renderHomeScreen() {
  g_tft.fillScreen(Theme::BG);
  drawHeader();
  drawMenuGrid();
  drawFooter();
}

void printStartupLog() {
  Serial.println(F("=================================================="));
  Serial.println(F("Smart Shooting Training System"));
  Serial.println(F("Sketch      : smart-shooting-home-screen"));
  Serial.println(F("Mode        : Static display prototype (no touch)"));
  Serial.println(F("Range IO    : DISABLED"));
  Serial.print(F("readID()    : "));
  printHex16(g_rawReadId);
  Serial.println();
  Serial.print(F("Active Drv  : "));
  printHex16(g_activeDrvId);
  if (g_rawReadId == WRITE_ONLY_SENTINEL) {
    Serial.println(F(" (fallback from 0xD3D3)"));
  } else {
    Serial.println();
  }
  Serial.print(F("Resolution  : "));
  Serial.print(g_tft.width());
  Serial.print('x');
  Serial.println(g_tft.height());
  Serial.println(F("Status      : Home screen rendered."));
  Serial.println(F("=================================================="));
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  while (!Serial) {
    // Wait for native USB serial if built on a non-UNO board later.
  }

  initDisplay();
  renderHomeScreen();
  printStartupLog();
}

void loop() {
  // Static home-screen prototype. Touch handling and navigation are
  // intentionally deferred to a future milestone.
}
