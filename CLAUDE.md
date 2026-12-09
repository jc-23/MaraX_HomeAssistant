# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

ESP8266 (Wemos D1 mini) shot timer and monitor for a Lelit MaraX V1 espresso machine, with an SSD1306 128x64 OLED, integrated into Home Assistant via ESPHome. It reads the MaraX/Gicar serial frames (9600 baud, inverted logic, RX only on D5) and detects the pump through a reed contact on D7. Wiring and hardware notes are in `README.md`.

**Only the ESPHome firmware in `esphome/` is relevant.** The PlatformIO/MQTT variant (`src/`, `lib/`, `include/`, `platformio.ini`) is legacy: do not keep it in sync or port changes to it unless explicitly asked.

## Commands

`esphome` is not installed in this environment and there are no tests. The firmware is normally built and flashed from the Home Assistant ESPHome add-on: copy `marax.yaml` and the whole `components/` directory to `/config/esphome`, keeping the relative layout. `secrets.yaml` needs `wifi_ssid`, `wifi_password`, `ap_password` and `marax__encryption_key` (see `esphome/secrets.example.yaml`).

With a local ESPHome CLI:

```sh
esphome config esphome/marax.yaml    # validate
esphome compile esphome/marax.yaml
esphome run esphome/marax.yaml       # build + upload (USB first, then OTA)
esphome logs esphome/marax.yaml
```

The UART logger is disabled (`baud_rate: 0`), so logs are only available over the API.

## Architecture

- `esphome/marax.yaml`: device config, hardware pins, the `reed_contact` GPIO binary sensor, entity names, and the complete OLED drawing code in the `display:` lambda.
- `esphome/components/marax/__init__.py`: config schema for the local external component. Every sensor key is `Required`, and each one is bound to the C++ class through a setter in the `to_code` loop.
- `esphome/components/marax/marax.h`: header-only `MaraXComponent` (UART reading, frame parsing, pump and shot logic, publishing) plus the display font.
- `esphome/components/marax/bitmaps.h`: coffee cup animation frames and steam/cup icons (PROGMEM).

Adding an entity therefore touches three places: a schema entry and a `to_code` row in `__init__.py`, a setter and member in `marax.h`, and an entry under `marax:` in `marax.yaml`.

**Serial protocol.** Each frame is a comma-separated line ending in `\n`: `<mode char><firmware>,steamTemp,targetSteamTemp,hxTemp,boostCountdown,heatState[,pumpState]`. V1 sends 6 fields; a 7th field (V2 pump state) is accepted but ignored. Every field is validated strictly (mode `C`/`V`, digits only, temperatures ≤ 200, heat state 0/1), because D5 is a software UART and bit errors are common; invalid frames are dropped, never published. Frames longer than 31 chars are discarded until the next newline. No byte for 1 s, or no *valid* frame for 3 s, marks the data as unavailable: the display shows the status screen, and temperatures and boost are published as `NAN` (unknown in HA).

**Pump and shot logic.** The pump state comes only from the reed contact: `marax.yaml` calls `set_reed_state()` on press/release. Pump-off is debounced for 700 ms because vibration interrupts the contact; the shot ends at the moment the contact opened, not after the debounce, so the timer freezes during the debounce window. The display shows the shot timer only after 2 s, caps it at 99 s, and keeps it for 4 s after the pump stops. A shot is counted when a pump cycle of at least 20 s ends. The shot counter starts at 0 on every boot on purpose; Home Assistant handles that as a `total_increasing` reset.

**Publishing.** Telemetry is throttled to every 5 s (`SENSOR_PUBLISH_INTERVAL_MS`); heating and pump changes are published immediately, firmware and mode only when they change. `api: reboot_timeout: 0s` keeps the device running when Home Assistant is offline. The display uptime uses the component's 64-bit `uptime_ms()`, not `millis()`.

**Display.** The lambda draws text with `marax::classic_glyph()`, a cut-down Adafruit GFX 5x7 font scaled by integers instead of ESPHome fonts. It only contains the characters currently used, so new display text may need new glyphs in `marax.h`. Bitmaps are drawn pixel by pixel from the PROGMEM arrays.

## Conventions

- Licensed GPL-3.0-or-later. Source files carry SPDX headers, and `NOTICE` records where the code comes from (M1N1MaraX_MQTT, MaraX-Shot-Monitor). Keep both when editing or adding files.
- `secrets.yaml` is gitignored; only `secrets.example.yaml` is committed.
- `src/bitmaps.h` includes `esphome/components/marax/bitmaps.h` by relative path. Keep this in mind if the PlatformIO code is ever removed or the bitmaps are moved.
