/**
 * @file    touch_input.cpp
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   Debounced resistive touch polling with safe TFT shared-pin restore.
 */

#include "touch_input.h"
#include "TouchScreen_kbv.h"

namespace {

TouchScreen_kbv g_ts(TOUCH_PIN_XP, TOUCH_PIN_YP, TOUCH_PIN_XM, TOUCH_PIN_YM,
                     TOUCH_RX_OHMS);

uint8_t  g_xp         = TOUCH_PIN_XP;
uint8_t  g_xm         = TOUCH_PIN_XM;
uint8_t  g_yp         = TOUCH_PIN_YP;
uint8_t  g_ym         = TOUCH_PIN_YM;
bool     g_wasDown    = false;
bool     g_tapFired   = false;
uint32_t g_downStart  = 0UL;

void restoreSharedPins() {
  pinMode(g_yp, OUTPUT);
  pinMode(g_xm, OUTPUT);
  digitalWrite(g_yp, HIGH);
  digitalWrite(g_xm, HIGH);
}

int16_t mapClamped(int16_t val, int16_t inMin, int16_t inMax, int16_t outMin, int16_t outMax) {
  const int32_t mapped = map(val, inMin, inMax, outMin, outMax);
  if (mapped < outMin) return outMin;
  if (mapped > outMax) return outMax;
  return static_cast<int16_t>(mapped);
}

#if TOUCH_AUTO_DETECT_PINS
bool scanPins() {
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
    return true;
  }
  return false;
}
#endif

}  // namespace

namespace TouchInput {

bool begin(AppState& state) {
  state.touch.calibrated = (TOUCH_CALIBRATION_VERIFIED != 0);
  state.touch.lastRawX   = 0;
  state.touch.lastRawY   = 0;
  state.touch.lastRawZ   = 0;
  state.touch.lastPx     = -1;
  state.touch.lastPy     = -1;

#if TOUCH_AUTO_DETECT_PINS
  const bool ok = scanPins();
#else
  const bool ok = true;
#endif

  state.touch.ready = ok;
  state.touch.xp    = g_xp;
  state.touch.xm    = g_xm;
  state.touch.yp    = g_yp;
  state.touch.ym    = g_ym;

  if (ok) {
    g_ts = TouchScreen_kbv(g_xp, g_yp, g_xm, g_ym, TOUCH_RX_OHMS);
    Serial.print(F("[TOUCH] Ready: XP=D"));
    Serial.print(g_xp);
    Serial.print(F(" XM=A"));
    Serial.print(g_xm - A0);
    Serial.print(F(" YP=A"));
    Serial.print(g_yp - A0);
    Serial.print(F(" YM=D"));
    Serial.println(g_ym);
  } else {
    state.errorCount++;
    Serial.println(F("[TOUCH] Not detected (0..1 pairs found). UI runs display-only."));
  }
  return ok;
}

void poll(AppState& state, uint32_t nowMs, bool& outDown, bool& outTap,
          int16_t& outX, int16_t& outY) {
  outDown = false;
  outTap  = false;
  outX    = -1;
  outY    = -1;

  if (!state.touch.ready) {
    return;
  }

  TSPoint_kbv p = g_ts.getPoint();
  restoreSharedPins();

  const bool pressed = (p.z >= TOUCH_MIN_PRESSURE && p.z <= TOUCH_MAX_PRESSURE);
  if (pressed) {
    const int16_t xSrc = (TOUCH_SWAP_XY != 0) ? p.y : p.x;
    const int16_t ySrc = (TOUCH_SWAP_XY != 0) ? p.x : p.y;
    outX = mapClamped(xSrc, TOUCH_TS_LEFT, TOUCH_TS_RIGHT, 0, DISPLAY_WIDTH - 1);
    outY = mapClamped(ySrc, TOUCH_TS_TOP, TOUCH_TS_BOTTOM, 0, DISPLAY_HEIGHT - 1);
    outDown = true;

    state.touch.lastRawX = p.x;
    state.touch.lastRawY = p.y;
    state.touch.lastRawZ = p.z;
    state.touch.lastPx   = outX;
    state.touch.lastPy   = outY;

    if (!g_wasDown) {
      g_wasDown   = true;
      g_downStart = nowMs;
      g_tapFired  = false;
    } else if (!g_tapFired && (nowMs - g_downStart >= TOUCH_DEBOUNCE_MS)) {
      g_tapFired = true;
      outTap     = true;
    }
  } else {
    g_wasDown  = false;
    g_tapFired = false;
  }
}

}  // namespace TouchInput
