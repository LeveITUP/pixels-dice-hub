#!/usr/bin/env python3
"""Composite a dashboard screenshot onto the hero case render.

usage: hero_compose.py OUT.jpg [--rot DEG] [--shot img/08_four_dice.png] [--plate img/hero_plate.jpg]

The plate is the generated render with the screen opening inpainted away. The
screen is placed as a uniform inset of the case top face (CASE corners), with
an optional in-plane rotation (positive = clockwise) to taste.
"""
import argparse, cv2, numpy as np, pathlib
HERE = pathlib.Path(__file__).resolve().parent.parent
# Case top-face corners in the 1536x1024 render: TL TR BR BL
CASE = np.float32([[1069, 210], [1369, 325], [1031, 668], [697, 539]])
W, H = 42.0, 80.0                 # canonical face size (mm-ish)
BEZEL = dict(l=3.0, r=3.0, t=3.0, b=4.6)

ap = argparse.ArgumentParser()
ap.add_argument('out'); ap.add_argument('--rot', type=float, default=0.0)
ap.add_argument('--shot', default=str(HERE / 'img/08_four_dice.png'))
ap.add_argument('--plate', default=str(HERE / 'img/hero_plate.jpg'))
ap.add_argument('--debug', action='store_true')
a = ap.parse_args()

im = cv2.imread(a.plate).astype(np.float32); Hi, Wi = im.shape[:2]
shot = cv2.imread(a.shot); h, w = shot.shape[:2]
Hm = cv2.getPerspectiveTransform(np.float32([[0, 0], [W, 0], [W, H], [0, H]]), CASE)
rect = np.float32([[BEZEL['l'], BEZEL['t']], [W - BEZEL['r'], BEZEL['t']],
                   [W - BEZEL['r'], H - BEZEL['b']], [BEZEL['l'], H - BEZEL['b']]])
c = rect.mean(0); th = np.deg2rad(a.rot)
R = np.float32([[np.cos(th), -np.sin(th)], [np.sin(th), np.cos(th)]])
rect = (rect - c) @ R.T + c
screen = cv2.perspectiveTransform(rect[None], Hm)[0]
inner = screen.mean(0) + (screen - screen.mean(0)) * 0.962

gm = np.zeros((Hi, Wi), np.float32); cv2.fillConvexPoly(gm, screen.astype(np.int32), 1.0, cv2.LINE_AA)
out = im * (1 - gm[..., None]) + np.float32([10, 8, 12]) * gm[..., None]
M = cv2.getPerspectiveTransform(np.float32([[0, 0], [w, 0], [w, h], [0, h]]), inner)
S = 4; big = cv2.resize(shot, (w * S, h * S), interpolation=cv2.INTER_CUBIC)
warp = cv2.warpPerspective(big, M @ np.diag([1 / S, 1 / S, 1]), (Wi, Hi), flags=cv2.INTER_AREA).astype(np.float32)
wm = np.zeros((Hi, Wi), np.float32); cv2.fillConvexPoly(wm, inner.astype(np.int32), 1.0, cv2.LINE_AA)
yy, xx = np.mgrid[0:Hi, 0:Wi].astype(np.float32)
refl = np.clip(1 - np.abs((xx - yy * 0.9 - 760) / 120), 0, 1) * 0.10
warp = np.clip(warp * (1 + refl[..., None]) + refl[..., None] * 60, 0, 255)
out = out * (1 - wm[..., None]) + warp * wm[..., None]
glow = cv2.GaussianBlur(warp * wm[..., None], (0, 0), 25)
out = np.clip(out + glow * 0.2 * (1 - gm)[..., None], 0, 255).astype(np.uint8)
if a.debug:
    cv2.polylines(out, [CASE.astype(np.int32)], True, (0, 255, 0), 1)
cv2.imwrite(a.out, out, [cv2.IMWRITE_JPEG_QUALITY, 93])
print('wrote', a.out, 'rot', a.rot, 'screen', screen.round().tolist())
