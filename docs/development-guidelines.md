# Development Guidelines

These standards apply to all products, firmware sketches, documentation, and tooling in this repository.

## 1. Naming Conventions

| Item | Convention | Example |
| :--- | :--- | :--- |
| Directories (products, docs, modules) | `kebab-case` | `smart-shooting-training-system` |
| Arduino sketch folder & `.ino` file | Identical `kebab-case` (or `snake_case` if required by legacy tooling) | `tft-controller-test/tft-controller-test.ino` |
| Markdown documentation | `kebab-case.md` | `pin-mapping.md` |
| C/C++ headers & sources (future) | `snake_case.h` / `snake_case.cpp` | `display_hal.h` |
| Macros & compile-time constants | `UPPER_SNAKE_CASE` | `SERIAL_BAUD_RATE` |
| Functions & variables | `camelCase` or `snake_case` (consistent within a project) | `renderStatusScreen()` |

## 2. Arduino Sketch Rules

- Every Arduino sketch folder under `firmware/` must contain a `.ino` file with the exact same basename as its parent directory (required by Arduino IDE and `arduino-cli`).
- Keep `setup()` and `loop()` concise and readable.
- Prefer non-blocking timing (`millis()`) over long `delay()` calls in application firmware.
- Explicitly document target board, required core version, Serial baud rate, and external library dependencies in a header comment block at the top of each `.ino` file.

## 3. Resource Discipline (Especially 8-bit AVR)

For constrained MCUs such as the ATmega328P (2 KB SRAM, 32 KB Flash, 1 KB EEPROM):

- Avoid Arduino `String` heap fragmentation; prefer fixed `char[]` buffers and `snprintf()`.
- Store constant strings and lookup tables in Flash (`F(...)`, `PROGMEM`) where appropriate.
- Avoid dynamic memory allocation (`malloc`/`new`) during runtime loops.
- Track SRAM and Flash usage after each milestone build.

## 4. Hardware & Pin Configuration Rules

- Never hardcode magic pin numbers across multiple files. Define them in a single board/hardware configuration header once verified against physical hardware.
- Keep `pin-mapping.md` synchronized with code.
- Always mark unverified electrical ratings, pin assignments, controller IDs, and tolerances as `TBD`—never guess or invent hardware specifications.
- Verify logic voltage levels (e.g., 5 V vs. 3.3 V) before connecting peripherals, especially SD cards, displays, and future ESP32/STM32 boards.

## 5. Dependency Management

- Do **not** add external libraries unless clearly required for the current milestone.
- Record every approved library, exact version, license, and target compatibility in [`shared/libraries.md`](../shared/libraries.md) and in the product's `README.md`.
- Do not commit vendored copies of third-party libraries into `libraries/` unless explicitly approved for release archiving.

## 6. Documentation & Safety Discipline

- Document knowns vs. unknowns clearly. Use `TBD` for unconfirmed items.
- Record test evidence (serial logs, photos, wiring revisions) when closing hardware validation tasks.
- Never implement safety-critical controls, actuator interlocks, or physical authorization logic without approved requirements, hazard analysis, and independent hardware safety review.

## 7. Git & Commit Workflow

- Keep commits focused and scoped to one project or workspace concern.
- Never commit build outputs, temporary serial logs, or credentials (enforced via `.gitignore`).
- Confirm builds pass for the target board before opening a pull request or tagging a firmware release.
- Never modify shared utilities without noting which products consume them.
