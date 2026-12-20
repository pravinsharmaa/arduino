/**
 * @file    rf_tx.cpp
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   Non-blocking NRF24L01 transmitter implementation using RF24 library.
 */

#include "rf_tx.h"
#include <SPI.h>
#include <RF24.h>

namespace {

RF24     g_radio(NRF_CE_PIN, NRF_CSN_PIN);
uint32_t g_lastTxMs = 0UL;
uint16_t g_nextSeq  = 1U;

uint8_t buildDemoFlags(const AppState& state) {
  uint8_t flags = 0U;
  if (state.session.state == SessionState::RUNNING) {
    flags |= DEMO_FLAG_SESSION_RUNNING;
  } else if (state.session.state == SessionState::PAUSED) {
    flags |= DEMO_FLAG_SESSION_PAUSED;
  }
  if (state.touch.ready) {
    flags |= DEMO_FLAG_TOUCH_READY;
  }
  if (state.touch.calibrated) {
    flags |= DEMO_FLAG_TOUCH_CALIBRATED;
  }
  return flags;
}

}  // namespace

namespace RfTx {

uint8_t computeChecksum(const uint8_t* data, uint8_t len) {
  uint8_t x = 0U;
  for (uint8_t i = 0U; i < len; i++) {
    x ^= data[i];
  }
  return x;
}

bool begin(AppState& state) {
  // Ensure SPI SS (D10/CSN) starts HIGH before radio setup.
  pinMode(NRF_CSN_PIN, OUTPUT);
  digitalWrite(NRF_CSN_PIN, HIGH);

  const bool ok = g_radio.begin();
  if (!ok || !g_radio.isChipConnected()) {
    state.rf.initialized = false;
    state.rf.lastResult  = RfLastResult::OFFLINE;
    state.errorCount++;
    state.statsDirty = true;
    Serial.println(F("[RF24] Init FAILED (check 3.3V power, SPI wiring & empty SD slot)"));
    return false;
  }

  g_radio.setChannel(NRF_CHANNEL);
  g_radio.setDataRate(RF24_250KBPS);
  g_radio.setPALevel(RF24_PA_LOW);
  g_radio.setAutoAck(true);
  g_radio.setRetries(5, 15);  // 1500 us delay, 15 retries
  g_radio.setPayloadSize(sizeof(DemoTelemetryPacket));
  g_radio.openWritingPipe(NRF_TX_ADDRESS);
  g_radio.stopListening();    // Transmitter only

  state.rf.initialized = true;
  state.rf.lastResult  = RfLastResult::NONE;
  state.statsDirty     = true;
  g_lastTxMs           = millis();

  Serial.print(F("[RF24] Init OK | ch="));
  Serial.print(NRF_CHANNEL);
  Serial.print(F(" rate=250k addr="));
  Serial.print(F(NRF_ADDR_STR));
  Serial.print(F(" pkt="));
  Serial.print(sizeof(DemoTelemetryPacket));
  Serial.println(F("B ACK=ON"));
  return true;
}

void update(AppState& state, uint32_t nowMs) {
  if (!state.rf.initialized) {
    return;
  }
  if (nowMs - g_lastTxMs < NRF_TX_INTERVAL_MS) {
    return;
  }
  g_lastTxMs = nowMs;

  DemoTelemetryPacket pkt;
  pkt.version         = TELEMETRY_PROTO_VERSION;
  pkt.nodeId          = NODE_ID;
  pkt.seqNumber       = g_nextSeq++;
  pkt.uptimeMs        = nowMs;
  pkt.demoSessionId   = state.session.sessionId;
  pkt.demoLaneId      = state.session.laneId;
  pkt.demoStatusFlags = buildDemoFlags(state);
  pkt.checksum        = computeChecksum(reinterpret_cast<const uint8_t*>(&pkt),
                                        sizeof(pkt) - 1U);

  state.rf.txAttempts++;
  state.rf.lastSeq = pkt.seqNumber;

  // write() returns true ONLY when Auto-ACK is received from a peer.
  const bool acked = g_radio.write(&pkt, sizeof(pkt));
  if (acked) {
    state.rf.txAckOk++;
    state.rf.lastResult = RfLastResult::ACK_OK;
  } else {
    state.rf.txAckFail++;
    state.rf.lastResult = RfLastResult::NO_ACK;
  }
  state.statsDirty = true;

  Serial.print(F("[RF24] TX #"));
  Serial.print(pkt.seqNumber);
  Serial.print(F(" lane="));
  Serial.print(pkt.demoLaneId);
  Serial.print(F(" sess="));
  Serial.print(pkt.demoSessionId);
  Serial.println(acked ? F(" -> ACK OK") : F(" -> NO ACK"));
}

}  // namespace RfTx
