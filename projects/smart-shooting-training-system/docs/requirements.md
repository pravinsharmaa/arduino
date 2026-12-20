# Requirements — Smart Shooting Training System

Initial requirements baseline for the **Smart Shooting Training System**. Items outside the current Phase 0/Phase 1 scope are explicitly marked as future or TBD.

## 1. Product Vision

An electronic training and range-management platform designed for shooting academies, sports institutions, and training facilities. The platform will evolve iteratively from a benchtop display/console prototype into a modular commercial product line.

## 2. Current Scope (Phase 0 – Phase 1: Prototype Console)

### 2.1 Functional Requirements

| ID | Requirement | Priority | Status |
| :--- | :--- | :--- | :--- |
| `FR-001` | Identify the exact TFT LCD shield controller IC, bus type, resolution, and pinout on the prototype hardware. | Must | Planned (Phase 0) |
| `FR-002` | Report MCU target info, firmware version, and diagnostic heartbeat over USB Serial (`115200` baud). | Must | Skeleton created |
| `FR-003` | Render basic diagnostic test patterns, text, and orientation checks on the validated TFT display. | Must | Blocked by `FR-001` |
| `FR-004` | Display **simulated** training-console information (e.g., mock session timer, mock lane/station ID, simulated status messages, demo counters) without physical range actuation. | Should | Planned (Phase 1) |
| `FR-005` | Validate SD card detection and basic read-only file listing (if card and CS pin are confirmed). | Could | TBD (Phase 1) |

### 2.2 Non-Functional Requirements

| ID | Requirement | Target / Constraint | Status |
| :--- | :--- | :--- | :--- |
| `NFR-001` | Memory budget (ATmega328P prototype) | Stay safely within 32 KB Flash and 2 KB SRAM; track usage per milestone. | Active |
| `NFR-002` | Determinism & responsiveness | Avoid blocking delays in main console loop; use `millis()` scheduling. | Active |
| `NFR-003` | Hardware traceability | All pin assignments and verified specs recorded in `hardware/`. | Active |
| `NFR-004` | Portability | Separate UI/state logic from display driver calls so future migration to ESP32/STM32 is straightforward. | Active |
| `NFR-005` | Minimal dependencies | Only add approved libraries after hardware identification (`shared/libraries.md`). | Active |

## 3. Explicitly Out of Scope (Current Stage)

The following are **prohibited** in firmware until separate commercial specifications, regulatory review, and formal safety engineering are completed:

- Live-fire range controls.
- Firearm-related control mechanisms or actuation.
- Automatic shooting authorization or interlock logic.
- Safety-critical red/green range signals.

## 4. Open Requirements (TBD)

- Commercial product tiers and user personas (coach, trainee, range administrator) — **TBD**
- Physical target scoring / sensor interface specifications — **TBD**
- Wired/wireless networking requirements (RS-485, Ethernet, Wi-Fi, BLE) — **TBD**
- Companion desktop/web/mobile software requirements (`software/`) — **TBD**
- Production enclosure, power supply, mounting, and environmental ratings (IP rating, temperature) — **TBD**
- Production MCU selection (evaluate whether ATmega328P meets final needs vs. ESP32/STM32) — **TBD**
