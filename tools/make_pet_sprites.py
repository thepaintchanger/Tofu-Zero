#!/usr/bin/env python3
"""Draw the sprites of the virtual pet and write them as a C header.

Usage:
    pip install pillow
    python tools/make_pet_sprites.py [--preview sheet.png]

The cat is drawn from simple shapes on a large canvas and then made smaller,
so one set of drawings gives a kitten, a young cat and a grown-up cat.
"""

import argparse
import math
import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
CAT = ROOT / "tofuzero/animations/cat.h"
TARGET = ROOT / "tofuzero/keymaps/pet_test/sprites.h"

S = 8  # how much larger the canvas is while drawing
W, H = 56, 40  # size of a cat sprite
G = 39  # y of the ground in a cat sprite

# ---- Drawing ----


class Pen:
    """Draws in sprite pixels on a canvas that is S times larger."""

    def __init__(s, w, h):
        s.w, s.h = w, h
        s.im = Image.new("L", (w * S, h * S))
        s.d = ImageDraw.Draw(s.im)
        s.post = []

    def dot(s, x, y, rx, ry=None, c=255):
        ry = ry or rx
        s.d.ellipse(((x - rx) * S, (y - ry) * S, (x + rx) * S, (y + ry) * S), fill=c)

    def poly(s, p, c=255):
        s.d.polygon([(x * S, y * S) for x, y in p], fill=c)

    def curve(s, p, r0, r1=None, c=255):
        r1 = r0 if r1 is None else r1
        for i in range(61):
            t = i / 60
            x, y = bez(p, t)
            s.dot(x, y, r0 + (r1 - r0) * t, c=c)

    def out(s, th=112):
        im = s.im.resize((s.w, s.h), Image.BOX).point(lambda v: 255 if v >= th else 0).convert("1")
        for x, y, c in s.post:
            if 0 <= x < s.w and 0 <= y < s.h:
                im.putpixel((x, y), c)
        return im


def bez(p, t):
    p = list(p)
    while len(p) > 1:
        p = [((1 - t) * a[0] + t * b[0], (1 - t) * a[1] + t * b[1]) for a, b in zip(p, p[1:])]
    return p[0]


def leg(p, x0, y0, fx, fy, bend, r=2.1):
    kx, ky = (x0 + fx) / 2 + bend, (y0 + fy) / 2
    p.curve([(x0, y0), (kx, ky)], r + 1.0, r * 0.8)
    p.curve([(kx, ky), (fx, fy - 1.2)], r * 0.8, r * 0.68)
    p.dot(fx + 1, fy - 1.1, 2.1, 1.25)


def head(p, x, y, k=1, eye="open", tilt=0, mouth=False, ears=0, outline=True):
    r = 5.9 * k

    def rot(a, b):
        t = math.radians(tilt)
        return x + a * k * math.cos(t) - b * k * math.sin(t), y + a * k * math.sin(t) + b * k * math.cos(t)

    if outline:
        p.dot(x, y, r + 1.1, r * 0.93 + 1.1, c=0)
    for s in (-1, 1):
        e = [(s * 5.6, -1.5), (s * (5.0 + ears * 2.6), -10.2 + ears * 5), (s * 0.9, -4.8)]
        q = [rot(*a) for a in e]
        p.poly(q)
    p.dot(x, y, r, r * 0.9)
    a = rot(1.6, 2.6)
    p.dot(*a, 3.6 * k, 2.5 * k)
    big = k > 0.85
    gap = 5 if big else 4
    lx, ly = (int(v) for v in rot(-2.3 if big else -2.0, -1.3))
    for n in (0, 1):
        ex = lx + n * gap
        ey = ly + (round(tilt / 14) if n else 0)
        if eye == "open":
            px = [(0, 0), (1, 0), (0, 1), (1, 1)] + ([(0, 2), (1, 2)] if big else [])
        elif eye == "wide":
            px = [(i, j) for i in range(3 if big else 2) for j in range(-1, 3 if big else 2)]
        elif eye == "closed":
            px = [(-1, 1), (0, 2), (1, 2), (2, 1)] if big else [(0, 1), (1, 1)]
        else:
            px = [(-1, 2), (0, 1), (1, 1), (2, 2)] if big else [(0, 1), (1, 0), (2, 1)]
        for i in range(-1, 4):
            for j in range(-1, 4):
                p.post.append((ex + i, ey + j, 1)) if (i, j) in px else None
        p.post += [(ex + i, ey + j, 0) for i, j in px]
    a = rot(1.4, 2.2)
    if mouth:
        b = rot(1.4, 3.2)
        p.dot(b[0], b[1], 2, 1.9, c=0)
    else:
        p.dot(a[0], a[1], 0.75, 0.6, c=0)
    for s in (-1.6, 0.4, 2.2):
        a = rot(s, -5.3)
        b = rot(s * 0.9, -3.6)
        p.curve([a, b], 0.36, c=0)


def stripes(p, pts):
    for x, y, dx, dy in pts:
        p.curve([(x, y), (x + dx * 0.6, y + dy * 0.4), (x + dx, y + dy)], 0.5, 0.3, c=0)


def tail(p, pts, r=1.7):
    p.curve(pts, r, r * 0.75)
    for t in (0.55, 0.72, 0.88):
        a = bez(pts, t)
        b = bez(pts, t + 0.02)
        dx, dy = b[0] - a[0], b[1] - a[1]
        n = math.hypot(dx, dy) or 1
        nx, ny = -dy / n * 2, dx / n * 2
        p.curve([(a[0] - nx, a[1] - ny), (a[0] + nx, a[1] + ny)], 0.45, c=0)


# ---- The cat ----


class Age:
    def __init__(s, size, head, leg):
        s.z, s.hd, s.lg = size, head, leg


KITTEN, YOUNG, ADULT = Age(0.58, 0.80, 0.52), Age(0.8, 0.92, 0.76), Age(1, 1.03, 1)


def standing(a, phase=None, sway=0, hd=(0, 0), eye="open", tilt=0, hip=0, sho=0, mouth=False):
    p = Pen(W, H)
    z = a.z
    hx, sx = 17, 17 + 18 * z
    up = 10.5 * a.lg
    r = 5.4 * z + 0.9
    hy = G - up - r * 0.55 + hip
    sy = G - up - r * 0.55 + sho
    feet = []
    for i, (bx, off) in enumerate(((hx - 1, 0.0), (sx + 1, 0.25), (hx - 1, 0.5), (sx + 1, 0.75))):
        if phase is None:
            fx, fy = bx + (-1.5 if i < 2 else 1.5) * z, G
        else:
            t = (phase + off) % 1
            if t < 0.6:
                fx, fy = bx + (1 - t / 0.3) * 5 * a.lg, G
            else:
                u = (t - 0.6) / 0.4
                fx, fy = bx + (-1 + 2 * u) * 5 * a.lg, G - math.sin(u * math.pi) * 3.4 * a.lg
        feet.append((bx, fx, fy))
    tail(
        p,
        [
            (hx - r * 0.6, hy - r * 0.3),
            (hx - r - 6 * z, hy - 1 + sway * 0.2),
            (hx - r - 7 * z + sway, hy - 9 * z - 3),
            (hx - r - 3 * z + sway * 1.6, hy - 15 * z - 2),
        ],
        1.1 + 0.7 * z,
    )
    lr = 1.3 + 0.8 * z
    for i in (0, 1):
        b, fx, fy = feet[i]
        leg(p, b, (hy if i % 2 == 0 else sy) + 1, fx, fy, -1.6 * z if i % 2 == 0 else 0.6, lr)
    for i in (2, 3):
        b, fx, fy = feet[i]
    p.curve([(hx, hy), ((hx + sx) / 2, (hy + sy) / 2 + 1.6 * z), (sx, sy)], r, r * 0.95)
    p.curve([(hx, hy), ((hx + sx) / 2, (hy + sy) / 2 - 1), (sx, sy)], r * 0.9, r * 0.9)
    for i in (2, 3):
        b, fx, fy = feet[i]
        yy = (hy if i % 2 == 0 else sy) + 1
        q = Pen(W, H)
        leg(q, b, yy, fx, fy, -1.6 * z if i % 2 == 0 else 0.6, lr)
        # thin dark edge behind near legs, below the belly only
        m = q.im.filter(ImageFilter.MaxFilter(2 * S - 1))
        box = (0, int((yy + r * 0.75) * S), W * S, H * S)
        m2 = Image.new("L", m.size)
        m2.paste(m.crop(box), box[:2])
        p.im.paste(0, mask=m2)
        p.im.paste(255, mask=q.im)
    mid = (hx + sx) / 2
    top = (hy + sy) / 2 - r
    stripes(p, [(hx + k * z * 4.4, top + 0.0 + (hip * (1 - k / 4) + sho * k / 4) * 0.5, -1.2 * z, 4.2 * z) for k in range(0, 5)])
    hx2, hy2 = sx + 6.2 * z + hd[0], sy - 5.6 * z - 2 + hd[1]
    p.curve([(sx, sy - 1), (hx2 - 1, hy2 + 1)], r * 0.8, 4 * a.hd)
    head(p, hx2, hy2, a.hd, eye, tilt, mouth)
    return p.out()


def sitting(a, sway=0, eye="open", hd=(0, 0), tilt=0, paw=0, mouth=False, ears=0, arch=0):
    p = Pen(W, H)
    z = a.z
    hx = 18
    sx = hx + 8.5 * z
    r = 7 * z + 1
    hy = G - r + 0.3
    sy = G - 13 * z - 5
    tail(
        p,
        [(hx - r * 0.6, G - 2), (hx - r - 7 * z, G - 1.5), (hx - r - 9 * z, G - 6 * z + sway), (hx - r - 4 * z, G - 9 * z + sway * 1.5)],
        1.1 + 0.7 * z,
    )
    p.dot(hx, hy, r * 1.05, r)
    p.curve([(hx - 1 * z, hy - 1), (hx + 1 * z, sy + 3), (sx, sy)], r * 0.95, 4.7 * z + 0.6)
    p.curve([(sx, sy), (sx + 1.5, G - 6)], 4.4 * z + 0.5, 2.6 * z + 0.6)
    lr = 1.3 + 0.8 * z
    p.curve([(sx + 0.5, sy + 3), (sx + 1, G - 1.4)], lr + 0.4, lr * 0.8)
    p.dot(sx + 2, G - 1.1, 2.2, 1.25)
    p.curve([(sx + 3.4 * z + 1, sy + 7 * z), (sx + 3.4 * z + 1, G - 1)], 0.45, c=0)
    if paw:
        pass
    else:
        p.curve([(sx + 3.6 * z + 1.8, sy + 5), (sx + 3.6 * z + 2, G - 1.4)], lr * 0.95, lr * 0.8)
        p.dot(sx + 3.6 * z + 3, G - 1.1, 2.2, 1.25)
    p.curve([(hx + r * 0.2, G - r * 1.1), (hx + r * 0.95, G - r * 0.75), (hx + r * 0.8, G - 1)], 0.45, c=0)  # thigh
    stripes(p, [(hx - r * 0.9 + k * 2.1 * z, hy - 2 - k * 3.6 * z, 4.4 * z, 0.8) for k in range(4)])
    hx2, hy2 = sx + 2.4 * z + hd[0], sy - 5.6 * a.hd + hd[1]
    head(p, hx2, hy2, a.hd, eye, tilt, mouth, ears)
    if paw:
        q = [(sx + 1, sy + 6 * z), (sx + 8 * z + 3, sy + 7 * z), (hx2 + 5.6 * a.hd, hy2 + 7 * a.hd - paw)]
        p.curve(q, lr + 1.7, lr + 1.3, c=0)
        p.curve(q, lr + 0.5, lr + 0.3)
    return p.out()


def loaf(a, breath=0, eye="open", down=0):
    p = Pen(W, H)
    z = a.z
    cx = 25
    rx, ry = 14 * z + 2, 7.6 * z + 1.6 + breath * 0.5
    p.curve([(cx - rx + 1, G - 3), (cx - rx - 4 * z, G - 1.5), (cx - 4, G - 1.4)], 1.1 + 0.7 * z)
    p.dot(cx, G - ry + 0.8, rx, ry)
    p.poly([(cx - rx * 0.8, G - ry * 0.6), (cx + rx * 0.8, G - ry * 0.6), (cx + rx * 0.72, G), (cx - rx * 0.72, G)])
    stripes(p, [(cx - rx * 0.62 + k * 4.6 * z, G - ry * 2 + 1.2 + abs(k - 1.6) * 1.1, -1.0 * z, 4.4 * z) for k in range(4)])
    head(p, cx + rx * 0.78, G - ry * 1.45 - 2 * z + down, a.hd, eye)
    p.curve([(cx - rx * 0.45, G - ry * 0.5), (cx - rx * 0.0, G - ry * 0.75), (cx + 0.1 * rx, G - 1)], 0.4, c=0)
    return p.out()


def curled(a, breath=0):
    p = Pen(W, H)
    z = a.z
    w, h = 30 * z + 6, 15 * z + 4
    x0 = 13
    hr = 5.6 * a.hd
    cx, cy = x0 + w * 0.58, G - h * 0.46
    p.dot(cx, cy - breath * 0.5, w * 0.44, h * 0.54 + breath * 0.5)
    p.poly([(cx - w * 0.42, cy), (cx + w * 0.42, cy), (cx + w * 0.36, G), (cx - w * 0.36, G)])
    stripes(p, [(cx - w * 0.05 + k * 4.6 * z, cy - h * 0.54 - breath + 0.6 + k * k * 0.5 * z, 1.2 * z, 4.6 * z) for k in range(4)])
    q = [(cx + w * 0.42, G - 4 * z), (cx + w * 0.34, G - 1.4), (cx + w * 0.1, G - 1.6), (cx - w * 0.12, G - 2)]
    p.curve(q, 2.1 * z + 1.2, c=0)
    tail(p, q, 0.9 + 0.8 * z)
    head(p, x0 + hr + 0.5, G - hr * 0.86, a.hd, "closed", tilt=0)
    return p.out()


def crouch(a, w=0, eye="wide"):
    p = Pen(W, H)
    z = a.z
    hx, sx = 17, 17 + 17 * z
    r = 5.4 * z + 0.9
    hy = G - r - 2.4 * z + w * 0.6
    sy = G - r * 0.8
    tail(
        p,
        [(hx - r * 0.6, hy), (hx - r - 6 * z, hy + 1), (hx - r - 9 * z, hy - 1 + w * 2.5), (hx - r - 11 * z, hy - 5 + w * 4)],
        1.1 + 0.7 * z,
    )
    p.curve([(hx, hy), (sx, sy)], r, r * 0.85)
    p.dot(hx + w * 0.6, G - r * 0.8, r * 0.8, r * 0.8)
    for x in (hx + 1, sx + 2, sx + 5 * z):
        p.dot(x + 1, G - 1.2, 3, 1.4)
    stripes(p, [(hx + k * z * 4.4, hy - r + 0.2 + (sy - hy) * k / 4, -1.2 * z, 4 * z) for k in range(4)])
    p.curve([(hx - 1, G - r * 1.2), (hx + r * 0.8, G - r), (hx + r * 0.7, G - 1.6)], 0.4, c=0)
    head(p, sx + 6 * z + 1, sy - 3.0 * z - 1.0, a.hd, eye)
    return p.out()


def leap(a, t=0):
    p = Pen(W, H)
    z = a.z
    cx = 26
    y = G - 15 * z - 3
    r = 5 * z + 0.8
    hx, sx = cx - 10 * z, cx + 9 * z
    hy, sy = y + 3 * z * (1 - t * 2), y - 3 * z * (1 - t * 2)
    tail(p, [(hx - r * 0.6, hy), (hx - r - 6 * z, hy + 1), (hx - r - 9 * z, hy - 3), (hx - r - 12 * z, hy - 6)], 1.1 + 0.7 * z)
    lr = 1.3 + 0.8 * z
    for o in (0, 3):
        leg(p, hx, hy + 1, hx - (8 if t == 0 else 1) * z - o * z, hy + (9) * z + o * 0.3, -1, lr)
        leg(p, sx, sy + 1, sx + (9 if t == 0 else 5) * z + o * z, sy + (6 + t * 5) * z - o * 0.8, 1, lr)
    p.curve([(hx, hy), (cx, y - 1), (sx, sy)], r * 1.05, r * 0.95)
    stripes(p, [(hx + k * z * 4.4, hy - r + 0.2 + (sy - hy) * k / 4, -1.2 * z, 4 * z) for k in range(4)])
    head(p, sx + 6 * z + 1, sy - 4 * z - 1, a.hd, "wide")
    return p.out()


def stretch(a, t):
    p = Pen(W, H)
    z = a.z
    hx, sx = 17, 17 + 17 * z
    r = 5.2 * z + 0.9
    hy = G - 10.5 * a.lg - r * 0.5 - 1
    sy = G - r * 0.9 - (1 - t) * 6 * a.lg
    tail(
        p,
        [(hx - r * 0.5, hy - 1), (hx - r - 2 * z, hy - 6 * z), (hx - r - 1 * z, hy - 12 * z), (hx - r + 3 * z, hy - 16 * z)],
        1.1 + 0.7 * z,
    )
    lr = 1.3 + 0.8 * z
    leg(p, hx - 1, hy + 1, hx - 2 * z, G, -1.6 * z, lr)
    leg(p, hx + 1, hy + 1, hx + 3 * z, G, -1.6 * z, lr)
    p.curve([(hx, hy), ((hx + sx) / 2, (hy + sy) / 2 + 1.5), (sx, sy)], r, r * 0.85)
    p.curve([(sx, sy + 1), (sx + 11 * z * t + 3, G - 1.6)], lr + 0.7, lr * 0.8)
    p.dot(sx + 11 * z * t + 4, G - 1.2, 2.4, 1.3)
    stripes(p, [(hx + k * z * 4.4, (hy + (sy - hy) * k / 4) - r + 0.4, -0.6 * z, 4 * z) for k in range(4)])
    head(p, sx + 5 * z, sy - 4.2 * z - 1.5, a.hd, "closed", mouth=t > 0.8)
    return p.out()


def back(a, sway=0):
    p = Pen(W, H)
    z = a.z
    cx = 27
    r = 7.4 * z + 1.4
    p.curve(
        [(cx + r * 0.5, G - 2), (cx + r + 5 * z, G - 1.5), (cx + r + 8 * z, G - 5 * z + sway), (cx + r + 5 * z + sway, G - 10 * z)],
        1.1 + 0.7 * z,
    )
    p.dot(cx, G - r + 0.6, r * 1.08, r)
    p.curve([(cx, G - r), (cx, G - 16 * z - 3)], r * 0.95, 4.8 * z + 0.8)
    hy = G - 16 * z - 3 - 6 * a.hd
    p.dot(cx, hy, 5.9 * a.hd, 5.4 * a.hd)
    for s in (-1, 1):
        p.poly([(cx + s * 5.6 * a.hd, hy - 1.5), (cx + s * 5 * a.hd, hy - 10 * a.hd), (cx + s * 0.9, hy - 4.6 * a.hd)])
    for k in range(4):
        y = G - 3 - k * 4.2 * z
        for s in (-1, 1):
            p.curve([(cx + s * r * 1.0, y - 1), (cx + s * r * 0.45, y)], 0.5, 0.3, c=0)
    p.curve([(cx, hy + 5 * a.hd), (cx, G - r * 0.9)], 0.4, c=0)
    p.curve([(cx - 4.6 * a.hd, hy + 4.6 * a.hd), (cx, hy + 6.2 * a.hd), (cx + 4.6 * a.hd, hy + 4.6 * a.hd)], 0.45, c=0)
    return p.out()


def poses(age):
    s = {}
    for i in range(8):
        turn = i / 8 * 2 * math.pi
        s[f"walk_{i}"] = standing(age, i / 8, sway=math.sin(turn) * 2, hd=(0, 0.5 * math.cos(turn * 2)))
    for i, sway in enumerate((0, 2, 0, -2)):
        s[f"sit_{i}"] = sitting(age, sway)
    s["sit_4"] = sitting(age, 0, "closed")
    s["yawn_0"] = sitting(age, 0, "closed", mouth=True, tilt=-12)
    s["yawn_1"] = sitting(age, 0, "closed", mouth=True, tilt=-20, hd=(-0.5, -0.5))
    for i, (paw, down) in enumerate(((4, 2), (2.5, 3), (1, 4))):
        s[f"groom_{i}"] = sitting(age, 0, "closed", paw=paw, hd=(2 * age.z, down * age.z), tilt=14)
    for i in range(2):
        nod = 9.6 * age.z + 3 * age.lg - 2 + i * 1.2
        s[f"eat_{i}"] = standing(age, None, sway=i, sho=3.2 * age.lg, hd=(2.4, nod), eye="closed" if i else "open", tilt=16)
    s["loaf_0"], s["loaf_1"], s["loaf_2"] = loaf(age), loaf(age, 1), loaf(age, 0, "closed")
    s["ill_0"], s["ill_1"] = loaf(age, 0, "closed", 4 * age.z), loaf(age, 1, "closed", 4.6 * age.z)
    s["sleep_0"], s["sleep_1"] = curled(age), curled(age, 1)
    s["crouch_0"], s["crouch_1"] = crouch(age, -1), crouch(age, 1)
    s["leap_0"], s["leap_1"] = leap(age, 0), leap(age, 1)
    s["stretch_0"], s["stretch_1"] = stretch(age, 0.45), stretch(age, 1)
    for i, sway in enumerate((0, 2, 3, 1)):
        s[f"back_{i}"] = back(age, sway)
    return s


def face(lid=0, ears=0, mouth="calm", pupil=1.0, happy=False, look=0):
    """Close-up. lid: 0 open .. 1 closed. ears: 0 up .. 1 flat."""
    p = Pen(128, 64)
    cx, cy = 64, 42
    rx, ry = 37, 27
    for s in (-1, 1):
        o = [(cx + s * 35, cy - 8 + ears * 4), (cx + s * (33 + ears * 20), 2 + ears * 20), (cx + s * 9, cy - 23)]
        p.poly(o)
        m = [sum(v) / 3 for v in zip(*o)]
        p.poly([(m[0] + (x - m[0]) * 0.55, m[1] + (y - m[1]) * 0.6 + 2) for x, y in o], c=0)
    p.dot(cx, cy, rx, ry)
    p.poly([(cx - 30, 56), (cx + 30, 56), (cx + 36, 70), (cx - 36, 70)])
    for x in (-9, 0, 9):
        p.curve([(cx + x, cy - 26), (cx + x * 0.8, cy - 16 + abs(x) * -0.1)], 1.3, 0.5, c=0)
    for s in (-1, 1):
        for k in (0, 1):
            p.curve([(cx + s * 37, cy - 3 + k * 7), (cx + s * 27, cy - 1 + k * 6)], 1.1, 0.4, c=0)
        ex, ey = cx + s * 17, cy - 3
        h = 8.4 * (1 - lid)
        if happy:
            p.curve([(ex - 8, ey + 4), (ex, ey - 8), (ex + 8, ey + 4)], 1.2, c=0)
        elif h < 1.2:
            p.curve([(ex - 9, ey), (ex, ey + 7), (ex + 9, ey)], 1.2, c=0)
        else:
            p.dot(ex, ey, 9.6, h + 1.2, c=0)
            p.dot(ex, ey, 8.2, h, c=255)
            r = 6.6 * pupil
            p.dot(ex + look * 2, ey, max(1.7, r), min(h, 7.4), c=0)
            if pupil > 0.5 and h > 5:
                p.dot(ex - 2 + look * 2, ey - 3, 1.9, c=255)
        if ears > 0.5:
            p.curve([(ex - s * 9, ey - 6), (ex + s * 8, ey - 12)], 1.5, c=0)
    p.poly([(cx - 4, cy + 9), (cx + 4, cy + 9), (cx, cy + 13)], c=0)
    p.dot(cx, cy + 10, 4, 1.6, c=0)
    if mouth == "bite":
        p.dot(cx, cy + 18, 9, 5.5, c=0)
        for s in (-1, 1):
            p.poly([(cx + s * 7, cy + 13.5), (cx + s * 3, cy + 13.5), (cx + s * 5, cy + 19)])
    else:
        for s in (-1, 1):
            p.curve([(cx, cy + 13), (cx + s * 3, cy + 18), (cx + s * 8, cy + (14 if mouth == "calm" else 13))], 0.8, c=0)
    im = p.out()
    d = ImageDraw.Draw(im)
    for s in (-1, 1):
        for y0, y1 in ((-1, -4), (2, 3), (5, 10)):
            d.line([(cx + s * 24, cy + 11 + y0), (cx + s * 36, cy + 11 + (y0 + y1) // 2)], fill=0)
            d.line([(cx + s * 37, cy + 11 + (y0 + y1) // 2), (cx + s * 56, cy + 11 + y1)], fill=1)
    return im


def faces():
    return {
        "face_open": face(),
        "face_soft": face(0.3),
        "face_half": face(0.62),
        "face_closed": face(1),
        "face_happy": face(happy=True, mouth="smile"),
        "face_warn": face(0.15, 0.75, pupil=0.32),
        "face_bite": face(0.35, 1, "bite", 0.25),
        "face_wide": face(0, 0, pupil=1.15),
    }


# ---- Everything else ----


def art(text):
    rows = [r.strip() for r in text.strip().splitlines()]
    image = Image.new("1", (max(map(len, rows)), len(rows)))
    for y, row in enumerate(rows):
        for x, char in enumerate(row):
            image.putpixel((x, y), char == "#")
    return image


CAT_BOX = (14, 11, 58, 50)  # part of the 64x64 frames that has the cat


def cat_frames():
    data = [int(x, 16) for x in re.findall(r"0x(..),", CAT.read_text())]
    frames = []
    for start in range(0, len(data), 512):
        frame = Image.new("1", (64, 64))
        for i, byte in enumerate(data[start : start + 512]):
            for bit in range(8):
                frame.putpixel((i % 64, i // 64 * 8 + bit), byte >> bit & 1)
        frames.append(frame.crop(CAT_BOX))
    return frames


def box(lean, eyes):
    image = Image.new("1", (34, 26))
    d = ImageDraw.Draw(image)
    d.rectangle((4 + lean, 10, 29 + lean, 25), outline=1)
    d.line([(4 + lean, 10), (0 + lean // 2, 5)], fill=1)
    d.line([(29 + lean, 10), (33, 5)], fill=1)
    d.line([(4 + lean, 14), (29 + lean, 14)], fill=1)
    d.line([(16 + lean, 14), (16 + lean, 20)], fill=1)
    if eyes:  # someone is peeking out
        d.polygon([(9, 9), (11, 2), (15, 6), (18, 6), (22, 2), (24, 9)], fill=1)
        d.rectangle((12, 7, 13, 8), fill=0)
        d.rectangle((20, 7, 21, 8), fill=0)
    return image


ICONS = {
    "icon_games": """
        .........
        .#######.
        ##.###.##
        #...#####
        ##.###.##
        #########
        ###...###
        .#.....#.""",
    "icon_feed": """
        .........
        ..###..#.
        .#####.##
        #.######.
        ########.
        .#####.##
        ..###..#.
        .........""",
    "icon_cuddle": """
        .........
        .##...##.
        ####.####
        #########
        .#######.
        ..#####..
        ...###...
        ....#....""",
    "icon_play": """
        ..#####..
        .#..#..#.
        #...#...#
        #..###..#
        ###...###
        #.....#.#
        .#...#.#.
        ..#####..""",
    "icon_wash": """
        ....#....
        ...###...
        ..#####..
        .#######.
        .#.#####.
        .#..####.
        ..#####..
        ...###...""",
    "icon_vet": """
        ..#####..
        .#######.
        .###.###.
        .#.....#.
        .###.###.
        .#######.
        ..#####..
        .........""",
    "icon_snake": """
        .........
        .#####...
        .#...#.#.
        .#...#...
        .#...####
        .#......#
        .#..#####
        .........""",
    "icon_memory": """
        .##.##.##
        .##.##.##
        .........
        .##.##.##
        .##.##.##
        .........
        .##.##.##
        .##.##.##""",
    "icon_stats": """
        .......##
        .......##
        ....##.##
        ....##.##
        .##.##.##
        .##.##.##
        .##.##.##
        .........""",
    "icon_exit": """
        .........
        .##...##.
        ..##.##..
        ...###...
        ...###...
        ..##.##..
        .##...##.
        .........""",
}

PROPS = {
    "crown": """
        #....#....#
        ##..###..##
        ###########
        #.##.#.##.#
        ###########""",
    "heart": """
        .##.##.
        #######
        #######
        .#####.
        ..###..
        ...#...""",
    "zed": """
        #####
        ...#.
        ..#..
        .#...
        #####""",
    "apple": """
        .##.
        ####
        ####
        .##.""",
    "head": """
        #.....#..
        ##...##..
        #######..
        #.###.#..
        #.###.#..
        #######..
        .##.##...
        ..###....""",
    "poop": """
        ....##....
        ...###....
        ...#..##..
        ..######..
        ..#....##.
        .########.
        .#......##
        ##########""",
    "heart_empty": """
        .##.##.
        #..#..#
        #.....#
        .#...#.
        ..#.#..
        ...#...""",
    "hand": """
        .....##........
        ..##.##.##.....
        ..##.##.##.##..
        ..##.##.##.##..
        ..###########..
        ############...
        ############...
        .###########...
        ...########....""",
    "feather": """
        ....#....
        ...###...
        ..##.##..
        ..#.#.#..
        .##.#.##.
        .#..#..#.
        .##.#.##.
        ..#.#.#..
        ..##.##..
        ...###...
        ....#....""",
    "bowl": """
        ##################
        .################.
        .###..#####..####.
        ..##############..""",
    "bed": """
        .##################################.
        #..................................#
        #.################################.#
        .##################################.
        ..################################..""",
    "gift_leaf": """
        ......###
        ...#####.
        ..###.##.
        .###.###.
        .##.###..
        .#.###...
        .###.....
        #........""",
    "gift_button": """
        ..#####..
        .#.....#.
        #..#.#..#
        #.......#
        #..#.#..#
        .#.....#.
        ..#####..
        .........""",
    "gift_mouse": """
        .........
        ..##.....
        .####....
        .######..
        #.#######
        #########
        ....#....
        .....####""",
    "gift_shell": """
        ...###...
        .#.#.#.#.
        #..#.#..#
        #.#.#.#.#
        .#.#.#.#.
        ..#.#.#..
        ...###...
        ..#####..""",
    "gift_bow": """
        .........
        ##.....##
        #.##.##.#
        #...#...#
        #.##.##.#
        ##.#.#.##
        ..#...#..
        ..#...#..""",
    "gift_star": """
        ....#....
        ....#....
        ...###...
        #########
        .#######.
        ..#####..
        .###.###.
        .#.....#.""",
}


# For the games, in which the cat has to be small
GAME_ART = {
    "chubby_open": """
        ..#.............#..
        .###...........###.
        .####.........####.
        .#################.
        ###################
        ####..#######..####
        ####..#######..####
        ####..#######..####
        ########.#.########
        #####.........#####
        #####.........#####
        .#####.......#####.
        .######.....######.
        ..###############..
        ....###########....""",
    "chubby_closed": """
        ..#.............#..
        .###...........###.
        .####.........####.
        .#################.
        ###################
        ###################
        ####..#######..####
        ###.##.#####.##.###
        #########.#########
        #######.#.#.#######
        ########.#.########
        .#################.
        .#################.
        ..###############..
        ....###########....""",
    "chubby_sad": """
        ...................
        ##...............##
        .####.........####.
        .#################.
        ###################
        ###..#########..###
        ####..#######..####
        ####..#######..####
        #########.#########
        ########...########
        #######.###.#######
        .#################.
        .#################.
        ..###############..
        ....###########....""",
    "jumper_up": """
        .#.....#...
        .##...##...
        .#######...
        .#.###.#...
        .#.###.#..#
        .###.###..#
        ..#####..##
        .#######.#.
        #.#####.##.
        ..#######..
        ..#####....
        ..##.##....
        ..#...#....""",
    "jumper_down": """
        .#.....#..#
        .##...##..#
        .#######.##
        .#.###.#.#.
        .#.###.#.#.
        #########..
        #.#####.#..
        ..#####.#..
        ..#######..
        ..#####....
        .##...##...
        .#.....#...
        ...........""",
    "snack_fish": """
        ...###...#
        .######.##
        ##.######.
        #########.
        .######.##
        ...###...#""",
    "snack_chicken": """
        ..####...
        .######..
        ##.#####.
        ##.#####.
        .######..
        ..####...
        ....#.##.
        .....####
        ......##.""",
    "snack_cheese": """
        ......###
        ...######
        .########
        #########
        .........
        ##..#####
        ######..#
        ######..#
        #########""",
    "bomb": """
        ......#.#
        .....#...
        ...##...#
        ..####...
        .######..
        ##.#####.
        #.######.
        ########.
        .######..
        ..####...""",
    "cucumber": """
        ..##..
        .####.
        ##.###
        ######
        ####.#
        #.####
        ######
        ###.##
        ##.###
        ######
        .####.
        ..##..""",
    "vacuum": """
        ......####......
        ...##########...
        .##############.
        #..............#
        ##.##.##########
        ################
        .##############.
        ..##........##..""",
    "mouse_peek": """
        .##.....##.
        #..#...#..#
        #..#####..#
        .#########.
        .##.###.##.
        .##.###.##.
        .#########.
        ..###.###..
        ...#####...""",
    "dog_peek": """
        ..#######..
        ###########
        ##.#####.##
        ##..###..##
        ##.#.#.#.##
        ####...####
        .#.##.##.#.
        ...#...#...
        ...#####...""",
}


def build():
    """Returns {name: image}, and the names of the poses of each age."""
    sprites = {}
    ages = {"kitten": KITTEN, "young": YOUNG, "cat": ADULT}
    for age_name, age in ages.items():
        for pose, image in poses(age).items():
            sprites[f"{age_name}_{pose}"] = image
    # The original front view, as the grown-up cat that looks at you
    for i, frame in enumerate(cat_frames()):
        view = Image.new("1", (W, H))
        view.paste(frame, (6, 1))
        sprites[f"cat_front_{i}"] = view
    sprites.update(faces())
    sprites["box_0"], sprites["box_1"], sprites["box_2"] = box(0, False), box(-2, False), box(2, False)
    sprites["box_3"] = box(0, True)
    for name, text in {**ICONS, **PROPS, **GAME_ART}.items():
        sprites[name] = art(text)
    return sprites, list(ages), list(poses(KITTEN))


def outline_mask(image):
    """The filled shape plus one pixel, used to clear what is behind it."""
    padded = Image.new("L", (image.width + 2, image.height + 2))
    padded.paste(image.convert("L"), (1, 1))
    ImageDraw.floodfill(padded, (0, 0), 128)
    filled = padded.point(lambda v: 0 if v == 128 else 255).filter(ImageFilter.MaxFilter(3))
    return filled.crop((1, 1, image.width + 1, image.height + 1)).convert("1")


def c_sprite(name, image):
    w, h = image.size
    data = [
        sum(bool(image.getpixel((x, page * 8 + b))) << b for b in range(8) if page * 8 + b < h)
        for page in range((h + 7) // 8)
        for x in range(w)
    ]
    return [
        f"static const uint8_t PROGMEM {name}_data[] = {{",
        *("    " + " ".join(f"0x{b:02x}," for b in data[i : i + 16]) for i in range(0, len(data), 16)),
        "};",
        f"static const sprite_t {name} = {{{w}, {h}, {name}_data}};",
        "",
    ]


def c_code(sprites, ages, pose_names):
    out = ["// Made with tools/make_pet_sprites.py, so do not edit by hand.", "#pragma once", "", '#include "display.h"', ""]
    for name, image in sprites.items():
        out += c_sprite(name, image)
        if name.split("_")[0] in ages:
            out += c_sprite(f"{name}_mask", outline_mask(image))

    out += ["typedef struct {", "    const sprite_t *body;", "    const sprite_t *mask;", "} pose_sprite_t;", ""]
    out += ["typedef enum {", *(f"    POSE_{p.upper()}," for p in pose_names), "    POSE_COUNT,", "} pose_t;", ""]
    out += [f"static const pose_sprite_t cat_poses[{len(ages)}][POSE_COUNT] = {{"]
    for age in ages:
        out += ["    {", *(f"        {{&{age}_{p}, &{age}_{p}_mask}}," for p in pose_names), "    },"]
    out += ["};", "", "static const pose_sprite_t front_poses[] = {"]
    out += [*(f"    {{&cat_front_{i}, &cat_front_{i}_mask}}," for i in range(8)), "};", ""]
    return "\n".join(out)


def preview(sprites, path):
    scale, cols = 3, 8
    cell = (58 * scale, 46 * scale)
    small = {n: i for n, i in sprites.items() if i.width <= W}
    large = {n: i for n, i in sprites.items() if i.width > W}
    rows = -(-len(small) // cols)
    sheet = Image.new("RGB", (cols * cell[0], rows * cell[1] + -(-len(large) // 3) * 70 * scale), (0, 0, 40))
    d = ImageDraw.Draw(sheet)

    def put(name, image, x, y):
        sheet.paste(image.convert("RGB").resize((image.width * scale, image.height * scale), 0), (x, y + 13))
        d.text((x + 2, y + 1), name, fill="yellow")

    for i, (name, image) in enumerate(small.items()):
        put(name, image, i % cols * cell[0], i // cols * cell[1])
    for i, (name, image) in enumerate(large.items()):
        put(name, image, i % 3 * 132 * scale, rows * cell[1] + i // 3 * 70 * scale)
    sheet.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--preview", type=Path, help="also save all sprites as one picture")
    args = parser.parse_args()
    sprites, ages, pose_names = build()
    TARGET.write_text(c_code(sprites, ages, pose_names))
    print(f"Wrote {len(sprites)} sprites to {TARGET}")
    if args.preview:
        preview(sprites, args.preview)


if __name__ == "__main__":
    main()
