+++
title = "Flash firmware"
description = "Install or update the Pixels Dice Hub firmware from your browser, no toolchain required."
weight = 0
template = "flash.html"
+++

# Flash firmware

You can put the firmware on a board straight from this page. It uses
[ESP Web Tools](https://esphome.github.io/esp-web-tools/), which talks to the
board over USB using the browser's Web Serial API. Nothing is installed on your
computer.

**You will need:** Chrome, Edge or another Chromium-based browser on a desktop
or laptop (Firefox and Safari do not support Web Serial), and a USB‑C *data*
cable. Some cheap cables are charge-only and the board will not show up.

<div class="flash-unsupported">
<strong>This browser cannot flash the board.</strong> Web Serial is only available
in Chromium-based browsers such as Chrome or Edge on Windows, macOS, Linux and
ChromeOS. Open this page in one of those, or use the manual method below.
</div>

<p class="fw-meta">Current firmware: <span data-fw-version>…</span>, built <span data-fw-built>…</span>.</p>

## 1. Connect the board

1. Plug the board into your computer with a USB‑C cable.
2. If the board has never been flashed, or does not appear, hold **BOOT** while
   pressing **RESET** (or while plugging it in) to enter download mode.
3. On Linux your user needs access to the serial device: add yourself to the
   `dialout` (Debian/Ubuntu) or `uucp` (Arch) group and log in again.

## 2. Pick your board and install

<div class="flash-boards">
  <div class="flash-board">
    <h3>ESP32‑S3 1.64″ AMOLED</h3>
    <p>Waveshare ESP32‑S3‑Touch‑AMOLED‑1.64 (v2). 280×456 touch display, battery and IMU support. The board the printed case is designed around.</p>
    <div class="spacer"></div>
    <esp-web-install-button manifest="/firmware/s3_amoled_164/manifest.json"></esp-web-install-button>
    <div class="files"><a href="/firmware/s3_amoled_164/pixels-dice-hub-s3_amoled_164-merged.bin">merged .bin</a> · <a href="/firmware/s3_amoled_164/manifest.json">manifest</a></div>
  </div>
  <div class="flash-board">
    <h3>ESP32‑C6 1.47″ LCD</h3>
    <p>Waveshare ESP32‑C6‑Touch‑LCD‑1.47. 172×320 touch display, USB powered. The original target board.</p>
    <div class="spacer"></div>
    <esp-web-install-button manifest="/firmware/c6_lcd_147/manifest.json"></esp-web-install-button>
    <div class="files"><a href="/firmware/c6_lcd_147/pixels-dice-hub-c6_lcd_147-merged.bin">merged .bin</a> · <a href="/firmware/c6_lcd_147/manifest.json">manifest</a></div>
  </div>
  <div class="flash-board">
    <h3>Headless ESP32</h3>
    <p>Any classic ESP32 dev board with 4 MB flash and no display. Everything is driven from the <a href="/web-ui/">web UI</a>.</p>
    <div class="spacer"></div>
    <esp-web-install-button manifest="/firmware/headless/manifest.json"></esp-web-install-button>
    <div class="files"><a href="/firmware/headless/pixels-dice-hub-headless-merged.bin">merged .bin</a> · <a href="/firmware/headless/manifest.json">manifest</a></div>
  </div>
</div>

Click **Connect**, choose the board's serial port in the pop-up, and let it
run. A first install takes about a minute; the page reports progress and the
board restarts into the hub when it finishes.

- **Installing on a new board** — accept the offer to *erase* the device so it
  starts with clean settings.
- **Updating** — decline the erase and your paired dice, Wi‑Fi details and
  theme are kept.

The installer only talks to the board: nothing about your device is sent
anywhere.

## 3. After flashing

The screen should come up within a few seconds. Head to
[Getting started](/getting-started/) to pair your first dice, or
[Web UI](/web-ui/) to join it to your Wi‑Fi.

## Manual flashing with esptool

If you would rather use the command line, each board above has a single
*merged* image that contains the bootloader, partition table and application
at the right offsets. With [esptool](https://docs.espressif.com/projects/esptool/)
installed:

```sh
# ESP32-S3 AMOLED board
esptool --chip esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 pixels-dice-hub-s3_amoled_164-merged.bin

# ESP32-C6 LCD board
esptool --chip esp32c6 -p /dev/ttyACM0 -b 460800 write_flash 0x0 pixels-dice-hub-c6_lcd_147-merged.bin

# Headless classic ESP32
esptool --chip esp32 -p /dev/ttyUSB0 -b 460800 write_flash 0x0 pixels-dice-hub-headless-merged.bin
```

Replace the port with whatever your system assigned (`COM3` on Windows). To
wipe settings at the same time, run `esptool --chip <chip> -p <port>
erase_flash` first.

## Building it yourself

The firmware is open source and builds with ESP‑IDF 5.3 or newer; see the
[README on GitHub](https://github.com/LeveITUP/pixels-dice-hub#build-the-touchscreen-target) for
the board profiles and `idf.py` commands.

## Troubleshooting

| Symptom | Try |
|---|---|
| No serial port in the pop-up | Different cable (must carry data); hold **BOOT** while plugging in; on Linux check group membership |
| "Failed to initialize" / timeouts | Close anything else using the port (serial monitors, Arduino IDE); try a USB 2 port or hub rather than USB‑C directly on some laptops |
| Board flashed but screen stays dark | Press **BOOT** once to wake it; make sure you picked the image for the right board |
| Connect button missing | Your browser has no Web Serial support; use Chrome or Edge, or the manual method |
