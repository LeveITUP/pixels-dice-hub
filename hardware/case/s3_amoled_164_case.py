#!/usr/bin/env python3
"""Parametric enclosure for the Waveshare ESP32-S3-Touch-AMOLED-1.64 (v2).

All coordinates use the frame of the official Waveshare STEP model
(ESP32-S3-TOUCH-AMOLED-1_64_ASM): X across the board, Y along the board
(USB-C at -Y), Z towards the viewer with the display face at Z=+1.6 and
the PCB occupying Z=-4.0..-2.4. Dimensions below were measured from that
STEP file, not from the wiki.

Two printed parts:
  body  - open-fronted shell. The module drops in from the front and is
          fixed with 4x M2x4 pan-head screws driven from the rear, through
          the mid-plate, into the module's own M2 hex standoffs.
  lid   - rear battery cover, 2x M2x6 countersunk screws into diagonal
          bosses.

Run:  python s3_amoled_164_case.py [--check path/to/board.stp]
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path

import cadquery as cq

# ---------------------------------------------------------------- module facts
BEZEL_W, BEZEL_L, BEZEL_R = 29.12, 44.00, 3.69   # plastic display frame
BEZEL_CY = -0.5                                   # frame centre in STEP Y
Z_DISPLAY_FACE = 1.6
STANDOFF_XY = [(11.0, 18.75), (-11.0, 18.75), (11.0, -19.75), (-11.0, -19.75)]
Z_STANDOFF_END = -8.04                            # rear face of hex studs
STANDOFF_THREAD_DEPTH = 2.9                       # usable M2 female thread
USB_CY, USB_CZ = BEZEL_CY - BEZEL_L / 2, -5.67    # USB-C on -Y edge, mid-mount; CZ = shell centre
USB_SHELL_W, USB_SHELL_H, USB_SHELL_R = 8.94, 3.16, 1.28   # receptacle shell at its face (Y -22.70)
LED_X = 6.88                                      # side-view LEDs beside USB
LED_Y_FACE, LED_Z = -21.96, (-4.50, -4.00)        # LED emitting face / height (under the PCB, firing -Y)
PCB_Z_BOTTOM = -4.00                              # PCB underside (PCB spans Z -4.00..-2.40)
USB_SHELL_X = 4.79                                # receptacle body half-width
STUD_X_IN = 9.27                                  # inner face of the -Y hex studs
SWITCH_Y, SWITCH_Z = -15.24, -4.90                # side tact switch actuators (+/-X), 2.0 x 1.0 mm nubs
SWITCH_TIP_X = 14.27                              # actuator tip; PCB edge is 14.31, body ends at 13.30
SWITCH_TRAVEL = 0.25
BATT_CONN_CX, BATT_CONN_CY = -2.7, -10.4          # MX1.25 2P, rear side

# ---------------------------------------------------------------- parameters
P = dict(
    pocket_clearance=0.25,     # per side around the module
    front_proud=0.4,           # case rim stands proud of the glass
    plate_t=2.2,               # mid plate between module and battery
    plate_gap=0.06,            # plate sits just below the standoff ends
    cb_dia=4.4, cb_depth=1.0,  # counterbore for M2 pan heads (rear side)
    screw_hole=2.3,
    batt_l=40.0, batt_w=30.0, batt_t=6.0,   # 603040 cell nominal
    batt_clear_w=0.6, batt_clear_t=0.6,
    batt_lead_space=8.0,       # extra cavity length; lid bosses eat 2.3 mm at each end
    rib_h=1.0, rib_w=1.2,
    outer_w=34.4, outer_l=53.0, outer_r=5.0,
    cavity_r=1.5,
    lid_t=2.0, lid_lip_h=1.0, lid_lip_w=1.2, lid_clear=0.2,
    boss_dia=4.6, boss_hole=1.6, boss_x=8.0,
    lid_screw_hole=2.3, lid_csk_dia=4.2,
    usb_w=15.0, usb_h=7.0,     # includes the two LED windows
    led_baffle=False,          # shroud each side-view LED (variants with a tight USB window)
    # push-button plungers: inserted from inside before the module drops in, captive afterwards.
    # Rectangular flange sits below the PCB underside (-4.0) in a shallow pocket whose floor is
    # just outside the actuator tip; keyed stadium shaft through the wall.
    btn_pocket_x=15.0, btn_pocket_w=5.0, btn_pocket_h=3.4,
    btn_flange_w=4.6, btn_flange_h=3.0, btn_flange_t=0.6, btn_flange_cz=-5.7,
    # the shaft (and so the visible button) is centred on the switch actuator, 0.8 mm above the
    # flange centre; the flange itself has to stay below the PCB underside (-4.0)
    btn_shaft_w=3.6, btn_shaft_h=2.6, btn_shaft_cz=SWITCH_Z, btn_bore_clear=0.2, btn_proud=0.9,
    # print-in-place option: plunger is modelled inside the body with a bigger air gap and tied to the
    # pocket floor by two tiny sprue posts that shear off on the first press.  btn_rest_gap moves the
    # printed flange this far in from the pocket floor so the two faces do not fuse.
    btn_integrated=False, btn_rest_gap=0.0, btn_sprue=0.4, btn_sprue_dy=1.4,
    # lever option: a flush tongue cut into each side wall (hinged at the bottom, free end near the
    # screen) with a nub on its inside face that reaches the switch actuator; the wall's own
    # elasticity is the return spring.  Z values are body Z (face-up print: higher = nearer screen).
    btn_style="plunger",       # "plunger" (separate / print-in-place) or "lever"
    lever_w=5.0, lever_slit=0.4, lever_z_top=-1.5, lever_z_root=-12.5,
    lever_t=1.0,               # tongue thickness (thinned from the inside so it clears the bezel when pressed)
    lever_hinge_t=0.7, lever_hinge_len=3.0,
    lever_nub_gap=0.12, lever_nub_w=2.0, lever_nub_z=(-5.6, -4.2),
    lever_pad_proud=0.0,       # optional tactile pad on the tongue (0 = flush)
    lead_slot_w=10.0, lead_slot_l=9.0,
    edge_fillet=1.0,
    ext_y=0.0,                 # extra body length added at the +Y (J4) end, e.g. for lid bosses
    lid_fix="screw",           # "screw" (bosses at both ends), "tab" (2 bosses at +Y, hook tab at -Y), "snap"
    # proud is measured from the lip face and includes the lid_clear gap, so real engagement is
    # snap_proud - lid_clear.  Retention face is flat (not ramped) so the lid cannot creep out.
    snap_len=10.0, snap_proud=0.5, snap_h=0.8, snap_groove_extra=0.05, snap_ledge=0.4,
    snap_ends=True, snap_end_len=6.0, snap_end_x=9.0,   # extra nub pair on each end wall, clear of the notch
    tab_w=10.0, tab_len=1.0, tab_t=1.0,
)


def rrect(w: float, l: float, r: float, cy: float = BEZEL_CY) -> cq.Workplane:
    return cq.Workplane("XY").center(0, cy).rect(w, l).extrude(1).edges("|Z").fillet(r).faces("<Z").wires().toPending()


def box_xy(w: float, l: float, r: float, z0: float, z1: float, cy: float = BEZEL_CY) -> cq.Workplane:
    """Rounded-rectangle prism from z0 to z1 (z1 > z0)."""
    return (
        cq.Workplane("XY", origin=(0, 0, z0))
        .center(0, cy)
        .rect(w, l)
        .extrude(z1 - z0)
        .edges("|Z")
        .fillet(r)
    )


def snap_positions(d):
    return (d["cavity_cy"] - d["cavity_l"] / 4, d["cavity_cy"] + d["cavity_l"] / 4)


def snap_sites(d, inset: float):
    """(axis, sign, along-centre, length, face offset) for every nub/groove site.

    axis "x": nub on a long (+-X) face, running along Y at centre `along`.
    axis "y": nub on an end (+-Y) face, running along X at centre `along`.
    `inset` is how far the engaging face sits inside the cavity wall (lid_clear for the lip).
    """
    sites = []
    for sx in (1, -1):
        for yy in snap_positions(d):
            sites.append(("x", sx, yy, P["snap_len"], d["cavity_w"] / 2 - inset))
    if P.get("snap_ends", False):
        for sy in (1, -1):
            for xx in (P["snap_end_x"], -P["snap_end_x"]):
                sites.append(("y", sy, xx, P["snap_end_len"], d["cavity_l"] / 2 - inset))
    return sites


def derived():
    d = {}
    d["pocket_w"] = BEZEL_W + 2 * P["pocket_clearance"]
    d["pocket_l"] = BEZEL_L + 2 * P["pocket_clearance"]
    d["pocket_r"] = BEZEL_R + P["pocket_clearance"]
    d["z_front"] = Z_DISPLAY_FACE + P["front_proud"]
    d["z_plate_top"] = Z_STANDOFF_END - P["plate_gap"]
    d["z_plate_bot"] = d["z_plate_top"] - P["plate_t"]
    d["cavity_w"] = P["batt_w"] + P["batt_clear_w"]
    d["cavity_l"] = P["batt_l"] + P["batt_lead_space"]
    d["cavity_depth"] = P["rib_h"] + P["batt_t"] + P["batt_clear_t"] + P["lid_lip_h"]
    d["z_back"] = d["z_plate_bot"] - d["cavity_depth"]
    d["z_lid_bot"] = d["z_back"] - P["lid_t"]
    d["outer_l"] = P["outer_l"] + P["ext_y"]
    d["outer_cy"] = BEZEL_CY + P["ext_y"] / 2
    d["cavity_cy"] = BEZEL_CY + P["ext_y"] / 2 + P.get("cavity_shift_y", 0.0)
    d["boss_y"] = (d["cavity_cy"] + d["cavity_l"] / 2, d["cavity_cy"] - d["cavity_l"] / 2)
    if P["lid_fix"] == "screw":
        d["bosses"] = [(P["boss_x"], d["boss_y"][0]), (-P["boss_x"], d["boss_y"][1])]
    elif P["lid_fix"] == "tab":
        d["bosses"] = [(P["boss_x"], d["boss_y"][0]), (-P["boss_x"], d["boss_y"][0])]
    else:
        d["bosses"] = []
    return d


def build_body(d) -> cq.Workplane:
    body = box_xy(P["outer_w"], d["outer_l"], P["outer_r"], d["z_back"], d["z_front"], d["outer_cy"])
    body = body.faces(">Z").edges().fillet(P["edge_fillet"])

    # module pocket, open to the front
    body = body.cut(box_xy(d["pocket_w"], d["pocket_l"], d["pocket_r"], d["z_plate_top"], d["z_front"] + 1))

    # battery cavity, open to the rear
    body = body.cut(box_xy(d["cavity_w"], d["cavity_l"], P["cavity_r"], d["z_back"] - 1, d["z_plate_bot"], d["cavity_cy"]))

    # lid screw bosses (full cavity depth, half-buried in the end walls)
    for (bx, by) in d["bosses"]:
        boss = (
            cq.Workplane("XY", origin=(bx, by, d["z_back"]))
            .circle(P["boss_dia"] / 2)
            .extrude(d["z_plate_bot"] - d["z_back"] + 0.01)
        )
        body = body.union(boss)
        hole = (
            cq.Workplane("XY", origin=(bx, by, d["z_back"] - 0.01))
            .circle(P["boss_hole"] / 2)
            .extrude(7.0)
        )
        body = body.cut(hole)

    # battery support ribs across the cavity (also shorten bridging spans)
    for ry in (BEZEL_CY - 15.5, BEZEL_CY - 1.5, BEZEL_CY + 12.5):
        rib = (
            cq.Workplane("XY", origin=(0, ry, d["z_plate_bot"] - P["rib_h"]))
            .rect(d["cavity_w"], P["rib_w"])
            .extrude(P["rib_h"] + 0.01)
        )
        body = body.union(rib)

    # standoff screws: through-hole plus rear counterbore
    for (sx, sy) in STANDOFF_XY:
        through = (
            cq.Workplane("XY", origin=(sx, sy, d["z_plate_bot"] - P["rib_h"] - 0.5))
            .circle(P["screw_hole"] / 2)
            .extrude(P["plate_t"] + P["rib_h"] + 1.0)
        )
        # counterbore runs the full cavity depth so the head clears the walls on narrow cavities
        cb = (
            cq.Workplane("XY", origin=(sx, sy, d["z_back"] - 0.5))
            .circle(P["cb_dia"] / 2)
            .extrude(d["z_plate_bot"] - d["z_back"] + 0.5 + P["cb_depth"])
        )
        body = body.cut(through).cut(cb)

    # battery lead slot through the plate under the MX1.25 connector
    slot = (
        cq.Workplane("XY", origin=(BATT_CONN_CX, BATT_CONN_CY, d["z_plate_bot"] - P["rib_h"] - 0.5))
        .rect(P["lead_slot_w"], P["lead_slot_l"])
        .extrude(P["plate_t"] + P["rib_h"] + 1.0)
        .edges("|Z")
        .fillet(1.5)
    )
    body = body.cut(slot)

    if P["lid_fix"] == "snap":
        # grooves in the long cavity walls that the lid nubs click into, plus a thumbnail notch
        depth = P["snap_proud"] - P["lid_clear"] + P["snap_groove_extra"]
        for axis, sgn, along, length, face in snap_sites(d, 0.01 - depth / 2):
            if axis == "x":
                origin = (sgn * face, along, d["z_back"] + P["snap_ledge"])
                size = (depth + 0.02, length + 2.0)
            else:
                origin = (along, d["cavity_cy"] + sgn * face, d["z_back"] + P["snap_ledge"])
                size = (length + 2.0, depth + 0.02)
            groove = cq.Workplane("XY", origin=origin).rect(*size).extrude(P["snap_h"] + 0.15)
            body = body.cut(groove)
        notch = (
            cq.Workplane("XY", origin=(0, d["outer_cy"] + d["outer_l"] / 2, d["z_back"] - 0.01))
            .rect(10.0, 1.6)
            .extrude(1.2)
            .edges("|Z").fillet(0.7)
        )
        body = body.cut(notch)
    if P["lid_fix"] == "tab":
        # slot in the -Y end wall for the lid's hook tongue (opens into the cavity)
        y_edge = d["cavity_cy"] - d["cavity_l"] / 2
        slot = (
            cq.Workplane("XY", origin=(0, y_edge + 0.5, d["z_back"] - 0.01))
            .center(0, -(P["tab_len"] + 0.5 + 0.15) / 2)
            .rect(P["tab_w"] + 0.4, P["tab_len"] + 0.5 + 0.15)
            .extrude(P["tab_t"] + 0.25)
        )
        body = body.cut(slot)

    # USB-C + LED window through the -Y end wall
    usb = (
        cq.Workplane("XZ", origin=(0, USB_CY + 2, USB_CZ))
        .rect(P["usb_w"], P["usb_h"])
        .extrude(P["outer_l"])          # XZ normal is -Y: extrudes towards -Y
        .edges("|Y")
        .fillet(P.get("usb_fillet", 2.0))
    )
    body = body.cut(usb)
    y_in = BEZEL_CY - d["pocket_l"] / 2           # inner face of the end wall (0.05 mm off the receptacle face)
    y_out = BEZEL_CY - P["outer_l"] / 2           # outer face
    if P.get("usb_lip_t"):
        # Optional stepped window: relieve the wall from the inside down to a thin lip so an
        # oversize overmould that stops on the outer face still gets most of its insertion.
        relief = (
            cq.Workplane("XZ", origin=(0, y_in + 0.01, USB_CZ))
            .rect(P["usb_relief_w"], P["usb_relief_h"])
            .extrude(0.01 + (y_in - y_out) - P["usb_lip_t"])
            .edges("|Y")
            .fillet(2.0)
        )
        body = body.cut(relief)
    if P.get("usb_plate_t"):
        # Faceplate at the inner end of the window: fills the window outline down to a hole that hugs
        # the receptacle shell (plus usb_plate_clear), so the plug lands on a frame around the
        # connector.  Kept inside the wall - the PCB edge is only 0.5 mm behind the wall's inner face.
        t, cl = P["usb_plate_t"], P["usb_plate_clear"]
        plate = (
            cq.Workplane("XZ", origin=(0, y_in, USB_CZ))
            .rect(P["usb_w"], P["usb_h"])
            .extrude(t)
            .edges("|Y")
            .fillet(P.get("usb_fillet", 2.0))
        )
        hole = (
            cq.Workplane("XZ", origin=(0, y_in + 1, USB_CZ))
            .rect(USB_SHELL_W + 2 * cl, USB_SHELL_H + 2 * cl)
            .extrude(t + 2)
            .edges("|Y")
            .fillet(USB_SHELL_R + cl)
        )
        body = body.union(plate.cut(hole))
    if P.get("usb_chamfer"):
        # outer lead-in chamfer: guides the plug and lets fatter overmoulds nose into the wall
        c = P["usb_chamfer"]
        k = 3.0
        r = P.get("usb_fillet", 2.0)
        s0 = cq.Sketch().rect(P["usb_w"], P["usb_h"]).vertices().fillet(r)
        s1 = cq.Sketch().rect(P["usb_w"] + 2 * c * k, P["usb_h"] + 2 * c * k).vertices().fillet(r + c * k)
        lead_in = (
            cq.Workplane("XZ")
            .placeSketch(s0.moved(cq.Location(cq.Vector(0, USB_CZ, -(y_out + c)))),
                         s1.moved(cq.Location(cq.Vector(0, USB_CZ, -(y_out - c * (k - 1))))))
            .loft()
        )
        body = body.cut(lead_in)

    if P.get("led_baffle"):
        # Shroud beside each side-view LED.  The LEDs sit under the PCB (Z -4.5..-4.0) 0.3 mm
        # inside its -Y edge and fire straight at the end wall; the red one is the always-on power
        # indicator.  A block between the receptacle and the hex stud, from the pocket floor up to
        # 0.15 mm under the PCB and 0.2 mm short of the LED face, swallows most of the beam so it
        # cannot wash sideways into the USB tunnel or scatter up the wall.  Print the body in an
        # opaque filament for the rest.
        x0, x1 = USB_SHELL_X + 0.2, STUD_X_IN - 0.2
        y0, y1 = y_in - 0.3, LED_Y_FACE - 0.2
        z0, z1 = d["z_plate_top"] - 1.2, PCB_Z_BOTTOM - 0.15
        for sx in (1, -1):
            baffle = (
                cq.Workplane("XY")
                .box(x1 - x0, y1 - y0, z1 - z0, centered=False)
                .translate((x0 if sx > 0 else -x1, y0, z0))
            )
            body = body.union(baffle)

    if P["btn_style"] == "lever":
        return lever_buttons(body, d)

    # side switch plungers (+X and -X walls): flange pocket from the inside + keyed bore through the wall
    for sx in (1, -1):
        pocket = (
            cq.Workplane("YZ", origin=(sx * (d["pocket_w"] / 2 - 1), SWITCH_Y, P["btn_flange_cz"]))
            .rect(P["btn_pocket_w"], P["btn_pocket_h"])
            .extrude(sx * (1 + P["btn_pocket_x"] - d["pocket_w"] / 2))
        )
        bore = (
            # starts behind the flange face so the raised shaft clears the wall sliver above the
            # flange pocket when pressed
            cq.Workplane("YZ", origin=(sx * (P["btn_pocket_x"] - P["btn_rest_gap"] - P["btn_flange_t"] - 0.1), SWITCH_Y, P["btn_shaft_cz"]))
            .slot2D(P["btn_shaft_w"] + P["btn_bore_clear"], P["btn_shaft_h"] + P["btn_bore_clear"])
            .extrude(sx * 6.0)
        )
        body = body.cut(pocket).cut(bore)

    return body


def lever_region() -> cq.Workplane:
    """Bounding box of the +X tongue (wall material only, X outward of the thinned inner face)."""
    x_in = P["outer_w"] / 2 - P["lever_t"]
    return (cq.Workplane("XY")
            .box(P["outer_w"] / 2 + 1 - x_in, P["lever_w"], P["lever_z_top"] - P["lever_z_root"], centered=False)
            .translate((x_in, SWITCH_Y - P["lever_w"] / 2, P["lever_z_root"])))


def lever_nub() -> cq.Workplane:
    x_tip = SWITCH_TIP_X + P["lever_nub_gap"]
    x_in = P["outer_w"] / 2 - P["lever_t"]
    z0, z1 = P["lever_nub_z"]
    return (cq.Workplane("XY").box(x_in + 0.05 - x_tip, P["lever_nub_w"], z1 - z0, centered=False)
            .translate((x_tip, SWITCH_Y - P["lever_nub_w"] / 2, z0)))


def lever_buttons(body: cq.Workplane, d) -> cq.Workplane:
    """Cut a U-slit around a tongue in each side wall and add the actuator nub (see P['lever_*'])."""
    x_out = P["outer_w"] / 2
    x_in = x_out - P["lever_t"]
    slit = P["lever_slit"]
    w, z_top, z_root = P["lever_w"], P["lever_z_top"], P["lever_z_root"]
    y0 = SWITCH_Y - w / 2

    def box(x0, x1, ya, yb, za, zb):
        return cq.Workplane("XY").box(x1 - x0, yb - ya, zb - za, centered=False).translate((x0, ya, za))

    # relief behind the tongue and slits: clears the mid plate and thins the tongue to lever_t
    relief = box(SWITCH_TIP_X, x_in, y0 - slit - 0.1, y0 + w + slit + 0.1, z_root - 0.5, z_top + slit + 0.1)
    # hinge: thinner still over lever_hinge_len above the root
    hinge = box(SWITCH_TIP_X, x_out - P["lever_hinge_t"], y0, y0 + w, z_root, z_root + P["lever_hinge_len"])
    # U-slit through the wall: both long sides and the free (top) end
    slits = (box(x_in - 0.5, x_out + 1, y0 - slit, y0, z_root, z_top + slit)
             .union(box(x_in - 0.5, x_out + 1, y0 + w, y0 + w + slit, z_root, z_top + slit))
             .union(box(x_in - 0.5, x_out + 1, y0 - slit, y0 + w + slit, z_top, z_top + slit)))
    cut = relief.union(hinge).union(slits)
    add = lever_nub()
    if P["lever_pad_proud"] > 0:
        pad = (box(x_out - 0.2, x_out + P["lever_pad_proud"], y0 + 0.6, y0 + w - 0.6, z_top - 5.5, z_top - 1.0)
               .edges(">X").fillet(min(0.45, P["lever_pad_proud"] * 0.9)))
        add = add.union(pad)
    for sx in (1, -1):
        c = cut if sx > 0 else cut.mirror("YZ")
        a = add if sx > 0 else add.mirror("YZ")
        body = body.cut(c).union(a)
    return body


def lever_pressed_probe(body: cq.Workplane, travel: float) -> cq.Workplane:
    """The +X tongue and nub, moved inward by `travel` (approximating the hinge rotation)."""
    tongue = body.intersect(lever_region().union(lever_nub()))
    return tongue.translate((-travel, 0, 0))


def lever_report() -> str:
    nub_travel = P["lever_nub_gap"] + SWITCH_TRAVEL
    z_nub = sum(P["lever_nub_z"]) / 2
    arm_nub = z_nub - (P["lever_z_root"] + P["lever_hinge_len"] / 2)
    arm_tip = P["lever_z_top"] - (P["lever_z_root"] + P["lever_hinge_len"] / 2)
    theta = nub_travel / arm_nub
    strain = theta / P["lever_hinge_len"] * P["lever_hinge_t"] / 2
    E = 3000.0   # MPa, PLA/PETG ballpark
    I = P["lever_w"] * P["lever_hinge_t"] ** 3 / 12
    moment = theta * E * I / P["lever_hinge_len"]
    f_flex = moment / arm_tip
    f_switch = 1.6 * arm_nub / arm_tip
    return (f"lever: tongue {P['lever_w']} x {P['lever_z_top'] - P['lever_z_root']:.1f} mm, {P['lever_t']} mm thick, "
            f"hinge {P['lever_hinge_t']} x {P['lever_hinge_len']} mm; nub {arm_nub:.1f} mm above hinge, tip {arm_tip:.1f} mm; "
            f"nub travel {nub_travel:.2f} mm (gap {P['lever_nub_gap']}) -> tip {nub_travel * arm_tip / arm_nub:.2f} mm, "
            f"hinge strain {strain * 100:.2f}%, ~{f_flex:.1f} N to flex + ~{f_switch:.1f} N switch at the tip")


def build_button(d) -> cq.Workplane:
    """Plunger for one side switch, modelled in place on the +X wall at rest (flange on the pocket floor).

    Axis is +X; the flange face looks at the switch. Print flange-down.
    """
    x0 = P["btn_pocket_x"] - P["btn_rest_gap"] - P["btn_flange_t"]      # flange face (towards the switch)
    shaft_len = P["outer_w"] / 2 + P["btn_proud"] - x0
    flange = (cq.Workplane("YZ").rect(P["btn_flange_w"], P["btn_flange_h"]).extrude(P["btn_flange_t"])
              .edges("|X").fillet(0.5))
    shaft = (cq.Workplane("YZ", origin=(P["btn_flange_t"] - 0.01, 0, P["btn_shaft_cz"] - P["btn_flange_cz"]))
             .slot2D(P["btn_shaft_w"], P["btn_shaft_h"]).extrude(shaft_len - P["btn_flange_t"] + 0.01)
             .faces(">X").edges().chamfer(0.3))
    return flange.union(shaft).translate((x0, SWITCH_Y, P["btn_flange_cz"]))


def integrated_buttons(d) -> cq.Workplane:
    """Both plungers in their printed (rest) position plus the breakaway sprues: two posts per
    button standing on the pocket floor (print bed side, body printed face-up) under the flange."""
    button = build_button(d)
    z_pocket_bot = P["btn_flange_cz"] - P["btn_pocket_h"] / 2
    z_flange_bot = P["btn_flange_cz"] - P["btn_flange_h"] / 2
    x_flange_mid = P["btn_pocket_x"] - P["btn_rest_gap"] - P["btn_flange_t"] / 2
    sprue = P["btn_sprue"]
    posts = None
    for dy in (-P["btn_sprue_dy"], P["btn_sprue_dy"]):
        post = (cq.Workplane("XY", origin=(x_flange_mid, SWITCH_Y + dy, z_pocket_bot - 0.01))
                .rect(sprue, sprue).extrude(z_flange_bot - z_pocket_bot + 0.02))
        posts = post if posts is None else posts.union(post)
    one = button.union(posts)
    return one.union(one.mirror("YZ"))


def configure_integrated_buttons() -> None:
    """Switch the shared parameters to print-in-place plungers (0.3 mm layer-direction gaps)."""
    P.update(btn_integrated=True, btn_rest_gap=0.2, btn_pocket_x=15.2,
             btn_flange_w=4.4, btn_flange_h=2.8, btn_bore_clear=0.6)


def build_lid(d) -> cq.Workplane:
    lid = box_xy(P["outer_w"], d["outer_l"], P["outer_r"], d["z_lid_bot"], d["z_back"], d["outer_cy"])
    lid = lid.faces("<Z").edges().fillet(P["edge_fillet"])

    # locating lip that plugs into the battery cavity
    lip_w = d["cavity_w"] - 2 * P["lid_clear"]
    lip_l = d["cavity_l"] - 2 * P["lid_clear"]
    lip_r = max(P["cavity_r"] - P["lid_clear"], 0.3)
    outer = box_xy(lip_w, lip_l, lip_r, d["z_back"] - 0.01, d["z_back"] + P["lid_lip_h"], d["cavity_cy"])
    inner = box_xy(lip_w - 2 * P["lid_lip_w"], lip_l - 2 * P["lid_lip_w"], 0.3,
                   d["z_back"] - 1, d["z_back"] + P["lid_lip_h"] + 1, d["cavity_cy"])
    lip = outer.cut(inner)
    if P["lid_fix"] == "snap":
        # ramped nubs on the outside of the long lip faces, two per side; they click into grooves
        # in the cavity walls behind a 0.3 mm ledge at the cavity mouth
        pr, h = P["snap_proud"], P["snap_h"]
        z0 = d["z_back"] + P["snap_ledge"] + 0.05
        for axis, sgn, along, length, face in snap_sites(d, P["lid_clear"] + 0.01):
            profile = [(0, 0), (sgn * pr, 0), (sgn * pr, h * 0.45), (0, h)]   # flat retention face, ramped lead-in
            if axis == "x":
                wp = cq.Workplane("XZ", origin=(sgn * face, along + length / 2, z0))   # extrudes towards -Y
            else:
                wp = cq.Workplane("YZ", origin=(along - length / 2, d["cavity_cy"] + sgn * face, z0))   # towards +X
            lip = lip.union(wp.polyline(profile).close().extrude(length))
    if P["lid_fix"] == "tab":
        # hook tongue extending the -Y lip into the end wall slot
        y_edge = d["cavity_cy"] - d["cavity_l"] / 2
        tongue = (
            cq.Workplane("XY", origin=(0, y_edge + P["lid_clear"] + 0.01, d["z_back"] - 0.01))
            .center(0, -(P["tab_len"] + P["lid_clear"] + 0.01) / 2)
            .rect(P["tab_w"], P["tab_len"] + P["lid_clear"] + 0.01)
            .extrude(P["tab_t"] + 0.01)
        )
        lip = lip.union(tongue)
    for (bx, by) in d["bosses"]:
        lip = lip.cut(
            cq.Workplane("XY", origin=(bx, by, d["z_back"] - 1))
            .circle(P["boss_dia"] / 2 + 0.3)
            .extrude(P["lid_lip_h"] + 2)
        )
    lid = lid.union(lip)

    # countersunk lid screws
    for (bx, by) in d["bosses"]:
        lid = lid.cut(
            cq.Workplane("XY", origin=(bx, by, d["z_lid_bot"] - 1))
            .circle(P["lid_screw_hole"] / 2)
            .extrude(P["lid_t"] + P["lid_lip_h"] + 2)
        )
        csk_h = (P["lid_csk_dia"] - P["lid_screw_hole"]) / 2  # 90 deg countersink
        cone = cq.Solid.makeCone(P["lid_csk_dia"] / 2, P["lid_screw_hole"] / 2, csk_h,
                                 cq.Vector(bx, by, d["z_lid_bot"]), cq.Vector(0, 0, 1))
        lid = lid.cut(cq.Workplane("XY").add(cone))
    return lid


def check_interference(body: cq.Workplane, step_path: Path) -> None:
    """Intersect the body with the mechanically relevant module parts."""
    from OCP.STEPCAFControl import STEPCAFControl_Reader
    from OCP.TDocStd import TDocStd_Document
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.XCAFDoc import XCAFDoc_DocumentTool, XCAFDoc_ShapeTool
    from OCP.TDF import TDF_LabelSequence, TDF_Label
    from OCP.TDataStd import TDataStd_Name
    from OCP.TopLoc import TopLoc_Location

    wanted = {
        "BOARD", "ESP32-S3-TOUCH-AMOLED-1_64-CASE", "MS-DO0164FMST02",
        "HEX_STUDS-M2XH4XL3", "HP1_25MM-2P-SMT-HORIZONTAL", "MUP-M6017-8P-2_5H",
        "SWITCH-TS24CA", "SOLID-323683", "SOLID-182694", "USER_LIBRARY-U_FL-R-SMT_10_",
        "USER_LIBRARY-ESP32-S3-SOC_13", "EXTRUDED-25286",
    }
    doc = TDocStd_Document(TCollection_ExtendedString("doc"))
    rdr = STEPCAFControl_Reader()
    rdr.SetNameMode(True)
    rdr.ReadFile(str(step_path))
    rdr.Transfer(doc)
    st = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main())
    roots = TDF_LabelSequence()
    st.GetFreeShapes(roots)

    def name(l):
        n = TDataStd_Name()
        return n.Get().ToExtString() if l.FindAttribute(TDataStd_Name.GetID_s(), n) else "?"

    parts = []

    def walk(l, loc):
        nm = name(l)
        if XCAFDoc_ShapeTool.IsReference_s(l):
            rl = TDF_Label()
            XCAFDoc_ShapeTool.GetReferredShape_s(l, rl)
            loc = loc.Multiplied(XCAFDoc_ShapeTool.GetLocation_s(l))
            l = rl
        if XCAFDoc_ShapeTool.IsAssembly_s(l):
            comps = TDF_LabelSequence()
            XCAFDoc_ShapeTool.GetComponents_s(l, comps)
            for i in range(1, comps.Length() + 1):
                walk(comps.Value(i), loc)
            return
        if nm in wanted:
            parts.append((nm, cq.Shape.cast(XCAFDoc_ShapeTool.GetShape_s(l).Moved(loc))))

    for i in range(1, roots.Length() + 1):
        walk(roots.Value(i), TopLoc_Location())

    body_solid = body.val()
    bad = 0
    for nm, shp in parts:
        vol = body_solid.intersect(shp).Volume()
        bb = shp.BoundingBox()
        flag = "CLASH" if vol > 1e-3 else "ok"
        bad += flag == "CLASH"
        print(f"  {flag:5s} {nm:36s} overlap={vol:7.3f} mm^3  "
              f"X[{bb.xmin:6.2f},{bb.xmax:6.2f}] Y[{bb.ymin:6.2f},{bb.ymax:6.2f}] Z[{bb.zmin:6.2f},{bb.zmax:6.2f}]")
    print(f"  checked {len(parts)} parts, {bad} clash(es)")
    return bad


def lever_self_check(body: cq.Workplane) -> int:
    failures = 0
    nub = body.intersect(lever_nub()).val().BoundingBox()
    gap = nub.xmin - SWITCH_TIP_X
    ok = abs(gap - P["lever_nub_gap"]) < 0.01 and nub.zmax < -4.0 - 0.15
    failures += not ok
    print(f"  {'ok' if ok else 'FAIL':4s} {'lever nub':16s} tip X={nub.xmin:.2f} (actuator {SWITCH_TIP_X}), gap {gap:.2f} mm, "
          f"top Z={nub.zmax:.2f} (PCB -4.00)")
    # tongue must be attached only at the hinge: slits fully through the wall
    x_out = P["outer_w"] / 2
    probe = (cq.Workplane("XY").box(0.3, P["lever_slit"] - 0.05, P["lever_z_top"] - P["lever_z_root"] - 0.1, centered=False)
             .translate((x_out - 0.6, SWITCH_Y + P["lever_w"] / 2 + 0.025, P["lever_z_root"] + 0.05)))
    hit = body.intersect(probe)
    vol = hit.val().Volume() if hit.vals() else 0.0
    ok = vol < 1e-3
    failures += not ok
    print(f"  {'ok' if ok else 'FAIL':4s} {'lever slit':16s} material in slit={vol:.3f} mm^3")
    print("  " + lever_report())
    return failures


def self_check(body: cq.Workplane, lid: cq.Workplane, d) -> int:
    """Probe volumes that must be free (plug, pin, battery, screw access) or fully solid."""
    bs = body.val()
    probes = {
        # USB-C plug: 12x6.5 overmould up to the bezel face (or the faceplate), 8.4x2.6 shell 6.5 mm
        # into the receptacle
        "usb-c overmould": cq.Workplane("XY").box(12.0, 20.0, 6.5).translate(
            (0, (BEZEL_CY - d["pocket_l"] / 2 - P["usb_plate_t"] if P.get("usb_plate_t") else USB_CY) - 10, USB_CZ)),
        "usb-c shell": cq.Workplane("XY").box(8.4, 10.0, 2.6).translate((0, USB_CY - 5 + 6.5, USB_CZ)),
        # oversize (Thunderbolt) 13.5x7.5 overmould stopped against the outer face of the end wall
        "tb overmould": cq.Workplane("XY").box(13.5, 20.0, 7.5).translate((0, BEZEL_CY - P["outer_l"] / 2 - 10, USB_CZ)),
        # 603040 cell resting on the ribs, pushed against the +Y lid boss (leads at -Y)
        "battery": (cq.Workplane("XY").box(P["batt_w"], P["batt_l"], P["batt_t"]).edges("|Z").fillet(P.get("batt_corner_r", 0.001))).translate(
            (0, d["cavity_cy"] + d["cavity_l"] / 2 - (P["boss_dia"] / 2 if d["bosses"] else 0) - 0.3 - P["batt_l"] / 2,
             d["z_plate_bot"] - P["rib_h"] - P["batt_t"] / 2 - 0.05)),
        # M2 pan head (3.8 dia x 1.3) sitting in each counterbore
        **{f"screw head {i}": cq.Workplane("XY", origin=(sx, sy, d["z_plate_bot"] - P["rib_h"] + 0.0)).circle(1.9).extrude(-1.3)
           for i, (sx, sy) in enumerate(STANDOFF_XY)},
        # screwdriver shaft (3.5 mm) straight down to each standoff screw
        **{f"driver {i}": cq.Workplane("XY", origin=(sx, sy, d["z_plate_bot"])).circle(1.75).extrude(-(d["cavity_depth"] + 10))
           for i, (sx, sy) in enumerate(STANDOFF_XY)},
    }
    failures = 0
    for nm, probe in probes.items():
        vol = bs.intersect(probe.val()).Volume()
        ok = vol < 1e-3
        failures += not ok
        print(f"  {'ok' if ok else 'FAIL':4s} {nm:16s} overlap={vol:.3f} mm^3")
    if P["btn_style"] == "lever":
        failures += lever_self_check(body)
    else:
        # plunger: free in its bore at rest and when pressed; pressed flange must stay outside the PCB edge
        button = build_button(d)
        press = (button.val().BoundingBox().xmin - SWITCH_TIP_X) + SWITCH_TRAVEL   # pre-travel + switch travel
        pressed = button.translate((-press, 0, 0))
        for nm, probe in (("button rest", button), ("button pressed", pressed)):
            vol = bs.intersect(probe.val()).Volume()
            ok = vol < 1e-3
            failures += not ok
            print(f"  {'ok' if ok else 'FAIL':4s} {nm:16s} overlap={vol:.3f} mm^3")
        bb = button.val().BoundingBox()
        # only the flange (inside the PCB edge, X < 14.31 when pressed) must clear the PCB underside;
        # the shaft runs in the wall outside the board so it can sit higher, centred on the actuator
        flange_top = P["btn_flange_cz"] + P["btn_flange_h"] / 2
        ok = flange_top < -4.0 - 0.15 and pressed.val().BoundingBox().xmin > 13.30 + 0.3
        failures += not ok
        print(f"  {'ok' if ok else 'FAIL':4s} {'button geometry':16s} flange top Z={flange_top:.2f} (PCB -4.00), shaft Z={P['btn_shaft_cz']:.2f} (actuator {SWITCH_Z:.2f}), pressed face X="
              f"{pressed.val().BoundingBox().xmin:.2f} (switch body 13.30), press depth {press:.2f} mm, "
              f"proud {bb.xmax - P['outer_w'] / 2:.2f} mm")
    # lid must not collide with the body when seated
    vol = bs.intersect(lid.val()).Volume()
    ok = vol < 1e-3
    failures += not ok
    print(f"  {'ok' if ok else 'FAIL':4s} {'lid seated':16s} overlap={vol:.3f} mm^3")
    return failures


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=Path(__file__).parent)
    ap.add_argument("--check", type=Path, help="board STEP file for interference check")
    args = ap.parse_args()

    d = derived()
    body = build_body(d)
    lid = build_lid(d)

    total_t = d["z_front"] - d["z_lid_bot"]
    print(f"outer {P['outer_w']} x {P['outer_l']} x {total_t:.2f} mm "
          f"(front Z={d['z_front']:.2f}, back Z={d['z_lid_bot']:.2f})")
    print(f"module pocket {d['pocket_w']:.2f} x {d['pocket_l']:.2f}, plate Z {d['z_plate_top']:.2f}..{d['z_plate_bot']:.2f}")
    print(f"battery cavity {d['cavity_w']:.2f} x {d['cavity_l']:.2f} x {d['cavity_depth']:.2f} (incl. ribs+lid lip)")
    print(f"standoff screw engagement {P['plate_t'] - P['cb_depth']:.1f} mm under head -> "
          f"M2x4 gives {4 - (P['plate_t'] - P['cb_depth']):.1f} mm of {STANDOFF_THREAD_DEPTH} mm thread")

    args.out.mkdir(parents=True, exist_ok=True)
    cq.exporters.export(body, str(args.out / "s3_amoled_164_body.stl"), tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(lid, str(args.out / "s3_amoled_164_lid.stl"), tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(body, str(args.out / "s3_amoled_164_body.step"))
    cq.exporters.export(lid, str(args.out / "s3_amoled_164_lid.step"))
    button = build_button(d).translate((-(P["btn_pocket_x"] - P["btn_flange_t"]), -SWITCH_Y, -P["btn_flange_cz"]))
    button = button.rotate((0, 0, 0), (0, 1, 0), -90)   # flange down on the bed, shaft up (+Z)
    cq.exporters.export(button, str(args.out / "s3_amoled_164_button.stl"), tolerance=0.01, angularTolerance=0.05)
    cq.exporters.export(button, str(args.out / "s3_amoled_164_button.step"))
    print(f"body volume {body.val().Volume() / 1000:.1f} cm^3, lid {lid.val().Volume() / 1000:.1f} cm^3")

    print("access/fit probes")
    failures = self_check(body, lid, d)
    if args.check:
        print("interference check against", args.check)
        failures += check_interference(body, args.check)
    raise SystemExit(1 if failures else 0)


if __name__ == "__main__":
    main()
