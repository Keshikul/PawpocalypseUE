"""Writes Source/Pawpocalypse/Realm/PawFxLook.h: the field effects' look from tools/art (restyle D3, tools/art/fx_look.py).

  - the aura's lift and ring, the crit colour: sRGB floats (FPawFxCanvas takes Godot Colors), from tools/art/palette.py;
  - the strike paw: ui_cursor_paw_closed's drawing (tools/art/make_sweet_art.py _cursor_paw), shape by shape in its draw
    order, ellipses tessellated, in the drawing's 128-unit box; a stroked shape is its fill then an ink outline
    (sweet_shapes.to_svg draws stroke INK at STROKE). FPawFxCanvas draws convex polygons, and every shape here is one.
  - since D18 (Sticker Box): the strike's white arc and its ink slashes, the ground zones, Thunderclap's detonation,
    Rainbow Poop's swirl and ring (2026-12-05) and the Catnip Bomb's leaf burst (B2, 2026-12-17): each section of
    PawFxLook.h names its source in tools/art/fx_look.py.

When the cursor is redrawn (R6), re-run this and the strike paw follows.

    py tools/gen_fx_look.py [--check]
"""
import argparse
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools" / "art"))
import fx_look as FX  # noqa: E402
import make_sweet_art as ART  # noqa: E402
import palette as PAL  # noqa: E402
import sweet_shapes as S  # noqa: E402

OUT = ROOT / "Source" / "Pawpocalypse" / "Realm" / "PawFxLook.h"
ELLIPSE_POINTS = 24


def rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def godot(h, a=1.0):
    r, g, b = rgb(h)
    return "FLinearColor(%.6ff, %.6ff, %.6ff, %.6ff)" % (r / 255.0, g / 255.0, b / 255.0, a)


def outline(p):
    if p["k"] == "ell":
        return [(p["cx"] + p["rx"] * math.cos(2 * math.pi * i / ELLIPSE_POINTS),
                 p["cy"] + p["ry"] * math.sin(2 * math.pi * i / ELLIPSE_POINTS)) for i in range(ELLIPSE_POINTS)]
    if p["k"] == "tri":
        return list(p["pts"])
    raise SystemExit("the strike paw holds a %r shape; PawFxLook draws ellipses and triangles only" % p["k"])


def ellipse_pts(cx, cy, rx, ry, n=32):
    return [(cx + rx * math.cos(2 * math.pi * i / n), cy + ry * math.sin(2 * math.pi * i / n)) for i in range(n)]


def grown(pts, d, steps=4):
    """A convex polygon grown by d: each edge moved out by d, each corner rounded (steps segments)."""
    n = len(pts)
    area = sum(pts[i][0] * pts[(i + 1) % n][1] - pts[(i + 1) % n][0] * pts[i][1] for i in range(n))
    sign = 1.0 if area > 0 else -1.0

    def out_angle(a, b):   # the outward normal of edge a -> b, as an angle
        return math.atan2(-sign * (b[0] - a[0]), sign * (b[1] - a[1]))

    out = []
    for i in range(n):
        a0 = out_angle(pts[i - 1], pts[i])
        a1 = out_angle(pts[i], pts[(i + 1) % n])
        while a1 - a0 > math.pi:
            a1 -= 2 * math.pi
        while a0 - a1 > math.pi:
            a1 += 2 * math.pi
        for k in range(steps + 1):
            a = a0 + (a1 - a0) * k / steps
            out.append((pts[i][0] + d * math.cos(a), pts[i][1] + d * math.sin(a)))
    return out


def poop():
    """The Rainbow Poop's swirl (fx_look.POOP_*) as filled convex polygons in draw order, in field px about its foot: every
    shape's rim first, then every shape's ink (one die-cut rim and one outline round the whole), then tier by tier from
    the bottom a thin seam of ink and its fill, so each tier lies on the one below it."""
    k = FX.POOP_PX / S.SIZE
    ink, rim = FX.POOP_INK_PX / k, FX.POOP_RIM_PX / k
    shapes = [(FX.RAINBOW[i], ("ell", t)) for i, t in enumerate(FX.POOP_TIERS)]
    shapes.append((FX.RAINBOW[5], ("poly", FX.POOP_CURL)))

    def pts(shape, d):
        kind, v = shape
        if kind == "ell":
            cx, cy, rx, ry = v
            return ellipse_pts(cx, cy, rx + d, ry + d)
        return grown(list(v), d) if d > 0 else list(v)

    seam = FX.POOP_SEAM_PX / k
    layers = [(FX.POOP_RIM, pts(s, ink + rim)) for _, s in shapes]
    layers += [(S.INK, pts(s, ink)) for _, s in shapes]
    for i, (colour, s) in enumerate(shapes):
        if i > 0:
            layers.append((S.INK, pts(s, seam)))
        layers.append((colour, pts(s, 0.0)))
    return [(c, [((x - S.SIZE / 2) * k, (y - FX.POOP_GROUND_Y) * k) for x, y in ps]) for c, ps in layers]


def convex(pts):
    """True when the closed outline turns the same way at every corner (none straight back)."""
    n, sign = len(pts), 0
    for i in range(n):
        (ax, ay), (bx, by), (cx, cy) = pts[i], pts[(i + 1) % n], pts[(i + 2) % n]
        cross = (bx - ax) * (cy - by) - (by - ay) * (cx - bx)
        if abs(cross) < 1e-12:
            continue
        s = 1 if cross > 0 else -1
        if sign and s != sign:
            return False
        sign = s
    return True


def bomb_lines():
    leaf = FX.bomb_leaf_outline()
    if not convex(leaf):
        raise SystemExit("fx_look.bomb_leaf_outline is not convex: PawVfx fans it from its centre")
    L = []
    L.append("\t// The Catnip Bomb (B2; the designer chose draft A 2026-12-17: \"Leaf burst is best but make the outer outline a more")
    L.append("\t// natural color\"): a flash, a dark olive ring whose outer ink edge stops on the reach, leaves thrown to inside it, a")
    L.append("\t// wash on the ground. Times in seconds from the kill; a fade's pair is (from, to).")
    L.append("\tinline const FLinearColor BombFlash = %s;" % godot(FX.BOMB_FLASH))
    L.append("\tinline const FLinearColor BombRing = %s;" % godot(FX.BOMB_RING))
    L.append("\tinline const FLinearColor BombLeaf = %s;" % godot(FX.BOMB_LEAF))
    L.append("\tinline const FLinearColor BombLeafVein = %s;" % godot(FX.BOMB_LEAF_VEIN))
    L.append("\tinline const FLinearColor BombWash = %s;" % godot(FX.BOMB_WASH, FX.BOMB_WASH_ALPHA))
    for name, key in (("BombSec", "BOMB_SEC"), ("BombFlashFrom", "BOMB_FLASH_FROM"), ("BombFlashGrow", "BOMB_FLASH_GROW"),
                      ("BombFlashSec", "BOMB_FLASH_SEC"), ("BombFlashInk", "BOMB_FLASH_INK"), ("BombRingFrom", "BOMB_RING_FROM"),
                      ("BombRingGrowSec", "BOMB_RING_GROW_SEC"), ("BombRingWidth", "BOMB_RING_WIDTH"),
                      ("BombRingInk", "BOMB_RING_INK"), ("BombLeafPx", "BOMB_LEAF_PX"), ("BombLeafInk", "BOMB_LEAF_INK"),
                      ("BombLeafVeinPx", "BOMB_LEAF_VEIN_PX"), ("BombLeafThrowSec", "BOMB_LEAF_THROW_SEC"),
                      ("BombLeafSpin", "BOMB_LEAF_SPIN"), ("BombWashInSec", "BOMB_WASH_IN_SEC"),
                      ("BombWashGrowSec", "BOMB_WASH_GROW_SEC")):
        L.append("\tinline constexpr double %s = %.3f;" % (name, getattr(FX, key)))
    for name, key in (("BombRingFade", "BOMB_RING_FADE"), ("BombLeafReach", "BOMB_LEAF_REACH"),
                      ("BombLeafFade", "BOMB_LEAF_FADE"), ("BombWashFade", "BOMB_WASH_FADE")):
        L.append("\tinline constexpr double %s[2] = { %.3f, %.3f };" % ((name,) + tuple(getattr(FX, key))))
    L.append("\tinline constexpr int32 BombLeaves = %d;" % FX.BOMB_LEAVES)
    L.append("\t// The leaf: a convex blade one unit long along +x, centred on (0, 0) (the stalk at -0.5, the tip at +0.5).")
    L.append("\tinline constexpr double BombLeafPoints[][2] = {")
    for i in range(0, len(leaf), 4):
        L.append("\t\t" + " ".join("{ %.4f, %.4f }," % xy for xy in leaf[i:i + 4]))
    L.append("\t};")
    return L


def render():
    parts = ART._cursor_paw(True)
    points, rows = [], []
    for p in parts:
        pts = outline(p)
        first = len(points)
        points += pts
        rows.append((first, len(pts), p["fill"], False))
        if p.get("s", True):
            rows.append((first, len(pts), S.INK, True))
    L = []
    L.append("#pragma once")
    L.append("")
    L.append("// GENERATED by tools/gen_fx_look.py from tools/art (fx_look.py, palette.py, make_sweet_art.py). Do not edit: change")
    L.append("// the look there, then re-run the generator. The field effects' look (Sticker Box, D18): the concept's yellow aura")
    L.append("// ring, its white strike arc with three ink slashes (D3's clutching paw kept, switched off), crits in Sticker's")
    L.append("// yellow. Colours are Godot Colors (sRGB floats, straight alpha), as FPawFxCanvas takes them.")
    L.append("")
    L.append('#include "CoreMinimal.h"')
    L.append("")
    L.append("namespace PawFxLook")
    L.append("{")
    L.append("\t// The aura: a fill of the concept's yellow whose outer AuraFeather of the radius fades to clear (playtest 2026-11-26,")
    L.append("\t// note 31); a ring only when AuraRingWidth > 0, an ink edge only when AuraInkEdge > 0.")
    L.append("\tinline const FLinearColor AuraLift = %s;" % godot(FX.AURA_LIFT, FX.AURA_LIFT_ALPHA))
    L.append("\tinline constexpr double AuraFeather = %.3f;" % FX.AURA_FEATHER)
    L.append("\tinline const FLinearColor AuraRing = %s;" % godot(FX.AURA_RING, FX.AURA_RING_ALPHA))
    L.append("\tinline constexpr double AuraRingWidth = %.3f;" % FX.AURA_RING_WIDTH)
    L.append("\tinline constexpr double AuraInkEdge = %.3f;" % FX.AURA_INK_EDGE)
    L.append("\tinline constexpr double AuraInkAlpha = %.3f;" % FX.AURA_INK_ALPHA)
    L.append("\t// 2026-12-01 (\"make the aura effect much more visible\"): on the ground, breathing, with a soft wave rolling out.")
    L.append("\tinline constexpr bool AuraOnGround = %s;" % ("true" if FX.AURA_ON_GROUND else "false"))
    L.append("\tinline constexpr double AuraBreathe = %.3f;" % FX.AURA_BREATHE)
    L.append("\tinline constexpr double AuraBreatheHz = %.3f;" % FX.AURA_BREATHE_HZ)
    L.append("\tinline constexpr double AuraRimAlpha = %.3f;" % FX.AURA_RIM_ALPHA)
    L.append("\tinline constexpr double AuraRimAt = %.3f;" % FX.AURA_RIM_AT)
    L.append("\tinline constexpr double AuraRimWidth = %.3f;" % FX.AURA_RIM_WIDTH)
    L.append("\tinline constexpr double AuraRimFeather = %.3f;" % FX.AURA_RIM_FEATHER)
    L.append("\tinline const FLinearColor AuraWave = %s;" % godot(FX.AURA_WAVE, FX.AURA_WAVE_ALPHA))
    L.append("\tinline constexpr double AuraWaveSec = %.3f;" % FX.AURA_WAVE_SEC)
    L.append("\tinline constexpr double AuraWaveFrom = %.3f;" % FX.AURA_WAVE_FROM)
    L.append("\tinline constexpr double AuraWaveWidth = %.3f;" % FX.AURA_WAVE_WIDTH)
    L.append("\tinline constexpr double AuraWaveFeather = %.3f;" % FX.AURA_WAVE_FEATHER)
    L.append("")
    L.append("\t// The ground zones (Ember Trail red: playtest 2026-11-26, note 39).")
    L.append("\tinline const FLinearColor ZoneTrail = %s;" % godot(FX.ZONE_TRAIL))
    L.append("\tinline const FLinearColor ZoneCrater = %s;" % godot(FX.ZONE_CRATER))
    L.append("\tinline const FLinearColor ZoneEcho = %s;" % godot(FX.ZONE_ECHO))
    L.append("")
    L.append("\t// Thunderclap's detonation (playtest 2026-11-26, note 32).")
    L.append("\tinline const FLinearColor PulseRing = %s;" % godot(FX.PULSE_RING))
    L.append("\tinline constexpr double PulseRingWidth = %.3f;" % FX.PULSE_RING_WIDTH)
    L.append("\tinline constexpr double PulseInkEdge = %.3f;" % FX.PULSE_INK_EDGE)
    L.append("\tinline const FLinearColor PulseFlash = %s;" % godot(FX.PULSE_FLASH, FX.PULSE_FLASH_ALPHA))
    L.append("\tinline constexpr double PulseSec = %.3f;" % FX.PULSE_SEC)
    L.append("\tinline constexpr double PulseHold = %.3f;" % FX.PULSE_HOLD)
    L.append("")
    L.append("\t// Crits and earned crits (Godot's pink is the reward colour).")
    L.append("\tinline const FLinearColor Crit = %s;" % godot(FX.CRIT))
    L.append("")
    L.append("\t// The strike paw (S3): ui_cursor_paw_closed's drawing at the arc's tip, toes along the motion.")
    L.append("\t// The strike (D18): the concept's white arc, its claw slashes in ink, no paw unless StrikePaw.")
    L.append("\tinline constexpr bool StrikePaw = %s;" % ("true" if FX.STRIKE_PAW else "false"))
    L.append("\tinline const FLinearColor StrikeArc = %s;" % godot(FX.STRIKE_ARC))
    L.append("\tinline constexpr bool StrikeSlashInk = %s;" % ("true" if FX.STRIKE_SLASH_INK else "false"))
    L.append("\tinline constexpr double StrikePawPx = %.3f;       // the drawing's box in field px" % FX.STRIKE_PAW_PX)
    L.append("\tinline constexpr double StrikePawBox = %.3f;      // the drawing's units" % S.SIZE)
    L.append("\tinline constexpr double StrikePawStroke = %.3f;    // its ink outline, in drawing units" % S.STROKE)
    L.append("\tinline constexpr double StrikeArcTrail = %.3f;     // the arc's length, a share of Godot's" % FX.STRIKE_ARC_TRAIL)
    L.append("\tinline constexpr double StrikePawFadeGain = %.3f;  // the paw's opacity: min(1, the swipe's x this)" % FX.STRIKE_PAW_FADE_GAIN)
    L.append("\t// 2026-12-01 (\"make the basic attack arc much more visible\"): a crescent just outside the cat, over a swoosh.")
    for name, key in (("StrikeArcRadius", "STRIKE_ARC_RADIUS"), ("StrikeArcWidth", "STRIKE_ARC_WIDTH"),
                      ("StrikeArcInk", "STRIKE_ARC_INK"), ("StrikeArcSpan", "STRIKE_ARC_SPAN"), ("StrikeSweep", "STRIKE_SWEEP"),
                      ("StrikeSec", "STRIKE_SEC"), ("StrikeSolid", "STRIKE_SOLID"), ("StrikeSwooshAlpha", "STRIKE_SWOOSH_ALPHA"),
                      ("StrikeSwooshInner", "STRIKE_SWOOSH_INNER"), ("StrikeClawLength", "STRIKE_CLAW_LENGTH"),
                      ("StrikeClawWidth", "STRIKE_CLAW_WIDTH"), ("StrikeClawGap", "STRIKE_CLAW_GAP")):
        L.append("\tinline constexpr double %s = %.3f;" % (name, getattr(FX, key)))
    L.append("")
    L.append("\tstruct FStrikePawPart")
    L.append("\t{")
    L.append("\t\tint32 First;  // into StrikePawPoints")
    L.append("\t\tint32 Count;")
    L.append("\t\tuint8 R, G, B; // sRGB")
    L.append("\t\tbool bOutline; // false: a filled convex polygon; true: its closed ink outline, StrikePawStroke wide")
    L.append("\t};")
    L.append("\tinline constexpr double StrikePawPoints[][2] = {")
    for i in range(0, len(points), 4):
        L.append("\t\t" + " ".join("{ %.4f, %.4f }," % xy for xy in points[i:i + 4]))
    L.append("\t};")
    L.append("\tinline constexpr FStrikePawPart StrikePawParts[] = {")
    for first, count, col, ol in rows:
        r, g, b = rgb(col)
        L.append("\t\t{ %d, %d, %d, %d, %d, %s }," % (first, count, r, g, b, "true" if ol else "false"))
    L.append("\t};")
    L.append("")
    L.append("\t// Rainbow Poop (designer, 2026-12-05): the swirl dropped from under the unicorn's tail, and its rainbow ring.")
    L.append("\tinline const FLinearColor Rainbow[6] = {")
    for h in FX.RAINBOW:
        L.append("\t\t%s," % godot(h))
    L.append("\t};")
    L.append("\tinline constexpr double PoopFromX = %.3f, PoopFromY = %.3f; // shares of the cat's size, toward its back" % FX.POOP_FROM)
    L.append("\tinline constexpr double PoopLandX = %.3f, PoopLandY = %.3f;" % FX.POOP_LAND)
    for name, key in (("PoopFallSec", "POOP_FALL_SEC"), ("PoopFallScale", "POOP_FALL_SCALE"), ("PoopSquash", "POOP_SQUASH"),
                      ("PoopSettleSec", "POOP_SETTLE_SEC"), ("PoopGlintPx", "POOP_GLINT_PX"), ("PoopGlintSec", "POOP_GLINT_SEC"),
                      ("PoopPx", "POOP_PX"), ("RingBandPx", "RING_BAND_PX"), ("RingAlpha", "RING_ALPHA"),
                      ("RingInkPx", "RING_INK_PX"), ("RingFillAlpha", "RING_FILL_ALPHA"), ("RingFlow", "RING_FLOW"),
                      ("RingGrowSec", "RING_GROW_SEC"), ("RingFadeSec", "RING_FADE_SEC")):
        L.append("\tinline constexpr double %s = %.3f;" % (name, getattr(FX, key)))
    L.append("\tinline constexpr int32 PoopGlints = %d;" % FX.POOP_GLINTS)
    L.append("\tinline const FLinearColor PoopGlint = %s;" % godot(FX.POOP_RIM))
    L.append("\tinline const FLinearColor RingInk = %s;" % godot(S.INK))
    shapes = poop()
    flat = [xy for _, ps in shapes for xy in ps]
    L.append("\t// The swirl: filled convex polygons in draw order, field px about its foot (x toward the cat's back, y down).")
    L.append("\tstruct FPoopPart")
    L.append("\t{")
    L.append("\t\tint32 First; // into PoopPoints")
    L.append("\t\tint32 Count;")
    L.append("\t\tuint8 R, G, B; // sRGB")
    L.append("\t};")
    L.append("\tinline constexpr double PoopPoints[][2] = {")
    for i in range(0, len(flat), 4):
        L.append("\t\t" + " ".join("{ %.3f, %.3f }," % xy for xy in flat[i:i + 4]))
    L.append("\t};")
    L.append("\tinline constexpr FPoopPart PoopParts[] = {")
    first = 0
    for col, ps in shapes:
        r, g, b = rgb(col)
        L.append("\t\t{ %d, %d, %d, %d, %d }," % (first, len(ps), r, g, b))
        first += len(ps)
    L.append("\t};")
    L.append("")
    L += bomb_lines()
    L.append("}")
    return "\n".join(L) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    text = render()
    if args.check:
        have = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if have != text:
            print("%s is not what tools/gen_fx_look.py writes: re-run it" % OUT.relative_to(ROOT))
            return 1
        print("PawFxLook.h current")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print("wrote %s" % OUT.relative_to(ROOT))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
