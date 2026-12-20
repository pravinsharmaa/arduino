# Workspace Architecture Overview

This document defines the high-level engineering architecture for the `arduino` multi-product firmware workspace.

## 1. Design Principles

1. **Product Isolation:** Every commercial product lives in its own directory under `projects/<product-name>/`. Product firmware must not implicitly depend on another product's files.
2. **Hardware Independence:** Shared utilities must remain hardware-agnostic (or explicitly parameterized via pin/bus configuration). Never assume every product uses the same MCU, voltage level, display controller, or peripheral interface.
3. **Separation of Concerns:** Keep hardware documentation (`hardware/`), firmware source (`firmware/`), companion/host-side software modules (`software/`), product documentation (`docs/`), and tests (`tests/`) cleanly separated.
4. **Right-Sized Embedded Architecture:** Favor deterministic, simple, modular embedded designs (layered drivers, state machines, non-blocking cooperative scheduling where appropriate). Do **not** introduce microservices-style complexity, dynamic heap churn, or heavy abstraction layers on resource-constrained MCUs such as the ATmega328P (2 KB SRAM, 32 KB Flash).
5. **Validate Before Building:** Identify and verify physical hardware (controllers, pinouts, voltage domains, bus speeds) before writing application logic or committing to third-party drivers.

## 2. Repository Layering

| Directory | Scope | Allowed Contents |
| :--- | :--- | :--- |
| `docs/` | Workspace-wide | Architecture principles, coding standards, consolidated hardware inventory |
| `projects/<product>/` | Single product | Firmware sketches, product hardware specs, companion software modules, product docs, tests |
| `shared/common-config/` | Cross-product | Hardware-agnostic compile-time templates, status codes, version macros (opt-in only) |
| `shared/utilities/` | Cross-product | Pure, portable, tested C/C++ helpers with zero board-specific pin hardcoding |
| `shared/libraries.md` | Cross-product | Approved external library registry (versions, licenses, MCU compatibility) |
| `tools/` | Workspace-wide | Repo maintenance, flashing, formatting, or validation scripts |

## 3. Scaling to Multiple MCU Families

As new products adopt ESP32, STM32, RP2040, or other microcontrollers:

- Each product specifies its own build toolchain and target MCU in `projects/<product>/README.md` and `projects/<product>/hardware/components.md`.
- Arduino IDE sketches remain valid where a `.ino` folder matches its filename (`firmware/<sketch-name>/<sketch-name>.ino`).
- Products requiring PlatformIO, ESP-IDF, or STM32CubeIDE may place toolchain configuration files strictly inside their own `projects/<product>/` directory without disrupting sibling projects.
- Reusable modules in `shared/utilities/` must avoid MCU-specific registers and document minimum RAM/Flash impact and supported architectures before being shared across products.

## 4. Firmware Layered Architecture Pattern (Recommended)

Within an individual product's firmware, organize logic into clear logical layers as complexity grows (keeping code compact on 8-bit MCUs):

```text
+-------------------------------------------------------+
| Application Layer (UI screens, session simulation,    |
| cooperative state machine)                            |
+-------------------------------------------------------+
| Service / Module Layer (display formatting,           |
| telemetry framing, config management)                 |
+-------------------------------------------------------+
| Hardware Abstraction / Driver Layer (display driver,  |
| SD wrapper, serial transport)                         |
+-------------------------------------------------------+
| MCU / Board Layer (Arduino Core / ESP-IDF / STM32 HAL)|
+-------------------------------------------------------+
```

On constrained targets (e.g., ATmega328P), layers may be lightweight header/source modules compiled statically with zero virtual dispatch or heap allocation overhead.

## 5. Change Management & Promotion to `shared/`

Code starts inside a single product under `projects/<product>/`. Move code to `shared/utilities/` only when:

1. A second product genuinely needs it (avoid premature abstraction).
2. It has zero product-specific or safety-critical assumptions.
3. It is documented, reviewed, and verified to compile on its declared target architectures.
