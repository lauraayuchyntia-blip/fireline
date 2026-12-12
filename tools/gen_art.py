#!/usr/bin/env python3
"""Fireline art generator (cartoon style, drawn with Pillow).
Run from project root:  python3 tools/gen_art.py   ->  assets/img/*.png
Every frame is drawn at 4x and downsampled, so edges stay smooth.
Sprites face RIGHT. Sheets are horizontal strips: frame width = sheet width / frames.
"""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = os.path.join(ROOT, "assets", "img")
FONT_BOLD = os.path.join(ROOT, "assets", "fonts", "DejaVuSans-Bold.ttf")
os.makedirs(IMG, exist_ok=True)

OUT = (27, 24, 46)
TEAL = (46, 196, 182); TEAL_D = (30, 140, 140); TEAL_L = (140, 235, 220)
ORANGE = (255, 138, 61); ORANGE_D = (214, 92, 30); YELLOW = (255, 208, 90); CREAM = (255, 244, 224)
RED = (235, 76, 76); SKIN = (255, 214, 170); HAIR = (84, 52, 66); BOOT = (120, 78, 60)
PURPLE = (132, 96, 220); PURPLE_D = (84, 58, 170); PURPLE_L = (176, 150, 245)
STEEL = (104, 132, 190); STEEL_D = (66, 88, 140); GREY = (190, 200, 216); GREY_D = (120, 130, 156)
DARK = (34, 32, 62); CYAN = (110, 240, 255)


class C:
    def __init__(s, w, h, S=4, bg=(0, 0, 0, 0)):
        s.w, s.h, s.S = w, h, S
        s.im = Image.new("RGBA", (w * S, h * S), bg)
        s.d = ImageDraw.Draw(s.im)

    def P(s, pts):
        return [(x * s.S, y * s.S) for x, y in pts]

    def ell(s, cx, cy, rx, ry, fill, ol=OUT, ow=4):
        s.d.ellipse([(cx - rx) * s.S, (cy - ry) * s.S, (cx + rx) * s.S, (cy + ry) * s.S],
                    fill=fill, outline=ol if ow else None, width=int(ow * s.S))

    def poly(s, pts, fill, ol=OUT, ow=4):
        s.d.polygon(s.P(pts), fill=fill)
        if ow:
            s.d.line(s.P(list(pts) + [pts[0]]), fill=ol, width=int(ow * s.S), joint="curve")

    def rrect(s, x0, y0, x1, y1, r, fill, ol=OUT, ow=4):
        s.d.rounded_rectangle([x0 * s.S, y0 * s.S, x1 * s.S, y1 * s.S], radius=r * s.S,
                              fill=fill, outline=ol if ow else None, width=int(ow * s.S))

    def thick(s, p0, p1, w, fill, ol=OUT, ow=4):
        layers = [(w + 2 * ow, ol), (w, fill)] if ow else [(w, fill)]
        for ww, col in layers:
            s.d.line(s.P([p0, p1]), fill=col, width=int(ww * s.S))
            for p in (p0, p1):
                s.d.ellipse([(p[0] - ww / 2) * s.S, (p[1] - ww / 2) * s.S,
                             (p[0] + ww / 2) * s.S, (p[1] + ww / 2) * s.S], fill=col)

    def arc(s, cx, cy, rx, ry, a0, a1, w, col=OUT):
        s.d.arc([(cx - rx) * s.S, (cy - ry) * s.S, (cx + rx) * s.S, (cy + ry) * s.S],
                a0, a1, fill=col, width=int(w * s.S))

    def union(s, shapes, fill, ow=4):
        """Outline around the UNION of shapes (no inner seams)."""
        for expand, col in ((ow, OUT), (0, fill)):
            for sh in shapes:
                if sh[0] == "e":
                    _, cx, cy, rx, ry = sh
                    s.ell(cx, cy, rx + expand, ry + expand, col, ow=0)
                else:
                    pts = sh[1]
                    s.d.polygon(s.P(pts), fill=col)
                    if expand:
                        s.d.line(s.P(list(pts) + [pts[0]]), fill=col, width=int(2 * expand * s.S), joint="curve")

    def layer(s, im):
        s.im = Image.alpha_composite(s.im, im)
        s.d = ImageDraw.Draw(s.im)

    def glow(s, cx, cy, rx, ry, col, alpha=120, blur=12):
        lay = Image.new("RGBA", s.im.size, (0, 0, 0, 0))
        ImageDraw.Draw(lay).ellipse([(cx - rx) * s.S, (cy - ry) * s.S, (cx + rx) * s.S, (cy + ry) * s.S],
                                    fill=tuple(col) + (alpha,))
        s.layer(lay.filter(ImageFilter.GaussianBlur(blur * s.S)))

    def shadow(s, cx, cy, rx, ry, alpha=70):
        s.glow(cx, cy, rx, ry, (0, 0, 0), alpha, 3)

    def done(s):
        return s.im.resize((s.w, s.h), Image.LANCZOS)


def save(im, name):
    im.save(os.path.join(IMG, name))


def sheet(frames):
    w, h = frames[0].size
    out = Image.new("RGBA", (w * len(frames), h))
    for i, f in enumerate(frames):
        out.paste(f, (i * w, 0))
    return out


def fade(im, k):
    a = np.array(im)
    a[..., 3] = (a[..., 3] * k).astype(np.uint8)
    return Image.fromarray(a)


def shift(im, dx, dy):
    return ImageChops.offset(im, dx, dy)


def tongue(c, x, base, h, w, sway, fill, ow=0):
    n = 14
    L, R = [], []
    for i in range(n + 1):
        t = i / n
        wt = w * (1 - t) ** 0.75 * (0.55 + 0.45 * math.sin(min(1, t * 2.2) * math.pi / 2))
        off = sway * (t ** 1.6)
        y = base - h * t
        L.append((x - wt / 2 + off, y))
        R.append((x + wt / 2 + off, y))
    c.poly(L + R[::-1], fill, ow=ow)


def flame3(c, x, base, h, w, sway):
    tongue(c, x, base, h, w, sway, ORANGE)
    tongue(c, x, base, h * 0.78, w * 0.64, sway * 0.8, YELLOW)
    tongue(c, x, base, h * 0.5, w * 0.34, sway * 0.6, CREAM)


# ----------------------------------------------------------------- characters
def rin(p, breathe=0.0, head_dx=0.0):
    c = C(256, 256)
    c.shadow(128, 152, 58, 28)
    sw = 9 * math.sin(p + 1)
    c.poly([(100, 112), (56, 100 + sw), (18, 106 + sw * 1.3), (52, 124), (18, 144 - sw), (58, 144 - sw * .6), (100, 144)], ORANGE)
    fx = 22 * math.sin(p)
    c.ell(134 + fx, 96, 21, 13, BOOT)
    c.ell(134 - fx, 160, 21, 13, BOOT)
    c.rrect(80, 100, 112, 156, 10, (214, 160, 90))
    c.ell(122, 128, 30 + breathe, 46 + breathe, TEAL)
    c.ell(112, 128, 9, 38, TEAL_L, ow=0)
    c.thick((130, 92), (184, 122), 17, TEAL_D)
    c.thick((130, 164), (184, 134), 17, TEAL_D)
    c.ell(188, 121, 10, 10, SKIN)
    c.ell(188, 135, 10, 10, SKIN)
    c.rrect(172, 118, 232, 142, 9, GREY)
    c.rrect(176, 126, 214, 134, 3, GREY_D, ow=0)
    c.ell(234, 130, 10, 10, YELLOW)
    hx = 126 + head_dx
    c.ell(hx - 32, 128, 15, 15, HAIR)
    c.ell(hx, 128, 33, 33, HAIR)
    c.thick((hx - 34, 128), (hx + 6, 128), 8, ORANGE, ow=0)
    c.ell(hx + 22, 128, 17, 23, SKIN, ow=3)
    c.ell(hx + 33, 118, 4.5, 6, OUT, ow=0)
    c.ell(hx + 33, 138, 4.5, 6, OUT, ow=0)
    c.ell(hx + 34.5, 116.5, 1.8, 2, (255, 255, 255), ow=0)
    c.ell(hx + 34.5, 136.5, 1.8, 2, (255, 255, 255), ow=0)
    c.ell(hx + 27, 109, 5, 3, (255, 150, 140), ow=0)
    c.ell(hx + 27, 147, 5, 3, (255, 150, 140), ow=0)
    return c.done()


def pip(i, n=4):
    ph = 2 * math.pi * i / n
    c = C(160, 160)
    c.shadow(80, 108, 40, 14, 55)
    fl = math.sin(ph)
    c.poly([(40, 72), (18, 68 - 5 * fl), (2, 80 + 4 * fl), (18, 92 + 5 * fl), (40, 88)], ORANGE)
    c.poly([(36, 76), (20, 74 - 3 * fl), (10, 80 + 3 * fl), (20, 86 + 3 * fl), (36, 84)], YELLOW, ow=0)
    c.ell(50, 80, 20, 14, CREAM)
    c.poly([(98, 62), (104, 34), (124, 56)], ORANGE)
    c.poly([(98, 98), (104, 126), (124, 104)], ORANGE)
    c.ell(74, 80, 30, 25, CREAM)
    c.rrect(58, 66, 84, 94, 8, ORANGE, ow=3)
    c.ell(112, 80, 26, 24, CREAM)
    c.rrect(114, 64, 140, 96, 9, DARK, ow=3)
    c.ell(129, 73, 4.5, 5.5, CYAN, ow=0)
    c.ell(129, 87, 4.5, 5.5, CYAN, ow=0)
    c.ell(141, 80, 13, 10, CREAM)
    c.ell(150, 80, 5, 4.5, OUT, ow=0)
    c.thick((100, 56), (96, 44), 3, GREY_D, ow=2)
    c.ell(96, 42, 5, 5, ORANGE, ow=2)
    return shift(c.done(), 0, round(3 * math.sin(ph)))


def wisp(i, n=4):
    ph = 2 * math.pi * i / n
    c = C(192, 192)
    c.shadow(96, 160, 46, 12, 55)
    wob = 3 * math.sin(ph)
    skirt = [(48, 90)] + [(48 + k * 8, 138 + 8 * math.sin(k * 1.3 + ph)) for k in range(13)] + [(144, 90)]
    c.union([("e", 96, 88 - wob, 48 + wob, 44 - wob), ("p", skirt)], PURPLE)
    c.ell(80, 64, 18, 10, PURPLE_L, ow=0)
    c.ell(78, 92, 14, 17, (255, 255, 255), ow=3)
    c.ell(114, 92, 14, 17, (255, 255, 255), ow=3)
    c.ell(82, 96, 6.5, 8.5, OUT, ow=0)
    c.ell(118, 96, 6.5, 8.5, OUT, ow=0)
    c.thick((60, 70), (90, 80), 6, OUT, ow=0)
    c.thick((132, 70), (102, 80), 6, OUT, ow=0)
    c.ell(96, 120, 14, 7, OUT, ow=0)
    c.poly([(88, 116), (93, 125), (98, 116)], (255, 255, 255), ow=0)
    c.poly([(98, 116), (103, 125), (108, 116)], (255, 255, 255), ow=0)
    return c.done()


def brute(i, n=4):
    ph = 2 * math.pi * i / n
    c = C(192, 192)
    c.shadow(96, 168, 62, 14, 60)
    st = 5 * math.sin(ph)
    c.ell(68, 160 + st, 19, 12, STEEL_D)
    c.ell(124, 160 - st, 19, 12, STEEL_D)
    c.poly([(54, 70), (36, 20), (76, 52)], CREAM)
    c.poly([(138, 70), (156, 20), (116, 52)], CREAM)
    c.ell(28, 118 + st, 21, 19, STEEL_D)
    c.ell(164, 118 - st, 21, 19, STEEL_D)
    c.ell(96, 104, 62, 56, STEEL)
    c.ell(96, 130, 44, 24, STEEL_D, ow=0)
    c.rrect(70, 118, 122, 136, 6, GREY, ow=3)
    c.ell(72, 82, 13, 12, (255, 235, 140), ow=3)
    c.ell(120, 82, 13, 12, (255, 235, 140), ow=3)
    c.ell(74, 84, 4, 8, OUT, ow=0)
    c.ell(118, 84, 4, 8, OUT, ow=0)
    c.thick((52, 64), (84, 76), 8, OUT, ow=0)
    c.thick((140, 64), (108, 76), 8, OUT, ow=0)
    c.rrect(78, 100, 114, 116, 4, DARK, ow=0)
    for tx in (82, 94, 106):
        c.poly([(tx, 100), (tx + 6, 100), (tx + 3, 108)], (255, 255, 255), ow=0)
    return c.done()


def drone(i, n=4):
    ph = math.pi / 2 * i / n * 1.0
    c = C(192, 192)
    c.shadow(96, 160, 44, 10, 50)
    c.thick((96, 66), (96, 46), 4, GREY_D, ow=2)
    c.ell(96, 42, 7, 7, ORANGE, ow=3)
    for hx in (48, 144):
        c.thick((hx, 96), (96, 100), 8, GREY_D, ow=3)
        for k in range(2):
            a = ph + k * math.pi
            c.poly([(hx + 6 * math.cos(a + 1.57), 60 + 6 * math.sin(a + 1.57)),
                    (hx + 34 * math.cos(a), 60 + 12 * math.sin(a)),
                    (hx - 6 * math.cos(a + 1.57), 60 - 6 * math.sin(a + 1.57))], (200, 215, 235), ow=2)
        c.ell(hx, 60, 6, 6, GREY_D, ow=2)
        c.thick((hx, 60), (hx, 96), 7, GREY_D, ow=3)
    c.ell(96, 106, 46, 36, GREY)
    c.ell(96, 126, 34, 14, GREY_D, ow=0)
    c.ell(96, 104, 22, 22, DARK, ow=3)
    c.ell(96, 104, 14, 14, RED, ow=0)
    c.ell(91, 98, 4, 4, (255, 200, 200), ow=0)
    c.rrect(58, 126, 134, 134, 3, TEAL, ow=2)
    return shift(c.done(), 0, round(3 * math.sin(i * math.pi / 2)))


def fx_hit(i, n=4):
    c = C(96, 96)
    r = 14 + 9 * i
    pts = []
    for k in range(16):
        rr = r if k % 2 == 0 else r * 0.45
        a = math.pi * 2 * k / 16
        pts.append((48 + rr * math.cos(a), 48 + rr * math.sin(a)))
    c.poly(pts, ORANGE, ow=0)
    pts2 = [(48 + (q[0] - 48) * .55, 48 + (q[1] - 48) * .55) for q in pts]
    c.poly(pts2, CREAM, ow=0)
    return fade(c.done(), 1 - 0.22 * i)


def fx_puff(i, n=5):
    c = C(128, 128)
    rnd = random.Random(5)
    t = (i + 1) / n
    for k in range(7):
        a = math.pi * 2 * k / 7 + rnd.random()
        d = 10 + 40 * t
        rad = 16 * (1 - t * 0.5)
        col = PURPLE_L if k % 2 else CREAM
        c.ell(64 + d * math.cos(a), 64 + d * math.sin(a), rad, rad, col, ow=0)
    return fade(c.done(), 1 - 0.7 * t * t)


def flame_tile(i, n=4):
    ph = 2 * math.pi * i / n
    c = C(128, 128)
    for k, (x, h, w) in enumerate(((22, 96, 46), (64, 116, 54), (106, 88, 46))):
        for off in (-128, 0, 128):
            flame3(c, x + off, 124, h, w, 12 * math.sin(ph + k * 2.1))
    return c.done()


def bullet():
    c = C(64, 64)
    c.glow(32, 32, 24, 24, (255, 255, 255), 150, 5)
    c.ell(32, 32, 11, 11, (255, 255, 255), ow=0)
    return c.done()


def gem():
    c = C(64, 64)
    c.shadow(32, 54, 16, 5, 50)
    c.poly([(32, 8), (50, 26), (32, 56), (14, 26)], TEAL, ow=3)
    c.poly([(32, 8), (50, 26), (32, 26)], TEAL_L, ow=0)
    c.poly([(14, 26), (32, 26), (32, 56)], TEAL_D, ow=0)
    c.poly([(32, 8), (50, 26), (32, 56), (14, 26)], None, ow=3) if False else None
    return c.done()


def heart():
    c = C(64, 64)
    c.shadow(32, 56, 18, 5, 50)
    c.union([("e", 22, 26, 14, 14), ("e", 42, 26, 14, 14), ("p", [(10, 32), (54, 32), (32, 56)])], RED, ow=3)
    c.ell(20, 22, 5, 4, (255, 170, 160), ow=0)
    return c.done()


# ----------------------------------------------------------------- world
def ground(seed):
    # all variants share the SAME base blobs so neighbouring tiles join seamlessly;
    # only grass tufts and flowers differ per variant.
    rnd = random.Random(seed)
    base = random.Random(100)
    c = C(256, 256, S=2, bg=(40, 58, 92, 255))
    offs = (-256, 0, 256)

    def wrap(fn, x, y):
        for dx in offs:
            for dy in offs:
                fn(x + dx, y + dy)
    for _ in range(14):
        x, y, rx, ry = base.uniform(0, 256), base.uniform(0, 256), base.uniform(30, 70), base.uniform(20, 50)
        col = base.choice([(48, 70, 106), (34, 50, 82), (52, 80, 112)])
        wrap(lambda X, Y, rx=rx, ry=ry, col=col: c.ell(X, Y, rx, ry, col, ow=0), x, y)
    for _ in range(26):
        x, y = rnd.uniform(0, 256), rnd.uniform(0, 256)
        col = rnd.choice([(70, 168, 150), (90, 190, 160), (60, 140, 140)])

        def tuft(X, Y, col=col):
            for k in (-5, 0, 5):
                c.thick((X + k, Y), (X + k * 1.8, Y - 11 - abs(k)), 3, col, ow=0)
        wrap(tuft, x, y)
    for _ in range(5):
        x, y = rnd.uniform(0, 256), rnd.uniform(0, 256)
        col = rnd.choice([YELLOW, (255, 150, 190), CYAN])
        wrap(lambda X, Y: (c.ell(X, Y, 4, 4, col, ow=0), c.ell(X, Y, 1.5, 1.5, CREAM, ow=0)), x, y)
    return c.done()


def rock(v):
    c = C(128, 128)
    c.shadow(64, 100, 44, 12, 60)
    if v == 0:
        c.union([("e", 62, 78, 40, 26), ("e", 82, 70, 26, 22), ("e", 44, 66, 22, 18)], (120, 120, 160), ow=4)
        c.ell(52, 62, 12, 7, (160, 160, 200), ow=0)
    else:
        c.union([("e", 60, 76, 30, 24), ("e", 84, 86, 20, 14)], (110, 112, 150), ow=4)
        c.ell(52, 66, 9, 6, (150, 150, 190), ow=0)
    return c.done()


def crystal():
    c = C(128, 128)
    c.glow(64, 72, 46, 46, (120, 200, 255), 110, 10)
    c.shadow(64, 108, 40, 9, 60)
    for pts, col in (([(36, 100), (44, 50), (56, 100)], (110, 170, 255)),
                     ([(52, 104), (66, 18), (84, 104)], (140, 205, 255)),
                     ([(76, 102), (90, 54), (100, 102)], (100, 160, 245))):
        c.poly(pts, col, ow=3)
    c.poly([(66, 18), (84, 104), (70, 104)], (190, 235, 255), ow=0)
    return c.done()


def bush():
    c = C(128, 128)
    c.shadow(64, 104, 46, 11, 55)
    c.union([("e", 44, 80, 28, 22), ("e", 82, 80, 30, 24), ("e", 62, 64, 30, 26)], (58, 160, 128), ow=4)
    c.ell(52, 56, 12, 7, (110, 210, 170), ow=0)
    for bx, by in ((46, 82), (78, 74), (64, 60), (92, 90)):
        c.ell(bx, by, 5, 5, (255, 120, 150), ow=2)
    return c.done()


# ----------------------------------------------------------------- UI
def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def round_btn(size, col, col_d, icon, down):
    c = C(size, size)
    s = size
    dy = 6 if down else 0
    c.ell(s / 2, s / 2 + 8, s / 2 - 8, s / 2 - 8, (0, 0, 0), ow=0) if not down else None
    base = lerp(col, col_d, .35) if down else col
    c.ell(s / 2, s / 2 + dy, s / 2 - 10, s / 2 - 10, col_d)
    c.ell(s / 2, s / 2 + dy - (0 if down else 6), s / 2 - 12, s / 2 - 16, base)
    if not down:
        c.ell(s / 2, s * 0.32, s * 0.30, s * 0.14, lerp(col, (255, 255, 255), .45), ow=0)
    icon(c, s / 2, s / 2 + dy - (0 if down else 4), s)
    return c.done()


def pill_btn(w, h, col, col_d, down, icon=None):
    c = C(w, h)
    dy = 6 if down else 0
    c.rrect(8, 14 + dy, w - 8, h - 8 + dy * 0, h / 2 - 10, col_d)
    top = lerp(col, col_d, .35) if down else col
    c.rrect(8, 8 + dy, w - 8, h - 22 + dy, h / 2 - 16, top)
    if not down:
        c.rrect(30, 16, w - 30, h * .38, 16, lerp(col, (255, 255, 255), .4), ol=OUT, ow=0)
    if icon:
        icon(c, w / 2, (h - 14) / 2 + dy, h)
    return c.done()


def ic_flame(c, x, y, s):
    k = s / 200
    pts = [(x, y - 52 * k), (x + 30 * k, y - 8 * k), (x + 38 * k, y + 22 * k), (x + 20 * k, y + 46 * k),
           (x - 20 * k, y + 46 * k), (x - 38 * k, y + 22 * k), (x - 24 * k, y - 6 * k), (x - 8 * k, y + 6 * k)]
    c.poly(pts, CREAM, ow=0)
    c.ell(x, y + 28 * k, 14 * k, 16 * k, YELLOW, ow=0)


def ic_dash(c, x, y, s):
    k = s / 160
    for off in (-22, 12):
        c.poly([(x + off * k, y - 34 * k), (x + (off + 26) * k, y), (x + off * k, y + 34 * k),
                (x + (off - 14) * k, y + 34 * k), (x + (off + 12) * k, y), (x + (off - 14) * k, y - 34 * k)], CREAM, ow=0)


def ic_skip(c, x, y, s):
    k = s / 90
    for off in (-22, 2):
        c.poly([(x + off * k, y - 18 * k), (x + (off + 22) * k, y), (x + off * k, y + 18 * k)], CREAM, ow=0)
    c.rrect(x + 26 * k, y - 18 * k, x + 33 * k, y + 18 * k, 2, CREAM, ow=0)


def ic_globe(c, x, y, s):
    k = s / 120
    c.ell(x, y, 30 * k, 30 * k, None, ol=CREAM, ow=5 * k)
    c.ell(x, y, 13 * k, 30 * k, None, ol=CREAM, ow=4 * k)
    c.d.line(c.P([(x - 30 * k, y), (x + 30 * k, y)]), fill=CREAM, width=int(4 * k * c.S))


def ic_pause(c, x, y, s):
    k = s / 120
    for off in (-14, 8):
        c.rrect(x + off * k, y - 24 * k, x + (off + 12) * k, y + 24 * k, 4, CREAM, ow=0)


def ui_assets():
    for name, col, cd, ic, sz in (("fire", ORANGE, ORANGE_D, ic_flame, 200), ("dash", TEAL, TEAL_D, ic_dash, 160),
                                  ("lang", PURPLE, PURPLE_D, ic_globe, 120), ("pause", STEEL, STEEL_D, ic_pause, 110)):
        for down in (0, 1):
            save(round_btn(sz, col, cd, ic, down), f"btn_{name}_{'down' if down else 'up'}.png")
    for down in (0, 1):
        save(pill_btn(480, 140, ORANGE, ORANGE_D, down), f"btn_pill_{'down' if down else 'up'}.png")
        save(pill_btn(480, 140, TEAL, TEAL_D, down), f"btn_pill2_{'down' if down else 'up'}.png")
        save(pill_btn(220, 96, STEEL, STEEL_D, down, ic_skip), f"btn_skip_{'down' if down else 'up'}.png")
    c = C(256, 256, S=2)
    c.rrect(6, 6, 250, 250, 40, (24, 22, 48), ol=ORANGE, ow=6)
    c.rrect(18, 18, 238, 238, 30, None, ol=(255, 138, 61), ow=0) if False else None
    c.rrect(16, 16, 240, 240, 32, (24, 22, 48), ol=(70, 60, 120), ow=3)
    im = c.done()
    a = np.array(im)
    a[..., 3] = np.minimum(a[..., 3], 238)
    save(Image.fromarray(a), "panel_dialog.png")
    c = C(256, 256, S=2)
    c.rrect(6, 6, 250, 250, 40, (36, 30, 74), ol=YELLOW, ow=6)
    c.rrect(18, 18, 238, 238, 30, (46, 40, 92), ol=(90, 80, 150), ow=3)
    save(c.done(), "panel_card.png")
    c = C(256, 256)
    c.ell(128, 128, 110, 110, (255, 255, 255), ol=(255, 255, 255), ow=10)
    im = c.done()
    a = np.array(im)
    a[..., 3] = (a[..., 3] * 0.22).astype(np.uint8)
    save(Image.fromarray(a), "joy_base.png")
    c = C(128, 128)
    c.ell(64, 64, 46, 46, (255, 255, 255), ow=0)
    c.ell(64, 64, 34, 34, (255, 255, 255), ow=0)
    im = c.done()
    a = np.array(im)
    a[..., 3] = (a[..., 3] * 0.55).astype(np.uint8)
    save(Image.fromarray(a), "joy_knob.png")


def logo():
    W, H = 2400, 800
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    font = ImageFont.truetype(FONT_BOLD, 340)
    d = ImageDraw.Draw(im)
    bb = d.textbbox((0, 0), "FIRELINE", font=font, stroke_width=24)
    tx, ty = (W - (bb[2] - bb[0])) // 2 - bb[0], 150 - bb[1]
    d.text((tx, ty + 14), "FIRELINE", font=font, fill=(0, 0, 0, 120), stroke_width=24, stroke_fill=(0, 0, 0, 120))
    d.text((tx, ty), "FIRELINE", font=font, fill=OUT, stroke_width=24, stroke_fill=OUT)
    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).text((tx, ty), "FIRELINE", font=font, fill=255)
    grad = np.zeros((H, W, 3), np.uint8)
    for y in range(H):
        t = min(1, max(0, (y - ty - 60) / 300))
        col = lerp(YELLOW, (235, 70, 60), t) if t < 1 else (235, 70, 60)
        grad[y, :, :] = col
    g = Image.fromarray(grad).convert("RGBA")
    g.putalpha(mask)
    im = Image.alpha_composite(im, g)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([tx + 20, 470, W - tx - 20, 500], radius=15, fill=ORANGE, outline=OUT, width=10)
    rnd = random.Random(3)
    for _ in range(26):
        x, y, r = rnd.randint(tx, W - tx), rnd.randint(40, 180), rnd.randint(5, 12)
        d.ellipse([x - r, y - r, x + r, y + r], fill=rnd.choice([YELLOW, ORANGE, CREAM]))
    save(im.resize((W // 2, H // 2), Image.LANCZOS), "logo.png")


def app_icon():
    big = C(512, 512, S=2)
    big.rrect(0, 0, 512, 512, 110, (30, 28, 66), ol=OUT, ow=0)
    big.glow(256, 330, 190, 150, ORANGE, 170, 40)
    flame3(big, 256, 440, 340, 250, 18)
    big.ell(256, 380, 40, 46, CREAM, ow=0)
    im = big.done()
    save(im, "icon.png")
    for dens, px in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
        d = os.path.join(ROOT, "android", "res", f"mipmap-{dens}")
        os.makedirs(d, exist_ok=True)
        im.resize((px, px), Image.LANCZOS).save(os.path.join(d, "ic_launcher.png"))


# ----------------------------------------------------------------- portraits
def eyes_rin(c, kind):
    for ex in (100, 156):
        if kind == "happy":
            c.arc(ex, 126, 14, 12, 200, 340, 6)
        else:
            rr = 16 if kind == "shock" else 14
            c.ell(ex, 124, rr, rr + 3, (255, 255, 255), ow=3)
            c.ell(ex + 2, 126, 6 if kind == "shock" else 9, 6 if kind == "shock" else 10, TEAL_D, ow=0)
            c.ell(ex + 2, 126, 3.5, 4, OUT, ow=0)
            c.ell(ex + 5, 120, 3, 3, (255, 255, 255), ow=0)
    if kind == "determined":
        c.thick((82, 100), (116, 108), 7, OUT, ow=0)
        c.thick((174, 100), (140, 108), 7, OUT, ow=0)
    elif kind == "shock":
        c.thick((84, 96), (116, 94), 6, OUT, ow=0)
        c.thick((172, 96), (140, 94), 6, OUT, ow=0)
    else:
        c.thick((84, 98), (116, 96), 5, OUT, ow=0)
        c.thick((172, 98), (140, 96), 5, OUT, ow=0)


def portrait_rin(kind):
    c = C(256, 256)
    c.ell(128, 128, 120, 120, (48, 46, 96), ol=ORANGE, ow=6)
    c.poly([(40, 230), (60, 190), (196, 190), (216, 230)], TEAL)
    c.poly([(98, 190), (128, 214), (158, 190)], ORANGE, ow=3)
    c.ell(128, 130, 78, 82, HAIR)
    c.ell(60, 100, 20, 20, HAIR)
    c.ell(128, 138, 60, 64, SKIN, ow=4)
    c.poly([(66, 118), (80, 70), (128, 56), (176, 70), (190, 118), (160, 92), (128, 84), (96, 92)], HAIR)
    c.thick((92, 80), (170, 74), 9, ORANGE, ow=0)
    eyes_rin(c, kind)
    c.ell(88, 152, 11, 6, (255, 160, 150), ow=0)
    c.ell(168, 152, 11, 6, (255, 160, 150), ow=0)
    if kind == "happy":
        c.arc(128, 160, 20, 14, 20, 160, 5)
    elif kind == "shock":
        c.ell(128, 172, 8, 11, OUT, ow=0)
    elif kind == "determined":
        c.arc(132, 168, 18, 8, 10, 150, 5)
    else:
        c.arc(128, 164, 14, 8, 20, 160, 4)
    return c.done()


def portrait_pip(kind):
    c = C(256, 256)
    c.ell(128, 128, 120, 120, (48, 46, 96), ol=CYAN, ow=6)
    c.poly([(54, 120), (64, 36), (118, 84)], ORANGE)
    c.poly([(202, 120), (192, 36), (138, 84)], ORANGE)
    c.poly([(70, 100), (74, 62), (100, 86)], (255, 190, 140), ow=0)
    c.ell(128, 140, 82, 70, CREAM)
    c.rrect(66, 108, 190, 164, 22, DARK, ow=4)
    for ex in (100, 156):
        if kind == "happy":
            c.arc(ex, 142, 14, 12, 200, 340, 7, CYAN)
        elif kind == "shock":
            c.ell(ex, 136, 15, 15, CYAN, ow=0)
            c.ell(ex, 136, 6, 6, DARK, ow=0)
        else:
            c.ell(ex, 136, 11, 13, CYAN, ow=0)
            c.ell(ex + 3, 131, 3.5, 4, (255, 255, 255), ow=0)
    c.ell(128, 184, 20, 14, OUT, ow=0)
    c.ell(122, 180, 5, 3, (120, 120, 160), ow=0)
    if kind == "happy":
        c.arc(128, 190, 16, 10, 20, 160, 4)
    c.thick((128, 72), (128, 52), 4, GREY_D, ow=3)
    c.ell(128, 48, 7, 7, ORANGE, ow=3)
    return c.done()


# ----------------------------------------------------------------- scenes (1280x720)
def scene(variant):
    W, H = 1280, 720
    arr = np.zeros((H, W, 3), np.uint8)
    top, mid, bot = (16, 12, 46), (92, 44, 110), (230, 110, 90)
    for y in range(H):
        t = y / 470
        col = lerp(top, mid, t * 1.2) if t < .83 else lerp(mid, bot, min(1, (t - .83) * 5))
        arr[y, :, :] = col
    base = Image.fromarray(arr).convert("RGBA")
    c = C(W, H, S=2)
    c.layer(base.resize((W * 2, H * 2)))
    rnd = random.Random(11)
    for _ in range(140):
        x, y, r = rnd.uniform(0, W), rnd.uniform(0, 330), rnd.choice([1, 1, 1.5, 2])
        c.ell(x, y, r, r, (255, 255, 255), ow=0)
    c.glow(1010, 130, 110, 110, (255, 230, 200), 90, 30)
    c.ell(1010, 130, 62, 62, (255, 240, 220), ow=0)
    c.ell(990, 116, 12, 10, (235, 215, 200), ow=0)
    c.ell(1034, 150, 16, 12, (235, 215, 200), ow=0)
    c.poly([(0, 470), (0, 380), (140, 330), (300, 400), (470, 340), (640, 410), (820, 350), (1000, 420), (1280, 360), (1280, 470)],
           (52, 34, 92), ow=0)
    c.glow(640, 470, 700, 120, ORANGE, 150, 50)
    for x in range(-20, W + 40, 46):
        h = rnd.randint(90, 210)
        flame3(c, x, 480, h, 70, rnd.uniform(-14, 14))
    if variant == "breach":
        c.poly([(560, 480), (590, 330), (640, 400), (680, 300), (720, 480)], (30, 14, 40), ow=0)
        for ex, ey in ((600, 440), (690, 420), (650, 460), (760, 450)):
            c.ell(ex, ey, 10, 14, (255, 235, 120), ow=0)
            c.ell(ex + 22, ey, 10, 14, (255, 235, 120), ow=0)
    c.rrect(-20, 470, W + 20, H + 20, 0, (22, 18, 44), ow=0)
    c.glow(640, 480, 640, 24, ORANGE, 140, 12)
    for bx in range(0, 460, 52):
        bh = rnd.randint(110, 260)
        c.rrect(bx, 470 - bh, bx + 44, 470 + 20, 0, (22, 18, 44), ow=0)
        for wy in range(470 - bh + 14, 450, 26):
            if rnd.random() > .45:
                c.rrect(bx + 8, wy, bx + 16, wy + 12, 0, (255, 214, 120), ow=0)
            if rnd.random() > .45:
                c.rrect(bx + 26, wy, bx + 34, wy + 12, 0, (255, 214, 120), ow=0)
        if rnd.random() > .6:
            c.poly([(bx + 22, 470 - bh - 40), (bx + 32, 470 - bh), (bx + 12, 470 - bh)], (110, 190, 255), ow=0)
    for x in range(0, W, 70):
        c.ell(x + rnd.randint(-20, 20), 640 + rnd.randint(0, 60), rnd.randint(40, 90), 18, (30, 24, 58), ow=0)
    if variant == "intro":
        c.shadow(900, 640, 60, 14, 120)
        c.ell(900, 600, 26, 30, (12, 10, 28), ow=0)
        c.ell(900, 560, 18, 18, (12, 10, 28), ow=0)
        c.poly([(880, 580), (820, 600), (850, 612), (884, 604)], (12, 10, 28), ow=0)
        c.rrect(906, 590, 960, 604, 5, (12, 10, 28), ow=0)
        c.ell(988, 610, 16, 12, (12, 10, 28), ow=0)
        c.ell(1000, 606, 4, 3, CYAN, ow=0)
    return c.done().convert("RGB")


def main():
    save(sheet([rin(2 * math.pi * i / 6) for i in range(6)]), "rin_walk.png")
    save(sheet([rin(0, breathe=2.5 * math.sin(2 * math.pi * i / 4), head_dx=1.5 * math.sin(2 * math.pi * i / 4)) for i in range(4)]), "rin_idle.png")
    save(sheet([pip(i) for i in range(4)]), "pip_idle.png")
    save(sheet([wisp(i) for i in range(4)]), "wisp.png")
    save(sheet([brute(i) for i in range(4)]), "brute.png")
    save(sheet([drone(i) for i in range(4)]), "drone.png")
    save(sheet([fx_hit(i) for i in range(4)]), "fx_hit.png")
    save(sheet([fx_puff(i) for i in range(5)]), "fx_puff.png")
    save(sheet([flame_tile(i) for i in range(4)]), "flame.png")
    save(bullet(), "bullet.png")
    save(gem(), "gem.png")
    save(heart(), "heart.png")
    for v in range(4):
        save(ground(100 + v), f"ground_{v}.png")
    save(rock(0), "rock_0.png"); save(rock(1), "rock_1.png")
    save(crystal(), "crystal.png"); save(bush(), "bush.png")
    ui_assets(); logo(); app_icon()
    for k in ("neutral", "happy", "shock", "determined"):
        save(portrait_rin(k), f"portrait_rin_{k}.png")
    for k in ("neutral", "happy", "shock"):
        save(portrait_pip(k), f"portrait_pip_{k}.png")
    for v in ("menu", "intro", "breach"):
        scene(v).save(os.path.join(IMG, f"bg_{v}.png"))
    print("OK:", len(os.listdir(IMG)), "files in", IMG)


if __name__ == "__main__":
    main()
