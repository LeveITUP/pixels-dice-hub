+++
title = "Web UI"
description = "Mirroring the hub in a browser over Wi-Fi, and the small HTTP API behind it."
weight = 8
+++

# Web UI

When Wi-Fi is on the hub serves a single-page web UI that mirrors the touchscreen in real time: the same tiles, ring colours, results panel, guided calculator and settings — plus a combined roll timeline that the screen doesn't have room for.

## Connecting

1. In Settings tap **WIFI** until it reads **AP**.
2. Join the network **`Pixels-Dice`** (password **`pixelsdice`**) from your phone or laptop.
3. Open **http://10.47.1.1**.
4. Optionally tap the cog → **Join network**, enter your home Wi-Fi name and password, and the hub will connect. Its new IP address is shown under the WIFI row on the hub's Settings page. The AP stays up as a fallback.

**Forget network** (web UI → cog) erases the saved credentials and drops back to AP-only mode.

## What's on the page

| Area | Notes |
|---|---|
| Header | Network state, hub battery, active/paired count, settings cog |
| Dice tiles | Type, battery, last value, state ring — identical to the screen |
| Results panel | Shows mode and `n rolls`; click to cycle SUM → HIGHEST → LOWEST; **CLR** clears the round |
| Guided calculator | Same presets and options as the hub |
| Die page | Click a tile: last 20 rolls, battery, RSSI, firmware, **Unpair** |
| Timeline | Last 20 rolls across all dice, newest first |
| Settings | Pair dice, theme, auto sleep, Join / Forget network, power off, factory reset |

Updates arrive over Server-Sent Events, so the page follows the hub without polling or refreshing.

## Headless hubs

A classic ESP32 with no display runs the same firmware in headless mode. Everything is then done through the web UI — pairing, modes, themes and so on. Settings that only make sense with a screen (theme, auto sleep) are stored but have no visible effect.

## HTTP API

The web page is built on a handful of plain HTTP endpoints, which are handy for scripts or home-automation integrations.

| Endpoint | Method | Purpose |
|---|---|---|
| `/` | GET | The web UI |
| `/api/state` | GET | Full JSON snapshot: dice, round results, calculator, network, battery, theme, sleep timeout |
| `/api/events` | GET | Server-Sent Events stream; each event is the same JSON as `/api/state` |
| `/api/history?id=<dieId>` | GET | Last 20 rolls for one die (`value`, `ageMs`) |
| `/api/action?op=<op>[&id=…][&value=…]` | GET | Perform an action (below) |
| `/api/wifi` | POST | Form fields `ssid` and `password`; saves credentials and connects |

Common `op` values for `/api/action`:

| `op` | Parameters | Effect |
|---|---|---|
| `pair` / `unpair` | `id` | Pair or remove a die |
| `blink` | `id` | Flash the die's LEDs |
| `info` | `id` | Request fresh battery/RSSI/firmware info |
| `cycle` | — | Next roll mode (SUM → HIGHEST → LOWEST) |
| `clear` | — | Clear the current round |
| `theme` | `value` 0–6 | Set theme |
| `sleep` | `value` minutes (0 = off) | Set auto sleep |
| `wifiMode` | — | Cycle Wi-Fi OFF → AP → CONNECTED |
| `wifiForget` | — | Erase saved credentials |
| `powerOff` | — | Deep sleep |
| `factoryReset` | — | Erase all settings and restart |
| `calc`, `calcStart`, `calcCancel`, `calcPrev`, `calcNext`, `calcModUp/Down`, `calcDcToggle`, `calcDcUp/Down`, `calcDie`, `calcPoolUp/Down`, `calcKeepUp/Down`, `calcThresholdUp/Down`, `calcCrit` | — | Drive the guided calculator exactly as the on-screen buttons do |

Example — read the current sum from a shell:

```sh
curl -s http://10.47.1.1/api/state | jq '.aggregate'
```

> The API has no authentication. Keep the hub on a trusted network.

Developer builds (`-DPIXELS_DEV_TOOLS=ON`) add extra endpoints for screenshots and simulated dice; see the project README.
