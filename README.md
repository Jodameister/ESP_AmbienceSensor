# AmbienceSensor Firmware

Firmware for an ESP8266/ESP32 based ambience sensor that reads a Bosch BME680 (via BSEC), optionally a BH1750 lux sensor, and publishes measurements via MQTT. Wi-Fi provisioning is handled through WiFiManager; holding the BOOT/FLASH button during boot opens the configuration portal. OTA updates can be enabled via the `OTA` flag in `constants.h`.

## Hardware
- ESP8266 NodeMCU (default) or ESP32 board
- Bosch BME680 sensor module
- Optional BH1750 light sensor (`LUX` flag)
- BOOT/FLASH button (GPIO0) used to force WiFiManager config mode

## Features
- BSEC based temperature, humidity, pressure, IAQ, CO₂ equivalent & VOC readings
- Optional lux measurement
- MQTT telemetry topics `wohnzimmer/ambienceSensor/data` and `.../info`
- WiFiManager portal auto-starts on boot if credentials missing or BOOT button held ~1s
- OTA updates available when `OTA` is defined

## Build & Flash
```bash
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 AmbienceSensor
arduino-cli upload  --fqbn esp8266:esp8266:nodemcuv2 --port /dev/ttyUSB0 AmbienceSensor
```
Adjust the FQBN/serial port for ESP32 or other boards. Enable/disable features in `constants.h` before compiling.

## Configuration
- `constants.h` hosts Wi-Fi/ MQTT definitions (`ESPNAME`, `SERVER`, `RAUM`, `DEVICE`).
- WiFi credentials are stored by WiFiManager; hold the BOOT button during reset to reopen the configuration portal.
- Keep real secrets (Wi-Fi passwords, MQTT keys) out of source control (see `.gitignore`).

## Runtime
- Telemetry publishes every 10 s (`sendingIntervalLive`), system info every 60 s (`sendingInterval`).
- OTA (`OTA` flag) registers `ArduinoOTA.handle()` in `loop()`.
- Serial monitor at 115200 baud shows WiFi/BSEC debug output.

## Troubleshooting
- If MQTT payloads fail, verify `MQTT_MAX_PACKET_SIZE` and broker reachability.
- For calibration issues, restart while keeping the device powered until IAQ accuracy stabilises.
- ESP8266 IRAM is limited; disable unused flags (`OTA`, `LUX`) or move to ESP32 if builds run out of memory.
