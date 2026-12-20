# Development Roadmap & Testing Strategy

Phased development plan, testing strategy, and hardware integration approach for the **Smart Shooting Training System**.

## 1. Development Phases

| Phase | Name | Primary Goals | Exit Criteria | Status |
| :--- | :--- | :--- | :--- | :--- |
| **Phase 0** | Hardware Identification & Validation | Inspect `MCU-001` (`COM5`, sig `1E 95 0F`) and `SHD-001` (`tftlcd for arduino uno (spiflash)`); verify bare-board diagnostic upload. | `tft-controller-test.ino` compiled & uploaded cleanly on `COM5`. | **Completed** |
| **Phase 1** | Display Bring-Up & Static Home Screen | Install `MCUFRIEND_kbv` (`3.0.0-Release`) + `Adafruit GFX` (`2.0.1`); verify `0x9341` fallback (`readID()` returns `0xD3D3`); render static 320×240 home screen. | Static home screen (`smart-shooting-home-screen.ino`, 59% Flash / 20% SRAM) rendered cleanly on `COM5`. | **Completed** |
| **Phase 2** | Resistive Touch Diagnostics & Interactive UI | Auto-detect touch pins (`XP`/`XM`/`YP`/`YM`), calibrate for `ROTATION=1`, enable touch navigation across 4 placeholder pages + `BACK`. | Verified calibration pasted into `smart-shooting-interactive-console.ino` (74% Flash / 21% SRAM); all 4 panels respond accurately. | **Current** |
| **Phase 3** | Storage, Host Comms & MCU Evaluation | Evaluate SD card (note ATmega328P Flash headroom: only ~26% left on interactive console!) and decide whether to migrate commercial target to ESP32 / STM32 / Mega2560. | Approved Commercial Requirements Specification & MCU selection decision record. | Planned |
| **Phase 4** | Commercial Prototyping & Verification | Custom PCB/enclosure design (if applicable), formal compliance & safety review before any physical facility integration. | Formal design review and test certification sign-off. | TBD |

## 1.1 Hardware Test Results Log

| Date | Sketch | Port / Board | Measured Result | Flash / Global SRAM |
| :--- | :--- | :--- | :--- | :--- |
| 2026-12-20 | `tft-controller-test.ino` | `COM5` / `arduino:avr:uno` | Upload OK (`sig 1E 95 0F`, Optiboot 4.4); safe GPIO lock verified | 4,212 B (13%) / 200 B (9%) |
| 2026-12-20 | `tft-identification-test.ino` | `COM5` / `arduino:avr:uno` | `readID()` returned `0xD3D3` (write-only/unreadable bus); user verified `0x9341` fallback initializes display, text & 5 colors | 18,234 B (56%) / 425 B (20%) |
| 2026-12-20 | `smart-shooting-home-screen.ino` | `COM5` / `arduino:avr:uno` | Upload OK; Serial confirmed `Active Drv: 0x9341 (fallback from 0xD3D3)`, `320x240`, static home screen rendered | 19,058 B (59%) / 417 B (20%) |
| 2026-12-20 | `touch-controller-test.ino` | Compile only (not uploaded yet) | Pending user review & hardware run for touch pin ID + calibration | 26,952 B (83%) / 533 B (26%) |
| 2026-12-20 | `smart-shooting-interactive-console.ino` | Compile only (not uploaded yet) | Pending verified touch calibration constants from `touch-controller-test.ino` | 23,974 B (74%) / 449 B (21%) |

> **Scope Reminder:** Phases 0–2 remain strictly limited to display validation and simulated training-console information—no live-fire controls, firearm mechanisms, automatic authorization, or safety-critical red/green range signals.

## 2. Testing Strategy

### 2.1 Level 1 — Compile & Static Verification

- Verify each sketch compiles cleanly with zero unexpected warnings for `arduino:avr:uno` (`MCU-001`).
- Record Flash and SRAM usage after every milestone change; investigate any sudden increase.
- Review code for blocking delays, dynamic memory allocation, and hardcoded pin numbers.

### 2.2 Level 2 — Hardware Bring-Up Tests (Phase 0)

- **Power & Mechanical Check:** Visual header alignment, no shorts, normal regulator temperature under USB power.
- **Serial Diagnostics Test:** Confirm `tft-controller-test.ino` prints board metadata and heartbeat reliably at `115200` baud.
- **Controller Identification Test:** After confirming shield bus topology, run a non-destructive read-ID probe and save the captured Serial log under `tests/`.
- **SD Slot Inspection:** Confirm form factor, CS pin, and card detection (if SD card is present).

### 2.3 Level 3 — Display & Console Simulation Tests (Phase 1)

- **Display Sanity:** Solid color fills, text legibility, rotation/orientation mapping, corner/boundary alignment.
- **UI Refresh & Flicker Check:** Verify partial dirty-region updates remain smooth and non-blocking.
- **Soak Test:** Run simulated console continuously (duration TBD, e.g., multi-hour bench run) and verify no display corruption, freezes, or Serial errors.

### 2.4 Level 4 — Future Host/Unit Testing (Phase 2+)

- Host-side unit tests for pure C/C++ logic modules (`ConsoleModel`, protocol framing) under `tests/` once separated from hardware drivers.
- Protocol fuzzing/error-handling checks for malformed Serial frames.

## 3. Hardware Integration Strategy

1. **One peripheral at a time:** Validate MCU → TFT display → SD card (optional) → touch (if present) → host Serial link sequentially.
2. **Freeze documentation before coding:** Every confirmed hardware detail goes into `hardware/components.md`, `hardware/pin-mapping.md`, and `hardware/wiring-diagrams/` before moving to application code.
3. **Keep bring-up and application separate:** Never mix one-off hardware probing code into `smart-shooting-console.ino`.
4. **Gate library additions:** Approve and pin every required library in `shared/libraries.md` only after hardware confirmation.
