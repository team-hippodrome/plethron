#!/usr/bin/env python3 -I
"""Redraws every app icon: a slashed "terminal" zero on the existing sky.

The zero is an oval ring torn into three pieces, fire (top left), water (right) and grass (bottom), with the sawtooth
tears, gold rims and dark outlines of the Pocket Monsters Stadium katakana logo; a lightning bolt is the slash. The
textures are drawn here from noise, no game art. The sky and clouds come from tools/macos/AppIconSky.png (the
1024 px macOS tile with no lettering, drawn by tools/macos_icon.swift) and android/.../ic_launcher_background.png. Writes:
tools/macos/AppIcon.png (1024 px, macOS), tools/launcher/assets/plethron.png (256 px tile, AppImage and launcher),
tools/launcher/assets/plethron.ico (16-256 px, the Windows executable), and the Android launcher icons (plain
ic_launcher.png, the adaptive foreground layer with the zero only, and the themed-icon monochrome layer). Needs Pillow and numpy. Running it twice gives the
same picture (the noise is seeded).
Usage: python3 -I tools/make_plethron_icons.py [--preview out.png]"""
import pathlib
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = pathlib.Path(__file__).resolve().parent.parent
RES = ROOT / "android/app/src/main/res"
WORK = 1024  # the zero is drawn once at this size (x2 supersampled) and scaled for every icon

# shape, in units of WORK: centre, outer and inner radii of the ring
CX, CY = 512, 512
RXO, RYO, RXI, RYI = 228, 312, 112, 196
# piece boundaries, degrees clockwise from +x (y down): fire 150..260, water -100..25, grass 25..150
CUTS = (-100, 25, 150)
GAP = 26  # px between pieces (room for both outlines)
TEETH, TOOTH = 5, 22  # sawtooth teeth across the band and their depth in px
OUTLINE, RIM, SHINE = 13, 9, 3  # dark outline, gold rim and white inner highlight widths in px
BOLT = [(588, 262), (646, 262), (566, 482), (624, 482), (436, 772), (488, 538), (430, 538)]

GOLD, GOLD_DARK, WHITE = np.array([255, 205, 40]), np.array([214, 140, 10]), np.array([255, 250, 225])
BOLT_FILL, BOLT_SHADE, BOLT_LINE = np.array([255, 222, 30]), np.array([245, 160, 20]), np.array([28, 40, 90])
INK = {"fire": (90, 10, 15), "water": (15, 30, 95), "grass": (10, 60, 25)}


def disk_dilate(mask, r):
    """Boolean dilation by a disk of radius r (pixels), by OR-ing shifted copies."""
    out = mask.copy()
    h, w = mask.shape
    r = int(round(r))
    for dy in range(-r, r + 1):
        for dx in range(-r, r + 1):
            if dx * dx + dy * dy > r * r or (dx == 0 and dy == 0):
                continue
            ys, yd = (slice(dy, h), slice(0, h - dy)) if dy >= 0 else (slice(0, h + dy), slice(-dy, h))
            xs, xd = (slice(dx, w), slice(0, w - dx)) if dx >= 0 else (slice(0, w + dx), slice(-dx, w))
            out[yd, xd] |= mask[ys, xs]
    return out


def erode(mask, r):
    return ~disk_dilate(~mask, r)


def fbm(rng, n, octaves=5, base=6, sx=1, sy=1):
    """Fractal value noise in 0..1 on an n x n grid (sx, sy stretch the cell counts across and down)."""
    acc = np.zeros((n, n))
    amp, total = 1.0, 0.0
    for o in range(octaves):
        cells = base * 2 ** o
        g = rng.random((int(cells * sy) + 1, int(cells * sx) + 1))
        acc += amp * np.asarray(Image.fromarray((g * 255).astype(np.uint8)).resize((n, n), Image.BICUBIC)) / 255
        total += amp
        amp *= 0.5
    acc /= total
    return (acc - acc.min()) / (acc.max() - acc.min())


def ramp(t, stops):
    """Maps t (0..1) through colour stops [(pos, (r, g, b)), ...]."""
    pos = np.array([p for p, _ in stops])
    cols = np.array([c for _, c in stops], dtype=float)
    return np.stack([np.interp(t, pos, cols[:, i]) for i in range(3)], -1)


def textures(n, s):
    rng = np.random.default_rng(1998)
    y, x = np.mgrid[0:n, 0:n] / s
    # fire: tongues (noise stretched upwards, bent sideways by coarser noise), hottest low down
    warp = fbm(rng, n, 3, 3)
    tongues = 0.5 + 0.5 * np.sin(x * 0.07 + warp * 9 + 2.5 * fbm(rng, n, 4, 4, 2.5, 0.6))
    f = fbm(rng, n, 5, 5, 2, 0.7)
    flame = np.clip(1.25 * (0.65 * f + 0.35 * tongues ** 2) - 0.2 + 0.22 * (y - 512) / 320, 0, 1)
    fire = ramp(flame, [(0, (110, 8, 12)), (0.3, (200, 25, 20)), (0.55, (240, 80, 20)), (0.78, (255, 160, 40)),
                        (1, (255, 235, 140))])
    # water: interfering ripples bent by noise, bright caustic crests
    w1 = fbm(rng, n, 4, 3) * 7
    rip = 0.5 + 0.5 * np.sin(x * 0.025 + y * 0.045 + w1)
    caustic = np.clip(1 - np.abs(2 * fbm(rng, n, 4, 5) - 1) * 7, 0, 1) ** 1.5
    water = ramp(np.clip(0.75 * rip + 0.25 * fbm(rng, n, 5, 6), 0, 1),
                 [(0, (8, 30, 110)), (0.35, (20, 75, 185)), (0.65, (40, 140, 230)), (1, (120, 210, 255))])
    water = water + caustic[..., None] * (np.array([235, 250, 255]) - water) * 0.6
    # grass: overlapping leaves (stretched, turned Voronoi cells) with dark gaps between and a pale midrib
    pts = rng.random((140, 2)) * WORK
    turn = rng.random(len(pts)) * np.pi
    tone = rng.random(len(pts))
    xx, yy = (np.arange(n) / s)[None, :], (np.arange(n) / s)[:, None]
    d1 = np.full((n, n), 1e9)
    d2 = np.full((n, n), 1e9)
    shade = np.zeros((n, n))
    rib = np.zeros((n, n))
    for (px, py), a, t in zip(pts, turn, tone):
        u = (xx - px) * np.cos(a) + (yy - py) * np.sin(a)
        v = -(xx - px) * np.sin(a) + (yy - py) * np.cos(a)
        d = np.hypot(u / 2.4, v)
        closer = d < d1
        d2 = np.where(closer, d1, np.minimum(d2, d))
        shade = np.where(closer, t, shade)
        rib = np.where(closer, np.clip(1 - np.abs(v) / 2.5, 0, 1) * np.clip(1 - np.abs(u) / 60, 0, 1), rib)
        d1 = np.where(closer, d, d1)
    vein = np.clip((d2 - d1) / 6, 0, 1)
    leaf = np.clip(0.5 * shade + 0.35 * fbm(rng, n, 4, 6) + 0.3 * (1 - d1 / 30) + 0.35 * rib, 0, 1) * vein
    grass = ramp(leaf, [(0, (4, 40, 14)), (0.3, (20, 105, 35)), (0.6, (60, 170, 50)), (1, (175, 235, 95))])
    return {"fire": fire, "water": water, "grass": grass}


def zero(ss=2):
    """The zero on a transparent WORK x WORK canvas (RGBA uint8)."""
    n = WORK * ss
    y, x = (np.mgrid[0:n, 0:n] + 0.5) / ss
    dx, dy = x - CX, y - CY
    ro = np.hypot(dx / RXO, dy / RYO)
    ri = np.hypot(dx / RXI, dy / RYI)
    ring = (ro <= 1) & (ri >= 1)
    dist = np.hypot(dx, dy) + 1e-6
    with np.errstate(divide="ignore", invalid="ignore"):
        t = np.clip((1 - 1 / ri) / (1 / ro - 1 / ri), 0, 1)  # 0 on the inner edge, 1 on the outer edge
    saw = (t * TEETH) % 1.0  # sawtooth across the band
    ang = np.degrees(np.arctan2(dy, dx))
    pieces = {}
    names = ("water", "grass", "fire")
    for i, name in enumerate(names):
        a0, a1 = CUTS[i], CUTS[(i + 1) % 3]
        start = a0 + np.degrees((GAP / 2 + TOOTH * saw) / dist)  # teeth bite into the start of each piece
        end = a1 + np.degrees((TOOTH * saw - GAP / 2) / dist)  # the previous piece's end interlocks with them
        rel_s = (ang - start) % 360
        rel_e = (end - start) % 360
        pieces[name] = ring & (rel_s <= rel_e) & (((a1 - a0) % 360) > 0)
    bolt_img = Image.new("L", (n, n), 0)
    ImageDraw.Draw(bolt_img).polygon([(px * ss, py * ss) for px, py in BOLT], fill=255)
    bolt = np.asarray(bolt_img) > 127

    tex = {k: np.asarray(Image.fromarray(v.clip(0, 255).astype(np.uint8)).resize((n, n), Image.BICUBIC), float)
           for k, v in textures(WORK, 1).items()}
    rgb = np.zeros((n, n, 3))
    alpha = np.zeros((n, n))
    gloss = np.clip(1 - (y - (CY - RYO)) / (2 * RYO), 0, 1)

    def layer(mask, fill, ink):
        nonlocal rgb, alpha
        out = disk_dilate(mask, OUTLINE * ss)
        rim = mask & ~erode(mask, RIM * ss)
        shine = erode(mask, RIM * ss) & ~erode(mask, (RIM + SHINE) * ss)
        rgb[out] = ink
        alpha[out] = 1
        body = mask.copy()
        rgb[body] = fill[body]
        rimc = GOLD_DARK + (GOLD - GOLD_DARK) * gloss[..., None]
        rgb[rim] = rimc[rim]
        rgb[shine] = WHITE
        # light from the top: brighten the upper part of each body a little
        inner = mask & ~rim & ~shine
        rgb[inner] = rgb[inner] + (255 - rgb[inner]) * (0.18 * gloss[inner] ** 2)[:, None]

    # drop shadow under everything
    allm = disk_dilate(ring | bolt, OUTLINE * ss)
    shadow = Image.fromarray((allm * 150).astype(np.uint8)).filter(ImageFilter.GaussianBlur(8 * ss))
    shadow = np.roll(np.asarray(shadow, float) / 255, (10 * ss, 5 * ss), (0, 1))
    rgb[:] = np.array([10, 20, 50])
    alpha = shadow.copy()
    for name in names:
        layer(pieces[name], tex[name], INK[name])
    by = np.clip((y - 262) / 510, 0, 1)
    bfill = BOLT_FILL + (BOLT_SHADE - BOLT_FILL) * by[..., None]
    layer(bolt, bfill, BOLT_LINE)
    img = np.dstack([rgb, alpha * 255]).clip(0, 255).astype(np.uint8)
    # themed-icon silhouette: the three pieces, cut back around the bolt so the slash stays readable
    pieces_all = pieces["fire"] | pieces["water"] | pieces["grass"]
    mono = (pieces_all & ~disk_dilate(bolt, OUTLINE * ss)) | bolt
    mono_img = np.zeros((n, n, 4), np.uint8)
    mono_img[..., :3] = 255
    mono_img[..., 3] = mono * 255
    return (Image.fromarray(img, "RGBA").resize((WORK, WORK), Image.LANCZOS),
            Image.fromarray(mono_img, "RGBA").resize((WORK, WORK), Image.LANCZOS))


def placed(z, size, height):
    """The zero scaled so the ring is `height` px tall, centred on a transparent size x size square."""
    scale = height / (2 * RYO + 2 * OUTLINE)
    full = round(WORK * scale)
    small = z.resize((full, full), Image.LANCZOS)
    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    canvas.alpha_composite(small, ((size - full) // 2, (size - full) // 2))
    return canvas


def main():
    z, mono = zero()
    if "--preview" in sys.argv:
        z.save(sys.argv[sys.argv.index("--preview") + 1])
        return
    # macOS: 1024 px with the system margin; the tile spans 100..924
    app = Image.open(ROOT / "tools/macos/AppIconSky.png").convert("RGBA")
    app = Image.alpha_composite(app, placed(z, 1024, 660))
    app.save(ROOT / "tools/macos/AppIcon.png")

    # the tile without the margin: AppImage / launcher picture and the Windows .ico
    tile = app.crop((100, 100, 924, 924)).resize((256, 256), Image.LANCZOS)
    tile.save(ROOT / "tools/launcher/assets/plethron.png")
    tile.save(ROOT / "tools/launcher/assets/plethron.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])

    # Android: adaptive foreground (the zero inside the 66 dp safe zone of 108 dp) and the plain icon for old versions
    for density, layer_px, plain_px in (("mdpi", 108, 48), ("hdpi", 162, 72), ("xhdpi", 216, 96), ("xxhdpi", 324, 144),
                                        ("xxxhdpi", 432, 192)):
        d = RES / f"mipmap-{density}"
        placed(z, layer_px, round(layer_px * 0.6)).save(d / "ic_launcher_foreground.png")
        placed(mono, layer_px, round(layer_px * 0.6)).save(d / "ic_launcher_monochrome.png")
        plain = Image.open(d / "ic_launcher_background.png").convert("RGBA").resize((plain_px, plain_px), Image.LANCZOS)
        plain = Image.alpha_composite(plain, placed(z, plain_px, round(plain_px * 0.84)))
        mask = Image.new("L", plain.size, 0)
        ImageDraw.Draw(mask).rounded_rectangle((0, 0, plain_px - 1, plain_px - 1), radius=plain_px // 5, fill=255)
        plain.putalpha(mask)
        plain.save(d / "ic_launcher.png")
    print("wrote the macOS, Windows, launcher and Android icons")


if __name__ == "__main__":
    main()
