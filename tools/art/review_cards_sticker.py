"""The card pictures in Sticker Box, for the designer's yes or no per card: build/review/cards_sticker.png.

Every card of the game (the 28 of Data/CardData.csv, by the game's groups, and the three pictures the art has with no row)
as a numbered cell: today's picture (SourceArt/png/icons/card_<id>.png) and the Sticker Box draft
(tools/art/sticker_cards.py), both on the card's own art panel (the group's colour 55 % of the way to white, PawUiConstants
CardArtTint), with the card's English name (ST_Data.csv), its id and its line. Nothing here is in the game.

    py tools/art/review_cards_sticker.py            # the sheet + build/review/cards_sticker_src/card_<id>.png and .svg
    py tools/art/review_cards_sticker.py --small    # also cards_sticker_src/_small.png: every draft at 96 px (a legibility check)
"""
from __future__ import annotations

import csv
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
import palette as PAL  # noqa: E402
import sticker_cards as K  # noqa: E402
from sticker_draw import mix  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
TODAY = ROOT / "SourceArt" / "png" / "icons"
FONTS = ROOT / "SourceArt" / "fonts"
STRINGS = ROOT / "Content" / "Pawpocalypse" / "Localization" / "Strings"
OUT = ROOT.parent / "build" / "review" / "cards_sticker.png"
SRC = OUT.parent / "cards_sticker_src"

INK = PAL.STICKER["ink"]
PAPER = PAL.STICKER["card"]
RAISED = PAL.STICKER["raised"]
MUTED = PAL.STICKER["muted"]
SHEET = "#F6EEDE"          # the review sheets' cream (review_signatures.py)

# The group's band colour (PawCardPickScreen.cpp FlavourColour) and the name the player reads (ST_UI PICK_flavour_*).
BAND = {
    "POUNCE": (PAL.UI["card_pounce"], "PICK_flavour_pounce"),
    "FORTUNE": (PAL.UI["card_deck"], "PICK_flavour_fortune"),
    "SWARM": (PAL.UI["card_swarm"], "PICK_flavour_swarm"),
    "AURA": (PAL.UI["card_aura"], "PICK_flavour_aura"),
    "DECK": (PAL.header("grey"), "PICK_flavour_deck"),
    "KITTEN": (PAL.UI["tab_upgrades"], "PICK_flavour_kitten"),
    "ZONE": (PAL.header("slate"), "PICK_flavour_zone"),
    "NO ROW": (PAL.STICKER["off"], None),
}
ART_TINT = 0.55            # PawUiConstants CardArtTint
SS = 4                     # the rasteriser's supersampling


def rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) + (255,)


def font(size, black=False):
    try:
        return ImageFont.truetype(str(FONTS / ("Nunito-Black.ttf" if black else "Nunito-Bold.ttf")), size)
    except OSError:
        return ImageFont.truetype("arialbd.ttf", size)


# ---- the drawings' parts (sticker_draw's kinds) as pixels ------------------------------------------------------------
def _stroke(d, pts, width, colour, closed):
    if width <= 0:
        return
    seq = list(pts) + ([pts[0]] if closed else [])
    d.line(seq, fill=colour, width=max(1, int(round(width))), joint="curve")
    r = width / 2
    for x, y in pts:
        d.ellipse((x - r, y - r, x + r, y + r), fill=colour)


def render(card_id, px):
    """A draft as an RGBA image, px square (flat fills, centred strokes with round joins, as the SVG draws them)."""
    placed, _k = K.parts(card_id)
    f = px * SS / 128.0
    im = Image.new("RGBA", (px * SS, px * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    ink = rgb(INK)
    for p in placed:
        if p["k"] == "line":
            _stroke(d, [(x * f, y * f) for x, y in p["pts"]], p["w"] * f, rgb(p["fill"]), False)
            continue
        sw = p["sw"] * f if p.get("s") else 0.0
        if p["k"] == "ell":
            cx, cy, rx, ry = p["cx"] * f, p["cy"] * f, p["rx"] * f, p["ry"] * f
            if sw:
                d.ellipse((cx - rx - sw / 2, cy - ry - sw / 2, cx + rx + sw / 2, cy + ry + sw / 2), fill=ink)
                rx, ry = rx - sw / 2, ry - sw / 2
            if rx > 0 and ry > 0:
                d.ellipse((cx - rx, cy - ry, cx + rx, cy + ry), fill=rgb(p["fill"]))
        elif p["k"] == "rect":
            cx, cy, w, h, r = p["cx"] * f, p["cy"] * f, p["w"] * f, p["h"] * f, p["r"] * f
            if sw:
                d.rounded_rectangle((cx - w / 2 - sw / 2, cy - h / 2 - sw / 2, cx + w / 2 + sw / 2, cy + h / 2 + sw / 2),
                                    radius=r + sw / 2, fill=ink)
                w, h, r = w - sw, h - sw, max(0.0, r - sw / 2)
            d.rounded_rectangle((cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2), radius=r, fill=rgb(p["fill"]))
        else:
            pts = [(x * f, y * f) for x, y in p["pts"]]
            d.polygon(pts, fill=rgb(p["fill"]))
            _stroke(d, pts, sw, ink, True)
    return im.resize((px, px), Image.LANCZOS)


# ---- the game's words --------------------------------------------------------------------------------------------------
def table(name):
    with open(STRINGS / name, encoding="utf-8", newline="") as f:
        return {r[0]: r[1] for r in csv.reader(f) if len(r) > 1}


def wrap(d, text, f, width):
    lines, line = [], ""
    for word in text.split():
        trial = (line + " " + word).strip()
        if d.textlength(trial, font=f) <= width or not line:
            line = trial
        else:
            lines.append(line)
            line = word
    return lines + [line]


# ---- the sheet ---------------------------------------------------------------------------------------------------------
ART = 128                  # a picture, px (the game shows 104)
PANEL = 148                # its art panel
CELL_W, CELL_H = 2 * PANEL + 16 + 26, 346
LEFT, TOP, GAP = 124, 104, 14


def panel(d, x, y, tint):
    d.rounded_rectangle((x, y, x + PANEL, y + PANEL), radius=12, fill=rgb(tint), outline=rgb(INK), width=3)


def main() -> int:
    data, ui = table("ST_Data.csv"), table("ST_UI.csv")
    SRC.mkdir(parents=True, exist_ok=True)
    over = {i: K.overflow(i) for i in K.CARDS if K.overflow(i) > 0}
    if over:
        print("OUTSIDE THE BOX:", over)
    W = LEFT + 4 * (CELL_W + GAP) + 16
    H = TOP + len(K.GROUPS) * (CELL_H + GAP) + 46
    sheet = Image.new("RGBA", (W, H), rgb(SHEET))
    d = ImageDraw.Draw(sheet)
    d.text((20, 14), "Card pictures in Sticker Box: 31 drafts for a yes or no each", fill=rgb(INK), font=font(34, True))
    d.text((20, 60), "In every cell: LEFT today's picture, RIGHT the Sticker Box draft, on the card's own art panel. "
                     "Shown at 128 px (the game shows 104 px). Nothing here is in the game.", fill=rgb(INK), font=font(18))
    n = 0
    small = []
    for g, (group, ids) in enumerate(K.GROUPS):
        band, key = BAND[group]
        tint = mix(band, "#FFFFFF", ART_TINT)
        y = TOP + g * (CELL_H + GAP)
        d.rounded_rectangle((14, y, LEFT - 10, y + CELL_H), radius=12, fill=rgb(band), outline=rgb(INK), width=3)
        title = ui.get(key, "") if key else "NO CARD"
        d.text((24, y + 12), title, fill=rgb(INK), font=font(19 if key else 15, True))
        note = ("flavour\n" + group) if key else "a picture,\nno row in\nCardData"
        d.multiline_text((24, y + 42), note, fill=rgb(INK), font=font(14), spacing=2)
        for j, cid in enumerate(ids):
            n += 1
            x = LEFT + j * (CELL_W + GAP)
            d.rounded_rectangle((x, y, x + CELL_W, y + CELL_H), radius=14, fill=rgb(PAPER), outline=rgb(INK), width=3)
            d.ellipse((x + 10, y + 10, x + 46, y + 46), fill=rgb(INK))
            d.text((x + 28, y + 28), str(n), fill=rgb(PAPER), font=font(19, True), anchor="mm")
            d.text((x + 56, y + 14), "today", fill=rgb(MUTED), font=font(15))
            d.text((x + 13 + PANEL + 16 + 4, y + 14), "Sticker Box draft", fill=rgb(INK), font=font(15, True))
            px0, py0 = x + 13, y + 52
            panel(d, px0, py0, tint)
            panel(d, px0 + PANEL + 16, py0, tint)
            old = Image.open(TODAY / ("card_%s.png" % cid)).convert("RGBA").resize((ART, ART), Image.LANCZOS)
            new = render(cid, ART)
            off = (PANEL - ART) // 2
            sheet.alpha_composite(old, (px0 + off, py0 + off))
            sheet.alpha_composite(new, (px0 + PANEL + 16 + off, py0 + off))
            new.save(SRC / ("card_%s.png" % cid))
            (SRC / ("card_%s.svg" % cid)).write_text(K.svg(cid), encoding="utf-8", newline="\n")
            small.append((cid, tint))
            ty = py0 + PANEL + 8
            name = data.get("CARD_%s_name" % cid, cid.replace("_", " ").title())
            d.text((x + 14, ty), name, fill=rgb(INK), font=font(22, True))
            d.text((x + 14, ty + 29), "id: " + cid, fill=rgb(INK), font=font(15))
            line = data.get("CARD_%s_desc" % cid, "(no card text: not in Data/CardData.csv)")
            shows = "Shows: " + K.WHY[cid] + "."
            f15 = font(14)
            yy = ty + 52
            for text, col in ((line, MUTED), (shows, INK)):
                for ln in wrap(d, text, f15, CELL_W - 28)[:2]:
                    d.text((x + 14, yy), ln, fill=rgb(col), font=f15)
                    yy += 17
    d.text((20, H - 36), "Grey line: what the card does ({v}, {c}: its numbers). Dark line: what the draft shows. "
                         "Drafts: tools/art/sticker_cards.py; the files: build/review/cards_sticker_src/.",
           fill=rgb(INK), font=font(16))
    sheet.convert("RGB").save(OUT)
    print(OUT, sheet.size, "%d cards" % n)

    if "--small" in sys.argv:
        s = 96
        strip = Image.new("RGBA", (8 * (s + 8) + 8, 4 * (s + 8) + 8), rgb(SHEET))
        for i, (cid, tint) in enumerate(small):
            x, y = 8 + (i % 8) * (s + 8), 8 + (i // 8) * (s + 8)
            ImageDraw.Draw(strip).rectangle((x, y, x + s, y + s), fill=rgb(tint))
            strip.alpha_composite(render(cid, s), (x, y))
        strip.convert("RGB").save(SRC / "_small.png")
        print(SRC / "_small.png")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
