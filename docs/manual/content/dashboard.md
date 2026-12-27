+++
title = "The dashboard"
description = "Reading the dice tiles: type, battery, value and the coloured state ring."
weight = 3
+++

# The dashboard

The dashboard is the home screen. Each paired die gets a tile; the grid changes shape as you add dice so the tiles stay as large as possible.

<div class="shots">
  <figure><img src="/img/06_one_die.png" alt="One die"><figcaption>One die.</figcaption></figure>
  <figure><img src="/img/07_two_dice.png" alt="Two dice"><figcaption>Two dice.</figcaption></figure>
  <figure><img src="/img/08_four_dice.png" alt="Four dice"><figcaption>Four dice.</figcaption></figure>
  <figure><img src="/img/09_eight_dice.png" alt="Eight dice"><figcaption>Eight dice.</figcaption></figure>
</div>

## Anatomy of a tile

| Part | Meaning |
|---|---|
| Type label (`D20`, `D6`, …) | The die's type |
| Small battery icon | The die's own battery: grey normal, orange at ≤25 %, red when nearly flat, green while charging |
| Large number | Last rolled face value |
| Coloured ring | What the die is doing right now (see below) |

## State ring colours

| Ring | State |
|---|---|
| <span class="swatch" style="background:#22c55e"></span> Green | **Rolled** — the value is final and counts toward the round |
| <span class="swatch" style="background:#3b82f6"></span> Blue | **Rolling** — the die is in the air or tumbling |
| <span class="swatch" style="background:#f59e0b"></span> Amber | **Handling** — being picked up or moved |
| <span class="swatch" style="background:#ef4444"></span> Red | **Crooked** — the die is not flat on a face; re-roll it |
| <span class="swatch" style="background:#8b5cf6"></span> Violet | **On face** — resting, but not from a roll (e.g. placed down by hand) |
| <span class="swatch" style="background:#6b7280"></span> Grey | **Stale** — no activity for 30 minutes; the die is probably asleep |

<div class="shots">
  <figure><img src="/img/05_one_die_rolling.png" alt="Die rolling"><figcaption>Blue ring while the die tumbles…</figcaption></figure>
  <figure><img src="/img/06_one_die.png" alt="Die rolled"><figcaption>…green once it lands.</figcaption></figure>
</div>

## Interacting

- **Tap a tile** to open that die's [roll history and info](/history/).
- **Tap the results panel** at the bottom to change how the round is totalled — see [Roll results](/results/).
- **Hold the results panel** for 2 seconds to power off.
