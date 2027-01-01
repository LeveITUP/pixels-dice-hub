+++
title = "Getting started"
description = "Powering on, waking, sleeping and the two screen layouts of the Pixels Dice Hub."
weight = 1
+++

# Getting started

If your board does not have the firmware on it yet, see [Flash firmware](/flash/)
first — it can be done from a Chrome or Edge browser in about a minute.

## Power on and wake

The hub runs from USB-C or from its internal battery.

- **Wake / power on** — press the **BOOT** button (on the printed case, this is the small lever nub on the side).
- **Power off** — hold the **results panel** at the bottom of the screen for **2 seconds**, or use **POWER OFF** in Settings.
- **Auto sleep** — on battery the hub sleeps after 15 minutes of no touch and no dice activity by default. You can change this in [Settings](/settings/#auto-sleep). Sleep is disabled while USB power is connected.

Deep sleep draws well under 1 mA, so a charged hub will keep for days between sessions.

## First screen

<div class="shots">
  <figure><img src="/img/01_empty.png" alt="Empty dashboard"><figcaption>No dice paired yet — tap the cog to add some.</figcaption></figure>
  <figure><img src="/img/02_settings.png" alt="Settings page"><figcaption>Settings page.</figcaption></figure>
</div>

Until a die is paired the dashboard shows a prompt to open **Settings** (the cog in the top-right corner). From there, **PAIR DICE** finds any Pixels dice that are awake nearby — see [Pairing dice](/pairing/).

## The header bar

From left to right the header shows:

| Item | Meaning |
|---|---|
| **NET** label | Current network state: `OFF`, `AP`, connecting or the connected network |
| ⚡ bolt | Shown while USB power is present |
| Battery icon | Hub battery level (colour changes as it drains / charges) |
| `n/m` | Active dice / paired dice. A die counts as *active* if it has been handled or rolled in the last 30 minutes |
| Cog | Opens Settings |

## Portrait and landscape

The hub re-tiles the dashboard automatically for one to eight dice. Rotate the hub and the layout flips to landscape:

<div class="shots wide">
  <figure><img src="/img/15_landscape_4.png" alt="Landscape with four dice"><figcaption>Four dice, landscape.</figcaption></figure>
  <figure><img src="/img/15b_landscape_8.png" alt="Landscape with eight dice"><figcaption>Eight dice, landscape.</figcaption></figure>
</div>

Everything else — the results panel, settings and guided rolls — works the same in either orientation.
