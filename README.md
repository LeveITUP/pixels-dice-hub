# Pixels Dice Hub

ESP-IDF firmware for monitoring and interacting with up to eight
[Pixels](https://gamewithpixels.com/) dice. It provides a compact touchscreen
dashboard for the Waveshare ESP32-C6-Touch-LCD-1.47 and a responsive web
dashboard that can also run on a headless classic ESP32.

The adaptive dice grid shows each die type, live roll state, and latest value.
A permanent aggregate panel cycles through sum, highest, and lowest, while a
separate clear action starts a new round. Repeated rolls from the same die are
included, and the newest 20 completed rolls are retained in RAM both globally
and per die.

> [!NOTE]
> This is an independent community project and is not affiliated with or
> endorsed by Systemic Games or the Pixels team.

## Hardware targets

| Target | Interface | Status |
| --- | --- | --- |
| Waveshare ESP32-C6-Touch-LCD-1.47 | 172 x 320 touch display and web UI | Builds; physical touchscreen validation still required |
| Waveshare ESP32-S3-Touch-AMOLED-1.64-v2 | 280 x 456 touch display and web UI | Hardware validated |
| Classic ESP32/ESP32-WROOM | Web UI only | Hardware tested |
| Generic ESP32-C3/C6/S3 boards | Web UI only | Planned |

The C6 board combines a JD9853 LCD, AXS5106L capacitive touch controller, and
QMI8658 IMU. The S3 profile supports the SH8601 QSPI AMOLED, FT3168 touch
controller, command-based brightness, 16 MB flash, and 8 MB octal PSRAM on the
Waveshare 1.64-inch v2 board. The dashboard automatically switches between
portrait and landscape layouts. Display hardware is isolated behind a
build-selectable board profile that exposes resolution and peripheral
capabilities to the responsive LVGL UI. Additional boards can provide their own
display, touch, IMU, brightness, and orientation implementations without
changing the dice or web application; see the
[project plan](docs/project-plan.md#hardware-targets) for selection criteria
and porting phases.

The default display profile is `c6_lcd_147`. Select a profile at CMake
configuration time with `-DPIXELS_BOARD_PROFILE=<profile>`. Unsupported profile
names fail configuration rather than silently building for the wrong pinout.

## Features

- Discovers and pairs up to eight Pixels dice using BLE advertisements.
- Persists paired Pixel IDs in NVS without requiring BLE bonding.
- Shows die type, latest value, live state, battery, charging, RSSI, and
  online status.
- Retrieves firmware, installed-profile, available-flash, and temperature
  details when a die is selected.
- Tracks sum, highest, or lowest across a manually cleared round.
- Guides D20 checks, advantage/disadvantage, success pools,
  keep-highest/lowest pools, and damage rolls with modifiers and critical
  doubling from the touchscreen or web dashboard.
- Stores the newest 20 overall rolls and 20 rolls per die in RAM.
- Serializes identification and information commands through one short-lived
  GATT connection at a time.
- Provides a responsive, dependency-free web dashboard embedded in firmware.
- Runs the touchscreen with Wi-Fi off by default for higher BLE scan duty.
- Supports four-way touchscreen orientation using the onboard IMU.
- Supports optional board-profile status lighting for dice state feedback, with
  off, solid, and pulsing modes selectable from the touchscreen or web UI.
- Shows only dice handled or rolled within the last 30 minutes while retaining
  all pairings; the empty dashboard reports paired/discovered counts.
- Battery-friendly power off on the ESP32-S3 AMOLED board: hold the aggregate
  panel for 2 s, tap `POWER OFF` in settings, or leave the hub idle for the
  `AUTO SLEEP` period chosen in settings (5/15/30 min, 1 h or off; default 15 min; only while running on battery)
  to enter deep sleep; press `BOOT` to wake (motion wake is available behind a
  compile-time flag but off by default). Sleep current
  is roughly 0.3–1 mA.
- Hub battery gauge on the ESP32-S3 AMOLED board (`BAT_ADC`, GPIO4): a header
  battery icon with a charge bolt while external power is present, the percentage on the
  settings `POWER OFF` button and the web status line, and an automatic clean
  shutdown when the cell drops below 3.35 V on battery power. Hub and dice
  indicators share one colour scheme: green charging, amber at 25%, red low.

## User manual

A printable A4 manual for the S3 touchscreen edition, with screenshots of every
screen, lives in [docs/manual/pixels-dice-hub-manual.pdf](docs/manual/pixels-dice-hub-manual.pdf)
(source: `docs/manual/manual.html`; render with headless Chromium
`--print-to-pdf`). The same content is published as a browsable site at
<https://pixelshub.levelitup.tech>, built with Zola from `docs/manual/content/`;
see [docs/manual/README.md](docs/manual/README.md) for building and deploying it.

### Flashing without a toolchain

Pre-built images for every board profile can be installed from a Chromium
browser at <https://pixelshub.levelitup.tech/flash/> (ESP Web Tools over Web
Serial), or downloaded as a single merged `.bin` for `esptool`.
`tools/package-firmware.sh` collects the images from the build directories
into `docs/manual/static/firmware/` and writes the manifests; `deploy.sh` runs
it automatically.

## Planning artifacts

- [Project plan](docs/project-plan.md)
- [UI behavior and layout](docs/ui-spec.md)
- [Pairing mockup](docs/mockups/pairing.svg)
- [One-die dashboard](docs/mockups/dashboard-1-die.svg)
- [Four-dice dashboard](docs/mockups/dashboard-4-dice.svg)
- [Eight-dice dashboard](docs/mockups/dashboard-8-dice.svg)
- [Four-dice landscape dashboard](docs/mockups/dashboard-landscape-4-dice.svg)
- [Eight-dice landscape dashboard](docs/mockups/dashboard-landscape-8-dice.svg)
- [Current touchscreen UI audit](docs/touchscreen-ui-audit.md)

## Architecture

The normal dashboard uses active BLE scanning to collect advertisements and
scan responses without maintaining GATT connections. Pixels packets contain the
unique Pixel ID, die type/color, roll state, face, battery level, charging
state, and firmware timestamp. This supports eight tracked dice without
allocating eight BLE connection slots. Identification and information commands
use a bounded queue of serialized, short-lived GATT connections and resume
scanning after each command.

## Web dashboard

When enabled, both firmware variants create a WPA2 access point:

- Network: `Pixels-Dice`
- Password: `pixelsdice`
- Address: `http://10.47.1.1`

The single-page dashboard mirrors the dice grid and aggregate control, supports
pairing and removal, displays live roll states, and keeps the last 20
completed rolls overall plus the last 20 rolls for each paired die in RAM. Tap
or click a die card to open its individual history and briefly blink that
physical die for identification. On the touchscreen, a separate `INFO` view
shows battery level, charging state, roll state, signal strength, firmware
information, installed profile hash, available die flash, and temperatures,
and provides an unpair action. Closing the history view blinks the die again.
The aggregate has a separate `CLR` action that does not erase history.
Server-sent events notify the page of model changes, with periodic HTTP refresh
as a fallback. The page uses the same layout as the touchscreen: a settings
cog in the header opens `Pair dice`, Wi-Fi (showing the current address and a
form to join an existing network while the access point stays available),
status light, theme, auto sleep, power off and factory reset. The page's
colours follow the theme selected on the hub.

The touchscreen settings page (the header cog) starts with `PAIR DICE`, which
opens a separate page listing discovered and paired dice (`ADD` / `REMOVE`),
and `ROLL MODE`, a second way into the result-mode and guided-roll menu.
The system rows follow.

The touchscreen firmware defaults Wi-Fi off. Its settings page
can enable or disable Wi-Fi, and the saved choice persists across reboots. The
header shows `OFF`, `AP`, `...`, or `NET` for the current network state. BLE
scan duty is 100% while Wi-Fi is off and 50% while the radios are shared. The
headless firmware keeps Wi-Fi enabled because its web page is the only UI.

On board profiles with a programmable status light, the settings page
can cycle the light between off, solid, and pulse modes. The light is amber
while dice are handled, blue while rolling, red for crooked dice, and green
after every die participating in the current throw has reported a completed
roll.

The `THEME` row cycles the colour scheme (`MIDNIGHT`, Catppuccin `MOCHA` and
`LATTE`, `DRACULA`, `NORD`, `GRUVBOX`, `TOKYO` Night). Palettes live in
`main/theme.cpp`; the selection is persisted and the screen is rebuilt
immediately.

The last row of the settings list is `FACTORY RESET`. After confirmation it
erases all persisted state (paired dice, aggregate mode, Wi-Fi credentials and
enable flag, status light mode, theme, auto-sleep period) and restarts the hub.

Roll history intentionally resets on reboot to avoid frequent flash writes.
Paired Pixel IDs, aggregate mode, the touchscreen Wi-Fi choice, and optional
Wi-Fi credentials are persisted in NVS. The web server is intended for a
trusted local network and should not be exposed directly to the internet.

## Guided dice calculator

Tap the result panel on the touchscreen to choose `SUM`, `HIGHEST`, `LOWEST`,
or a guided preset from a scrollable list. The web page continues to expose its
**Guided calculator** section directly. A started round names the paired
physical die to roll, its die type, the logical roll number, and any
substitution step. Only a completed roll from that instructed die advances the
round. The same physical die may therefore be requested multiple times when a
pool is larger than the number of paired dice.

Pool presets select the largest group of equivalent paired dice, such as two
D6s. Each throw may use any number of those dice, from one die through the
whole group, and every new completed roll counts toward the requested total.
Direct D20 advantage/disadvantage behaves the same way with paired D20s.
The pool die setting defaults to `AUTO` and can be overridden with an available
`D4`, `D6`, `D8`, `D10`, `D12`, or `D20`. For success pools, AUTO ignores dice
that cannot reach the configured success threshold, then prefers the largest
equivalent group.

The presets are:

- D20 check with modifier and optional DC
- D&D advantage or disadvantage
- success pool with configurable success threshold
- keep-highest or keep-lowest N from a configurable pool
- damage pool with modifier and optional critical doubling (dice subtotal is
  doubled, then the modifier is added)

If no physical D20 is paired, the calculator constructs an exact virtual D20
from paired D4, D6/D6 pipped, D8, D10, D00, or D12 dice. It prefers a physical
D20, then the recipe requiring the fewest expected physical rolls after
rejections are accounted for. Outcomes are normalized to zero-based digits
and combined as a mixed-radix integer. Only
`floor(product / 20) * 20` states are accepted; the result is
`state modulo 20 + 1`. A state in the remaining tail is rejected without bias,
and the display explicitly asks for every step of that virtual-D20 attempt to
be rerolled. Fudge and unknown dice are not used for exact substitution.

For pool, keep, and damage presets, D10 `0` is treated as `10`. D00 percentile
dice are reserved for exact D20 substitution and are not selected for pools.

Calculator configuration and active rounds are RAM-only and reset on reboot.
Roll history and the normal aggregate continue to operate while a calculator
round is active.

## Build the touchscreen target

ESP-IDF 5.3 or newer is required:

```sh
# Waveshare ESP32-C6-Touch-LCD-1.47
idf.py set-target esp32c6
idf.py build
idf.py flash monitor

# Waveshare ESP32-S3-Touch-AMOLED-1.64-v2
idf.py -B build-s3-amoled \
  -D SDKCONFIG_DEFAULTS=sdkconfig.s3_amoled_164.defaults \
  -D PIXELS_BOARD_PROFILE=s3_amoled_164 \
  set-target esp32s3
idf.py -B build-s3-amoled \
  -D SDKCONFIG_DEFAULTS=sdkconfig.s3_amoled_164.defaults \
  -D PIXELS_BOARD_PROFILE=s3_amoled_164 \
  build
idf.py -B build-s3-amoled -p /dev/ttyACM1 flash monitor
```

### Developer tools build

Adding `-D PIXELS_DEV_TOOLS=ON` to the configure step (and
`CONFIG_LV_USE_SNAPSHOT=y` to the sdkconfig defaults) starts a plain HTTP API on
port 8080 once the hub is on Wi-Fi. It is used to drive the real device for
manual screenshots and UI testing and must not be enabled in release builds:

| Endpoint | Purpose |
| --- | --- |
| `GET /shot` | PNG screenshot of the current LVGL screen |
| `GET /tap?x=&y=[&ms=]` / `GET /drag?x0=&y0=&x1=&y1=[&ms=]` | Synthetic touch input (`ms` = hold/drag duration) |
| `GET /die?id=&type=&face=&state=[&bat=&chg=&rssi=&pair=]` | Create or update a fake die (`type` d4…d20, d00, d6p, d6f, unknown) |
| `GET /unpair?id=` | Unpair a die (RAM only) |
| `GET /orient?o=` | Force screen orientation 0-3 |
| `GET /save` | Persist current pairings to NVS |
| `GET /heap` | Internal/PSRAM heap statistics |

Host-side protocol tests do not require ESP-IDF:

```sh
./tests/run-host-tests.sh
```

## Build the headless target

For an ESP32-WROOM-based Duinotech board:

```sh
cd headless
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

The generated application image is
`headless/build/pixels_dice_hub_headless.bin`. Change the serial device as
needed.

## Current limitations

- Histories and the active aggregate round reset on reboot.
- Calculator configuration, results, and active rounds reset on reboot.
- The local web interface is HTTP-only and has no authentication beyond the
  Wi-Fi network password.
- The touchscreen layouts are functional but remain constrained at the
  eight-die maximum; see the
  [touchscreen UI audit](docs/touchscreen-ui-audit.md).
- OTA partitions and firmware updates are not yet implemented.
- Power off and the hub battery gauge are only available on the ESP32-S3
  AMOLED profile; the ESP32-C6 LCD board has no sleep path yet and
  wake-on-touch is not implemented. The board exposes no charger status pin,
  so external power is inferred from a USB host connection or from the charger
  holding the cell above 4.1 V (covers wall chargers; a freshly charged cell
  can look "plugged in" for a few minutes after unplugging). The percentage is
  estimated from cell voltage and reads ~100% while charging.
- Named Pixels animation profiles are not exposed because animation indexes
  depend on the dataset installed on each die.

## References

- [Pixels communications protocol](https://github.com/GameWithPixels/.github/blob/main/doc/CommunicationsProtocol.md)
- [Official Pixels Unity plugin](https://github.com/GameWithPixels/PixelsUnityPlugin)
- [Arduino Pixels Dice library](https://github.com/axlan/arduino-pixels-dice)
- [Original ESP32 example](https://gist.github.com/JpEncausse/cb1dbcca156784ac1e0804243da8e481)
- [Waveshare ESP32-C6-Touch-LCD-1.47](https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47)

## License

Pixels Dice Hub is available under the [MIT License](LICENSE). See
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for bundled component
attribution.
