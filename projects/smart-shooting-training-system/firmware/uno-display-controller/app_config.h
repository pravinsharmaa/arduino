/**
 * @file    app_config.h
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   Central configuration, pin map, RF24 parameters, telemetry packet
 *          definition, theme colors, and shared runtime state structs.
 *
 * SAFETY SCOPE:
 * - Benchtop UNO-side display + touch + NRF24L01 demo transmitter prototype.
 * - No firearm control, shooting authorization, live-fire range logic, or
 *   safety-critical lighting/interlock functionality.
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <Arduino.h>

// -----------------------------------------------------------------------------
// Firmware Identity
// -----------------------------------------------------------------------------
#define FW_VERSION_STR          "v0.1.0-demo"
#define CONTROLLER_NAME_STR     "UNO-CTRL-01"
#define NODE_ID                 0x01U
#define SERIAL_BAUD_RATE        115200UL

// -----------------------------------------------------------------------------
// TFT Display Configuration (MCUFRIEND_kbv UNO 8-bit parallel shield)
// -----------------------------------------------------------------------------
// Pins occupied by MCUFRIEND_kbv (do NOT reassign):
//   LCD_D0 -> D8   LCD_D1 -> D9   LCD_D2..D7 -> D2..D7
//   LCD_RD -> A0   LCD_WR -> A1   LCD_RS -> A2   LCD_CS -> A3   LCD_RST -> A4
#define DISPLAY_ROTATION        1U      // Landscape 320 x 240
#define DISPLAY_WIDTH           320
#define DISPLAY_HEIGHT          240
#define DISPLAY_FALLBACK_ID     0x9341U // Confirmed working ILI9341-compatible driver
#define DISPLAY_WRITE_ONLY_ID   0xD3D3U // Observed from readID() on COM5

// -----------------------------------------------------------------------------
// Touch Configuration (NO BLIND GUESSING — verify via touch-controller-test.ino)
// -----------------------------------------------------------------------------
// Status on COM5 as of last hardware test:
//   touch-controller-test.ino returned "found 0" resistive pairs.
// Set TOUCH_AUTO_DETECT_PINS to 0 and TOUCH_CALIBRATION_VERIFIED to 1 ONLY
// after running touch-controller-test.ino successfully on real hardware.
#define TOUCH_AUTO_DETECT_PINS      1
#define TOUCH_CALIBRATION_VERIFIED  0

// Fallback placeholders (used ONLY when TOUCH_AUTO_DETECT_PINS == 0)
#define TOUCH_PIN_XP                8
#define TOUCH_PIN_XM                A2
#define TOUCH_PIN_YP                A3
#define TOUCH_PIN_YM                9

// PLACEHOLDER calibration values — replace with verified touch-controller-test output!
#define TOUCH_SWAP_XY               1
#define TOUCH_TS_LEFT               150
#define TOUCH_TS_RIGHT              920
#define TOUCH_TS_TOP                150
#define TOUCH_TS_BOTTOM             920

#define TOUCH_MIN_PRESSURE          150
#define TOUCH_MAX_PRESSURE          1000
#define TOUCH_RX_OHMS               300U
#define TOUCH_DEBOUNCE_MS           40UL

// -----------------------------------------------------------------------------
// NRF24L01 Transmitter Configuration (CONDITIONAL PIN ALLOCATION!)
// -----------------------------------------------------------------------------
// IMPORTANT PIN CONFLICT NOTE:
//   - A5 is the ONLY completely free header pin when SHD-001 is seated.
//   - D10..D13 are wired to the shield's SD card slot (SD_SS/DI/DO/SCK) and
//     shared with the UNO 2x3 ICSP header (MOSI/MISO/SCK).
//   - D10 (NRF_CSN_PIN) is ONLY safe when NO SD card is inserted in SHD-001.
//   - NEVER connect NRF24L01 VCC to 5V! Use a regulated 3.3V supply with
//     10 uF + 100 nF decoupling capacitors across VCC and GND.
#define NRF_CE_PIN                  A5      // Only completely free UNO pin
#define NRF_CSN_PIN                 10U     // Shared with shield SD_SS (SD slot MUST be empty)
#define NRF_CHANNEL                 108U    // 2508 MHz (above Wi-Fi ch 1..11)
#define NRF_TX_INTERVAL_MS          2000UL  // Non-blocking periodic telemetry interval
#define NRF_ADDR_STR                "SST01"
constexpr uint8_t NRF_TX_ADDRESS[5] = {'S', 'S', 'T', '0', '1'};

// -----------------------------------------------------------------------------
// Demo Telemetry Packet (13 bytes, packed, little-endian on AVR)
// NON-SAFETY-CRITICAL DEMO TELEMETRY ONLY
// -----------------------------------------------------------------------------
#define TELEMETRY_PROTO_VERSION     0x01U

// demoStatusFlags bit definitions (local UI demonstration only)
#define DEMO_FLAG_SESSION_RUNNING   (1U << 0)
#define DEMO_FLAG_SESSION_PAUSED    (1U << 1)
#define DEMO_FLAG_TOUCH_READY       (1U << 2)
#define DEMO_FLAG_TOUCH_CALIBRATED  (1U << 3)

struct __attribute__((packed)) DemoTelemetryPacket {
  uint8_t  version;          // Byte 0:     Protocol version (0x01)
  uint8_t  nodeId;           // Byte 1:     Transmitter node ID (0x01)
  uint16_t seqNumber;        // Bytes 2..3: Incrementing TX attempt counter
  uint32_t uptimeMs;         // Bytes 4..7: Sender uptime (millis())
  uint16_t demoSessionId;    // Bytes 8..9: Local demo session ID
  uint8_t  demoLaneId;       // Byte 10:    Selected demo lane (1..10)
  uint8_t  demoStatusFlags;  // Byte 11:    Local UI / HW status flags
  uint8_t  checksum;         // Byte 12:    XOR of bytes 0..11
};

// -----------------------------------------------------------------------------
// UI Theme Palette (RGB565 — dark theme, avoids red/green range signals)
// -----------------------------------------------------------------------------
namespace Theme {
constexpr uint16_t BG          = 0x0841U;
constexpr uint16_t BAR_BG      = 0x08C4U;
constexpr uint16_t CARD_BG     = 0x10E5U;
constexpr uint16_t CARD_PRESS  = 0x1988U;
constexpr uint16_t BORDER      = 0x328AU;
constexpr uint16_t ACCENT      = 0x05FFU;  // Cyan-blue primary accent
constexpr uint16_t ACCENT_ALT  = 0x4C9FU;  // Sky-blue secondary accent
constexpr uint16_t WARN        = 0xFD20U;  // Amber for errors/uncalibrated states
constexpr uint16_t TEXT_MAIN   = 0xFFFFU;
constexpr uint16_t TEXT_SUB    = 0xBDF7U;
constexpr uint16_t TEXT_MUTED  = 0x7BEFU;
}  // namespace Theme

// -----------------------------------------------------------------------------
// Shared Application State
// -----------------------------------------------------------------------------
enum class ScreenId : uint8_t {
  HOME = 0,
  DEVICE_INFO,
  WIRELESS,
  DEMO_SESSION,
  DIAGNOSTICS,
  SETTINGS
};

enum class SessionState : uint8_t {
  IDLE = 0,
  RUNNING,
  PAUSED
};

enum class RfLastResult : uint8_t {
  NONE = 0,
  ACK_OK,
  NO_ACK,
  OFFLINE
};

struct RfStats {
  bool         initialized;
  uint32_t     txAttempts;
  uint32_t     txAckOk;
  uint32_t     txAckFail;
  uint16_t     lastSeq;
  RfLastResult lastResult;
};

struct DemoSession {
  uint16_t     sessionId;
  uint8_t      laneId;
  SessionState state;
  uint32_t     elapsedSec;
  uint32_t     lastTickMs;
};

struct TouchInfo {
  bool    ready;
  bool    calibrated;
  uint8_t xp;
  uint8_t xm;
  uint8_t yp;
  uint8_t ym;
  int16_t lastRawX;
  int16_t lastRawY;
  int16_t lastRawZ;
  int16_t lastPx;
  int16_t lastPy;
};

struct AppState {
  ScreenId    screen;
  ScreenId    prevScreen;
  uint16_t    rawDisplayId;
  uint16_t    activeDisplayId;
  uint16_t    errorCount;
  bool        screenDirty;
  bool        statsDirty;
  RfStats     rf;
  DemoSession session;
  TouchInfo   touch;
};

#endif  // APP_CONFIG_H
