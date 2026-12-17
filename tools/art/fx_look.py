"""The field effects' look, restyle decision D3 (designer, 2026-11-09: "Recommended", on the canvas board "Review: D3, the
aura and the paw strike"; docs/WORKLIST-RESTYLE-2026-11-07.md §2).

  aura   Sticker Box (D18, 2026-11-18): the UI concept's ring, its halo yellow at 85 % over a 16 % fill of the same, 6 px
         (5 at the concept's 1600-wide mock), no ink edge. (D3 had a white lift and a Bone ring on a Plum edge.)
  strike Sticker Box (D18, 2026-11-18): the concept's swipe, a white arc with its ink edge and the three claw slashes in
         ink, at Godot's length; no paw. (D3's S3, the clutching paw riding a shorter arc, can be switched back on:
         STRIKE_PAW.)
  crit   Sticker's yellow (D3: Butter; Godot's pink is the reward colour)

One source for the review sheet (tools/art/review_d3.py) and the game (tools/gen_fx_look.py -> Realm/PawFxLook.h), so what
was approved is what ships. Timing, sizes of the arc and the claws, and when each part shows stay Godot's (vfx_swipe.gd).
"""

import math

import palette as PAL

# The aura (playtest 2026-11-26, note 31: "the aura shouldn't have a huge round outline. just feather is good"): the fill
# alone, its outer AURA_FEATHER of the radius fading to clear; no ring (width 0: not drawn). D18 had a 6 px ring at 85 %.
#
# 2026-12-01 (designer: "Can you make the aura effect much more visible?"): the aura lies on the GROUND now (under the
# creatures, over their shadows), so a stronger fill no longer tints the enemies inside it; its fill 0.18 -> 0.34, breathing,
# and a soft wave rolls from inside it out to its edge, one after another. Still no hard ring (note 31).
AURA_LIFT = PAL.STICKER_CREATURES["halo"]
AURA_LIFT_ALPHA = 0.34
AURA_FEATHER = 0.30          # the share of the radius that fades from AURA_LIFT_ALPHA to clear
AURA_ON_GROUND = True        # under the creatures (the first try drew it over them, behind the cat)
AURA_BREATHE = 0.12          # the fill's alpha rises and falls by this share of itself
AURA_BREATHE_HZ = 0.6
# The base aura (77 px) is smaller than half the cat (87 px): most of a flat fill lies under the cat. So the glow is strongest
# toward its edge, where it shows past the body: a soft band (no line: it fades both ways) whose outer side ends at the radius.
AURA_RIM_ALPHA = 0.36
AURA_RIM_AT = 0.80           # the band's middle, a share of the radius
AURA_RIM_WIDTH = 0.10        # its solid core
AURA_RIM_FEATHER = 0.10      # the soft fade each side
AURA_WAVE = PAL.STICKER_CREATURES["halo"]
AURA_WAVE_ALPHA = 0.60       # a wave's core at its start (it fades as it reaches the edge)
AURA_WAVE_SEC = 1.4          # one wave's journey; the next starts as it ends
AURA_WAVE_FROM = 0.30        # where it starts, a share of the radius
AURA_WAVE_WIDTH = 0.06       # its solid core, a share of the radius
AURA_WAVE_FEATHER = 0.09     # the soft fade each side of the core, a share of the radius
AURA_RING = PAL.STICKER_CREATURES["halo"]
AURA_RING_ALPHA = 0.85
AURA_RING_WIDTH = 0.0        # px; 0: no ring
AURA_INK_EDGE = 0.0          # none: the concept's ring has no ink edge
AURA_INK_ALPHA = 0.0

# The ground zones cards leave (they were the first try's colours, hard-coded in PawVfx). Ember Trail burns red (playtest
# 2026-11-26, note 39: "ember trail is blue. it should be red"); Hammerfall's crater and Anvil Echo keep theirs.
ZONE_TRAIL = PAL.STICKER["badge"]
ZONE_CRATER = "#FF853D"
ZONE_ECHO = "#9EE0F0"

# Thunderclap's detonation (playtest 2026-11-26, note 32: "thunderclap doesn't have a visual effect?": the first try's 4 px
# pale ring faded as it grew and was gone inside the cat). A bold white ring on an ink edge sweeps out to the aura's edge
# and holds its strength for PULSE_HOLD of its life, over a quick flash of the aura's yellow.
PULSE_RING = PAL.STICKER["white"]
PULSE_RING_WIDTH = 10.0      # px
PULSE_INK_EDGE = 3.0         # px each side
PULSE_FLASH = PAL.STICKER_CREATURES["halo"]
PULSE_FLASH_ALPHA = 0.35
PULSE_SEC = 0.45
PULSE_HOLD = 0.6             # the share of its life at full strength

CRIT = PAL.STICKER["yellow"]  # crits and earned crits (an earned crit stays twice as wide, as in Godot)

STRIKE_PAW = False           # D18: the concept's swipe has no paw (D3's paw, drawn when True)
STRIKE_ARC = PAL.STICKER["white"]   # the concept's arc
STRIKE_SLASH_INK = True      # the concept's slashes are ink, with no colour inside
STRIKE_PAW_PX = 46.0         # the drawing's 128-unit box, in field px (the cat is 175)
STRIKE_ARC_TRAIL = 1.0       # the arc's length, a share of Godot's (D3 had 0.6, behind its paw)
STRIKE_PAW_FADE_GAIN = 1.6   # the paw's opacity = min(1, the swipe's fade x this): solid for the first 37 % of the sweep

# 2026-12-01 (designer: "make the basic attack arc much more visible"). Godot's arc ran at 0.88 of the paw's reach (55 px)
# round the cat's centre, inside the 175 px cat, which hid most of it, 9 px wide and faded from its first frame. It now
# sweeps just outside the cat's body as a crescent (thickest in the middle, pointed ends) on its ink edge, over a soft swoosh
# that fills the swept band, longer and slower, solid for most of its life; the claw slashes on the victim are bigger.
STRIKE_ARC_RADIUS = 96.0     # px from the cat's centre at the paw's base reach (Anvil Echo's longer reach draws it wider)
STRIKE_ARC_WIDTH = 16.0      # px at its thickest (a crit 1.5x, an earned crit 2x, as before)
STRIKE_ARC_INK = 4.5         # px each side
STRIKE_ARC_SPAN = 1.9        # radians, the arc's own length (Godot's: 0.85)
STRIKE_SWEEP = 2.4           # radians its leading end travels, centred on the victim (Godot's: 1.55)
STRIKE_SEC = 0.30            # its life (Godot's: 0.24); the cat's swing lasts as long (PawFieldLook.h StrikeAnimSec)
STRIKE_SOLID = 0.45          # the share of its life at full strength before it fades and thins
STRIKE_SWOOSH_ALPHA = 0.32   # the swept band's fill
STRIKE_SWOOSH_INNER = 0.60   # its inner edge, a share of the arc's radius
STRIKE_CLAW_LENGTH = 32.0    # px (Godot's 26)
STRIKE_CLAW_WIDTH = 6.0      # px (Godot's 4.5)
STRIKE_CLAW_GAP = 11.0       # px (Godot's 9)

# Rainbow Poop (designer, 2026-12-05: "a rainbow poop should appear at the end on the horse and the effect ring should have a
# rainbow"). The first try's puddle was five translucent discs of different hues stacked on one another, which mixed to a
# grey disc, under one colour-cycling rim. Now:
#   the poop  the skill picture's soft-serve swirl (make_sweet_art K["rainbow_poop"]) in the unicorn's own rainbow (its mane
#             and tail, sticker_colours rainbow0..5), one tier a colour, a violet curl on top, ink outline and white die-cut
#             rim like every field sticker. It drops from under the unicorn's tail to the ground behind its hind legs, lands
#             with a squash, sits there while the puddle lasts and shrinks away with it.
#   the ring  six solid bands, red outside to violet inside, between two ink lines, at the zone's true radius (the damage
#             reach: centred where the cat stood, as the rules have it); inside, the same six colours as faint rings that
#             flow outward from the centre (rings side by side, never stacked: no grey). It grows out on the drop and fades
#             at the end.
RAINBOW = [PAL.STICKER_CREATURES["rainbow%d" % i] for i in range(6)]    # red, orange, yellow, green, blue, violet
POOP_RIM = "#FFFDF6"         # pack_atlas.RIM_COLOUR: the die-cut rim every field sticker has
POOP_PX = 60.0               # the drawing's 128-unit box in field px (the cat is 175): the swirl about 52 px wide
POOP_INK_PX = 3.2            # its outline round the whole (the rider's is 3.7)
POOP_SEAM_PX = 1.6           # the thinner line where one tier lies on the one below
POOP_RIM_PX = 3.6            # its rim (the rider's is 4.4)
# The swirl in the 128-unit box (y down): five tiers bottom to top, then the curl. The ground is the base tier's bottom.
POOP_TIERS = [(64, 103, 48, 15), (65, 87, 40, 14), (63, 72, 33, 13), (65, 58, 26, 12), (64, 46, 19, 10.5)]
POOP_CURL = [(55, 46), (58, 37), (63, 29), (69, 23), (74, 20), (75, 27), (74, 36), (74, 45)]   # a cone curling right
POOP_GROUND_Y = 118          # the base tier's bottom: the drawing's foot
# Where it comes from and lands, in shares of the cat's 175 px from the cat's centre, toward its back (the art faces left:
# the tail is on the right unless the cat is turned). Measured on player_cat_stage_4..7: the tail's root at (0.24, 0.12),
# the tail reaches x 0.48 in the game, the feet 0.47 (PawFieldLook FeetShare).
POOP_FROM = (0.30, 0.16)     # under the tail's root
POOP_LAND = (0.62, 0.50)     # its foot on the ground clear of the tail (0.46 landed under it: hidden in the take)
POOP_FALL_SEC = 0.24         # the drop (falling under gravity, growing from POOP_FALL_SCALE)
POOP_FALL_SCALE = 0.55
POOP_SQUASH = 0.30           # on landing: this much wider and flatter, springing back over POOP_SETTLE_SEC
POOP_SETTLE_SEC = 0.30
POOP_GLINTS = 3              # white four-point sparkles twinkling round it
POOP_GLINT_PX = 8.0
POOP_GLINT_SEC = 1.2
RING_BAND_PX = 5.0           # each of the six bands
RING_ALPHA = 0.95
RING_INK_PX = 2.5            # an ink line each side of the bands
RING_FILL_ALPHA = 0.14       # the inner rings
RING_FLOW = 0.5              # inner rings a second the colours move outward
RING_GROW_SEC = 0.35         # from nothing to the full radius on the drop (ease out)
RING_FADE_SEC = 0.45         # the last seconds: the ring fades and the poop shrinks away

# The Catnip Bomb (B2; playtest 2026-12-16, note 3: "it also needs vfx"). The designer chose draft A of the review sheet
# (tools/art/review_catnip_bomb.py), 2026-12-17: "Leaf burst is best but make the outer outline a more natural color".
# A cream flash at the kill; a ring that runs out to the bomb's reach and stops there, its outer ink edge on the reach;
# catnip leaves thrown out to just inside it, spinning; a light green wash on the ground over what it hits. The ring was
# the UI's yellow; it is a dark olive now (the bestiary's toadWart): measured against every biome's floor it stands out
# as far as the yellow did (its closest floor, the Turf's, delta E 33; the catnip greens tie with the green floors, 11 to
# 19). Times are seconds from the kill; a pair is (from, to) of a fade from full to clear.
BOMB_SEC = 0.50
BOMB_FLASH = PAL.STICKER["rim"]
BOMB_FLASH_FROM = 0.32       # its radius at the kill, a share of the reach
BOMB_FLASH_GROW = 0.25       # what it grows by (ease out) over BOMB_FLASH_SEC
BOMB_FLASH_SEC = 0.10        # it fades out over the same time
BOMB_FLASH_INK = 3.0         # px, its ink edge
BOMB_RING = PAL.STICKER_CREATURES["toadWart"]
BOMB_RING_FROM = 0.30        # the ring's outer edge at the kill, a share of the reach
BOMB_RING_GROW_SEC = 0.18    # to the reach (ease out)
BOMB_RING_WIDTH = 10.0       # px, its colour
BOMB_RING_INK = 3.0          # px, an ink edge each side; the outer one ends on the reach
BOMB_RING_FADE = (0.28, 0.50)
BOMB_LEAF = PAL.STICKER_CREATURES["rainbow3"]
BOMB_LEAF_VEIN = PAL.STICKER["good"]
BOMB_LEAVES = 12             # at full effects (fewer at a lower effects setting, at least one)
BOMB_LEAF_PX = 38.0          # a leaf's length
BOMB_LEAF_INK = 2.4          # px, its ink outline
BOMB_LEAF_VEIN_PX = 2.0
BOMB_LEAF_REACH = (0.65, 1.0)  # where a leaf lands: a share of the reach less a leaf's half and its ink width (inside the
                               # ring: the ink's mitred tips stand out past the blade by more than half the ink)
BOMB_LEAF_THROW_SEC = 0.32   # to where it lands (ease out)
BOMB_LEAF_SPIN = 9.0         # radians a second, every other leaf the other way
BOMB_LEAF_FADE = (0.32, 0.50)
BOMB_WASH = PAL.STICKER_CREATURES["rainbow3"]
BOMB_WASH_ALPHA = 0.22
BOMB_WASH_IN_SEC = 0.06      # it comes up over this
BOMB_WASH_GROW_SEC = 0.18    # to the reach (ease out)
BOMB_WASH_FADE = (0.30, 0.50)
BOMB_LEAF_POINTS = 24        # each side of the blade


def bomb_leaf_outline(n=BOMB_LEAF_POINTS):
    """A catnip leaf for a blade one unit long along +x, centred on (0, 0): the stalk at x -0.5, the tip at +0.5. An ovate
    blade, widest a third of the way up, pointed at the tip. The draft's toothed edge is left out: at the game's 38 px
    its teeth were under 2 px, the width of the ink. The outline goes round once (no point repeated) and is convex."""
    side = []
    for i in range(n + 1):
        u = i / n
        w = 0.42 * math.sin(math.pi * u) ** 0.8 * (1.0 - 0.35 * u)
        side.append((u - 0.5, w))
    return side + [(x, -y) for x, y in reversed(side[1:-1])]
