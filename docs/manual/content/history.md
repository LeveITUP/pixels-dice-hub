+++
title = "History & die info"
description = "Per-die roll history, the info page and unpairing a die."
weight = 5
+++

# History & die info

Tap any tile on the dashboard to open that die's page.

<div class="shots">
  <figure><img src="/img/13_history.png" alt="Die history"><figcaption>Last 20 rolls, newest first.</figcaption></figure>
  <figure><img src="/img/14_info.png" alt="Die info"><figcaption>INFO page.</figcaption></figure>
</div>

## History

The history page lists the die's last **20** completed rolls with how long ago each happened. Only rolls that ended face-up are recorded; crooked landings and handling are not.

The [Web UI](/web-ui/) shows the same per-die history plus a combined timeline across all dice.

## Info

Tap **INFO** for the die's details:

| Field | Meaning |
|---|---|
| **ID** | The die's Pixels identifier |
| **Battery** | Charge level and whether it is charging |
| **State** | Current roll state (see [ring colours](/dashboard/#state-ring-colours)) |
| **RSSI** | Bluetooth signal strength in dBm; closer to 0 is stronger |
| **Firmware** | Build date reported by the die |

## Unpairing

Tap **UNPAIR DIE** on the Info page to remove the die from the hub. There is no confirmation — the die disappears immediately and the dashboard re-tiles. You can pair it again at any time.
