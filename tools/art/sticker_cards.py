"""The 31 card pictures in Sticker Box (approved by the designer 2026-12-14: build_art.py writes them over the
grammar's cards, SourceArt/svg/cards/card_<id>.svg).

Each card id -> one drawing function, in the UI concept's kit grammar (tools/art/sticker_draw.py's P, C, E, R, T, G, RING;
the kit's icons recorded in tools/art/sticker_cast.py; the colours of palette.STICKER_CREATURES and mix() of them), after
the drafts of tools/art/concept_cards.js (the approved direction, its conventions kept: Catnip is the HUD's leaf, the aura
is the gold ring, damage is the red scratches, the cat is its paw). Each draws in the kit's box, +-20 round (0, 0), at the
icon line (2.6, no rim), flat fills.

What this adds to the drafts:
  * an enemy on a card panics (huge mismatched eyes, an o mouth, no drop): mouse_head();
  * a kitten on a card schemes (crossed pinprick pupils, brows down, a fang grin): kitten_head();
  * "the aura shrinks" is the approved Aura Radius icon's arrows turned inward (Close Quarters, Feral Focus);
  * the three pictures the game's art has with no row in Data/CardData.csv (hoarders, understudy, ricochet).

CARDS: id -> function. WHY: id -> what the picture shows. svg(id) / parts(id): the drawing as the game's file would be.
py tools/art/review_cards_sticker.py draws the review sheet (build/review/cards_sticker.png).
"""
from __future__ import annotations

import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import sticker_cast as SC  # noqa: E402
import sticker_draw as SD  # noqa: E402
from sticker_draw import C, E, G, ICON_LW, INK, NO, P, R, RING, T, at, mix, r2, star4  # noqa: E402
import palette as PAL  # noqa: E402

c = PAL.STICKER_CREATURES
PAPER = c["uiPaper"]
WHITE = c["uiWhite"]
FACE_LW = 1.7          # a small face's eye line (the cast's eyeLW at the icon line, for heads drawn under scale 1)
BOX = 50.0             # the kit's box with its outlines: 50 units across fill the 128 px file (every card at ONE scale,
                       # so every card has the same line)


# ---- shapes the cards share --------------------------------------------------------------------------------------
def starN(n, ro, ri, cx=0.0, cy=0.0):
    """The UI concept's starN(): an n-pointed burst."""
    d = ""
    for i in range(2 * n):
        a = -math.pi / 2 + i * math.pi / n
        rr = ri if i % 2 else ro
        d += ("L" if i else "M") + "%s %s " % (r2(cx + rr * math.cos(a)), r2(cy + rr * math.sin(a)))
    return d + "Z"


def paw(x, y, s, rot=0.0, fur=None):
    """The kit's paw (the cat's, grey), or a kitten's in its fur. A paw drawn small takes a finer line (as the cast's
    small hard parts do), so its toes stay fur and not four ink dots."""
    def fig():
        f = fur or c["catFur"]
        o = {"lw": max(1.3, r2(ICON_LW * min(1.0, s * 1.25)))}
        E(0, 7, 10.5, 8.5, f, o)
        C(-11.5, -4, 4.8, f, o)
        C(-4.5, -11, 4.8, f, o)
        C(4.5, -11, 4.8, f, o)
        C(11.5, -4, 4.8, f, o)
        E(0, 8, 5.5, 4, c["pink"], NO)
    G(x, y, s, rot, fig)


def leaf(x, y, s, rot=0.0):
    G(x, y, s, rot, SC.icon_leaf)


def flame(x, y, s):
    P("M%s %s C %s %s, %s %s, %s %s C %s %s, %s %s, %s %s Z" % (x, y - 14 * s, x + 10 * s, y - 4 * s, x + 9 * s, y + 8 * s,
                                                              x, y + 8 * s, x - 9 * s, y + 8 * s, x - 10 * s, y - 4 * s,
                                                              x, y - 14 * s), c["rainbow1"])
    P("M%s %s C %s %s, %s %s, %s %s C %s %s, %s %s, %s %s Z" % (x, y - 5 * s, x + 4 * s, y, x + 4 * s, y + 6 * s, x, y + 6 * s,
                                                              x - 4 * s, y + 6 * s, x - 4 * s, y, x, y - 5 * s),
      c["rainbow2"], NO)


def crater(y):
    E(0, y, 17, 6.5, c["grip"])
    E(0, y - 1, 10, 3.5, mix(c["grip"], INK, 0.45), NO)


def bomb(x, y, r):
    T("M%s %s C %s %s, %s %s, %s %s" % (x + r * 0.6, y - r * 0.75, x + r, y - r * 1.4, x + r * 1.4, y - r * 1.2,
                                        x + r * 1.5, y - r * 1.55), 2.4, c["grip"])
    C(x, y, r, c["wheel"])
    C(x - r * 0.35, y - r * 0.35, r * 0.25, mix(c["wheel"], WHITE, 0.24), NO)
    P(star4(r2(x + r * 1.55), r2(y - r * 1.6), 4.5), c["horn"], {"lw": 1.6})


def clock(x, y, r):
    C(x, y, r, PAPER)
    T("M%s %s L%s %s" % (x, y, x, y - r * 0.62), 2.4, "INK")
    T("M%s %s L%s %s" % (x, y, x + r * 0.45, y + r * 0.25), 2.4, "INK")
    C(x, y, 1.8, "INK")


def card(x, y, rot, s=1.0, fill=None, mark=None):
    """A level-up card: card stock with its picture well; mark() draws on it."""
    def fig():
        R(-8, -11, 16, 22, 3.5, fill or PAPER)
        R(-5, -8, 10, 9, 2, mix(fill or PAPER, WHITE, 0.5) if fill else c["uiPaper2"], NO)
        if mark:
            mark()
    G(x, y, s, rot, fig)


def reroll(x, y, r):
    """A reroll: three quarters of a turn, clockwise, its head at the top."""
    T("M%s %s A%s %s 0 1 1 %s %s" % (x + r, y, r, r, x, y - r), 3, c["rainbow3"])
    P("M%s %s L%s %s L%s %s Z" % (x - 1, y - r - 5.5, x + 7, y - r, x - 1, y - r + 5.5), c["rainbow3"])


def snail(x, y, s):
    P("M%s %s C %s %s, %s %s, %s %s L%s %s C %s %s, %s %s, %s %s Z"
      % (x - 16 * s, y + 7 * s, x - 18 * s, y, x - 12 * s, y - 2 * s, x - 10 * s, y + 2 * s, x + 14 * s, y + 2 * s,
         x + 18 * s, y + 2 * s, x + 18 * s, y + 8 * s, x + 14 * s, y + 8 * s), c["mouseBelly"])
    T("M%s %s L%s %s" % (x - 13 * s, y, x - 15 * s, y - 6 * s), 1.8, "INK")
    T("M%s %s L%s %s" % (x - 11 * s, y, x - 10 * s, y - 6 * s), 1.8, "INK")
    sx, sy, r = x + 3 * s, y - 3 * s, 9 * s
    C(sx, sy, r, c["kitten"])
    T("M%s %s C %s %s, %s %s, %s %s C %s %s, %s %s, %s %s C %s %s, %s %s, %s %s"
      % (sx, sy, sx + r * 0.45, sy - r * 0.1, sx + r * 0.35, sy + r * 0.5, sx - r * 0.05, sy + r * 0.45,
         sx - r * 0.6, sy + r * 0.4, sx - r * 0.6, sy - r * 0.45, sx, sy - r * 0.55,
         sx + r * 0.7, sy - r * 0.6, sx + r * 0.8, sy + r * 0.25, sx + r * 0.55, sy + r * 0.6), 2, c["kittenStripe"], NO)


def crown(x, y, s):
    P("M%s %s L%s %s L%s %s L%s %s L%s %s L%s %s L%s %s Z"
      % (x - 9 * s, y + 4 * s, x - 10 * s, y - 6 * s, x - 4 * s, y - 1 * s, x, y - 8 * s, x + 4 * s, y - 1 * s,
         x + 10 * s, y - 6 * s, x + 9 * s, y + 4 * s), c["crown"])
    C(x, y + 1 * s, 1.6 * s, c["plume"], NO)


def dots(pts):
    for x, y in pts:
        C(x, y, 1.6, "INK")


def squeeze(r, ys=True):
    """Ink arrows pointing IN at (0, 0) from r out: the approved Aura Radius icon's arrows, turned (the aura shrinks)."""
    P("M%s -5 L%s 0 L%s 5 Z" % (-r - 7, -r, -r - 7), "INK")
    P("M%s -5 L%s 0 L%s 5 Z" % (r + 7, r, r + 7), "INK")
    if ys:
        P("M-5 %s L0 %s L5 %s Z" % (-r - 7, -r, -r - 7), "INK")
        P("M-5 %s L0 %s L5 %s Z" % (r + 7, r, r + 7), "INK")


def puddle(x, y, s):
    """A Rainbow Poop puddle (the draft's: the rainbow's bands, the outer one outlined)."""
    def fig():
        E(0, 0, 18, 7, c["rainbow5"])
        E(0, -1, 14, 5, c["rainbow4"], NO)
        E(0, -2, 10, 3.5, c["rainbow3"], NO)
        E(0, -3, 6, 2, c["rainbow2"], NO)
    G(x, y, s, 0, fig)


def arrow(x, y, rot, col):
    def fig():
        T("M-5 0 L0 0", 2.6, col)
        P("M-1 -4.6 L6.5 0 L-1 4.6 Z", col)
    G(x, y, 1, rot, fig)


# ---- the faces -----------------------------------------------------------------------------------------------------
def mouse_head(x, y, s, fur=None, belly=None, face=True, rot=0.0):
    """An enemy's head, panicking: huge eyes of two sizes looking two ways, an o mouth. No drop (designer, 2026-11-17)."""
    fur = fur or c["mouseFur"]
    belly = belly or c["mouseBelly"]

    def fig():
        C(-10, -8, 7, fur)
        C(10, -8, 7, fur)
        if face:
            C(-10, -8, 3.2, c["pink"], NO)
            C(10, -8, 3.2, c["pink"], NO)
        E(0, 4, 14.5, 12, fur)
        if not face:
            return
        E(0, 10, 7.5, 5, belly, NO)
        C(-6, 0.5, 5.6, c["eye"], {"lw": FACE_LW})
        C(5.8, -0.5, 4.1, c["eye"], {"lw": FACE_LW})
        C(-7.6, 1.8, 1.9, "INK")
        C(6.9, -1.9, 1.4, "INK")
        C(0, 6.6, 1.5, c["pink"], NO)
        E(0, 11.2, 2.1, 2.7, "INK")
    G(x, y, s, rot, fig)


def kitten_head(x, y, s, fur=None, belly=None, stripe=None):
    """A kitten's head, scheming as the cat does: crossed pinprick pupils, brows down, a fang grin. Never cute."""
    fur = fur or c["kitten"]
    belly = belly or c["kittenBelly"]
    stripe = stripe or c["kittenStripe"]

    def fig():
        P("M-13 -2 L-12.5 -19 L-3 -9 Z", fur)
        P("M13 -2 L12.5 -19 L3 -9 Z", fur)
        P("M-11 -6 L-10.8 -14 L-6 -9 Z", c["pink"], NO)
        P("M11 -6 L10.8 -14 L6 -9 Z", c["pink"], NO)
        E(0, 3, 14.5, 11.5, fur)
        T("M-2.6 -7.2 L-2.6 -4.8", 1.6, stripe, NO)
        T("M0 -7.6 L0 -4.6", 1.6, stripe, NO)
        T("M2.6 -7.2 L2.6 -4.8", 1.6, stripe, NO)
        E(0, 8.6, 7.5, 4.6, belly, NO)
        C(-5.8, 2, 4.3, c["eye"], {"lw": FACE_LW})
        C(5.8, 2, 4.3, c["eye"], {"lw": FACE_LW})
        C(-4.3, 2.7, 1.25, "INK")
        C(4.3, 2.7, 1.25, "INK")
        T("M-11.5 -4.2 L-2.2 -0.4", 2.3, "INK")
        T("M11.5 -4.2 L2.2 -0.4", 2.3, "INK")
        T("M-5.5 8.2 Q0 12.4 5.5 8.2", 1.5, "INK")
        P("M-3.4 9.6 L-2.2 12.9 L-1 10.5 Z", c["eye"], {"lw": 1.0})
    G(x, y, s, 0, fig)


def gold_kitten(x, y, s):
    kitten_head(x, y, s, c["gold"], c["goldBelly"], mix(c["gold"], c["grip"], 0.45))


def sparkle(x, y, r):
    P(star4(x, y, r), WHITE, {"lw": 1.5})


# ---- the cards -------------------------------------------------------------------------------------------------------
# POUNCE
def bloodlust():
    with at(-3, 3, 1, 0):          # the approved Pounce Cooldown icon's clock
        C(0, 0, 15, PAPER)
        P("M0 0 L0 -11.5 A11.5 11.5 0 1 1 -10.9 -3.6 Z", c["uiYellow"], NO)
        T("M0 0 L0 -10", 2.4, "INK")
        T("M0 0 L6.5 3.5", 2.4, "INK")
        C(0, 0, 2.2, "INK")
    G(12, -10, 0.62, 0, SC.skill_claws)   # a kill (the red scratches) takes a bite out of it


def chain_pounce():
    paw(-14, 13, 0.46)
    paw(-1, 2, 0.58)
    paw(12, -12, 0.7)


def feral_focus():
    crater(12)
    flame(0, 2, 1.1)
    with at(0, -2, 1, 0):
        squeeze(15, ys=False)


def scorched_landing():
    crater(11)
    flame(-13, 4, 0.5)
    flame(13, 4, 0.5)
    paw(0, -5, 0.78)


# FORTUNE
def bounty():
    mouse_head(-5, 3, 0.9)
    leaf(12, 9, 0.62, -20)
    leaf(13, -9, 0.42, 15)
    sparkle(-19, -16, 4.5)


def compound_interest():
    leaf(-13, 11, 0.46, -30)
    leaf(-7, 3, 0.6, -10)
    leaf(-2, -7, 0.74, 10)
    T("M15 9 L15 -12", 3, c["rainbow3"])
    P("M9 -9 L15 -18 L21 -9 Z", c["rainbow3"])


def hoarder():
    leaf(-9, -9, 0.46, -35)
    leaf(1, -13, 0.5, 5)
    leaf(10, -8, 0.44, 40)
    R(-17, 1, 34, 17, 3, c["grip"])
    P("M-17 1 C -17 -11, 17 -11, 17 1 Z", mix(c["grip"], WHITE, 0.15))
    R(-3, -2, 6, 8, 1.5, c["gold"])


def scavenger():
    P("M-13 -6 C -16 4, -14 16, 0 16 C 14 16, 16 4, 13 -6 C 8 -9, -8 -9, -13 -6 Z", c["clump"])
    P("M-8 -8 C -11 -14, -6 -17, 0 -14 C 6 -17, 11 -14, 8 -8 Z", c["clump"])
    T("M-8 -8 C -4 -10.5, 4 -10.5, 8 -8", 2.4, c["grip"])
    leaf(0, 5, 0.46)


# SWARM
def catnip_bomb():
    bomb(-2, 5, 13)
    leaf(-2, 6, 0.44)


def gold_rush():
    mouse_head(-10, -4, 0.62, c["gold"], c["goldBelly"])
    mouse_head(4, 6, 0.88, c["gold"], c["goldBelly"])
    sparkle(17, -14, 5.5)
    sparkle(-19, 13, 3.5)


def notoriety():
    mouse_head(-4, 5, 0.95)
    P(starN(8, 9.5, 5.5, 13, -11), c["plusRed"])
    T("M13 -15.5 L13 -11", 2.4, WHITE, NO)
    C(13, -7.2, 1.3, WHITE, NO)


def stampede():
    bomb(3, 7, 10.5)
    leaf(3, 8, 0.36)
    T("M-20 -3 L-10 -3", 2.6, "INK")
    T("M-22 5 L-12 5", 2.6, "INK")
    T("M-19 13 L-9 13", 2.6, "INK")


# AURA
def close_quarters():
    RING(0, 0, 10.5, 10.5, 3.5, c["halo"])
    P(starN(8, 7, 3.6), c["rainbow0"], {"lw": 1.8})
    squeeze(16)


def ember_trail():
    flame(-18, -11, 0.4)
    flame(-10, -2, 0.55)
    flame(-1, 7, 0.7)
    RING(11, 8, 9, 9, 3, c["halo"])


def rigor():
    RING(0, 5, 19.5, 9.5, 2.6, c["halo"])
    snail(0, 0, 1.05)


def thunderclap():
    RING(0, 0, 17, 17, 3.5, c["halo"])
    G(0, 0, 0.85, 0, SC.icon_bolt)


# DECK
def dilated():
    card(-10, 5, -14, 1.1, c["rainbow4"])
    card(10, 5, 14, 1.1, c["rainbow3"])
    E(0, -5, 15, 9, WHITE)
    C(0, -5, 6, c["rainbow4"])
    C(0, -5, 2.8, "INK")


def fixation():
    card(-8, -3, -12, 1.3)
    card(6, 0, 7, 1.5, None, lambda: paw(0, 0, 0.4))   # the cat's own print: a card it already has
    G(-12, 12, 0.62, 0, SC.icon_lock)


def not_that_one():
    card(0, 0, 0, 1.45)
    T("M-12 -14 L12 14", 4, c["plusRed"])
    T("M12 -14 L-12 14", 4, c["plusRed"])


def spite():
    card(-10, 5, -16, 1.15)
    card(0, 3, 0, 1.15)
    card(10, 5, 16, 1.15)
    reroll(0, -2, 10)


# KITTEN
def giblets():
    P(starN(10, 15, 7.5, 9, -7), c["rainbow1"])
    P(starN(8, 7, 3.5, 9, -7), c["rainbow2"], NO)
    C(-17, -14, 2.2, c["plusRed"], {"lw": 1.6})
    C(21, 9, 2.6, c["plusRed"], {"lw": 1.6})
    kitten_head(-5, 8, 0.82)


def gilded_kitten():
    gold_kitten(0, 6, 0.98)
    crown(0, -14, 0.82)
    sparkle(-19, -8, 4.5)
    sparkle(20, 0, 3.8)
    sparkle(16, -17, 2.8)


def lone_hunter():
    gold_kitten(-7, 6, 0.8)
    crown(-7, -11, 0.68)
    paw(13, 14, 0.27, 25, c["kitten"])
    paw(18, 3, 0.23, 25, c["kitten"])
    paw(20, -7, 0.19, 25, c["kitten"])


def peer_pressure():
    paw(0, -12, 0.6)
    kitten_head(-11, 9, 0.62)
    kitten_head(11, 9, 0.62)


# ZONE
def hot_borders():
    R(-17, -14, 34, 29, 5, PAL.STICKER_GROUNDS["tier_1_backyard"][0])
    mouse_head(0, 1, 0.62)
    flame(-17, -11, 0.44)
    flame(17, -11, 0.44)
    flame(-17, 17, 0.44)
    flame(17, 17, 0.44)


def lingering_rainbow():
    puddle(-1, 9, 1.05)
    clock(10, -9, 8.5)


def rainbow_trail():
    puddle(-9, 13, 0.7)
    puddle(4, 3, 0.5)
    puddle(11, -5, 0.34)
    paw(14, -15, 0.42, 25)


def slow_burn():
    flame(-4, -8, 0.8)
    mouse_head(-4, 8, 0.85)
    clock(14, -10, 7.5)


# The three pictures with no row in Data/CardData.csv (make_sweet_art.py: "the three missing cards")
def hoarders():
    T("M-22 9 L-14 9", 2.6, "INK")
    T("M-20 16 L-12 16", 2.6, "INK")
    mouse_head(3, 13, 0.56)
    kitten_head(0, -5, 0.86)


def understudy():
    mouse_head(4, -4, 1.05, c["goldBelly"], face=False)
    kitten_head(-4, 8, 0.8)


def ricochet():
    arrow(11, -14, -38, c["rainbow0"])
    arrow(15, 1, 0, c["rainbow0"])
    arrow(11, 16, 38, c["rainbow0"])
    P(starN(8, 11, 6, -11, 1), c["rainbow0"])
    P(starN(8, 5, 2.6, -11, 1), c["rainbow2"], NO)


# The game's groups (Data/CardData.csv "flavour"), in the drafts' order; then the three without a row.
GROUPS = [
    ("POUNCE", ["bloodlust", "chain_pounce", "feral_focus", "scorched_landing"]),
    ("FORTUNE", ["bounty", "compound_interest", "hoarder", "scavenger"]),
    ("SWARM", ["catnip_bomb", "gold_rush", "notoriety", "stampede"]),
    ("AURA", ["close_quarters", "ember_trail", "rigor", "thunderclap"]),
    ("DECK", ["dilated", "fixation", "not_that_one", "spite"]),
    ("KITTEN", ["giblets", "gilded_kitten", "lone_hunter", "peer_pressure"]),
    ("ZONE", ["hot_borders", "lingering_rainbow", "rainbow_trail", "slow_burn"]),
    ("NO ROW", ["hoarders", "understudy", "ricochet"]),
]

CARDS = {
    "bloodlust": bloodlust, "chain_pounce": chain_pounce, "feral_focus": feral_focus, "scorched_landing": scorched_landing,
    "bounty": bounty, "compound_interest": compound_interest, "hoarder": hoarder, "scavenger": scavenger,
    "catnip_bomb": catnip_bomb, "gold_rush": gold_rush, "notoriety": notoriety, "stampede": stampede,
    "close_quarters": close_quarters, "ember_trail": ember_trail, "rigor": rigor, "thunderclap": thunderclap,
    "dilated": dilated, "fixation": fixation, "not_that_one": not_that_one, "spite": spite,
    "giblets": giblets, "gilded_kitten": gilded_kitten, "lone_hunter": lone_hunter, "peer_pressure": peer_pressure,
    "hot_borders": hot_borders, "lingering_rainbow": lingering_rainbow, "rainbow_trail": rainbow_trail, "slow_burn": slow_burn,
    "hoarders": hoarders, "understudy": understudy, "ricochet": ricochet,
}

WHY = {
    "bloodlust": "the Pounce cooldown clock, red scratches (a kill) biting into it",
    "chain_pounce": "three paw prints landing one after another, each bigger: Pounce jumps on",
    "feral_focus": "a big fire in the crater, arrows squeezing in: the aura shrinks",
    "scorched_landing": "the paw landing in a burning crater",
    "bounty": "a panicking enemy with a sparkle (a signature) and Catnip leaves",
    "compound_interest": "Catnip leaves stacking up, a green arrow rising",
    "hoarder": "a chest stuffed with Catnip",
    "scavenger": "a tied sack of Catnip: what the escaped enemies left",
    "catnip_bomb": "a lit bomb with a Catnip leaf",
    "gold_rush": "two golden enemies, sparkling: they turn up more",
    "notoriety": "an enemy under a red alert star: signatures turn up more",
    "stampede": "the Catnip bomb with speed lines: enemies run faster",
    "close_quarters": "the gold aura ring squeezed small by four arrows, a burst inside",
    "ember_trail": "the aura ring with flames trailing off behind it",
    "rigor": "a snail inside the aura ring: enemies crawl",
    "thunderclap": "the aura ring with a bolt through it",
    "dilated": "a wide eye over the cards: see more",
    "fixation": "a card with the cat's paw print on it, and a lock: only cards you own",
    "not_that_one": "a card struck out in red",
    "spite": "a hand of three cards and a green reroll arrow",
    "giblets": "a scheming kitten in front of a burst with bits flying",
    "gilded_kitten": "a gold kitten with a crown, sparkling",
    "lone_hunter": "the gold crowned kitten alone, the others' paw prints walking off",
    "peer_pressure": "the cat's paw coming down, two kittens pouncing with it",
    "hot_borders": "the field with its corners on fire, an enemy inside",
    "lingering_rainbow": "a rainbow puddle and a clock: it stays longer",
    "rainbow_trail": "a trail of rainbow puddles behind the paw",
    "slow_burn": "an enemy with its head on fire and a clock: it keeps burning",
    "hoarders": "a kitten with a panicking enemy in its jaws, hauling it off",
    "understudy": "a kitten in front of a signature enemy's pale gold shape",
    "ricochet": "a burst with three arrows leaving it",
}

assert set(CARDS) == set(WHY) == {i for _g, ids in GROUPS for i in ids} and len(CARDS) == 31


def parts(card_id):
    """The drawing in the 128 box: every card at the same scale (BOX units across), the icon line, no rim."""
    k = SD.SIZE / BOX
    return SD.fit(SD.draw(CARDS[card_id], ICON_LW), (k, SD.SIZE / 2, SD.SIZE / 2))


def svg(card_id, px=SD.SIZE):
    """The game's file as it would be written (SourceArt/svg/cards/card_<id>.svg) on a yes."""
    placed, k = parts(card_id)
    return SD.to_svg(placed, px, k, rim=0.0, ink=ICON_LW)


def overflow(card_id):
    """How far (128-box px) the drawing leaves the box; 0 = inside."""
    placed, _k = parts(card_id)
    x0, y0, x1, y1 = SD.extent(placed, 0.0)
    return max(0.0, -x0, -y0, x1 - SD.SIZE, y1 - SD.SIZE)


def write(cards_dir) -> None:
    """The approved pictures over the grammar's files of the same names (build_art.py, after make_sweet_art)."""
    d = pathlib.Path(cards_dir)
    for card_id in CARDS:
        target = d / ("card_%s.svg" % card_id)
        if not target.exists():
            sys.exit("sticker_cards: the grammar wrote no %s to draw over" % target)
        target.write_text(svg(card_id), encoding="utf-8", newline="\n")
    print("  sticker_cards: %d card pictures (Sticker Box)" % len(CARDS))
