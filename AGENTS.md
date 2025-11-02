# Repository Guidelines

## Project Structure & Module Organization
- `AmbienceSensor.ino` hosts setup/loop, WiFiManager provisioning, MQTT publishing, and OTA handling.
- BSEC integration lives in `bme680bsec.cpp/h`; adjust offsets or sensor behaviour there rather than in the sketch.
- `constants.h` stores compile-time flags (OTA, LUX, MQTT) and MQTT/Wi-Fi naming.

## Build, Test, and Development Commands
- `arduino-cli board list` confirms the board is reachable.
- `arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 AmbienceSensor` (or ESP32 equivalent) builds the firmware.
- `arduino-cli upload --fqbn esp8266:esp8266:nodemcuv2 --port /dev/ttyUSB0 AmbienceSensor` flashes via USB; adjust the port as needed.
- `arduino-cli monitor -p /dev/ttyUSB0 -b 115200` tails serial logs for BSEC/WiFi status.

## Coding Style & Naming Conventions
- Follow two-space indentation; brace style matches existing sketch (opening brace on same line).
- Store immutable configuration via `static constexpr` or `PROGMEM` when practical to conserve RAM.
- Keep MQTT topics, Wi-Fi credentials, and timing constants centralised in `constants.h`.

## Testing Guidelines
- Unit tests are not yet part of the toolchain; rely on serial log assertions (`debugOut`) and staged sensor reads within `measureSensorData()`.
- When logic depends on build flags (`LUX`, `MQTT`, `OTA`), compile with `arduino-cli compile --build-property compiler.cpp.extra_flags="-D<FLAG>"` and verify each variant on hardware.
- Capture baseline BME680 readings at stable temperature/humidity points and compare them after firmware changes to catch regressions early.

## Commit & Pull Request Guidelines
- Use imperative, scoped commit messages (e.g., `Add WiFiManager reconnect timeout`); keep the subject under 72 characters and add a short body when describing calibration changes.
- Reference GitHub or issue-tracker IDs in brackets (`[#123]`) so automation links deployments.
- For pull requests, summarise the intent, list compile/upload checks performed, and include serial output snippets or screenshots showing sensor health and MQTT publishing status.

## Configuration & Security Tips
- Do not commit real credentials; keep production Wi-Fi passwords, MQTT keys, and OTA tokens in a local `secrets.h`.
- If you must share example credentials, mask the sensitive parts (`"Medi****"`) and document replacement steps in the PR description.
