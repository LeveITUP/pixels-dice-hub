#!/usr/bin/env python3
"""Render the printed case STL with a dashboard screenshot mapped onto the display.

usage: hero_render3d.py OUT.png [--shot img/08_four_dice.png] [--yaw DEG] [--pitch DEG]
                        [--roll DEG] [--dist MM] [--fov DEG] [--size WxH]

Pure numpy z-buffer rasteriser (no GL needed).  The screen is a planar quad at
the module's display face, so the screenshot is applied with an exact homography
from the projected quad corners - the geometry is therefore guaranteed to match
the case.
"""
import argparse, pathlib
import cv2, numpy as np, trimesh

ROOT = pathlib.Path(__file__).resolve().parents[3]
CASE_DIR = ROOT / 'hardware/case'
BODY = CASE_DIR / 's3_amoled_164_bordered_603040_snap_lever_body.stl'
LID = CASE_DIR / 's3_amoled_164_bordered_603040_snap_lever_lid.stl'

# Module facts (see hardware/case/s3_amoled_164_case.py)
BEZEL_CY, Z_FACE = -0.5, 1.6
ACTIVE_W, ACTIVE_H = 21.8, 35.5          # 1.64" 280x456 active area
PURPLE = np.float32([0.62, 0.25, 0.80])  # linear-ish RGB of silk purple PLA

ap = argparse.ArgumentParser()
ap.add_argument('out')
ap.add_argument('--shot', default=str(ROOT / 'docs/manual/img/08_four_dice.png'))
ap.add_argument('--yaw', type=float, default=-38.0, help='device rotation about its own Z (deg)')
ap.add_argument('--pitch', type=float, default=52.0, help='camera elevation above the table (deg)')
ap.add_argument('--roll', type=float, default=0.0)
ap.add_argument('--dist', type=float, default=170.0)
ap.add_argument('--fov', type=float, default=38.0)
ap.add_argument('--size', default='1536x1024')
ap.add_argument('--ss', type=int, default=2, help='supersampling factor')
ap.add_argument('--stand', default='flat', choices=['flat', 'end', 'side'],
                help='flat on its back, upright on the USB end, or on its long (+X) side')
ap.add_argument('--lean', type=float, default=0.0, help='lean back when standing (deg)')
ap.add_argument('--bg', default='table', choices=['table', 'black', 'grey'])
a = ap.parse_args()
W, H = (int(v) for v in a.size.split('x'))
SW, SH = W * a.ss, H * a.ss

# ---------------------------------------------------------------- geometry
body = trimesh.load(BODY); lid = trimesh.load(LID)
mesh = trimesh.util.concatenate([body, lid])
V = np.asarray(mesh.vertices, np.float64); F = np.asarray(mesh.faces)
mat = np.zeros(len(F), np.int32)                       # 0 = case
# screen quad (two triangles), material 1, UV from corners
sx, sy = ACTIVE_W / 2, ACTIVE_H / 2
quad = np.array([[-sx, BEZEL_CY + sy, Z_FACE], [sx, BEZEL_CY + sy, Z_FACE],
                 [sx, BEZEL_CY - sy, Z_FACE], [-sx, BEZEL_CY - sy, Z_FACE]])  # TL TR BR BL (top = +Y)
# glass/bezel plate filling the whole pocket under the rim, material 2
gx, gy = 29.12 / 2 - 0.2, 44.0 / 2 - 0.2
glass = np.array([[-gx, BEZEL_CY + gy, Z_FACE - 0.02], [gx, BEZEL_CY + gy, Z_FACE - 0.02],
                  [gx, BEZEL_CY - gy, Z_FACE - 0.02], [-gx, BEZEL_CY - gy, Z_FACE - 0.02]])
n0 = len(V)
V = np.vstack([V, quad, glass])
F = np.vstack([F, [[n0, n0 + 1, n0 + 2], [n0, n0 + 2, n0 + 3]],
               [[n0 + 4, n0 + 5, n0 + 6], [n0 + 4, n0 + 6, n0 + 7]]])
mat = np.concatenate([mat, [1, 1, 2, 2]])
# stand the unit up: rotate so the chosen face becomes the bottom, then lean back
def rot(axis, deg):
    t = np.deg2rad(deg); c, s = np.cos(t), np.sin(t)
    return {'x': np.array([[1, 0, 0], [0, c, -s], [0, s, c]]),
            'y': np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]),
            'z': np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])}[axis]
if a.stand == 'end':      # USB (-Y) end down, screen faces -Y... i.e. toward the viewer after yaw
    V = V @ rot('x', 90).T           # +Y -> +Z (top of screen up), screen normal +Z -> -Y
    V = V @ rot('x', -a.lean).T
elif a.stand == 'side':   # +X long side down, screen normal -> -Y
    V = V @ rot('y', 90).T @ rot('z', -90).T
    V = V @ rot('x', -a.lean).T
V[:, 2] -= V[:, 2].min()
# table plane under the case, material 3
zb = V[:, 2].min() - 0.01
T = 220.0
table = np.array([[-T, T, zb], [T, T, zb], [T, -T, zb], [-T, -T, zb]])
n1 = len(V); V = np.vstack([V, table])
F = np.vstack([F, [[n1, n1 + 1, n1 + 2], [n1, n1 + 2, n1 + 3]]]); mat = np.concatenate([mat, [3, 3]])

# ---------------------------------------------------------------- camera
Rw = rot('z', a.yaw)                                  # spin the device on the table
Vw = V @ Rw.T
# camera: on a circle at elevation pitch, looking at the device centre, "up" = +Z
el = np.deg2rad(a.pitch)
ctr = np.array([0.0, 0.0, 0.5 * (Vw[:n0, 2].min() + Vw[:n0, 2].max())])
cam = np.array([0.0, -np.cos(el), np.sin(el)]) * a.dist + ctr
target = ctr
fwd = target - cam; fwd /= np.linalg.norm(fwd)
right = np.cross(fwd, [0, 0, 1.0]); right /= np.linalg.norm(right)
up = np.cross(right, fwd)
Rc = np.stack([right, up, -fwd])                      # world -> camera (looking down -z)
if a.roll: Rc = rot('z', a.roll) @ Rc
Vc = (Vw - cam) @ Rc.T
f = 0.5 * SH / np.tan(np.deg2rad(a.fov) / 2)
z = -Vc[:, 2]
px = SW / 2 + f * Vc[:, 0] / z
py = SH / 2 - f * Vc[:, 1] / z
P = np.stack([px, py], 1)

# ---------------------------------------------------------------- lighting
N = np.cross(Vw[F[:, 1]] - Vw[F[:, 0]], Vw[F[:, 2]] - Vw[F[:, 0]])
N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
key = np.array([-0.45, -0.35, 0.82]); key /= np.linalg.norm(key)
fill = np.array([0.7, 0.3, 0.5]); fill /= np.linalg.norm(fill)
view = -fwd
def shade(n):
    nd = np.abs(n @ key); nf = np.abs(n @ fill)
    h = key + view; h /= np.linalg.norm(h)
    spec = np.clip(np.abs(n @ h), 0, 1) ** 40
    return 0.18 + 0.72 * nd + 0.22 * nf, spec
diff, spec = shade(N)

# ---------------------------------------------------------------- rasterise
zbuf = np.full((SH, SW), np.inf, np.float64)
mbuf = np.full((SH, SW), -1, np.int32)
fbuf = np.zeros((SH, SW), np.int32)
yy, xx = np.mgrid[0:SH, 0:SW]
order = np.argsort(-z[F].mean(1))                      # far to near (not needed with zbuf, but cheap)
for fi in order:
    i0, i1, i2 = F[fi]
    (x0, y0), (x1, y1), (x2, y2) = P[i0], P[i1], P[i2]
    xmin, xmax = int(max(0, np.floor(min(x0, x1, x2)))), int(min(SW - 1, np.ceil(max(x0, x1, x2))))
    ymin, ymax = int(max(0, np.floor(min(y0, y1, y2)))), int(min(SH - 1, np.ceil(max(y0, y1, y2))))
    if xmin > xmax or ymin > ymax: continue
    det = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
    if abs(det) < 1e-9: continue
    X = xx[ymin:ymax + 1, xmin:xmax + 1] + 0.5; Y = yy[ymin:ymax + 1, xmin:xmax + 1] + 0.5
    l1 = ((X - x0) * (y2 - y0) - (x2 - x0) * (Y - y0)) / det
    l2 = ((x1 - x0) * (Y - y0) - (X - x0) * (y1 - y0)) / det
    l0 = 1 - l1 - l2
    inside = (l0 >= -1e-6) & (l1 >= -1e-6) & (l2 >= -1e-6)
    if not inside.any(): continue
    # perspective-correct depth via 1/z
    iz = l0 / z[i0] + l1 / z[i1] + l2 / z[i2]
    depth = 1.0 / np.maximum(iz, 1e-9)
    zb = zbuf[ymin:ymax + 1, xmin:xmax + 1]
    upd = inside & (depth < zb)
    zb[upd] = depth[upd]
    mbuf[ymin:ymax + 1, xmin:xmax + 1][upd] = mat[fi]
    fbuf[ymin:ymax + 1, xmin:xmax + 1][upd] = fi

# ---------------------------------------------------------------- compose
img = np.zeros((SH, SW, 3), np.float32)
rng = np.random.default_rng(3)
# table background
if a.bg == 'table':
    base = np.float32([0.16, 0.10, 0.07])
    grain = cv2.GaussianBlur(rng.normal(0, 1, (SH, SW)).astype(np.float32), (0, 0), 1.0)
    grain = cv2.resize(grain, None, fx=1, fy=0.08, interpolation=cv2.INTER_LINEAR)
    grain = cv2.resize(grain, (SW, SH), interpolation=cv2.INTER_LINEAR)
    vign = 1 - 0.6 * (((xx / SW - 0.5) ** 2 + (yy / SH - 0.5) ** 2) * 2)
    img[:] = base * (1 + 0.25 * grain)[..., None] * vign[..., None]
elif a.bg == 'grey':
    img[:] = 0.35
case_px = mbuf == 0
tbl_px = mbuf == 3
# case shading with fuzzy-skin micro-noise
d = diff[fbuf]; s = spec[fbuf]
noise = rng.normal(0, 1, (SH, SW)).astype(np.float32)
noise = cv2.GaussianBlur(noise, (0, 0), 0.7 * a.ss)
col = PURPLE[None, None, :] * (d * (1 + 0.10 * noise))[..., None] + (0.35 * s)[..., None]
img[case_px] = col[case_px]
# contact shadow on the table: blurred silhouette shifted away from the key light
sil = (mbuf >= 0) & (mbuf != 3)
sh = cv2.GaussianBlur(sil.astype(np.float32), (0, 0), 14 * a.ss)
sh = np.roll(sh, (int(10 * a.ss), int(8 * a.ss)), (0, 1))
img[tbl_px] *= (1 - 0.75 * sh[tbl_px])[..., None]
# bezel/glass area: near black with slight sheen
glass_px = mbuf == 2
img[glass_px] = np.float32([0.03, 0.025, 0.04]) + (0.25 * s[glass_px])[..., None]
# screen: homography from projected quad corners
shot = cv2.cvtColor(cv2.imread(a.shot), cv2.COLOR_BGR2RGB).astype(np.float32) / 255
h, w = shot.shape[:2]
dst = P[n0:n0 + 4].astype(np.float32)
Hm = cv2.getPerspectiveTransform(np.float32([[0, 0], [w, 0], [w, h], [0, h]]), dst)
S = 3; big = cv2.resize(shot, (w * S, h * S), interpolation=cv2.INTER_CUBIC)
warp = cv2.warpPerspective(big, Hm @ np.diag([1 / S, 1 / S, 1]), (SW, SH), flags=cv2.INTER_AREA)
scr = mbuf == 1
img[scr] = warp[scr] * 1.05 + (0.12 * s[scr])[..., None]
# emissive glow onto the bezel/case
glow = cv2.GaussianBlur(warp * scr[..., None], (0, 0), 18 * a.ss)
img += glow * 0.25 * (~scr)[..., None]
# tone map + downsample
img = np.clip(img, 0, 1) ** (1 / 1.9)
out = cv2.resize(img, (W, H), interpolation=cv2.INTER_AREA)
cv2.imwrite(a.out, cv2.cvtColor((out * 255).astype(np.uint8), cv2.COLOR_RGB2BGR))
print('wrote', a.out, 'screen px quad', (dst / a.ss).round().tolist())
