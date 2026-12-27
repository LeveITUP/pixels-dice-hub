+++
title = "Settings"
description = "Every row on the Settings page: pairing, roll mode, Wi-Fi, themes, auto sleep, power off and factory reset."
weight = 6
+++

# Settings

Open Settings with the **cog** in the top-right corner of the dashboard. Scroll to see all rows.

<div class="shots">
  <figure><img src="/img/02_settings.png" alt="Settings page"><figcaption>Top of the Settings page.</figcaption></figure>
  <figure><img src="/img/16_settings_scrolled.png" alt="Settings page scrolled"><figcaption>Scrolled down.</figcaption></figure>
</div>

## PAIR DICE

Opens the pairing page — see [Pairing dice](/pairing/).

## ROLL MODE

Same page as tapping the results panel: choose SUM / HIGHEST / LOWEST or a [guided roll](/advanced/).

## WIFI

Tap to cycle through the Wi-Fi modes:

| Mode | What happens |
|---|---|
| **OFF** | Radio off. Longest battery life. |
| **AP** | The hub broadcasts its own network, SSID **`Pixels-Dice`**, password **`pixelsdice`**. Browse to **http://10.47.1.1** for the web UI and to enter your home network details. |
| **CONNECTED** | Joins the network you saved. Only offered once credentials have been entered. The IP address appears under the WIFI row so you know where to browse. |

The AP stays available while connected, so you can always reach the hub at 10.47.1.1 if your router changes. Use **Forget network** in the web UI to erase saved credentials and return to AP mode.

## THEME

Cycles through seven colour themes. The whole UI recolours instantly.

<div class="shots small">
  <figure><img src="/img/08_four_dice.png" alt="Midnight theme"><figcaption>Midnight (default)</figcaption></figure>
  <figure><img src="/img/18_theme_mocha.png" alt="Mocha theme"><figcaption>Mocha</figcaption></figure>
  <figure><img src="/img/18_theme_latte.png" alt="Latte theme"><figcaption>Latte</figcaption></figure>
  <figure><img src="/img/18_theme_dracula.png" alt="Dracula theme"><figcaption>Dracula</figcaption></figure>
  <figure><img src="/img/18_theme_nord.png" alt="Nord theme"><figcaption>Nord</figcaption></figure>
  <figure><img src="/img/18_theme_gruvbox.png" alt="Gruvbox theme"><figcaption>Gruvbox</figcaption></figure>
  <figure><img src="/img/18_theme_tokyo.png" alt="Tokyo theme"><figcaption>Tokyo</figcaption></figure>
</div>

## STATUS LIGHT

Only shown on boards with a programmable status LED. Cycles **OFF → SOLID → PULSE**. The light is amber while dice are handled, blue while rolling, red for a crooked die and green once every die in the current throw has landed.

## AUTO SLEEP

How long the hub waits with no touch and no dice activity before sleeping, when running on battery: **OFF**, **5 MIN**, **15 MIN** (default), **30 MIN** or **1 HOUR**. Press BOOT to wake. Auto sleep never triggers while USB power is connected.

## POWER OFF

Shows the hub battery percentage and puts the hub straight into deep sleep. Holding the results panel for 2 seconds does the same thing.

## FACTORY RESET

Erases paired dice, Wi-Fi credentials, theme and all other settings, then restarts. A confirmation dialog is shown first.

<div class="shots">
  <figure><img src="/img/17_factory_confirm.png" alt="Factory reset confirmation"><figcaption>Factory reset confirmation.</figcaption></figure>
</div>
