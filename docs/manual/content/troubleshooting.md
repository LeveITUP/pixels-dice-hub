+++
title = "Troubleshooting"
description = "Quick fixes for the most common problems."
weight = 11
+++

# Troubleshooting

## A die doesn't show up on the pairing page
The die is asleep. Roll it or shake it and it will appear within a second or two. Make sure it is within a few metres of the hub.

## A die's tile is grey
It hasn't been handled or rolled for 30 minutes and is probably asleep. Roll it; the tile will light up again. It is still paired.

## The ring is red
The die landed crooked — leaning on another die or the edge of the tray. Pick it up and roll again.

## A roll doesn't count toward the result
Only dice with a **green** ring are in the round. A violet ring means the die was placed down rather than rolled.

## The hub goes to sleep while I'm playing
Auto sleep only counts touch and dice activity. Raise **AUTO SLEEP** in Settings (or set it to OFF), or plug in USB — sleep never triggers on external power.

## I can't reach the web UI
- Check the header: it must say `AP` or show the network name, not `OFF`.
- In AP mode join **Pixels-Dice** / **pixelsdice** and browse to **http://10.47.1.1**.
- When connected to your own network, the hub's IP address is shown under the WIFI row in Settings.
- Some phones drop a Wi-Fi network that has no internet; disable "switch to mobile data" while using the AP.

## I entered the wrong Wi-Fi password
Open the web UI over the AP (10.47.1.1), tap the cog → **Forget network**, then enter the details again. A factory reset also clears credentials.

## The screen is blank but the LED is lit
The hub is asleep or powered off. Press the **BOOT** button (lever nub on the case) to wake it.

## Everything is wrong — start over
Settings → **FACTORY RESET** → confirm. This removes all paired dice and settings and restarts the hub.

## Still stuck?
Open an issue on GitHub at [github.com/LeveITUP/pixels-dice-hub/issues](https://github.com/LeveITUP/pixels-dice-hub/issues) with your board (S3 AMOLED, C6 LCD or headless ESP32), the die type involved and what you were doing when it went wrong.
