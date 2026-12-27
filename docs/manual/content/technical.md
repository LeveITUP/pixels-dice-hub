+++
title = "Technical reference"
description = "How the firmware is put together: BLE advertisements, board profiles, LVGL UI, web server and building from source."
weight = 10
+++

# Technical reference

Source: [github.com/LeveITUP/pixels-dice-hub](https://github.com/LeveITUP/pixels-dice-hub). Firmware is C++ on **ESP-IDF 5.3+** (developed on 5.5) with **LVGL 9** via `esp_lvgl_port`.

## How dice are tracked

Pixels dice broadcast their state in BLE advertisements — die type, roll state, current face, battery and charging state. The hub keeps a continuous scan running and decodes those packets, so it can follow **eight dice without holding eight connections**. Short-lived GATT connections are used only when needed: to blink a die for identification or to fetch detailed info (firmware, profile hash, temperatures).

While Wi-Fi is on the BLE scan shares the radio and runs at a 50 % duty cycle; with Wi-Fi off it scans continuously.

Dice are shown as *active* if seen rolling or handled within the last 30 minutes; otherwise their tile greys out but they stay paired. Pairings and settings are stored in NVS and survive reboots and power loss.

## Project layout

| Path | Contents |
|---|---|
| `main/` | Application: dice model, BLE scanner, LVGL UI (`ui.cpp`), themes (`theme.cpp`), calculator, web server, power management |
| `main/boards/` | Board profiles: `c6_lcd_147.cpp`, `s3_amoled_164.cpp` |
| `headless/` | Web-only build for classic ESP32 |
| `tests/` | Host unit tests for the dice model, calculator and history |
| `docs/` | This manual, the PDF manual, web UI design notes, project plan |
| `hardware/case/` | CadQuery case model |

## Building from source

Install ESP-IDF 5.3 or newer and source its `export.sh`, then:

```sh
# Waveshare ESP32-C6-Touch-LCD-1.47 (default profile)
idf.py set-target esp32c6
idf.py build
idf.py flash monitor

# Waveshare ESP32-S3-Touch-AMOLED-1.64 v2
idf.py -B build-s3-amoled \
  -D SDKCONFIG_DEFAULTS=sdkconfig.s3_amoled_164.defaults \
  -D PIXELS_BOARD_PROFILE=s3_amoled_164 \
  set-target esp32s3
idf.py -B build-s3-amoled \
  -D SDKCONFIG_DEFAULTS=sdkconfig.s3_amoled_164.defaults \
  -D PIXELS_BOARD_PROFILE=s3_amoled_164 \
  build
idf.py -B build-s3-amoled -p /dev/ttyACM0 flash monitor

# Headless classic ESP32
cd headless
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

`-D PIXELS_BOARD_PROFILE=<name>` selects the board; an unknown name fails configuration rather than building for the wrong pins.

### Developer tools build

Add `-D PIXELS_DEV_TOOLS=ON` at configure time (and `CONFIG_LV_USE_SNAPSHOT=y` in the sdkconfig defaults) to enable a plain HTTP API on port 8080 for screenshots and simulated dice. It is how the screenshots in this manual were captured. Do not ship it — it is unauthenticated. The README lists the endpoints.

## Memory notes for the S3 build

LVGL draw buffers and the frame buffer live in **internal SRAM**, not PSRAM: the QSPI AMOLED is driven by DMA, and PSRAM-backed buffers caused tearing and stalls. The large PSRAM is used for the web UI, history and everything else that doesn't touch the display pipeline.

## Persistence

| Stored in NVS | Reset by |
|---|---|
| Paired dice (ID + type) | Unpair / factory reset |
| Theme, auto-sleep timeout, Wi-Fi mode, status light mode | Factory reset |
| Wi-Fi credentials | Forget network / factory reset |

Roll history, the current round and calculator state are RAM-only and start fresh on every boot.
