/**
 * @file    rf_tx.h
 * @project Smart Shooting Training System — UNO Display Controller
 * @brief   NRF24L01 transmitter-only wrapper (no receiver/relay functions).
 */

#ifndef RF_TX_H
#define RF_TX_H

#include "app_config.h"

namespace RfTx {

// Initializes the NRF24L01 radio in TX-only mode. Non-fatal on failure:
// updates state.rf.initialized and increments state.errorCount if absent.
bool begin(AppState& state);

// Non-blocking scheduler: transmits one DemoTelemetryPacket every
// NRF_TX_INTERVAL_MS when initialized. Does nothing if radio is offline.
void update(AppState& state, uint32_t nowMs);

// Computes XOR integrity byte over bytes 0..len-2 of a packet buffer.
uint8_t computeChecksum(const uint8_t* data, uint8_t len);

}  // namespace RfTx

#endif  // RF_TX_H
