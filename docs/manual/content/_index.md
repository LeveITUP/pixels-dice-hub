+++
title = "Pixels Dice Hub"
sort_by = "weight"
+++

## What it does

- Pairs with **up to eight** Pixels dice at once and keeps them paired across restarts.
- Shows each die's type, battery, live state and last rolled value on a dashboard that re-tiles itself as dice are added.
- A permanent **results panel** shows the **SUM**, **HIGHEST** or **LOWEST** of the current round — tap it to change mode.
- Keeps the last **20 rolls per die** and a 20-roll overall timeline.
- **Guided rolls**: D20 checks against a DC, advantage/disadvantage, success pools, keep-highest/lowest and damage with crits.
- Optional Wi-Fi with a **web UI** that mirrors the screen live in any browser.
- Runs for hours on a small battery with automatic sleep.

<div class="cards">
  <div class="card"><h3><a href="/getting-started/">Getting started</a></h3><p>Power on, wake, sleep and the two screen layouts.</p></div>
  <div class="card"><h3><a href="/pairing/">Pairing dice</a></h3><p>Add your dice from the Settings page in a few seconds.</p></div>
  <div class="card"><h3><a href="/dashboard/">The dashboard</a></h3><p>Reading tiles, ring colours and battery icons.</p></div>
  <div class="card"><h3><a href="/results/">Roll results</a></h3><p>Sum, highest or lowest — and clearing a round.</p></div>
  <div class="card"><h3><a href="/advanced/">Guided rolls</a></h3><p>Checks, advantage, pools and damage rolls.</p></div>
  <div class="card"><h3><a href="/web-ui/">Web UI</a></h3><p>Mirror the hub in a browser over Wi-Fi.</p></div>
</div>

## Supported hardware

| Board | Display | Role |
|---|---|---|
| Waveshare ESP32-S3-Touch-AMOLED-1.64 (v2) | 280 × 456 AMOLED, touch | Primary board — this manual's screenshots |
| Waveshare ESP32-C6-Touch-LCD-1.47 | 172 × 320 LCD, touch | Secondary board, same firmware |
| Any classic ESP32 | none | Headless: web UI only |

See [Hardware](/hardware/) for details and the printable case.

## Source code

The Pixels Dice Hub is open source. Firmware (ESP-IDF / LVGL), the web UI, the CadQuery case model and this manual all
live in one repository: **[github.com/LeveITUP/pixels-dice-hub](https://github.com/LeveITUP/pixels-dice-hub)**.

- [Issues](https://github.com/LeveITUP/pixels-dice-hub/issues) — bug reports and feature requests
- [`hardware/case/`](https://github.com/LeveITUP/pixels-dice-hub/tree/main/hardware/case) — case generator script
- [`docs/manual/`](https://github.com/LeveITUP/pixels-dice-hub/tree/main/docs/manual) — this manual (corrections welcome)

The firmware is MIT licensed; the manual is CC BY-NC 4.0 — see [License](/license/).

> The screenshots in this manual are taken from the S3 AMOLED build. The C6 LCD build shows the same screens scaled to the smaller display.
