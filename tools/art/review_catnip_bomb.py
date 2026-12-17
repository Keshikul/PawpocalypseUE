"""B2 (playtest 2026-12-16, note 3: "the catnip bomb is way too strong and it also needs vfx"): the Catnip Bomb's look, a
review sheet. The designer chose A, 2026-12-17: "Leaf burst is best but make the outer outline a more natural color". Row A
draws the look as built (tools/art/fx_look.py BOMB_*, which Realm/PawFxLook.h is generated from): its ring a dark olive,
its leaves smooth-edged; B and C stay the drafts they were.

Rows: today's look (`Realm/PawVfx.cpp`: a translucent green burst the size of the radius and 16 green shards), then three
drafts in the Sticker Box look (flat colour, one ink edge, no glow), each as five frames from the kill (0.00 to 0.50 s),
around a bomb on the Neighborhood Park's floor (the demo's last biome). The bomb reaches `catnip_bomb_radius` (240
units) from the kill; enemies inside it die. Below: each look at its loudest frame on four floors, and the reach on the
whole field (about 1440 x 1080 units beside the dock at 1920 x 1080).

  A  Leaf burst: a cream flash, a yellow ring with ink edges that runs out to the reach and stops there, catnip leaves
     thrown to the edge, a light green wash over what it hits.
  B  Stamp: a yellow starburst sticker at the kill, a dashed ink ring at the reach from the first frame, a few leaves.
  C  Cloud: catnip-green puffs with ink edges that fill the reach and shrink away.

Sizes are the game's (the cat 175 units, a common enemy 64.4); the cells show the field at 0.55.

Usage:  py tools/art/review_catnip_bomb.py        -> build/review/catnip_bomb.png
"""
from __future__ import annotations

import csv
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

import fx_look as FX

ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / "SourceArt" / "png" / "atlas"
FONTS = ROOT / "SourceArt" / "fonts"
OUT = ROOT.parent / "build" / "review" / "catnip_bomb.png"


def hexc(h: str, a: int = 255) -> tuple:
    h = h.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), a)


INK = hexc("#2A2131")          # STICKER ink
CARD = hexc("#FFF8EB")         # STICKER card (the sheet)
MUTED = hexc("#6E6276")        # STICKER muted
YELLOW = hexc("#FFC83D")       # STICKER yellow
RIM = hexc("#FFFDF6")          # STICKER rim (the flash)
LEAF = hexc("#6BD48C")         # STICKER_CREATURES rainbow3: a catnip leaf
LEAF_DARK = hexc("#4E9A2E")    # STICKER good: the leaf's vein
PUFF = hexc("#AEDC84")         # STICKER green (light)
TODAY_BURST = (140, 255, 115)  # FColorG(0.55, 1.0, 0.45): today's burst
TODAY_SHARD = (115, 242, 97)   # FColorG(0.45, 0.95, 0.38): today's shards
FLOORS = {                     # PcBackdropTones: each biome's base floor
    "Backyard": (154, 207, 108),
    "Neighborhood Park": (124, 196, 106),
    "Sewers": (111, 143, 136),
    "Mythic Realm": (199, 166, 238),
}
R = 240.0                      # catnip_bomb_radius
CAT_PX, ENEMY_PX = 175.0, 64.4
SCALE = 0.55                   # cell pixels per field unit
SS = 3                         # supersampling
FRAMES = (0.0, 0.06, 0.15, 0.30, 0.50)
PEAK = 0.15


def font(name: str, size: int):
    try:
        return ImageFont.truetype(str(FONTS / name), size)
    except OSError:
        return ImageFont.load_default()


def cells() -> dict:
    page = Image.open(ATLAS / "field_0.png").convert("RGBA")
    out = {}
    with open(ATLAS / "field.csv", encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            x, y, w, h = (int(r[k]) for k in ("x", "y", "w", "h"))
            out[r["id"]] = page.crop((x, y, x + w, y + h))
    return out


def ease_out(x: float) -> float:
    x = min(max(x, 0.0), 1.0)
    return 1.0 - (1.0 - x) ** 3


def fade(t: float, start: float, end: float) -> float:
    """1 before start, 0 after end, linear between."""
    if t <= start:
        return 1.0
    if t >= end:
        return 0.0
    return 1.0 - (t - start) / (end - start)


class Canvas:
    """A cell: field units in, supersampled pixels out; the bomb at the cell's centre."""

    def __init__(self, size_units: float, floor: tuple):
        self.px = int(size_units * SCALE)
        self.k = SCALE * SS
        self.c = size_units / 2.0
        self.img = Image.new("RGBA", (self.px * SS, self.px * SS), floor + (255,))

    def p(self, x: float, y: float) -> tuple:
        return ((self.c + x) * self.k, (self.c + y) * self.k)

    def layer(self) -> tuple:
        lay = Image.new("RGBA", self.img.size, (0, 0, 0, 0))
        return lay, ImageDraw.Draw(lay)

    def put(self, lay: Image.Image, alpha: float = 1.0) -> None:
        if alpha < 1.0:
            a = lay.getchannel("A").point(lambda v: int(v * max(alpha, 0.0)))
            lay.putalpha(a)
        self.img.alpha_composite(lay)

    def circle(self, d: ImageDraw.ImageDraw, x, y, r, fill=None, outline=None, width=0.0):
        (cx, cy), rr = self.p(x, y), r * self.k
        d.ellipse((cx - rr, cy - rr, cx + rr, cy + rr), fill=fill, outline=outline,
                  width=max(int(round(width * self.k)), 0) if outline else 0)

    def ring(self, d, r, core: float, edge: float, colour, ink=INK):
        """A ring of `core` units with `edge` ink lines either side, centred on r."""
        if edge > 0:
            self.circle(d, 0, 0, r + core / 2 + edge, outline=ink, width=core + 2 * edge)
        self.circle(d, 0, 0, r + core / 2, outline=colour, width=core)

    def sprite(self, im: Image.Image, x: float, y: float, h: float, alpha: float = 1.0) -> None:
        s = int(h * self.k)
        sp = im.resize((s, s), Image.LANCZOS)
        if alpha < 1.0:
            sp.putalpha(sp.getchannel("A").point(lambda v: int(v * alpha)))
        cx, cy = self.p(x, y)
        self.img.alpha_composite(sp, (int(cx - s / 2), int(cy - s / 2)))

    def done(self) -> Image.Image:
        return self.img.resize((self.px, self.px), Image.LANCZOS)


def leaf_poly(cx, cy, length, angle) -> list:
    """A catnip leaf: an ovate blade with a toothed edge, pointed tip, in field units."""
    pts = []
    n = 40
    for i in range(n + 1):
        u = i / n                               # 0 at the stalk, 1 at the tip, along one side
        w = 0.42 * math.sin(math.pi * u) ** 0.8 * (1.0 - 0.35 * u)
        tooth = 0.05 * (1 if (i % 4) < 2 else -1) * math.sin(math.pi * u)
        pts.append((u * length, (w + tooth) * length))
    pts += [(x, -y) for x, y in reversed(pts)]
    ca, sa = math.cos(angle), math.sin(angle)
    return [(cx + x * ca - y * sa, cy + x * sa + y * ca) for x, y in pts]


def draw_leaf(cv: Canvas, d, cx, cy, length, angle, alpha=1.0):
    poly = [cv.p(x, y) for x, y in leaf_poly(cx - length * 0.5 * math.cos(angle), cy - length * 0.5 * math.sin(angle),
                                            length, angle)]
    a = int(255 * alpha)
    d.polygon(poly, fill=LEAF[:3] + (a,), outline=INK[:3] + (a,), width=max(int(2.4 * cv.k), 1))
    x0, y0 = cv.p(cx - length * 0.42 * math.cos(angle), cy - length * 0.42 * math.sin(angle))
    x1, y1 = cv.p(cx + length * 0.38 * math.cos(angle), cy + length * 0.38 * math.sin(angle))
    d.line((x0, y0, x1, y1), fill=LEAF_DARK[:3] + (a,), width=max(int(2.0 * cv.k), 1))


def star_poly(cv: Canvas, r_out, r_in, points, turn=0.0) -> list:
    out = []
    for i in range(points * 2):
        r = r_out if i % 2 == 0 else r_in
        a = turn + math.pi * i / points
        out.append(cv.p(r * math.cos(a), r * math.sin(a)))
    return out


# --- the scene: a few enemies inside and outside the reach, the cat close by ------------------------------------------

def scene(seed: int = 7) -> list:
    rnd = random.Random(seed)
    out = []
    for i in range(14):
        a = rnd.uniform(0, 2 * math.pi)
        dist = rnd.uniform(40, 220) if i < 9 else rnd.uniform(275, 380)
        out.append((dist * math.cos(a), dist * math.sin(a) * 0.9))
    return out


ENEMIES = scene()
CAT_AT = (-120.0, 170.0)


def creatures(cv: Canvas, art: dict, enemy: str, t: float, killed: bool) -> None:
    for x, y in ENEMIES:
        inside = math.hypot(x, y) <= R
        if inside and killed and t >= 0.06:
            continue
        cv.sprite(art[enemy], x, y, ENEMY_PX)
    cv.sprite(art["player_cat_stage_2"], CAT_AT[0], CAT_AT[1], CAT_PX)


# --- the looks -----------------------------------------------------------------------------------------------------

def look_today(cv: Canvas, t: float, under: bool) -> None:
    if under:
        return
    lay, d = cv.layer()
    k = ease_out(t / 0.45)
    a = 0.95 * fade(t, 0.0, 0.45)
    if a > 0:
        cv.circle(d, 0, 0, max(R * k, 6), fill=TODAY_BURST + (int(255 * a * 0.55),))
    rnd = random.Random(3)
    for i in range(16):
        ang = 2 * math.pi * i / 16 + rnd.uniform(-0.15, 0.15)
        dist = R * 1.6 * ease_out(t / 0.6)
        sa = fade(t, 0.2, 0.6)
        if sa > 0 and t > 0:
            x, y = dist * math.cos(ang), dist * math.sin(ang)
            cv.circle(d, x, y, 11 * 0.5, fill=TODAY_SHARD + (int(242 * sa),))
    cv.put(lay)


def draw_leaf_built(cv: Canvas, d, cx, cy, angle, alpha=1.0):
    """The leaf as the game draws it (fx_look.bomb_leaf_outline: smooth-edged, BOMB_LEAF_PX long)."""
    L = FX.BOMB_LEAF_PX
    ca, sa = math.cos(angle), math.sin(angle)
    poly = [cv.p(cx + (x * ca - y * sa) * L, cy + (x * sa + y * ca) * L) for x, y in FX.bomb_leaf_outline()]
    a = int(255 * alpha)
    d.polygon(poly, fill=hexc(FX.BOMB_LEAF)[:3] + (a,), outline=INK[:3] + (a,), width=max(int(FX.BOMB_LEAF_INK * cv.k), 1))
    x0, y0 = cv.p(cx - L * 0.42 * ca, cy - L * 0.42 * sa)
    x1, y1 = cv.p(cx + L * 0.38 * ca, cy + L * 0.38 * sa)
    d.line((x0, y0, x1, y1), fill=hexc(FX.BOMB_LEAF_VEIN)[:3] + (a,), width=max(int(FX.BOMB_LEAF_VEIN_PX * cv.k), 1))


def look_a(cv: Canvas, t: float, under: bool, ring: tuple = None) -> None:
    """A as built: Realm/PawVfx.cpp's CatnipBomb, from the same fx_look values (ring: another colour for its ring)."""
    if under:  # the light wash over what it hits, on the ground
        a = FX.BOMB_WASH_ALPHA * fade(t, *FX.BOMB_WASH_FADE) * min(1.0, t / FX.BOMB_WASH_IN_SEC)
        if a > 0:
            lay, d = cv.layer()
            cv.circle(d, 0, 0, max(R * ease_out(t / FX.BOMB_WASH_GROW_SEC), 1), fill=hexc(FX.BOMB_WASH)[:3] + (int(255 * a),))
            cv.put(lay)
        return
    lay, d = cv.layer()
    fa = fade(t, 0.0, FX.BOMB_FLASH_SEC)
    if fa > 0:  # the flash
        cv.circle(d, 0, 0, R * (FX.BOMB_FLASH_FROM + FX.BOMB_FLASH_GROW * ease_out(t / FX.BOMB_FLASH_SEC)),
                  fill=hexc(FX.BOMB_FLASH)[:3] + (int(255 * fa),), outline=INK[:3] + (int(255 * fa),), width=FX.BOMB_FLASH_INK)
    cv.put(lay)
    lay, d = cv.layer()
    outer = R * (FX.BOMB_RING_FROM + (1.0 - FX.BOMB_RING_FROM) * ease_out(t / FX.BOMB_RING_GROW_SEC))
    ra = fade(t, *FX.BOMB_RING_FADE)
    if ra > 0:  # its outer ink edge on `outer`
        cv.ring(d, outer - FX.BOMB_RING_INK - FX.BOMB_RING_WIDTH / 2, FX.BOMB_RING_WIDTH, FX.BOMB_RING_INK,
                ring or hexc(FX.BOMB_RING))
    cv.put(lay, ra)
    lay, d = cv.layer()
    rnd = random.Random(11)
    inner = R - FX.BOMB_LEAF_PX * 0.5 - FX.BOMB_LEAF_INK
    for i in range(FX.BOMB_LEAVES):
        ang = 2 * math.pi * i / FX.BOMB_LEAVES + rnd.uniform(-0.2, 0.2)
        dist = inner * rnd.uniform(*FX.BOMB_LEAF_REACH) * ease_out(t / FX.BOMB_LEAF_THROW_SEC)
        la = fade(t, *FX.BOMB_LEAF_FADE)
        if la > 0 and t > 0:
            draw_leaf_built(cv, d, dist * math.cos(ang), dist * math.sin(ang),
                            ang + t * FX.BOMB_LEAF_SPIN * (1 if i % 2 else -1), la)
    cv.put(lay)


def look_b(cv: Canvas, t: float, under: bool) -> None:
    if under:
        a = 0.20 * fade(t, 0.25, 0.45)
        lay, d = cv.layer()
        cv.circle(d, 0, 0, R, fill=RIM[:3] + (int(255 * a),))
        cv.put(lay)
        return
    lay, d = cv.layer()
    da = fade(t, 0.20, 0.45)
    if da > 0:  # the dashed reach, from the first frame
        (cx, cy), rr = cv.p(0, 0), R * cv.k
        w = int(5 * cv.k)
        for i in range(28):
            a0 = 360.0 * i / 28
            d.arc((cx - rr, cy - rr, cx + rr, cy + rr), a0, a0 + 360.0 / 28 * 0.55, fill=INK[:3] + (int(255 * da),), width=w)
    cv.put(lay)
    lay, d = cv.layer()
    pop = 0.6 + 0.55 * ease_out(t / 0.07) - 0.15 * ease_out((t - 0.07) / 0.08) if t > 0 else 0.6
    sa = fade(t, 0.30, 0.45)
    if sa > 0:
        out = R * 0.42 * pop
        d.polygon(star_poly(cv, out, out * 0.62, 10, 0.2), fill=YELLOW[:3] + (int(255 * sa),),
                  outline=INK[:3] + (int(255 * sa),), width=int(4 * cv.k))
        d.polygon(star_poly(cv, out * 0.55, out * 0.36, 10, 0.2 + math.pi / 10), fill=RIM[:3] + (int(255 * sa),))
    cv.put(lay)
    lay, d = cv.layer()
    rnd = random.Random(5)
    for i in range(7):
        ang = 2 * math.pi * i / 7 + rnd.uniform(-0.3, 0.3)
        dist = R * rnd.uniform(0.55, 0.9) * ease_out(t / 0.3)
        la = fade(t, 0.30, 0.50)
        if la > 0 and t > 0.03:
            draw_leaf(cv, d, dist * math.cos(ang), dist * math.sin(ang), 32, ang + t * 8, la)
    cv.put(lay)


PUFFS = [(0, 0, 0.42)] + [(0.55 * math.cos(2 * math.pi * i / 7 + 0.3), 0.55 * math.sin(2 * math.pi * i / 7 + 0.3), 0.40)
                          for i in range(7)]


def look_c(cv: Canvas, t: float, under: bool) -> None:
    if under:
        return
    lay, d = cv.layer()
    grow = ease_out(t / 0.15) if t > 0 else 0.15
    shrink = 1.0 if t < 0.28 else max(0.0, 1.0 - (t - 0.28) / 0.25)
    a = fade(t, 0.30, 0.52)
    if a > 0:
        for i, (px, py, pr) in enumerate(PUFFS):
            rr = R * pr * grow * (0.5 + 0.5 * shrink)
            off = 1.0 if i == 0 else grow
            cv.circle(d, px * R * off, py * R * off, rr + 3, fill=INK[:3] + (255,))
        for i, (px, py, pr) in enumerate(PUFFS):
            rr = R * pr * grow * (0.5 + 0.5 * shrink)
            off = 1.0 if i == 0 else grow
            cv.circle(d, px * R * off, py * R * off, rr, fill=PUFF[:3] + (255,))
        for i, (px, py, pr) in enumerate(PUFFS):  # a lighter cap on each puff: flat, a sticker's two tones
            rr = R * pr * grow * (0.5 + 0.5 * shrink)
            off = 1.0 if i == 0 else grow
            cv.circle(d, px * R * off - rr * 0.18, py * R * off - rr * 0.22, rr * 0.55, fill=(206, 236, 176, 255))
    cv.put(lay, a)


LOOKS = [
    ("Today", "a translucent green burst the size of the reach, 16 green shards", look_today),
    ("A  Leaf burst", "CHOSEN: cream flash, a dark olive ring that stops at the reach, leaves thrown inside it", look_a),
    ("A  as drafted", "the same with the draft's yellow ring, for comparison",
     lambda cv, t, under: look_a(cv, t, under, ring=YELLOW)),
    ("B  Stamp", "a yellow starburst at the kill, a dashed ink ring at the reach", look_b),
    ("C  Cloud", "green puffs with ink edges fill the reach, then shrink away", look_c),
]


def frame(art: dict, look, t: float, floor: tuple, enemy: str, size_units: float = 640.0) -> Image.Image:
    cv = Canvas(size_units, floor)
    look(cv, t, True)
    creatures(cv, art, enemy, t, killed=True)
    look(cv, t, False)
    return cv.done()


def whole_field(floor: tuple) -> Image.Image:
    W, H, k = 1440, 1080, 0.26
    img = Image.new("RGBA", (int(W * k), int(H * k)), floor + (255,))
    d = ImageDraw.Draw(img)
    cx, cy, rr = 0.45 * W * k, 0.5 * H * k, R * k
    d.ellipse((cx - rr, cy - rr, cx + rr, cy + rr), outline=INK, width=3)
    d.ellipse((cx - 3, cy - 3, cx + 3, cy + 3), fill=INK)
    d.rectangle((0, 0, img.width - 1, img.height - 1), outline=INK, width=2)
    return img


def main() -> int:
    art = cells()
    head, small, tiny = font("Nunito-Black.ttf", 26), font("Nunito-Bold.ttf", 17), font("Nunito-Bold.ttf", 15)
    park = FLOORS["Neighborhood Park"]
    rows = [[frame(art, fn, t, park, "enemy_park_rat") for t in FRAMES] for _, _, fn in LOOKS]
    cw = rows[0][0].width
    gap, left, top = 14, 20, 120
    row_h = cw + 56
    floors_cw = 200
    floor_block_h = 64 + len(FLOORS) * (floors_cw + 30)
    W = left * 2 + len(FRAMES) * (cw + gap)
    H = top + len(LOOKS) * row_h + 40 + floor_block_h + 30
    sheet = Image.new("RGBA", (W, H), CARD)
    d = ImageDraw.Draw(sheet)
    d.text((left, 18), "B2, the Catnip Bomb's look: A chosen (2026-12-17), its ring a natural colour; B and C drafts",
           fill=INK, font=head)
    d.text((left, 56), "Five frames from the kill, on the Neighborhood Park's floor. The bomb reaches 240 units; the "
                       "enemies inside it die. The cat (175) and enemies (64.4) at the game's sizes, the field at 0.55.",
           fill=MUTED, font=small)
    for i, t in enumerate(FRAMES):
        d.text((left + i * (cw + gap), top - 26), f"{t:.2f} s", fill=MUTED, font=small)
    for r, ((name, what, _), frames) in enumerate(zip(LOOKS, rows)):
        y = top + r * row_h
        d.text((left, y), name, fill=INK, font=font("Nunito-Black.ttf", 20))
        d.text((left + 190, y + 3), what, fill=MUTED, font=tiny)
        for i, im in enumerate(frames):
            x = left + i * (cw + gap)
            sheet.alpha_composite(im, (x, y + 30))
            d.rectangle((x, y + 30, x + cw - 1, y + 30 + cw - 1), outline=INK, width=2)
    y0 = top + len(LOOKS) * row_h + 20
    d.text((left, y0), f"Each look at {PEAK:.2f} s on four floors (does it read on green?), and the reach on the whole "
                       "field (1440 x 1080 units at 1920 x 1080):", fill=INK, font=font("Nunito-Black.ttf", 20))
    enemy_of = {"Backyard": "enemy_backyard_mouse", "Neighborhood Park": "enemy_park_rat", "Sewers": "enemy_sewer_rat",
                "Mythic Realm": "enemy_mythic_imp"}
    for fi, (fname, fl) in enumerate(FLOORS.items()):
        y = y0 + 64 + fi * (floors_cw + 30)
        d.text((left, y + floors_cw // 2 - 10), fname, fill=MUTED, font=small)
        for li, (lname, _, fn) in enumerate(LOOKS):
            im = frame(art, fn, PEAK, fl, enemy_of[fname]).resize((floors_cw, floors_cw), Image.LANCZOS)
            x = left + 190 + li * (floors_cw + gap)
            sheet.alpha_composite(im, (x, y))
            d.rectangle((x, y, x + floors_cw - 1, y + floors_cw - 1), outline=INK, width=2)
            if fi == 0:
                d.text((x, y - 22), lname, fill=INK, font=tiny)
    wf = whole_field(park)
    wx = left + 190 + len(LOOKS) * (floors_cw + gap) + 30
    sheet.alpha_composite(wf, (wx, y0 + 64))
    d.text((wx, y0 + 64 + wf.height + 8), "The reach on the field: a third of its width", fill=MUTED, font=tiny)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    sheet.convert("RGB").save(OUT)
    print(OUT)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
