#!/usr/bin/env python3
"""Flush variant: the display module sits ON the case, not in it.

The case walls follow the bezel outline (29.12 x 44.0, R3.69) and their top
edge butts against the underside of the PCB, so from the front you see only
the module's own metal frame. Fastening is unchanged: 4x M2x4 from inside the
battery cavity into the module's hex standoffs through a mid-plate.

Trade-off: the inside is only ~25.9 mm wide, so this variant is sized for a
602535 cell (~500 mAh, 6 x 25 x 35 mm) rather than the 603040.

Run:  python s3_amoled_164_case_flush.py [--check path/to/board.stp]
"""

from __future__ import annotations

import argparse
from pathlib import Path

import cadquery as cq

from s3_amoled_164_case import (
    BEZEL_CY, BEZEL_L, BEZEL_R, BEZEL_W, LED_X, STANDOFF_XY, STANDOFF_THREAD_DEPTH,
    SWITCH_Y, SWITCH_Z, SWITCH_TIP_X, SWITCH_TRAVEL, USB_CY, USB_CZ, Z_STANDOFF_END,
    BATT_CONN_CX, BATT_CONN_CY, box_xy,
)

Z_PCB_BOTTOM = -4.0

P = dict(
    wall=1.6,
    boss_block_w=6.0, boss_block_d=4.0,   # centre blocks on the +/-Y walls (below the plate) for the lid screws
    cavity_r_lower=1.0,
    standoff_pocket_w=4.2, standoff_clear=0.25,
    j4_w=7.2, j4_z_bottom=-5.3,           # display flex connector overhangs the +Y wall
    top_gap=0.1,               # wall top sits this far below the PCB; standoffs take the load
    plate_t=2.2,
    cb_dia=4.0, cb_depth=1.0, driver_dia=3.6,  # for 3.5 mm dia low/pan heads; wall behind it is ~0.75 mm
    screw_hole=2.3,
    batt_l=35.0, batt_w=25.0, batt_t=6.0,   # 602535 cell nominal
    batt_clear_t=0.6,
    rib_h=1.5, rib_w=1.2,      # 1.5 mm so the folded lead fits over the cell
    lid_t=2.0, lid_lip_h=1.0, lid_lip_w=1.2, lid_clear=0.2,
    boss_hole=1.6,
    lid_screw_hole=2.3, lid_csk_dia=4.2,
    usb_w=17.0, usb_z_bottom=-7.9,          # window also clears both side LEDs
    switch_w=5.2, switch_z_bottom=-7.0,
    # push buttons: the actuator tip is only 0.29 mm inside the wall face, so a small exterior boss
    # houses a plunger. Flange pocket is closed on the outside; plunger inserted from inside.
    btn_pad_w=8.0, btn_pad_z=(-9.0, -2.5), btn_pad_proud=1.6, btn_pad_r=1.5,
    btn_switch_body_x=13.7,              # clearance notch for the switch body (ends at X 13.30)
    btn_pocket_x=15.0,                   # flange pocket floor (actuator tip 14.27 + flange 0.6 + play)
    btn_flange_w=4.8, btn_flange_h=2.7, btn_flange_t=0.6, btn_flange_cz=-5.55,  # flange sits below the PCB (-4.0)
    btn_shaft_w=3.8, btn_shaft_h=1.8, btn_bore_clear=0.2, btn_proud=1.0,           # stadium shaft, keyed; 0.35 mm lips
    lead_slot_w=9.0, lead_slot_l=8.0,
    edge_fillet=0.8,
)


def derived():
    d = {}
    d["outer_w"], d["outer_l"], d["outer_r"] = BEZEL_W, BEZEL_L, BEZEL_R
    d["z_top"] = Z_PCB_BOTTOM - P["top_gap"]
    d["z_plate_top"] = Z_STANDOFF_END
    d["z_plate_bot"] = d["z_plate_top"] - P["plate_t"]
    d["inner_w"] = BEZEL_W - 2 * P["wall"]
    d["inner_l_upper"] = BEZEL_L - 2 * P["wall"]
    d["inner_l_lower"] = BEZEL_L - 2 * P["wall"]
    d["batt_space_l"] = BEZEL_L - 2 * P["boss_block_d"]
    d["inner_r"] = max(BEZEL_R - P["wall"], 0.8)
    d["cavity_depth"] = P["rib_h"] + P["batt_t"] + P["batt_clear_t"] + P["lid_lip_h"]
    d["z_back"] = d["z_plate_bot"] - d["cavity_depth"]
    d["z_lid_bot"] = d["z_back"] - P["lid_t"]
    d["bosses"] = [(0.0, BEZEL_CY + BEZEL_L / 2 - P["boss_block_d"] / 2),
                   (0.0, BEZEL_CY - BEZEL_L / 2 + P["boss_block_d"] / 2)]
    return d


def build_body(d) -> cq.Workplane:
    body = box_xy(d["outer_w"], d["outer_l"], d["outer_r"], d["z_back"], d["z_top"])
    body = body.faces("<Z").edges().fillet(P["edge_fillet"])

    # upper cavity: everything below the PCB down to the plate
    body = body.cut(box_xy(d["inner_w"], d["inner_l_upper"], d["inner_r"], d["z_plate_top"], d["z_top"] + 1))
    # lower cavity (battery)
    body = body.cut(box_xy(d["inner_w"], d["inner_l_lower"], P["cavity_r_lower"], d["z_back"] - 1, d["z_plate_bot"]))

    # standoff relief pockets in the +/-Y walls (the hex studs sit 0.35 mm into a 1.6 mm wall)
    for (sx, sy) in STANDOFF_XY:
        y_out = (20.25 if sy > 0 else -21.25) + (P["standoff_clear"] if sy > 0 else -P["standoff_clear"])
        y_in = sy
        body = body.cut(
            cq.Workplane("XY", origin=(sx, (y_out + y_in) / 2, d["z_plate_top"] - 0.01))
            .rect(P["standoff_pocket_w"], abs(y_out - y_in)).extrude(d["z_top"] - d["z_plate_top"] + 1.01)
        )

    # display flex connector (J4) notch in the +Y wall, open at the top edge
    body = body.cut(
        cq.Workplane("XY", origin=(0.17, BEZEL_CY + BEZEL_L / 2, P["j4_z_bottom"]))
        .rect(P["j4_w"], 2 * P["wall"] + 1).extrude(d["z_top"] + 1 - P["j4_z_bottom"])
        .edges("|Y").fillet(0.6)
    )

    # lid screw boss blocks on the centre of each end wall, below the plate
    for (bx, by) in d["bosses"]:
        blk = (
            cq.Workplane("XY", origin=(bx, by, d["z_back"]))
            .rect(P["boss_block_w"], P["boss_block_d"]).extrude(d["z_plate_bot"] - d["z_back"] + 0.01)
            .edges("|Z").fillet(1.0)
        )
        body = body.union(blk)
        body = body.cut(cq.Workplane("XY", origin=(bx, by, d["z_back"] - 0.01)).circle(P["boss_hole"] / 2).extrude(7.0))

    # battery ribs
    for ry in (BEZEL_CY - 11.0, BEZEL_CY + 0.5, BEZEL_CY + 12.0):
        body = body.union(
            cq.Workplane("XY", origin=(0, ry, d["z_plate_bot"] - P["rib_h"]))
            .rect(d["inner_w"] + 0.5, P["rib_w"]).extrude(P["rib_h"] + 0.01)
            .intersect(box_xy(d["outer_w"], d["outer_l"], d["outer_r"], d["z_back"], d["z_top"]))
        )

    # standoff screws through the plate, counterbored from below, with a driver
    # channel down each corner (leaves a ~0.95 mm skin on the end walls)
    for (sx, sy) in STANDOFF_XY:
        body = body.cut(cq.Workplane("XY", origin=(sx, sy, d["z_back"] - 1)).circle(P["driver_dia"] / 2)
                        .extrude(d["z_plate_bot"] - d["z_back"] + 1 - P["cb_depth"] + 0.5))
        z0 = d["z_plate_bot"] - P["rib_h"] - 0.5
        body = body.cut(cq.Workplane("XY", origin=(sx, sy, z0)).circle(P["screw_hole"] / 2).extrude(P["plate_t"] + P["rib_h"] + 1.0))
        body = body.cut(cq.Workplane("XY", origin=(sx, sy, z0)).circle(P["cb_dia"] / 2).extrude(P["cb_depth"] + P["rib_h"] + 0.5))

    # battery lead slot under the MX1.25 header
    body = body.cut(
        cq.Workplane("XY", origin=(BATT_CONN_CX, BATT_CONN_CY, d["z_plate_bot"] - P["rib_h"] - 0.5))
        .rect(P["lead_slot_w"], P["lead_slot_l"]).extrude(P["plate_t"] + P["rib_h"] + 1.0)
        .edges("|Z").fillet(1.5)
    )

    # USB-C + LED notch in the -Y wall, open at the top edge
    usb_h = d["z_top"] + 1 - P["usb_z_bottom"]
    body = body.cut(
        cq.Workplane("XY", origin=(0, USB_CY, P["usb_z_bottom"]))
        .rect(P["usb_w"], 2 * P["wall"] + 1).extrude(usb_h)
        .edges("|Y").fillet(1.0)
    )

    # side push buttons: exterior boss, switch-body notch (open top), closed flange pocket, plunger bore
    z0, z1 = P["btn_pad_z"]
    x_inner = d["inner_w"] / 2
    for sx in (1, -1):
        pad = (
            cq.Workplane("YZ", origin=(sx * d["outer_w"] / 2, SWITCH_Y, (z0 + z1) / 2))
            .rect(P["btn_pad_w"], z1 - z0)
            .extrude(sx * P["btn_pad_proud"])
            .edges("|X").fillet(P["btn_pad_r"])
        )
        pad = pad.faces(">X" if sx > 0 else "<X").edges().fillet(0.6)
        body = body.union(pad)
        notch_w = P["btn_switch_body_x"] - (x_inner - 1)
        notch = (
            cq.Workplane("XY", origin=(sx * (x_inner - 1 + notch_w / 2), SWITCH_Y, P["switch_z_bottom"]))
            .rect(notch_w, P["switch_w"]).extrude(d["z_top"] + 1 - P["switch_z_bottom"])
        )
        pocket_w = P["btn_pocket_x"] - (x_inner - 1)
        pocket = (
            cq.Workplane("XY", origin=(sx * (x_inner - 1 + pocket_w / 2), SWITCH_Y, P["switch_z_bottom"]))
            .rect(pocket_w, P["switch_w"]).extrude(d["z_top"] - P["switch_z_bottom"])
        )
        bore = (
            cq.Workplane("YZ", origin=(sx * (P["btn_pocket_x"] - 0.1), SWITCH_Y, P["btn_flange_cz"]))
            .slot2D(P["btn_shaft_w"] + P["btn_bore_clear"], P["btn_shaft_h"] + P["btn_bore_clear"])
            .extrude(sx * (P["btn_pad_proud"] + P["wall"] + 1))
        )
        body = body.cut(notch).cut(pocket).cut(bore)

    return body


def build_button(d) -> cq.Workplane:
    """Plunger modelled in place on the +X side at rest (flange against the pocket floor). Print flange-down."""
    guide_len = d["outer_w"] / 2 + P["btn_pad_proud"] - P["btn_pocket_x"]
    shaft_len = P["btn_flange_t"] + guide_len + P["btn_proud"]
    flange = (cq.Workplane("YZ").rect(P["btn_flange_w"], P["btn_flange_h"]).extrude(P["btn_flange_t"])
              .edges("|X").fillet(0.5))
    shaft = (cq.Workplane("YZ").slot2D(P["btn_shaft_w"], P["btn_shaft_h"]).extrude(shaft_len)
             .faces(">X").edges().chamfer(0.3))
    button = flange.union(shaft)
    return button.translate((P["btn_pocket_x"] - P["btn_flange_t"], SWITCH_Y, P["btn_flange_cz"]))


def build_lid(d) -> cq.Workplane:
    lid = box_xy(d["outer_w"], d["outer_l"], d["outer_r"], d["z_lid_bot"], d["z_back"])
    lid = lid.faces("<Z").edges().fillet(P["edge_fillet"])

    lip_w = d["inner_w"] - 2 * P["lid_clear"]
    lip_l = d["inner_l_lower"] - 2 * P["lid_clear"]
    lip_r = max(P["cavity_r_lower"] - P["lid_clear"], 0.3)
    outer = box_xy(lip_w, lip_l, lip_r, d["z_back"] - 0.01, d["z_back"] + P["lid_lip_h"])
    inner = box_xy(lip_w - 2 * P["lid_lip_w"], lip_l - 2 * P["lid_lip_w"], 0.3,
                   d["z_back"] - 1, d["z_back"] + P["lid_lip_h"] + 1)
    lip = outer.cut(inner)
    for (bx, by) in d["bosses"]:
        lip = lip.cut(
            cq.Workplane("XY", origin=(bx, by, d["z_back"] - 1))
            .rect(P["boss_block_w"] + 0.6, P["boss_block_d"] + 0.6).extrude(P["lid_lip_h"] + 2)
        )
    lid = lid.union(lip)

    for (bx, by) in d["bosses"]:
        lid = lid.cut(cq.Workplane("XY", origin=(bx, by, d["z_lid_bot"] - 1)).circle(P["lid_screw_hole"] / 2).extrude(P["lid_t"] + 2))
        csk_h = (P["lid_csk_dia"] - P["lid_screw_hole"]) / 2
        cone = cq.Solid.makeCone(P["lid_csk_dia"] / 2, P["lid_screw_hole"] / 2, csk_h,
                                 cq.Vector(bx, by, d["z_lid_bot"]), cq.Vector(0, 0, 1))
        lid = lid.cut(cq.Workplane("XY").add(cone))
    return lid


def check_all_parts(body: cq.Workplane, step_path: Path, ignore: tuple = ()) -> int:
    """Intersect the body with EVERY solid in the STEP (the walls run close to the PCB edge)."""
    from OCP.STEPCAFControl import STEPCAFControl_Reader
    from OCP.TDocStd import TDocStd_Document
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.XCAFDoc import XCAFDoc_DocumentTool, XCAFDoc_ShapeTool
    from OCP.TDF import TDF_LabelSequence, TDF_Label
    from OCP.TDataStd import TDataStd_Name
    from OCP.TopLoc import TopLoc_Location

    doc = TDocStd_Document(TCollection_ExtendedString("doc"))
    rdr = STEPCAFControl_Reader(); rdr.SetNameMode(True)
    rdr.ReadFile(str(step_path)); rdr.Transfer(doc)
    st = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main())
    roots = TDF_LabelSequence(); st.GetFreeShapes(roots)

    def name(l):
        n = TDataStd_Name()
        return n.Get().ToExtString() if l.FindAttribute(TDataStd_Name.GetID_s(), n) else "?"

    parts = []

    def walk(l, loc, path):
        nm = name(l)
        if XCAFDoc_ShapeTool.IsReference_s(l):
            rl = TDF_Label(); XCAFDoc_ShapeTool.GetReferredShape_s(l, rl)
            loc = loc.Multiplied(XCAFDoc_ShapeTool.GetLocation_s(l)); l = rl
        if XCAFDoc_ShapeTool.IsAssembly_s(l):
            comps = TDF_LabelSequence(); XCAFDoc_ShapeTool.GetComponents_s(l, comps)
            for i in range(1, comps.Length() + 1):
                walk(comps.Value(i), loc, path + [nm])
            return
        if nm.startswith("PIN_HEADER"):      # not populated on the user's board
            return
        parts.append((" / ".join(path[-2:] + [nm]), cq.Shape.cast(XCAFDoc_ShapeTool.GetShape_s(l).Moved(loc))))

    for i in range(1, roots.Length() + 1):
        walk(roots.Value(i), TopLoc_Location(), [])

    bs = body.val(); bb_body = bs.BoundingBox()
    bad = 0; tested = 0
    for nm, shp in parts:
        bb = shp.BoundingBox()
        if bb.zmin > bb_body.zmax + 0.01:
            continue                                     # entirely above the case
        tested += 1
        vol = bs.intersect(shp).Volume()
        if vol > 1e-3 and any(tag in nm for tag in ignore):
            print(f"  (expected) {nm:54s} overlap={vol:7.3f} mm^3")
            continue
        if vol > 1e-3:
            bad += 1
            print(f"  CLASH {nm:60s} overlap={vol:7.3f} mm^3 "
                  f"X[{bb.xmin:6.2f},{bb.xmax:6.2f}] Y[{bb.ymin:6.2f},{bb.ymax:6.2f}] Z[{bb.zmin:6.2f},{bb.zmax:6.2f}]")
    print(f"  tested {tested} of {len(parts)} solids below the PCB, {bad} clash(es)")
    return bad


def self_check(body, lid, d) -> int:
    bs = body.val()
    probes = {
        "usb-c overmould": cq.Workplane("XY").box(12.0, 20.0, 6.5).translate((0, USB_CY - 10, USB_CZ)),
        "usb-c shell": cq.Workplane("XY").box(8.4, 10.0, 2.6).translate((0, USB_CY - 5 + 6.5, USB_CZ)),
        "battery": cq.Workplane("XY").box(P["batt_w"], P["batt_l"], P["batt_t"]).translate(
            (0, BEZEL_CY, d["z_plate_bot"] - P["rib_h"] - P["batt_t"] / 2 - 0.05)),
        **{f"screw head {i}": cq.Workplane("XY", origin=(sx, sy, d["z_plate_bot"] - P["rib_h"])).circle(1.75).extrude(-1.3)
           for i, (sx, sy) in enumerate(STANDOFF_XY)},
        **{f"driver {i}": cq.Workplane("XY", origin=(sx, sy, d["z_plate_bot"])).circle(1.75).extrude(-(d["cavity_depth"] + 10))
           for i, (sx, sy) in enumerate(STANDOFF_XY)},
        "lid seated": lid,
    }
    button = build_button(d)
    press = (button.val().BoundingBox().xmin - SWITCH_TIP_X) + SWITCH_TRAVEL
    pressed = button.translate((-press, 0, 0))
    probes["button rest"] = button
    probes["button pressed"] = pressed
    failures = 0
    for nm, probe in probes.items():
        vol = bs.intersect(probe.val()).Volume()
        ok = vol < 1e-3; failures += not ok
        print(f"  {'ok' if ok else 'FAIL':4s} {nm:16s} overlap={vol:.3f} mm^3")
    bb = button.val().BoundingBox()
    ok = bb.zmax < Z_PCB_BOTTOM - 0.15 and bb.ymin > -17.52 - 2 and pressed.val().BoundingBox().xmin > 13.30 + 0.3
    failures += not ok
    print(f"  {'ok' if ok else 'FAIL':4s} {'button geometry':16s} flange top Z={bb.zmax:.2f} (PCB -4.00), pressed face X="
          f"{pressed.val().BoundingBox().xmin:.2f} (switch body 13.30), press depth {press:.2f} mm, "
          f"proud {bb.xmax - d['outer_w'] / 2 - P['btn_pad_proud']:.2f} mm")
    return failures


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=Path(__file__).parent)
    ap.add_argument("--check", type=Path)
    args = ap.parse_args()

    d = derived()
    body = build_body(d); lid = build_lid(d)
    print(f"outer {d['outer_w']} x {d['outer_l']} x {d['z_top'] - d['z_lid_bot']:.2f} mm below the PCB "
          f"({1.6 - d['z_lid_bot']:.2f} mm overall incl. module)")
    print(f"battery space {d['inner_w']:.2f} x {d['batt_space_l']:.2f} (between boss blocks) x {d['cavity_depth']:.2f}")
    print(f"standoff clearance to side wall: {d['inner_w'] / 2 - 12.73:.2f} mm; end walls pocketed to {BEZEL_L / 2 - (20.25 - BEZEL_CY) - P['standoff_clear']:.2f} mm")
    print(f"M2x4 engagement {4 - (P['plate_t'] - P['cb_depth']):.1f} of {STANDOFF_THREAD_DEPTH} mm")

    args.out.mkdir(parents=True, exist_ok=True)
    button = (build_button(d)
              .translate((-(P["btn_pocket_x"] - P["btn_flange_t"]), -SWITCH_Y, -P["btn_flange_cz"]))
              .rotate((0, 0, 0), (0, 1, 0), -90))   # flange on the bed, shaft up
    for obj, nm in ((body, "body"), (lid, "lid"), (button, "button")):
        cq.exporters.export(obj, str(args.out / f"s3_amoled_164_flush_{nm}.stl"), tolerance=0.02, angularTolerance=0.1)
        cq.exporters.export(obj, str(args.out / f"s3_amoled_164_flush_{nm}.step"))

    print("fit probes"); failures = self_check(body, lid, d)
    if args.check:
        print("interference check against", args.check); failures += check_all_parts(body, args.check)
    raise SystemExit(1 if failures else 0)


if __name__ == "__main__":
    main()
