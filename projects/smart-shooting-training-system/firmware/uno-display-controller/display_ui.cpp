/**
 * @file    display_ui.cpp
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   Compact, modular 6-screen TFT UI for 320x240 landscape display.
 *          No String heap allocation and no printf/float bloat.
 */

#include "display_ui.h"
#include <MCUFRIEND_kbv.h>

namespace {

struct Rect {
  int16_t x, y, w, h;
};

MCUFRIEND_kbv g_tft;
uint32_t      g_lastUptimeSec   = 0xFFFFFFFFUL;
uint32_t      g_lastSessSec     = 0xFFFFFFFFUL;
int16_t       g_diagLastX       = -1;
int16_t       g_diagLastY       = -1;

// Shared sub-screen navigation footer buttons
constexpr Rect kBtnBack  = {10, 198, 102, 34};
constexpr Rect kBtnHome  = {208, 198, 102, 34};

// Home Dashboard 2x3 grid (slot 5 is a live TX/ACK summary tile)
constexpr Rect kHomeDemo = {12, 66, 142, 46};
constexpr Rect kHomeRf   = {166, 66, 142, 46};
constexpr Rect kHomeInfo = {12, 120, 142, 46};
constexpr Rect kHomeDiag = {166, 120, 142, 46};
constexpr Rect kHomeSet  = {12, 174, 142, 46};
constexpr Rect kHomeStat = {166, 174, 142, 46};

// Wireless screen button
constexpr Rect kBtnRfRetry = {216, 152, 92, 34};

// Demo Session buttons
constexpr Rect kBtnStart = {12, 146, 94, 40};
constexpr Rect kBtnPause = {113, 146, 94, 40};
constexpr Rect kBtnStop  = {214, 146, 94, 40};

// Diagnostics touch-test area
constexpr Rect kDiagPad  = {178, 52, 130, 136};

// Settings demo lane stepper buttons
constexpr Rect kBtnLaneMinus = {178, 86, 42, 36};
constexpr Rect kBtnLanePlus  = {264, 86, 42, 36};

bool inRect(int16_t px, int16_t py, const Rect& r) {
  return (px >= r.x && px < (r.x + r.w) && py >= r.y && py < (r.y + r.h));
}

void print2Digit(uint32_t v) {
  if (v < 10UL) g_tft.print('0');
  g_tft.print(v);
}

void printHex16(uint16_t v) {
  g_tft.print(F("0x"));
  if (v < 0x1000U) g_tft.print('0');
  if (v < 0x0100U) g_tft.print('0');
  if (v < 0x0010U) g_tft.print('0');
  g_tft.print(v, HEX);
}

void printMmSs(uint32_t totalSec) {
  print2Digit((totalSec / 60UL) % 100UL);
  g_tft.print(':');
  print2Digit(totalSec % 60UL);
}

void printHhMmSs(uint32_t totalSec) {
  print2Digit(totalSec / 3600UL);
  g_tft.print(':');
  print2Digit((totalSec / 60UL) % 60UL);
  g_tft.print(':');
  print2Digit(totalSec % 60UL);
}

const __FlashStringHelper* rfLastResultStr(RfLastResult res) {
  switch (res) {
    case RfLastResult::ACK_OK:  return F("ACK OK ");
    case RfLastResult::NO_ACK:  return F("NO ACK ");
    case RfLastResult::OFFLINE: return F("OFFLINE");
    default:                    return F("WAITING");
  }
}

const __FlashStringHelper* sessionStateStr(SessionState s) {
  switch (s) {
    case SessionState::RUNNING: return F("RUNNING");
    case SessionState::PAUSED:  return F("PAUSED ");
    default:                    return F("IDLE   ");
  }
}

void drawButton(const Rect& r, const __FlashStringHelper* label,
                uint16_t borderColor, bool pressed = false) {
  g_tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, pressed ? Theme::CARD_PRESS : Theme::CARD_BG);
  g_tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, borderColor);
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(1);
  // Approximate center vertically for 8 px font height
  const int16_t tx = r.x + 8;
  const int16_t ty = r.y + (r.h - 8) / 2;
  g_tft.setCursor(tx, ty);
  g_tft.print(label);
}

void drawCenteredBtn(const Rect& r, const __FlashStringHelper* label,
                     uint8_t charCount, uint16_t borderColor, uint8_t size = 1) {
  g_tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, Theme::CARD_BG);
  g_tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, borderColor);
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(size);
  const int16_t tw = charCount * 6 * size;
  const int16_t th = 8 * size;
  g_tft.setCursor(r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2);
  g_tft.print(label);
}

void drawTopBar(const __FlashStringHelper* title, uint16_t accent) {
  g_tft.fillRect(0, 0, DISPLAY_WIDTH, 38, Theme::BAR_BG);
  g_tft.fillRect(0, 38, DISPLAY_WIDTH, 2, accent);
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(12, 11);
  g_tft.print(title);
}

void drawNavFooter(const __FlashStringHelper* centerNote) {
  g_tft.fillRect(0, 192, DISPLAY_WIDTH, 48, Theme::BAR_BG);
  g_tft.drawFastHLine(0, 192, DISPLAY_WIDTH, Theme::BORDER);
  drawCenteredBtn(kBtnBack, F("< BACK"), 6, Theme::BORDER);
  drawCenteredBtn(kBtnHome, F("HOME"), 4, Theme::ACCENT);
  g_tft.setTextColor(Theme::TEXT_MUTED);
  g_tft.setTextSize(1);
  g_tft.setCursor(124, 211);
  g_tft.print(centerNote);
}

void drawHomeStatusStrip(const AppState& state) {
  g_tft.fillRect(0, 40, DISPLAY_WIDTH, 18, Theme::BG);
  g_tft.drawFastHLine(0, 58, DISPLAY_WIDTH, Theme::BORDER);
  g_tft.setTextSize(1);

  g_tft.setCursor(10, 45);
  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.print(F("CTRL:OK  "));

  g_tft.setTextColor(state.rf.initialized ? Theme::ACCENT : Theme::WARN);
  g_tft.print(state.rf.initialized ? F("NRF:OK  ") : F("NRF:ERR "));

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.print(F("NODE:01  MODE:DEMO"));
}

void drawHomeTxTile(const AppState& state) {
  g_tft.fillRoundRect(kHomeStat.x, kHomeStat.y, kHomeStat.w, kHomeStat.h, 5, Theme::BAR_BG);
  g_tft.drawRoundRect(kHomeStat.x, kHomeStat.y, kHomeStat.w, kHomeStat.h, 5, Theme::BORDER);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_MUTED);
  g_tft.setCursor(kHomeStat.x + 8, kHomeStat.y + 8);
  g_tft.print(F("TX/ACK/FAIL"));
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setCursor(kHomeStat.x + 8, kHomeStat.y + 24);
  g_tft.print(state.rf.txAttempts);
  g_tft.print('/');
  g_tft.print(state.rf.txAckOk);
  g_tft.print('/');
  g_tft.print(state.rf.txAckFail);
}

void drawHome(const AppState& state) {
  g_tft.fillScreen(Theme::BG);
  g_tft.fillRect(0, 0, DISPLAY_WIDTH, 38, Theme::BAR_BG);
  g_tft.fillRect(0, 38, DISPLAY_WIDTH, 2, Theme::ACCENT);

  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(16, 11);
  g_tft.print(F("SMART SHOOTING SYSTEM"));

  drawHomeStatusStrip(state);

  drawCenteredBtn(kHomeDemo, F("DEMO SESSION"), 12, Theme::ACCENT);
  drawCenteredBtn(kHomeRf,   F("WIRELESS"), 8, Theme::ACCENT);
  drawCenteredBtn(kHomeInfo, F("DEVICE INFO"), 11, Theme::ACCENT_ALT);
  drawCenteredBtn(kHomeDiag, F("DIAGNOSTICS"), 11, Theme::ACCENT_ALT);
  drawCenteredBtn(kHomeSet,  F("SETTINGS"), 8, Theme::BORDER);
  drawHomeTxTile(state);

  g_tft.setTextColor(Theme::TEXT_MUTED);
  g_tft.setTextSize(1);
  g_tft.setCursor(12, 228);
  g_tft.print(F("BENCHTOP DEMO ONLY - NO RANGE I/O"));
}

void drawDeviceInfo(const AppState& state) {
  g_tft.fillScreen(Theme::BG);
  drawTopBar(F("DEVICE INFO"), Theme::ACCENT_ALT);

  g_tft.fillRoundRect(12, 50, 296, 132, 6, Theme::CARD_BG);
  g_tft.drawRoundRect(12, 50, 296, 132, 6, Theme::BORDER);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_SUB);

  g_tft.setCursor(22, 62);
  g_tft.print(F("Controller : " CONTROLLER_NAME_STR " (Node 01)"));
  g_tft.setCursor(22, 80);
  g_tft.print(F("Board      : Arduino UNO / ATmega328P"));
  g_tft.setCursor(22, 98);
  g_tft.print(F("Display    : 320x240 Drv "));
  printHex16(state.activeDisplayId);
  g_tft.print(F(" (raw "));
  printHex16(state.rawDisplayId);
  g_tft.print(')');

  g_tft.setCursor(22, 116);
  g_tft.print(F("Touch      : "));
  if (!state.touch.ready) {
    g_tft.setTextColor(Theme::WARN);
    g_tft.print(F("NOT DETECTED"));
  } else if (!state.touch.calibrated) {
    g_tft.setTextColor(Theme::WARN);
    g_tft.print(F("DETECTED (UNCAL)"));
  } else {
    g_tft.setTextColor(Theme::ACCENT);
    g_tft.print(F("READY (CALIBRATED)"));
  }

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setCursor(22, 134);
  g_tft.print(F("NRF24L01   : "));
  g_tft.setTextColor(state.rf.initialized ? Theme::ACCENT : Theme::WARN);
  g_tft.print(state.rf.initialized ? F("INIT OK") : F("INIT ERROR / OFFLINE"));

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setCursor(22, 152);
  g_tft.print(F("Firmware   : " FW_VERSION_STR));

  drawNavFooter(F("INFO"));
}

void drawWirelessStats(const AppState& state) {
  g_tft.fillRect(20, 116, 190, 62, Theme::CARD_BG);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_SUB);

  g_tft.setCursor(22, 118);
  g_tft.print(F("TX Attempts : "));
  g_tft.print(state.rf.txAttempts);

  g_tft.setCursor(22, 133);
  g_tft.print(F("ACK OK      : "));
  g_tft.print(state.rf.txAckOk);

  g_tft.setCursor(22, 148);
  g_tft.print(F("ACK Failed  : "));
  g_tft.print(state.rf.txAckFail);

  g_tft.setCursor(22, 163);
  g_tft.print(F("Last Status : "));
  g_tft.setTextColor((state.rf.lastResult == RfLastResult::ACK_OK) ? Theme::ACCENT : Theme::WARN);
  g_tft.print(rfLastResultStr(state.rf.lastResult));
}

void drawWireless(const AppState& state) {
  g_tft.fillScreen(Theme::BG);
  drawTopBar(F("WIRELESS (TX)"), Theme::ACCENT);

  g_tft.fillRoundRect(12, 48, 296, 136, 6, Theme::CARD_BG);
  g_tft.drawRoundRect(12, 48, 296, 136, 6, Theme::BORDER);
  g_tft.setTextSize(1);

  g_tft.setCursor(22, 58);
  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.print(F("NRF Status  : "));
  g_tft.setTextColor(state.rf.initialized ? Theme::ACCENT : Theme::WARN);
  g_tft.print(state.rf.initialized ? F("INITIALIZED") : F("ERROR / OFFLINE"));

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setCursor(22, 73);
  g_tft.print(F("Channel     : 108 (2508 MHz)"));
  g_tft.setCursor(22, 88);
  g_tft.print(F("Data Rate   : 250 kbps | ACK ON"));
  g_tft.setCursor(22, 103);
  g_tft.print(F("Dest Addr   : \"" NRF_ADDR_STR "\" (CE=A5 CSN=D10)"));

  drawWirelessStats(state);
  drawCenteredBtn(kBtnRfRetry, F("RETRY"), 5, Theme::ACCENT);
  drawNavFooter(F("TX ONLY"));
}

void drawDemoSessionValues(const AppState& state) {
  g_tft.fillRect(102, 58, 198, 72, Theme::CARD_BG);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_MAIN);

  g_tft.setCursor(104, 62);
  g_tft.print(state.session.sessionId);
  g_tft.setCursor(104, 80);
  g_tft.print(F("LANE "));
  g_tft.print(state.session.laneId);
  g_tft.setCursor(104, 98);
  g_tft.setTextColor(Theme::ACCENT);
  g_tft.print(sessionStateStr(state.session.state));

  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(104, 114);
  printMmSs(state.session.elapsedSec);
}

void drawDemoSession(const AppState& state) {
  g_tft.fillScreen(Theme::BG);
  drawTopBar(F("DEMO SESSION"), Theme::ACCENT);

  g_tft.fillRoundRect(12, 48, 296, 90, 6, Theme::CARD_BG);
  g_tft.drawRoundRect(12, 48, 296, 90, 6, Theme::BORDER);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setCursor(22, 62);
  g_tft.print(F("Session ID :"));
  g_tft.setCursor(22, 80);
  g_tft.print(F("Demo Lane  :"));
  g_tft.setCursor(22, 98);
  g_tft.print(F("Status     :"));
  g_tft.setCursor(22, 118);
  g_tft.print(F("Elapsed    :"));

  g_tft.setTextColor(Theme::WARN);
  g_tft.setCursor(204, 62);
  g_tft.print(F("LOCAL DEMO"));

  drawDemoSessionValues(state);

  drawCenteredBtn(kBtnStart, F("START"), 5, Theme::ACCENT);
  drawCenteredBtn(kBtnPause, F("PAUSE"), 5, Theme::WARN);
  drawCenteredBtn(kBtnStop,  F("STOP"), 4, Theme::BORDER);

  drawNavFooter(F("NO LIVE IO"));
}

void drawDiagValues(const AppState& state, uint32_t uptimeSec) {
  g_tft.fillRect(16, 54, 152, 128, Theme::CARD_BG);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_SUB);

  g_tft.setCursor(18, 60);
  g_tft.print(F("NRF : "));
  g_tft.setTextColor(state.rf.initialized ? Theme::ACCENT : Theme::WARN);
  g_tft.print(state.rf.initialized ? F("OK") : F("ERR"));

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setCursor(18, 76);
  g_tft.print(F("TX/OK: "));
  g_tft.print(state.rf.txAttempts);
  g_tft.print('/');
  g_tft.print(state.rf.txAckOk);

  g_tft.setCursor(18, 92);
  g_tft.print(F("FAIL : "));
  g_tft.print(state.rf.txAckFail);

  g_tft.setCursor(18, 108);
  g_tft.print(F("UP   : "));
  printHhMmSs(uptimeSec);

  g_tft.setCursor(18, 124);
  g_tft.print(F("ERRS : "));
  g_tft.print(state.errorCount);

  g_tft.setCursor(18, 140);
  g_tft.print(F("FW   : " FW_VERSION_STR));

  g_tft.setCursor(18, 156);
  g_tft.print(F("TCH  : "));
  g_tft.print(state.touch.lastPx);
  g_tft.print(',');
  g_tft.print(state.touch.lastPy);
}

void drawDiagnostics(const AppState& state, uint32_t uptimeSec) {
  g_tft.fillScreen(Theme::BG);
  drawTopBar(F("DIAGNOSTICS"), Theme::ACCENT_ALT);

  g_tft.fillRoundRect(12, 48, 160, 138, 6, Theme::CARD_BG);
  g_tft.drawRoundRect(12, 48, 160, 138, 6, Theme::BORDER);
  drawDiagValues(state, uptimeSec);

  // Interactive touch test pad
  g_tft.fillRoundRect(kDiagPad.x, kDiagPad.y - 4, kDiagPad.w, kDiagPad.h + 4, 6, Theme::CARD_BG);
  g_tft.drawRoundRect(kDiagPad.x, kDiagPad.y - 4, kDiagPad.w, kDiagPad.h + 4, 6, Theme::ACCENT);
  g_tft.setTextColor(Theme::TEXT_MUTED);
  g_tft.setTextSize(1);
  g_tft.setCursor(kDiagPad.x + 12, kDiagPad.y + 4);
  g_tft.print(F("TOUCH TEST PAD"));
  g_diagLastX = -1;
  g_diagLastY = -1;

  drawNavFooter(F("DIAG"));
}

void drawSettingsLane(const AppState& state) {
  g_tft.fillRect(224, 92, 36, 24, Theme::CARD_BG);
  g_tft.setTextColor(Theme::TEXT_MAIN);
  g_tft.setTextSize(2);
  g_tft.setCursor(232, 96);
  g_tft.print(state.session.laneId);
}

void drawSettings(const AppState& state) {
  g_tft.fillScreen(Theme::BG);
  drawTopBar(F("SETTINGS"), Theme::BORDER);

  g_tft.fillRoundRect(12, 48, 296, 136, 6, Theme::CARD_BG);
  g_tft.drawRoundRect(12, 48, 296, 136, 6, Theme::BORDER);
  g_tft.setTextSize(1);
  g_tft.setTextColor(Theme::TEXT_SUB);

  g_tft.setCursor(22, 62);
  g_tft.print(F("Backlight : Fixed / N/A (unsupported)"));

  g_tft.setCursor(22, 100);
  g_tft.print(F("Demo Lane (1..10) :"));
  drawCenteredBtn(kBtnLaneMinus, F("-"), 1, Theme::BORDER, 2);
  drawSettingsLane(state);
  drawCenteredBtn(kBtnLanePlus, F("+"), 1, Theme::ACCENT, 2);

  g_tft.setTextColor(Theme::TEXT_SUB);
  g_tft.setCursor(22, 140);
  g_tft.print(F("RF Config : CH 108 | 250k | PA_LOW | ACK"));
  g_tft.setCursor(22, 158);
  g_tft.print(F("Addr/Pins : \"" NRF_ADDR_STR "\" | CE=A5 CSN=D10"));

  drawNavFooter(F("CONFIG"));
}

void navigateTo(AppState& state, ScreenId next) {
  state.prevScreen  = state.screen;
  state.screen      = next;
  state.screenDirty = true;
}

}  // namespace

namespace DisplayUi {

void beginTft(AppState& state) {
  pinMode(NRF_CSN_PIN, OUTPUT);
  digitalWrite(NRF_CSN_PIN, HIGH);

  state.rawDisplayId    = g_tft.readID();
  state.activeDisplayId = (state.rawDisplayId == DISPLAY_WRITE_ONLY_ID)
                              ? DISPLAY_FALLBACK_ID
                              : state.rawDisplayId;
  g_tft.begin(state.activeDisplayId);
  g_tft.setRotation(DISPLAY_ROTATION);
  g_tft.setTextWrap(false);
}

void renderIfDirty(AppState& state) {
  if (!state.screenDirty) {
    return;
  }
  state.screenDirty = false;
  state.statsDirty  = false;

  const uint32_t upSec = millis() / 1000UL;
  g_lastUptimeSec = upSec;
  g_lastSessSec   = state.session.elapsedSec;

  switch (state.screen) {
    case ScreenId::HOME:         drawHome(state); break;
    case ScreenId::DEVICE_INFO:  drawDeviceInfo(state); break;
    case ScreenId::WIRELESS:     drawWireless(state); break;
    case ScreenId::DEMO_SESSION: drawDemoSession(state); break;
    case ScreenId::DIAGNOSTICS:  drawDiagnostics(state, upSec); break;
    case ScreenId::SETTINGS:     drawSettings(state); break;
    default:                     drawHome(state); break;
  }
}

void refreshLiveFields(AppState& state, uint32_t nowMs) {
  const uint32_t upSec = nowMs / 1000UL;

  if (state.statsDirty) {
    state.statsDirty = false;
    if (state.screen == ScreenId::HOME) {
      drawHomeStatusStrip(state);
      drawHomeTxTile(state);
    } else if (state.screen == ScreenId::WIRELESS) {
      drawWirelessStats(state);
    } else if (state.screen == ScreenId::DIAGNOSTICS) {
      drawDiagValues(state, upSec);
      g_lastUptimeSec = upSec;
    }
  }

  if (state.screen == ScreenId::DEMO_SESSION && state.session.elapsedSec != g_lastSessSec) {
    g_lastSessSec = state.session.elapsedSec;
    drawDemoSessionValues(state);
  }

  if (state.screen == ScreenId::DIAGNOSTICS && upSec != g_lastUptimeSec) {
    g_lastUptimeSec = upSec;
    drawDiagValues(state, upSec);
  }
}

bool handleTap(AppState& state, int16_t px, int16_t py) {
  if (state.screen == ScreenId::HOME) {
    if (inRect(px, py, kHomeDemo)) {
      drawButton(kHomeDemo, F("DEMO SESSION"), Theme::TEXT_MAIN, true);
      navigateTo(state, ScreenId::DEMO_SESSION);
    } else if (inRect(px, py, kHomeRf)) {
      drawButton(kHomeRf, F("WIRELESS"), Theme::TEXT_MAIN, true);
      navigateTo(state, ScreenId::WIRELESS);
    } else if (inRect(px, py, kHomeInfo)) {
      drawButton(kHomeInfo, F("DEVICE INFO"), Theme::TEXT_MAIN, true);
      navigateTo(state, ScreenId::DEVICE_INFO);
    } else if (inRect(px, py, kHomeDiag)) {
      drawButton(kHomeDiag, F("DIAGNOSTICS"), Theme::TEXT_MAIN, true);
      navigateTo(state, ScreenId::DIAGNOSTICS);
    } else if (inRect(px, py, kHomeSet)) {
      drawButton(kHomeSet, F("SETTINGS"), Theme::TEXT_MAIN, true);
      navigateTo(state, ScreenId::SETTINGS);
    }
    return false;
  }

  // Common BACK / HOME navigation footer
  if (inRect(px, py, kBtnHome)) {
    drawCenteredBtn(kBtnHome, F("HOME"), 4, Theme::TEXT_MAIN);
    navigateTo(state, ScreenId::HOME);
    return false;
  }
  if (inRect(px, py, kBtnBack)) {
    drawCenteredBtn(kBtnBack, F("< BACK"), 6, Theme::TEXT_MAIN);
    navigateTo(state, (state.prevScreen == state.screen) ? ScreenId::HOME : state.prevScreen);
    return false;
  }

  if (state.screen == ScreenId::WIRELESS && inRect(px, py, kBtnRfRetry)) {
    drawCenteredBtn(kBtnRfRetry, F("RETRY"), 5, Theme::TEXT_MAIN);
    return true;
  }

  if (state.screen == ScreenId::DEMO_SESSION) {
    if (inRect(px, py, kBtnStart)) {
      if (state.session.state == SessionState::IDLE) {
        state.session.sessionId++;
        state.session.elapsedSec = 0UL;
      }
      state.session.state      = SessionState::RUNNING;
      state.session.lastTickMs = millis();
      drawDemoSessionValues(state);
    } else if (inRect(px, py, kBtnPause)) {
      if (state.session.state == SessionState::RUNNING) {
        state.session.state = SessionState::PAUSED;
        drawDemoSessionValues(state);
      }
    } else if (inRect(px, py, kBtnStop)) {
      state.session.state      = SessionState::IDLE;
      state.session.elapsedSec = 0UL;
      drawDemoSessionValues(state);
    }
  } else if (state.screen == ScreenId::SETTINGS) {
    if (inRect(px, py, kBtnLaneMinus) && state.session.laneId > 1U) {
      state.session.laneId--;
      drawSettingsLane(state);
    } else if (inRect(px, py, kBtnLanePlus) && state.session.laneId < 10U) {
      state.session.laneId++;
      drawSettingsLane(state);
    }
  }
  return false;
}

void handleHold(AppState& state, int16_t px, int16_t py) {
  if (state.screen != ScreenId::DIAGNOSTICS) {
    return;
  }
  if (!inRect(px, py, kDiagPad)) {
    return;
  }
  if (px == g_diagLastX && py == g_diagLastY) {
    return;
  }
  if (g_diagLastX >= 0) {
    g_tft.drawFastHLine(g_diagLastX - 6, g_diagLastY, 13, Theme::CARD_BG);
    g_tft.drawFastVLine(g_diagLastX, g_diagLastY - 6, 13, Theme::CARD_BG);
  }
  if (py > kDiagPad.y + 20 && py < kDiagPad.y + kDiagPad.h - 10 &&
      px > kDiagPad.x + 8 && px < kDiagPad.x + kDiagPad.w - 8) {
    g_tft.drawFastHLine(px - 6, py, 13, Theme::ACCENT);
    g_tft.drawFastVLine(px, py - 6, 13, Theme::ACCENT);
    g_diagLastX = px;
    g_diagLastY = py;
  }
}

}  // namespace DisplayUi
