+++
title = "Guided rolls"
description = "The guided roll calculator: D20 checks, advantage/disadvantage, success pools, keep highest/lowest and damage."
weight = 7
+++

# Guided rolls

Guided rolls walk you through a multi-step roll and work out the answer. They live in the **GUIDED ROLLS** group on the ROLL MODE page (tap the results panel, or Settings → ROLL MODE).

Every preset follows the same pattern: **configure → roll the dice you're told to → read the result**. While a guided roll is active the results panel shows the prompt and the result instead of the plain sum.

## D20 check

Roll a D20 against a target number.

| Option | Meaning |
|---|---|
| **MOD** | Bonus/penalty added to the roll (−20 … +20) |
| **TARGET / DC** | Optional. When on, the result says **PASS** or **FAIL** |

<div class="shots">
  <figure><img src="/img/20_calc_d20_config.png" alt="D20 check config"><figcaption>Configuration.</figcaption></figure>
  <figure><img src="/img/20b_calc_d20_mod_target.png" alt="D20 check with modifier and target"><figcaption>MOD +5, DC 15.</figcaption></figure>
  <figure><img src="/img/21_calc_d20_waiting.png" alt="Waiting for a roll"><figcaption>Waiting for the D20.</figcaption></figure>
  <figure><img src="/img/22_calc_d20_result.png" alt="Check passed"><figcaption>Passed.</figcaption></figure>
  <figure><img src="/img/22b_calc_d20_fail.png" alt="Check failed"><figcaption>Failed.</figcaption></figure>
</div>

Natural 1 and natural 20 are called out on the result.

## Advantage / Disadvantage

Roll a D20 twice; keep the higher (advantage) or lower (disadvantage) and add **MOD**. If you own two D20s you can roll them together; with one D20 the hub asks for a second roll.

<div class="shots">
  <figure><img src="/img/24_calc_advantage_config.png" alt="Advantage config"><figcaption>Configure.</figcaption></figure>
  <figure><img src="/img/24b_calc_advantage_roll1.png" alt="Waiting for the rolls"><figcaption>Waiting for the rolls.</figcaption></figure>
  <figure><img src="/img/24d_calc_advantage_result.png" alt="Advantage result"><figcaption>Result with the kept die.</figcaption></figure>
</div>

## Success pool

Roll a pool of dice and count how many meet a threshold (World of Darkness, Shadowrun and similar).

| Option | Meaning |
|---|---|
| **DIE** | Die type to use. **AUTO** picks the type you own most of |
| **ROLLS** | Pool size |
| **TARGET** | A die counts as a success at this value or higher |

<div class="shots">
  <figure><img src="/img/25_calc_pool_config.png" alt="Success pool config"><figcaption>Success pool.</figcaption></figure>
</div>

## Keep highest / Keep lowest

Roll several dice and keep a subset — e.g. 4d6 drop lowest for ability scores.

| Option | Meaning |
|---|---|
| **DIE** | Die type (or AUTO) |
| **ROLLS** | How many dice to roll |
| **KEEP** | How many to keep |

<div class="shots">
  <figure><img src="/img/26_calc_keep_config.png" alt="Keep highest config"><figcaption>Keep highest.</figcaption></figure>
</div>

## Damage

Add up a handful of dice plus a modifier, with an optional critical hit.

| Option | Meaning |
|---|---|
| **DIE** | Die type (or AUTO) |
| **ROLLS** | Number of dice |
| **MOD** | Flat bonus |
| **CRIT** | When on, the dice total is doubled **before** MOD is added |

<div class="shots">
  <figure><img src="/img/27_calc_damage_config.png" alt="Damage config"><figcaption>Damage.</figcaption></figure>
</div>

## Rolling with fewer dice than asked

- If a preset needs more dice of a type than you own, the hub simply asks you to roll the same die again until it has enough results.
- **DIE AUTO** chooses the type you have the most of; ties go to the larger die.
- **No D20?** The D20 presets can emulate one from two or three smaller dice (D4/D6/D8/D10/D12) using rejection sampling, so the distribution stays fair. The prompt tells you which dice to roll. If you own none of the usable types the preset refuses to start with a message like *Need D20 or D4/D6/…*.
- **Cancel** at any time from the results panel or the ROLL MODE page to return to the plain SUM/HIGHEST/LOWEST modes.
