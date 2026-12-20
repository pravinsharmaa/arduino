# Firmware Architecture — Smart Shooting Training System

Proposed firmware architecture designed for simplicity, determinism, and hardware independence on the current ATmega328P prototype while enabling clean migration to future MCUs (ESP32, STM32, etc.).

## 1. Design Constraints

- **Current MCU:** ATmega328P (2 KB SRAM, 32 KB Flash, single-core, 8-bit, no RTOS needed).
- **Avoid over-engineering:** No microservices architecture, dynamic plugin loaders, heavy event buses, or heap-intensive frameworks.
- **Unverified Display:** The display driver layer remains an unimplemented boundary until `SHD-001` controller identification completes.
- **Safety Boundary:** Firmware handles *display and simulated training-console data only* at this stage.

## 2. Layered Module Architecture

```text
+----------------------------------------------------------------+
| Application Layer (smart-shooting-console.ino)                 |
|  - Cooperative loop scheduler (millis()-based)                 |
|  - Simulated session state machine (IDLE, DEMO_RUN, SUMMARY)   |
|  - UI screen orchestration (simulated console data only)       |
+----------------------------------------------------------------+
                                |
                                v
+----------------------------------------------------------------+
| Services / Domain Modules (lightweight .h/.cpp, static alloc)  |
|  - ConsoleModel      : simulated session/lane/timer data       |
|  - DisplayPresenter  : formats data into draw calls            |
|  - Diagnostics       : Serial heartbeat, version & health info |
|  - StorageService    : optional read-only SD wrapper (TBD)     |
+----------------------------------------------------------------+
                                |
                                v
+----------------------------------------------------------------+
| Hardware Abstraction / Driver Layer (implemented post-Phase 0) |
|  - BoardConfig       : verified pin definitions (single source)|
|  - DisplayDriver     : thin wrapper over validated TFT library |
|  - TouchDriver       : TBD (only if touch panel is confirmed)  |
+----------------------------------------------------------------+
                                |
                                v
+----------------------------------------------------------------+
| Platform Core                                                  |
|  - Arduino AVR Core (ATmega328P) today                         |
|  - Future: ESP-IDF / Arduino-ESP32 / STM32 HAL                 |
+----------------------------------------------------------------+
```

## 3. Execution Model

Use a simple cooperative superloop inside `loop()` (no preemptive RTOS, no blocking `delay()` in application mode):

1. Poll non-blocking inputs (currently Serial command stub; future input driver TBD).
2. Advance simulated session timer and state machine on fixed intervals (`millis()`).
3. Mark display dirty only when state/values change to avoid unnecessary redraw flicker and save CPU cycles.
4. Emit periodic diagnostic heartbeat over Serial at a configurable interval.

## 4. Memory Management Strategy (ATmega328P)

- Static allocation only; avoid `String`, `new`, and `malloc`.
- Keep string literals in Flash using `F(...)` and `PROGMEM`.
- Use compact integer types (`uint8_t`, `uint16_t`, `uint32_t`).
- Avoid full-screen framebuffer allocation in SRAM (a 320×240 16-bit framebuffer requires 150 KB, far exceeding the ATmega328P's 2 KB SRAM); render directly via partial dirty-region updates once the TFT controller is confirmed.

## 5. Hardware Integration Strategy

1. **Isolate hardware bring-up:** Keep `firmware/tft-controller-test/` dedicated solely to identifying and validating hardware (`SHD-001`).
2. **Freeze pin map:** Once verified, commit pin definitions into `hardware/pin-mapping.md` and a single board configuration header (`board_config.h`, created once pins are confirmed).
3. **Wrap third-party libraries:** Call the selected TFT library only inside a thin `DisplayDriver` adapter so switching display controllers or migrating to a higher-memory MCU does not require rewriting console state logic.
4. **Companion software separation:** Any future PC/mobile dashboards, communication parsers, or provisioning scripts belong under `software/display/`, `software/communication/`, or `software/device-management/`—not inside the Arduino sketch folder.

## 6. Future Scalability Path

If commercial requirements exceed ATmega328P limits (e.g., rich GUI, networking, multi-lane synchronization, encrypted storage):

- Keep `ConsoleModel` logic and protocol specifications portable.
- Add a new target board configuration / driver adapter (e.g., ESP32 or STM32) without discarding documentation, requirements, or host-side tooling.
- Migrate build system to PlatformIO (scoped to this project folder) only when multi-board builds or unit tests require it.
