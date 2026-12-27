"""Variant C - "bordered": Waveshare ESP32-S3-Touch-AMOLED-1.64 case, in between A and B.

The module drops into a front pocket like variant A, but the walls are only
1.6 mm thick around the pocket (same proud-ness as the flush variant's button
bosses), so the side push buttons sit flush in the wall.  The front rim is
chamfered from the outer edge down to a 0.1 mm lip around the glass.  Battery
is a 602535 cell (the 603040 is too wide/long for this footprint).

Builds on s3_amoled_164_case.py (shared parameters, pocket, plate, lid, buttons).
"""
from __future__ import annotations

import argparse
from pathlib import Path

import cadquery as cq

import s3_amoled_164_case as A
import s3_amoled_164_case_flush as B
from s3_amoled_164_case import BEZEL_CY, BEZEL_L, BEZEL_R, BEZEL_W, Z_DISPLAY_FACE

BORDER = 1.6                 # wall thickness around the module pocket
RIM_FLAT = 0.5               # flat crest left between the outer edge (R0.4) and the chamfer, all round
CHAMFER_RUN = BORDER - RIM_FLAT   # 1.1 mm on unextended sides; longer where ext_y applies
CHAMFER_RISE = 0.8           # height of the chamfer above the lip
LIP_ABOVE_GLASS = 0.1        # pocket edge sits this far above the glass face

A.P.update(
    outer_w=BEZEL_W + 2 * (A.P["pocket_clearance"] + BORDER),
    outer_l=BEZEL_L + 2 * (A.P["pocket_clearance"] + BORDER),
    outer_r=BEZEL_R + A.P["pocket_clearance"] + BORDER,
    front_proud=LIP_ABOVE_GLASS + CHAMFER_RISE,
    edge_fillet=0.4,
    batt_l=35.0, batt_w=25.0, batt_t=6.0,    # 602535
    batt_clear_w=0.6, batt_lead_space=7.0,
    rib_h=1.5,                               # folded lead fits over the cell
    boss_x=7.0,
    # tight USB window: 12.8 x 7.0 tunnel (USB-IF max overmould is 12.35 x 6.5) with a 0.4 mm outer
    # lead-in chamfer, closed at the inner end by a 0.8 mm faceplate whose hole hugs the receptacle
    # shell (0.25 mm clearance) - the plug overmould lands on the plate, 0.85 mm from the connector face.
    usb_w=12.8, usb_h=7.0, usb_fillet=1.0, usb_chamfer=0.4, usb_plate_t=0.8, usb_plate_clear=0.25,
    cavity_r=1.2,
    led_baffle=True,
)
P = A.P

# Battery / lid options (selected with --cell / --lid).  Measured 603040: 29.15 x 40.12 x 5.86 mm.
CELLS = {
    "602535": dict(batt_l=35.0, batt_w=25.0, batt_t=6.0, batt_clear_w=0.6, cavity_r=1.2),
    "603040": dict(batt_l=40.2, batt_w=29.2, batt_t=6.0, batt_clear_w=0.6, cavity_r=1.5, batt_corner_r=1.0),
}
LIDS = {
    # bosses at both ends; cavity needs batt_l + 2 x 2.3 (bosses) + lead fold
    "screw": dict(lid_fix="screw", ext_y=0.0, batt_lead_space=7.0, cavity_shift_y=0.0, lid_clear=0.2, lid_lip_h=1.0),
    # no bosses: lid clicks in on 4 nubs; cavity = batt_l + 2.0 lead fold, end walls get the rest
    # tighter lip (0.1 mm clearance, 1.4 mm tall) with 0.4 mm real engagement on 8 nubs
    "snap": dict(lid_fix="snap", ext_y=0.0, batt_lead_space=2.0, cavity_shift_y=0.0,
                 lid_clear=0.1, lid_lip_h=1.4),
    # 2 bosses at the +Y end inside a 2 mm extension, hook tongue under the -Y wall;
    # +Y end wall 2.85 mm thick so the bosses keep a 0.55 mm skin
    "tab": dict(lid_fix="tab", ext_y=2.0, batt_lead_space=5.05, cavity_shift_y=-0.625, tab_len=0.8,
                lid_clear=0.2, lid_lip_h=1.0),
}


def configure(cell: str, lid: str) -> None:
    P.update(CELLS[cell]); P.update(LIDS[lid])


def rrect_sketch(w: float, l: float, r: float) -> cq.Sketch:
    return cq.Sketch().rect(w, l).vertices().fillet(r)


def chamfer_cutter(d) -> cq.Workplane:
    """Bevel from a uniform RIM_FLAT crest (measured in from the outer edge, all the way round)
    down to the pocket edge at the lip height.  On sides where the body is extended (e.g. the
    tab build's +Y end) the bevel simply runs longer at a shallower angle, so the crest stays the
    same width everywhere instead of leaving a wider flat top on that end."""
    z0 = Z_DISPLAY_FACE + LIP_ABOVE_GLASS
    z1 = d["z_front"]
    s0 = rrect_sketch(d["pocket_w"], d["pocket_l"], d["pocket_r"])
    s1 = rrect_sketch(P["outer_w"] - 2 * RIM_FLAT, d["outer_l"] - 2 * RIM_FLAT, P["outer_r"] - RIM_FLAT)
    bevel = (
        cq.Workplane("XY")
        .placeSketch(s0.moved(cq.Location(cq.Vector(0, BEZEL_CY, z0))),
                     s1.moved(cq.Location(cq.Vector(0, d["outer_cy"], z1))))
        .loft(ruled=True)
    )
    above = (
        cq.Workplane("XY", origin=(0, d["outer_cy"], z1 - 0.01))
        .placeSketch(s1)
        .extrude(5.0)
    )
    return bevel.union(above)


def build_body(d) -> cq.Workplane:
    body = A.build_body(d)
    return body.cut(chamfer_cutter(d))


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=Path(__file__).parent)
    ap.add_argument("--check", type=Path, help="board STEP file for interference check")
    ap.add_argument("--cell", choices=CELLS, default="602535")
    ap.add_argument("--lid", choices=LIDS, default="screw")
    ap.add_argument("--buttons", choices=("separate", "integrated", "lever"), default="separate",
                    help="integrated = print-in-place plungers tied to the body by breakaway sprues; "
                         "lever = flush flexing tongues cut into the walls (no separate parts)")
    args = ap.parse_args()
    configure(args.cell, args.lid)
    integrated = args.buttons == "integrated"
    lever = args.buttons == "lever"
    if integrated:
        A.configure_integrated_buttons()
    if lever:
        P["btn_style"] = "lever"
    suffix = "" if (args.cell, args.lid) == ("602535", "screw") else f"_{args.cell}_{args.lid}"
    if integrated:
        suffix += "_pip"
    if lever:
        suffix += "_lever"

    d = A.derived()
    shell = build_body(d)        # body without plungers: used for the fit probes
    body = shell.union(A.integrated_buttons(d)) if integrated else shell
    lid = A.build_lid(d)
    button = None if lever else (A.build_button(d)
              .translate((-(P["btn_pocket_x"] - P["btn_flange_t"]), -A.SWITCH_Y, -P["btn_flange_cz"]))
              .rotate((0, 0, 0), (0, 1, 0), -90))

    print(f"cell {args.cell}, lid {args.lid}")
    print(f"outer {P['outer_w']:.2f} x {d['outer_l']:.2f} x {d['z_front'] - d['z_lid_bot']:.2f} mm "
          f"(rim Z={d['z_front']:.2f}, back Z={d['z_lid_bot']:.2f}); walls {BORDER} mm, "
          f"chamfer {CHAMFER_RUN} x {CHAMFER_RISE} mm down to a {LIP_ABOVE_GLASS} mm lip")
    y_end = d["outer_cy"] + d["outer_l"] / 2
    print(f"battery cavity {d['cavity_w']:.2f} x {d['cavity_l']:.2f} x {d['cavity_depth']:.2f}; "
          f"side walls {(P['outer_w'] - d['cavity_w']) / 2:.2f} mm, end walls "
          f"{(d['cavity_cy'] - d['cavity_l'] / 2) - (d['outer_cy'] - d['outer_l'] / 2):.2f} / "
          f"{y_end - (d['cavity_cy'] + d['cavity_l'] / 2):.2f} mm"
          + (f"; lid boss skin {y_end - (d['boss_y'][0] + P['boss_dia'] / 2):.2f} mm" if d["bosses"] else "")
          + f"; free length for cell {d['cavity_l'] - (P['boss_dia'] / 2 if d['bosses'] else 0):.2f} mm")
    if not lever:
        print(f"button proud of wall {A.build_button(d).val().BoundingBox().xmax - P['outer_w'] / 2:.2f} mm, "
              f"guide length {P['outer_w'] / 2 - P['btn_pocket_x']:.2f} mm")

    args.out.mkdir(parents=True, exist_ok=True)
    parts = [(body, "body"), (lid, "lid")] + ([(button, "button")] if not suffix else [])   # button is common
    if integrated:
        gap = P["btn_bore_clear"] / 2
        print(f"integrated plungers: {gap:.2f} mm bore gap, {P['btn_rest_gap']:.2f} mm flange-to-floor gap, "
              f"2 x {P['btn_sprue']} mm sprues per button, "
              f"{(P['btn_flange_cz'] - P['btn_flange_h'] / 2) - (P['btn_flange_cz'] - P['btn_pocket_h'] / 2):.2f} mm tall")
    for obj, nm in parts:
        cq.exporters.export(obj, str(args.out / f"s3_amoled_164_bordered{suffix}_{nm}.stl"), tolerance=0.02, angularTolerance=0.1)
        cq.exporters.export(obj, str(args.out / f"s3_amoled_164_bordered{suffix}_{nm}.step"))
    print(f"body volume {body.val().Volume() / 1000:.1f} cm^3, lid {lid.val().Volume() / 1000:.1f} cm^3")

    print("fit probes")
    failures = A.self_check(shell, lid, d)
    if integrated:
        # plungers must be joined to the shell only through the sprues
        joined = body.val().Volume() - shell.val().Volume() - A.integrated_buttons(d).val().Volume()
        ok = abs(joined) < 0.02          # only the 0.01 mm sprue overshoot into the floor
        failures += not ok
        print(f"  {'ok' if ok else 'FAIL':4s} {'pip overlap':16s} plunger/shell overlap={-joined:.3f} mm^3 (sprues only)")
        # air gap all round the printed plunger: shifting it by (gap - 0.02) must still clear the shell
        plunger = A.build_button(d)
        gap_z = P["btn_bore_clear"] / 2 - 0.02
        for nm, dv in (("pip gap +Z", (0, 0, gap_z)), ("pip gap -Z", (0, 0, -gap_z)),
                       ("pip gap +Y", (0, gap_z, 0)), ("pip gap -Y", (0, -gap_z, 0)),
                       ("pip gap +X", (P["btn_rest_gap"] - 0.02, 0, 0))):
            vol = shell.val().intersect(plunger.translate(dv).val()).Volume()
            ok = vol < 1e-3
            failures += not ok
            print(f"  {'ok' if ok else 'FAIL':4s} {nm:16s} overlap={vol:.3f} mm^3")
    if args.check:
        print("interference check against", args.check)
        failures += B.check_all_parts(body, args.check)
        if lever:
            travel = P["lever_nub_gap"] + A.SWITCH_TRAVEL
            for nm, t in (("nub on actuator", travel), ("over-pressed 0.6 mm", 0.6)):
                print(f"lever pressed probe ({nm}, {t:.2f} mm inward)")
                failures += B.check_all_parts(A.lever_pressed_probe(shell, t), args.check, ignore=("SWITCH-TS24CA",))
    raise SystemExit(1 if failures else 0)


if __name__ == "__main__":
    main()
