# Enclosure – Waveshare ESP32-S3-Touch-AMOLED-1.64 (v2)

Two-part 3D-printable case with an internal 3.7 V LiPo pocket, generated
parametrically from the official Waveshare STEP model of the board.

| File | What |
|------|------|
| `s3_amoled_164_body.stl` / `.step` | Main shell: display pocket (front), mid-plate, battery cavity (rear) |
| `s3_amoled_164_lid.stl` / `.step`  | Rear battery cover |
| `s3_amoled_164_case.py`            | CadQuery source – edit the `P` dict and re-run to regenerate |

Outer size **34.4 × 53.0 × 22.9 mm**. Portrait, USB-C at the bottom edge,
matching the firmware's default orientation.

## How it goes together

```
front  ┌────────────────────────────┐  Z=+2.0  rim 0.4 mm proud of the glass
       │  display module (bezel)    │
       │  PCB + rear components     │
       │  4× M2 hex standoffs ──────┼── rest on the mid-plate (Z=-8.1)
       ├──── mid-plate 2.2 mm ──────┤  4× M2×4 pan-head screws from the rear
       │  ribs 1.0 mm               │
       │  603040 LiPo 6×30×40       │
       │  lid lip 1.0 mm            │
rear   └──── lid 2.0 mm ────────────┘  2× M2×6 countersunk screws
```

1. Push a **button plunger** into each side-wall bore *from the inside*
   (flange sits in the shallow counterbore, shaft pokes out of the wall).
   They are captive once the module is in.
2. Drop the module into the front pocket (USB-C towards the end with the
   large cutout). It is a 0.25 mm/side fit; no force needed.
3. From the rear, drive **4× M2×4 pan-head screws** through the counterbored
   holes in the mid-plate into the board's own brass hex standoffs. The
   standoffs only have ~2.9 mm of female thread – do **not** use longer screws.
4. Plug the battery into the MX1.25 header on the back of the board
   (see polarity below). Feed the lead through the rounded slot in the
   plate, lay the cell on the three ribs with its leads at the USB end.
5. Fit the lid (lip plugs into the cavity) and secure with **2× M2×6
   countersunk self-tapping screws** into the diagonal bosses.

## Cutouts

| Feature | Location |
|---------|----------|
| USB-C + PWR/CHG LEDs | 15 × 7 mm window, bottom edge |
| BOOT / RESET side switches | keyed bores in the left/right walls with printed plungers (`s3_amoled_164_button.stl`, print 2) |
| Battery lead | 10 × 9 mm slot in the mid-plate under the MX1.25 header |

Not exposed: the microSD socket (sits between PCB and mid-plate) and the
U.FL antenna connector. Neither is used by the firmware.

## Battery

The header is a **2-pin 1.25 mm pitch (MX1.25 / "JST 1.25")**, J2 on the
schematic: **pin 1 = VBAT (+), pin 2 = GND (−)**, silkscreened `− +`
next to the connector. Charger is an ETA6098 set to **500 mA** CC charge,
and the V1.1 PCB has reverse-polarity protection, but still check polarity
before plugging in – vendors ship 1.25 mm leads both ways round.

Designed around a **603040 cell: 3.7 V, 700–800 mAh, 6 × 30 × 40 mm**,
ordered *with a 2-pin 1.25 mm connector* (listings titled e.g.
"603040 3.7V 800mAh LiPo with JST 1.25 / MX1.25 2P plug", from the usual
AliExpress/eBay/Amazon suppliers, or Waveshare's own "3.7V Lithium Battery
with MX1.25" accessories). Cavity is 30.6 × 48 × 6.6 mm, so any cell up to
30 × ~43 × 6 mm with leads at a short end also fits, e.g.:

| Cell | Capacity | Size (T×W×L) |
|------|----------|--------------|
| 603040 (design target) | ~750 mAh | 6 × 30 × 40 |
| 602535 | ~500 mAh | 6 × 25 × 35 |
| 503035 | ~500 mAh | 5 × 30 × 35 |
| 502030 | ~250 mAh | 5 × 20 × 30 |

Adafruit cells have JST-PH 2.0 mm plugs and will **not** fit the header
without re-terminating. If you must use one, crimp a 1.25 mm 2-pin housing
on with red to pin 1 (+).

For a thicker 103040 (~1200 mAh, 10 mm) cell set `batt_t=10.0` in the
script and regenerate; the case grows to ~27 mm deep.

## Side push buttons

The TS24CA tact switches sit on the PCB edge with a 2 × 1 mm actuator whose
tip is at X ±14.27 (PCB edge ±14.31, switch travel ≈0.25 mm, ≈1.6 N). Each
wall carries a small plunger so BOOT (power on / wake) and RESET can be
pressed with a fingertip:

```
   inside            wall (2.4)        outside
            ┌flange┐┌───────────┐
  switch ▶  │ 4.6× ││███████████│▶ 0.9 mm proud
  actuator  │ 3.0  ││ shaft     │
            └──────┘└───────────┘
            pocket   keyed 3.8×2.4 bore
```

- Rectangular flange 4.6 × 3.0 × 0.6 mm sits in a 5.0 × 3.4 pocket cut from
  the inside of the wall; the pocket floor is at X 15.0 so the flange face
  rests 0.13 mm from the actuator tip. The flange is entirely below the PCB
  underside (top at Z −4.2 vs −4.0), so the module still drops straight in.
- Keyed stadium shaft 3.6 × 2.6 mm in a 3.8 × 2.8 bore (2.2 mm guide
  length), 0.9 mm proud. The shaft is **centred on the switch actuator
  (Z −4.9)**, 0.8 mm higher than the flange centre, so the visible button
  lines up with the switch and the push is in line with the actuator; the
  flange stays under the PCB. The bore starts 0.6 mm behind the flange
  face so the raised shaft clears the wall when pressed.
- **Material:** print the plungers in a rigid filament (PLA/PETG/ASA). The
  switch only has 0.25 mm of travel and the plunger has 0.38 mm total
  press depth, so a TPU plunger would absorb most of the stroke and feel
  mushy or fail to actuate; the 0.6 mm flange and 2.2 mm guide also rely
  on stiffness to stay square in the bore. If you want a soft feel, keep
  the hard plunger and add a thin TPU cap on the outside (0.4–0.6 mm) or
  print just the proud tip in TPU with a multi-material printer.
- Pre-travel 0.13 mm + switch travel 0.25 mm = 0.38 mm total press; the
  pressed flange stays 0.7 mm clear of the switch body. No spring – the
  switch's own dome returns it.
- Print flange-down (the STL is already oriented), 0.1–0.15 mm layers if
  you can, 100 % infill. Deburr the shaft so it slides freely in the bore.
- Can only be fitted/removed with the module out (captive by design).

## Printing

- Material: PLA / PETG, 0.2 mm layers, 0.4 mm nozzle, 3 perimeters.
- **Body**: print with the front (display) face **up**. The only overhang
  is the mid-plate ceiling inside the battery cavity; the three ribs split
  it into ≤14 mm bridges, so it prints without supports. Use a brim – the
  bed contact is just the rear wall rim and the two bosses.
- **Lid**: flat face down, no supports.
- **Buttons** (×2): tiny parts – print both at once with a few other parts
  for cooling time, or slow the print to ~15 mm/s.
- Tolerances are tuned for a typical FDM printer (0.25 mm module
  clearance, 0.2 mm lid-lip clearance). Adjust `pocket_clearance` /
  `lid_clear` in `P` if your printer runs tight or loose.

## Hardware

| Qty | Part |
|-----|------|
| 4 | M2 × 4 mm pan-head machine screw (into the board standoffs) |
| 2 | M2 × 6 mm countersunk self-tapping screw (lid) |
| 1 | 603040 3.7 V LiPo with 1.25 mm 2-pin plug |
| 2 | printed `s3_amoled_164_button.stl` |

## Regenerating

```sh
python -m venv .venv && .venv/bin/pip install cadquery trimesh matplotlib
.venv/bin/python s3_amoled_164_case.py \
    --check ../../esp32-s3-touch-amoled-1_64.stp   # optional interference check
```

`--check` intersects the body with the key solids from Waveshare's STEP
(PCB, bezel, standoffs, USB-C, switches, battery header, SD socket …) and
also runs fit probes (USB plug, switch pin, battery block, screw heads,
screwdriver access, seated lid). Download the STEP from the Waveshare wiki
("3D drawing") if it isn't present; it is not committed (13 MB).

Dimensions taken from the STEP: bezel 29.12 × 44.0 mm R3.69, PCB
28.62 × 43.52 × 1.6 mm, standoff centres (±11.0, 18.75) / (±11.0, −19.75)
relative to board origin (22.0 × 38.5 mm pattern), rear face of standoffs
8.04 mm behind the display glass, switch actuators at Y −15.24 / Z −4.9,
USB-C shell 8.94 × 3.16 R1.28 centred Z −5.67 (face Y −22.70).

---

## Variant B – flush (`s3_amoled_164_flush_body.stl` / `_lid.stl`)

The module sits **on** the case instead of in it. The walls follow the
bezel outline exactly (29.12 × 44.0, R3.69) and their top edge stops
0.1 mm below the PCB, so the only visible step is the module's own metal
frame. Fastening is the same: 4× M2×4 from inside the battery cavity into
the hex standoffs; lid with 2× M2×6 countersunk into centre blocks on the
end walls. Overall 29.12 × 44.0 × 22.9 mm including the module.

Consequences of the slim outline:

- **Battery is a 602535 (~500 mAh, 6 × 25 × 35 mm)** – only 25.9 mm fits
  inside. A 502535/503035 also fits; the 603040 does not. Lead folds over
  the top of the cell (ribs are 1.5 mm to leave room).
- Use **M2×4 screws with a ≤3.5 mm head** (low-profile or small pan
  head). The counterbores are Ø4.0 and the driver channels Ø3.6, which
  leaves ~0.95 mm of wall on the outside of each corner – print with
  ≥3 perimeters.
- The hex standoffs sit 0.35 mm into the end walls, so there are relief
  pockets leaving a 1.0 mm skin behind each one.
- USB-C/LED and the display flex connector (J4, +Y end) are **notches in
  the top edge** of the wall, closed off by the PCB above.
- **Side push buttons.** Here the actuator tip is only 0.29 mm inside the
  wall face, so each side has a small exterior boss (8 × 6.5 mm, 1.6 mm
  proud, tucked right under the bezel edge) that houses a plunger
  (`s3_amoled_164_flush_button.stl`, print 2). The plunger has a
  4.8 × 2.7 × 0.6 mm rectangular flange that lives in a pocket behind the
  boss and a keyed 3.8 × 1.8 mm stadium shaft, 1.0 mm proud; 0.35 mm lips
  retain it. Insert from the inside before the module goes in (feed the
  flange through the 5.2 mm switch notch, then push the shaft out through
  the boss). Pre-travel 0.13 mm + 0.25 mm switch travel = 0.38 mm press; the
  flange sits 0.2 mm below the PCB underside and the pressed face stays
  0.7 mm clear of the switch body.

Regenerate with `python s3_amoled_164_case_flush.py --check <board.stp>`;
its interference check intersects every solid in the STEP below the PCB
(140 parts), not just the key ones.

---

## Variant C – bordered (`s3_amoled_164_bordered_body.stl` / `_lid.stl`)

Half-way between A and B. The module drops into the case as in A, but the
walls are only 1.6 mm (plus 0.25 mm clearance) outside the bezel, so the
outer footprint is **32.82 × 47.70 mm, R5.54, 23.9 mm tall** including the
rim. The body stands 0.9 mm proud of the glass and the rim is **chamfered
1.1 mm in × 0.8 mm down** (uniform 0.5 mm crest with an R0.4 edge) so it
angles into the screen, leaving a 0.1 mm lip above the glass. The crest
width is measured from the outer edge, so on an extended side (the tab
build's J4 end) the bevel just runs longer and shallower instead of
leaving a wider flat top. The outer wall face (16.41 mm from
centre) lines up with where the flush variant's button bosses sit, so the
plungers are **flush with the wall** – no bosses.

- **Battery is a 602535** by default (same as B). The bottom walls look
  thick (3.6 mm) only because the cavity was sized to that cell. For the
  **603040** (measured 29.15 × 40.12 × 5.86 mm) the limit is length, not
  width: the two lid-screw bosses each take 2.3 mm of the cavity, leaving
  39.7 mm. Two alternative builds move the fixing out of the way – see
  "603040 builds" below.
- The counterbores for the M2×4 screws run the full depth of the cavity
  so pan heads clear the walls of the narrow 602535 cavity (also true of
  A now – it is harmless there).
- Plungers: `s3_amoled_164_bordered_button.stl` ×2 (same geometry and
  pre-travel as A's; insert from the inside before the module goes in).
- **LED shrouds.** The board's red PWR LED is wired straight across the
  battery/USB rail (VCC → 10 kΩ → LED) and the green CHG LED to the
  charger's STAT pin, so neither can be turned off in firmware and the red
  one glows even in power-off. Both are side-view parts under the PCB
  (Z −4.5…−4.0 at X ±6.88) firing at the USB wall. The bordered body adds a
  block beside each one – between the receptacle and the hex stud, from the
  pocket floor up to 0.15 mm under the PCB and 0.2 mm short of the LED face –
  which swallows most of the beam so it cannot wash into the USB tunnel or
  scatter up the wall gap. The rest is up to the wall itself: print the body
  in an **opaque filament** (dark colours, or ≥ 4 perimeters for light ones);
  the 1.6 mm pocket wall transmits red through pale PLA. To kill it entirely,
  desolder R3 (the 10 kΩ next to the USB-C connector).
- Same screws as A/B: 4× M2×4 pan head (≤3.5 mm head), 2× M2×6
  countersunk self-tapping for the lid.
- The thicker end wall opposite the USB-C (J4 end) is the fix for the
  tight fit reported on the flush print.
- **USB-C tunnel with faceplate.** The opening is a 12.8 × 7.0 mm R1
  tunnel (just over the USB-IF maximum overmould of 12.35 × 6.5) with a
  0.4 mm lead-in chamfer. At its inner end, flush with the inside of the
  wall, a 0.8 mm faceplate closes the tunnel down to a 9.44 × 3.66 mm
  hole that hugs the receptacle shell (8.94 × 3.16, R1.28) with 0.25 mm
  clearance, so the plug overmould lands on a frame around the connector
  and the hole is the connector's shape. The plate is kept inside the wall
  because the PCB edge is only 0.5 mm behind the wall's inner face and the
  bezel 0.25 mm; the connector face itself is 0.05 mm from the plate. The
  overmould seats 0.85 mm from the receptacle face, leaving ~5.8 mm of the
  6.65 mm shell insertion. Oversize Thunderbolt overmoulds (≈13.5 × 7.5)
  stop in the chamfer, ~1.3 mm short, which still latches. The side-view
  LEDs (X ±5.9…8.1) sit just outside the tunnel. Tunables:
  `usb_w/usb_h/usb_fillet`, `usb_chamfer`, `usb_plate_t`,
  `usb_plate_clear` in the `A.P.update(...)` block.

### 603040 builds

Both keep the 1.6 mm side walls around the module; the battery cavity is
29.8 × (42.2 / 45.25) mm with R1.5 corners (≈1.0 mm of wall at the outer
corners – print with ≥3 perimeters), side walls 1.5 mm, and the cell is
modelled with R1 corners. Put the leads at the USB end (2 mm fold room);
the cell butts against the far end.

| Build | Files | Footprint | Lid fixing |
|-------|-------|-----------|------------|
| `--cell 603040 --lid snap` | `s3_amoled_164_bordered_603040_snap_{body,lid}` | 32.82 × 47.70 (unchanged, 0.4 mm taller) | No screws. Eight nubs on the lid lip (2 × 10 mm per long side, 2 × 6 mm per end at X ±9) with a flat retention face and ramped lead-in click into grooves behind a 0.4 mm ledge; 0.4 mm real engagement, lip 1.4 mm tall with 0.1 mm clearance so it cannot rattle. A 10 mm thumbnail notch in the J4-end bottom edge lets you pry it off. Free length 42.2 mm. |
| `--cell 603040 --lid tab` | `s3_amoled_164_bordered_603040_tab_{body,lid}` | 32.82 × **49.70** (+2 mm at the J4 end) | Two M2×6 countersunk screws into bosses at the J4 end (X ±7, 0.55 mm skin behind them), hook tongue (10 × 0.8 mm) on the USB end of the lid that slides into a slot under that wall. Hook first, then swing down and screw. Free length 42.95 mm. |

Both reuse `s3_amoled_164_bordered_button.stl` unless built with
`--buttons lever` (no button parts) or `--buttons integrated` (plungers
printed in place). Snap nub/groove sizes are
`snap_*` in `s3_amoled_164_case.py`'s `P`; tongue `tab_*`. If the snap is
too tight/loose on your printer, change `snap_proud` (0.5 includes the
0.1 mm lid clearance, so real engagement is 0.4) or `snap_ends=False` to
drop the end-wall nubs.

### Lever buttons (`--buttons lever`) - recommended

`python s3_amoled_164_case_bordered.py --cell 603040 --lid snap --buttons lever`
writes `s3_amoled_164_bordered_603040_snap_lever_body.{stl,step}` (lid
unchanged). No plungers at all: each side wall has a **flush tongue** cut
into it by a 0.4 mm U-slit, hinged at the bottom and free at the top, with
a nub on its inside face that sits 0.12 mm off the switch actuator. Pressing
the wall flexes the tongue inward on its own elasticity, the nub clicks the
switch, and the wall springs back. From the outside the case is a clean
slab with a thin outline where each button is.

- Tongue 5 mm wide (centred on the switch, Y -15.24) × 11 mm tall
  (Z -12.5 to -1.5), 1.0 mm thick: thinned from the inside so that when
  pressed it clears the module bezel (0.25 mm pocket clearance) by a margin.
  The relief behind it also notches the mid plate edge so nothing stops the
  flex.
- Hinge: the bottom 3 mm of the tongue is thinned to 0.7 mm. Nub 6.1 mm
  above the hinge centre, tip 9.5 mm. Nub travel 0.37 mm (0.12 gap + 0.25
  switch travel) = 0.58 mm at the top edge; hinge strain ≈ 0.7%, roughly
  0.9 N to flex plus 1 N for the switch at the tip. Pressing lower, near the
  nub, needs a little more force.
- Nub 2.0 × 1.4 mm (Z -5.6 to -4.2, under the PCB edge at -4.0) reaching
  in to X 14.39.
- Probes: nub gap, slit fully through the wall, body vs. all 261 board
  solids, and the tongue + nub translated 0.37 mm and 0.6 mm inward vs. the
  board (only the switch actuator is touched).
- Print face-up as before; the slits print as plain vertical gaps (0.4 mm
  ≥ one extrusion width – if your slicer closes them, bump `lever_slit`
  to 0.5). PETG is ideal (fatigue-tolerant); PLA is fine for a few thousand
  presses at 0.7% strain. Give each button one firm press after printing to
  free any stringing in the slits.
- Flush by default; set `lever_pad_proud` (e.g. 0.3) in `P` for a small
  rounded tactile pad on the tongue. Other tunables: `lever_w`,
  `lever_z_top` / `lever_z_root`, `lever_t`, `lever_hinge_t` /
  `lever_hinge_len`, `lever_nub_gap`.

### Print-in-place buttons (`--buttons integrated`)

`python s3_amoled_164_case_bordered.py --cell 603040 --lid snap --buttons integrated`
writes `s3_amoled_164_bordered_603040_snap_pip_body.{stl,step}` (lid unchanged):
the two plungers are printed *inside* the body, so there is nothing to
fiddle into the bores. Geometry is the same keyed plunger as the separate
part, modelled at its rest position with print-in-place clearances:

- 0.3 mm air gap all round the shaft and flange (bore 4.2 × 3.2 for the
  3.6 × 2.6 shaft, flange 4.4 × 2.8 in the 5.0 × 3.4 pocket) and a 0.2 mm
  gap between the flange and the pocket floor (floor moved out to X 15.2,
  guide length 1.21 mm). Press depth is still 0.38 mm, proud 0.9 mm.
- Each plunger stands on **two 0.4 × 0.4 × 0.3 mm sprue posts** rising from
  the pocket floor (the bed-facing face when the body is printed face-up)
  to the underside of the flange, ±1.4 mm either side of the switch centre.
  They anchor the plunger during the print and shear off the first time
  the button is pressed (the flange slides 0.38 mm across a 0.3 mm tall
  post). Press each button firmly once after printing; you may hear a tiny
  click as the sprues let go. The plunger is then captive like the
  separate version.
- Print the body face-up as before. The shaft's underside bridges 0.3 mm
  above the bore floor; use 0.15–0.2 mm layers, cooling on, and no
  supports anywhere near the buttons (the slicer must not fill the gaps).
  If a button is stuck after the first press, work it in and out with a
  fingernail from the outside – the fused line is only one layer thick.
  Rigid filament only (PLA/PETG); TPU would simply flex instead of
  breaking the sprues.

The build runs extra probes: the plungers overlap the shell only by the
sprues, and a plunger shifted ±0.28 mm in Y/Z (and 0.18 mm outward) still
clears the shell. Tunables in `s3_amoled_164_case.py`: `btn_rest_gap`,
`btn_sprue`, `btn_sprue_dy`, and `configure_integrated_buttons()` for the
clearances.

Tunables at the top of `s3_amoled_164_case_bordered.py`: `BORDER` (wall
thickness), `RIM_FLAT` / `CHAMFER_RISE`, `LIP_ABOVE_GLASS`. Regenerate
with `python s3_amoled_164_case_bordered.py [--cell 602535|603040] [--lid screw|snap|tab] --check <board.stp>`; it runs
A's fit probes (incl. standard and 13.5 × 7.5 overmould plugs) plus B's
all-solids interference check (261 parts).
