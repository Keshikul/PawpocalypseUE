"""The Steam page's moving pictures, recorded in the real game: text-free GIFs, the description clips and the trailer.

    py tools/store_clips.py                      # record every take, then cut everything
    py tools/store_clips.py --only hunt boss     # record these takes again (then cut everything)
    py tools/store_clips.py --cut                # cut only, from the takes on disk
    py tools/store_clips.py --list               # the takes and what each shows

RECORD (2026-11-25). One run of the game per take: the editor build with -game, as tools/store_shots.py, a FRESH sandboxed
save folder each (build/steam/clips/saves: never the designer's saves), started with -UseFixedTimeStep -FPS=60 so every
frame is 1/60 s of game time however long its file takes to write (KB U/18 §4): the frames play back at the game's real
speed. Each take is set up by the paw.* steps of the tour queue (Source/Pawpocalypse/Dev/PawShot.cpp); paw.Clip writes every
frame as a BMP into Saved/PawClips/<take>/, which is packed here into build/steam/clips/takes/<take>.mkv (lossless RGB) and
deleted.

NO TEXT IN THE GIFS (designer, 2026-11-25: "Make sure there is no text in gifs"). A take without `ui` is captured without a
single widget (FScreenshotRequest's bShowUI false: no HUD, no dock, no numbers, no prompts) and the field draws no text of
its own (no damage numbers: checked 2026-11-25). Those takes run with paw.Dock off (the field the whole window wide, so no
empty strip where the dock was) and paw.AutoPick (a level up takes a card without holding the field under a hand nobody
sees). Every GIF and every Steam clip comes from those takes; the `ui` takes (the dock, the cards, the tree) are the
trailer's alone.

CUT, into build/steam/clips/:
  gif/<name>.gif                  780 px (Steam's description column), 15 fps, each under 8 MB (Steam takes animated
                                  uploads up to 100 MB and makes video of them since 2025-08, Steam/05: the old 5 MB a GIF
                                  is gone; at 5 MB the busiest takes fell to 10 fps and 640 px)
  steam/<name>.webm + .mp4        Steam's description clips: 1170x658, 30 fps, at most 12 s, each under 3 MB (Steam/05)
  trailer/pawpocalypse_trailer.mp4   1920x1080 at 60 fps, H.264 + AAC: the takes cut on the score's bar lines, then the
                                     end card (the capsule's picture, the logo dancing), the score faded in and out
  contact/<name>.jpg              a contact sheet of every GIF and clip (what to look at before anything is uploaded)

THE SCORE: Loyalty Freak Music, "Can't Stop My Feet !" (ROLLER DISCO DANCE DANCE), CC0, the first try's trailer score
(its bpm 130 and first downbeat 0.924 s were measured then). Copied into build/steam/clips/music on first use; nothing here
ships. The game's own sound is not in the takes (recording it with the fixed step is not solved: KB U/18 §4).
"""
import argparse
import json
import math
import shutil
import subprocess
import sys
import time
from pathlib import Path

import imageio_ffmpeg

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import unreal_procs  # noqa: E402

EDITOR = r"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
FF = imageio_ffmpeg.get_ffmpeg_exe()
GIFSICLE = Path("C:/Users/Keshi/tools/gifsicle/gifsicle.exe")
OUT = ROOT.parent / "build" / "steam" / "clips"
TAKES = OUT / "takes"
SAVES = OUT / "saves"
FRAMES = ROOT / "Saved" / "PawClips"
MUSIC_SRC = Path("C:/Games/pawpocalypse/build/trailer/music/cant_stop_my_feet.ogg")   # read only (the first try's build)
MUSIC = OUT / "music" / "cant_stop_my_feet.ogg"
FPS = 60
# The score's grid, measured 2026-12-01 from the audio itself (an onset-strength fit over the whole track): 130.000 bpm,
# beats at 0.4292 + k x 0.4615 s, the kick on every other one from 0.891; the breakdown runs 44.3-46.1 s and the full
# groove returns at 48.891 s (bar 26 from 0.891). The first try's 0.924 was 33 ms late.
BPM, DOWNBEAT = 130.0, 0.891
BEAT = 60.0 / BPM
BAR = 4 * BEAT

# Slate.UseFixedDeltaTime: widgets tick with Slate's REAL-time delta even under -UseFixedTimeStep (measured 2026-11-25: the
# Unicorn ceremony, 3.75 s, lasted about 1 s of a take recorded slower than real time); on, every widget tick is 1/60 s.
START = ["paw.DebugHud 0", "paw.BackgroundFps 0", "DisableAllScreenMessages", "Slate.UseFixedDeltaTime 1"]
FIELD = ["paw.Dock off", "paw.AutoPick"]          # a take without the widgets (see the docstring)
CLEAR = ["paw.Take", "paw.Wait 10"] * 10           # store_shots.py: whatever card hands are open, taken
# paw.Row n presses Pc::ShopRowOrder()[n] (PcHud.cpp), which counts Aura Radius (5) even while it is hidden: 0 Paw Damage,
# 1 Attack Speed (at its cap after 2 on a fresh game), 2 Crit Chance, 3 Shred, 4 Execute, 5 Aura Radius, 6 Currency Find,
# 7 Spawn Rate, 8 Kitten Count (2026-11-25: 6 and 7 first bought Currency Find and Spawn Rate, and no kitten came).
STARTER = (["paw.Do paw.Cheat.Catnip 4000", "paw.Tab 1"] + ["paw.Row 0", "paw.Wait 2"] * 6 + ["paw.Row 1", "paw.Wait 2"] * 2
           + ["paw.Row 7", "paw.Wait 2"] * 3 + ["paw.Row 8", "paw.Wait 2"] * 2)


def wait(seconds):
    return ["paw.Wait %d" % round(seconds * FPS)]


# HOW STRONG THE CAT IS DECIDES WHAT A TAKE SHOWS (measured 2026-11-25, PAW_FIELD lines, one game second apart):
# - every upgrade maxed: every enemy dies on arrival and the maxed Kitten Count fills the frame with kittens (the first takes
#   showed no enemy at all); the Park Tyrant from its arrival to its death in ~9.5 s (with a Reawaken multiplier on top it
#   died before the take began);
# - the Backyard with a few upgrades (STARTER) and the aura: 70 -> 32 enemies on screen over 12 s, ~10 kills a second;
# - realm 8 with no upgrades: ~90 enemies, no kill; a Reawaken multiplier alone (1e9..1e15 Stardust ever): 1-2 kills a second
#   (the paw's rate, not its damage, is the limit), so the late takes add the starter upgrades and the aura to it.
#   No kittens there: with the multiplier the two kittens emptied realms 4-11 (2026-11-25), so LATE leaves Kitten Count out.
LATE = (["paw.Do paw.Cheat.UnlockStages"] + [s for s in STARTER if s != "paw.Row 8"]
        + ["paw.Own unlock_aura", "paw.Own aura_damage 3", "paw.Own aura_reach 2", "paw.Ever 1000000000000"])


def montage(name, realms, seconds_each):
    """One take of several realms: each travelled to and filled at 5x unrecorded, then recorded (paw.Clip append)."""
    frames = round(seconds_each * FPS)
    steps = ["paw.Boba 0"]  # no cameo at random in a take (P4.3)
    for n in realms:
        steps += (["paw.Travel %d" % n, "paw.Do paw.Cheat.Speed 5"] + wait(4) + ["paw.Do paw.Cheat.Speed 1"] + wait(0.5)
                  + ["paw.Clip %s %d append" % (name, frames), "paw.Wait %d" % (frames + 2)])
    return steps, frames * len(realms)


REALMS_STEPS, REALMS_FRAMES = montage("realms", (2, 4, 5, 6, 9, 11), 1.75)


def still_montage(name, realms, beats_each, x=960, y=540):
    """The cat held still at one point while the realms change round it (designer, 2026-12-01: "a gif of the cat and the
    biomes keep changing. Same place for the cat but the biomes switch"): each realm filled at 5x unrecorded, the cat put
    back on its spot, then recorded."""
    # Each realm lasts beats_each beats of the score (its frames rounded on the running total, so the changes never drift
    # off the beat): the trailer cuts it anywhere on the grid and every change still lands on a beat.
    steps, total = ["paw.Boba 0", "paw.Steer off"], 0
    for i, n in enumerate(realms):
        frames = round((i + 1) * beats_each * BEAT * FPS) - round(i * beats_each * BEAT * FPS)
        total += frames
        steps += (["paw.Travel %d" % n, "paw.Cat %d %d" % (x, y), "paw.Do paw.Cheat.Speed 5"] + wait(3)
                  + ["paw.Do paw.Cheat.Speed 1", "paw.Cat %d %d" % (x, y)] + wait(0.3)
                  + ["paw.Clip %s %d append" % (name, frames), "paw.Wait %d" % (frames + 2)])
    return steps, total


BIOMES_STEPS, BIOMES_FRAMES = still_montage("biomes", range(1, 13), 2)
# A player's hand (2026-12-01, the designer: "try to keep the mouse moving fluidly. Right now it jumps from enemy to enemy.
# A player would be moving it slower"): paw.Steer glide, crowd to crowd at a hand's pace, instead of hunt (enemy to enemy,
# retargeting every 0.4 s at up to 900 px/s).
GLIDE = "paw.Steer glide 420"
# The skill tree takes: a Reawaken, its ceremony, then the spend step's tree (fitted: the whole Compass).
TREE_OPEN = (["paw.AutoPick", "paw.Do paw.Cheat.UnlockStages", "paw.Travel 3", "paw.Do paw.Cheat.MaxUpgrades", GLIDE,
              "paw.Tab 2"] + wait(3) + ["paw.Reawaken jobs"] + wait(5.5))


def zoom_in(total=0.5, seconds=1.4):
    """The tree's view eased in about its middle, a step a frame (paw.Zoom is the tree's own zoom, instant)."""
    n = round(seconds * FPS)
    ease = [0.5 - 0.5 * math.cos(math.pi * i / n) for i in range(n + 1)]
    # one zoom step a frame (a step with a paw.Wait 1 between took three frames, measured 2026-12-01)
    return ["paw.Zoom %.5f" % (total * (ease[i] - ease[i - 1])) for i in range(1, n + 1)]


def zoom_to(branch, total=0.5, seconds=0.7):
    """The tree eased in ONTO a node (2026-12-01, the designer: "Right now it zoomes in the center not a skill"): each frame
    zooms about the node and pans it that frame's share of the rest of the way to the middle (paw.ZoomTo)."""
    n = round(seconds * FPS)
    e = [0.5 - 0.5 * math.cos(math.pi * i / n) for i in range(n + 1)]
    steps = []
    for i in range(1, n + 1):
        share = 1.0 if i == n else (e[i] - e[i - 1]) / max(1e-9, 1.0 - e[i - 1])
        steps.append("paw.ZoomTo %s %.5f %.5f" % (branch, total * (e[i] - e[i - 1]), share))
    return steps


def hold(branch, after=0.35):
    """A node held to buy (D39: one second), kept a moment, let go. The hold and the release steps cost three frames
    between them (measured 2026-12-01: holds 86 frames apart for 83 of waits), taken off the wait."""
    return ["paw.Hold %s" % branch, "paw.Wait %d" % (round((1.0 + after) * FPS) - 3), "paw.Release"]

# name: what it shows, ui (the widgets in the frames), seconds recorded, the steps before the take, the steps during it
# (or `steps` and `frames`: a take that places its own paw.Clip lines, a montage).
TAKES_LIST = {
    "hunt": dict(
        what="the Backyard: a young cat with a few upgrades and two kittens hunting a crowd",
        ui=False, seconds=12,
        # 2026-12-01 (the designer: "it has a lot of time where the player isn't attacking"): a fuller field (Spawn Rate,
        # row 7) and a slower hand; the GIF takes the take's busiest five seconds (most kills: PAW_FIELD)
        pre=FIELD + STARTER + ["paw.Do paw.Cheat.Catnip 30000"] + ["paw.Row 7", "paw.Wait 2"] * 6
        + ["paw.Do paw.Cheat.Speed 5"] + wait(8) + ["paw.Do paw.Cheat.Speed 1", "paw.Steer glide 340", "paw.Camera 1.5"] + wait(1),
        during=[]),
    "aura": dict(
        what="the Backyard: the aura round the cat thinning a crowd, two kittens",
        ui=False, seconds=12,
        # 2026-12-01 (the designer: "aura gif's aura should be larger"): Aura Reach 6 (x1.56) and two Aura Radius levels
        # (row 5, x1.6): about 190 px against 90; the camera wider to hold it; a fuller field
        pre=FIELD + STARTER + ["paw.Own unlock_aura", "paw.Own aura_damage 3", "paw.Own aura_reach 6",
                               "paw.Do paw.Cheat.Catnip 30000"] + ["paw.Row 5", "paw.Wait 2"] * 2
        + ["paw.Row 7", "paw.Wait 2"] * 5 + ["paw.Do paw.Cheat.Speed 5"]
        + wait(8) + ["paw.Do paw.Cheat.Speed 1", "paw.Steer glide 330", "paw.Camera 1.15"] + wait(0.5),
        during=[]),
    "pounce": dict(
        what="City Rooftops: Pounce slams into crowds",
        ui=False, seconds=10,
        pre=FIELD + LATE + ["paw.Own unlock_pounce", "paw.Own pounce 3", "paw.Travel 4", "paw.Do paw.Cheat.Speed 5"] + wait(6)
        + ["paw.Do paw.Cheat.Speed 1", GLIDE, "paw.Camera 1.5"] + wait(0.5),
        during=(wait(0.6) + ["paw.Pounce"]) * 15),
    "boss": dict(
        what="the Park Tyrant summoned and beaten; the cat evolves",
        ui=False, seconds=12,
        pre=FIELD + ["paw.Do paw.Cheat.MaxUpgrades"] + CLEAR + ["paw.Steer boss 900", "paw.Camera 1.25", "paw.Boss"] + wait(0.1),
        during=[]),
    # 2026-12-01 (the designer: "boss gif should switch to another boss as soon as the goose dies and end as soon as the
    # next boss dies"): the Litter King, the last boss, fought in its own take (the GIF joins the two fights on PAW_BOSS)
    "boss2": dict(
        what="the Litterbox Dimension: the Litter King summoned and beaten",
        ui=False, seconds=14,
        pre=FIELD + ["paw.Travel 12"] + wait(1) + ["paw.Do paw.Cheat.MaxUpgrades", "paw.Ever 8e15"] + CLEAR
        + ["paw.Steer boss 900", "paw.Camera 1.25", "paw.Boss"] + wait(0.1),
        during=[]),
    "realms": dict(
        what="six realms, 1.75 s each (travel never loads; each filled at 5x before it is recorded)",
        ui=False, seconds=REALMS_FRAMES / FPS, frames=REALMS_FRAMES,
        steps=FIELD + LATE + [GLIDE, "paw.Camera 1.4"] + REALMS_STEPS),
    "biomes": dict(
        what="the cat on one spot while the twelve realms change round it, two beats each (0.92 s)",
        ui=False, seconds=BIOMES_FRAMES / FPS, frames=BIOMES_FRAMES,
        steps=FIELD + [s for s in LATE if s != "paw.Do paw.Cheat.UnlockStages"] + ["paw.Camera 1.35"] + BIOMES_STEPS),
    "kittens": dict(
        what="the Backyard: the kitten army hunting with the cat",
        ui=False, seconds=12,
        # 2026-12-01: in the Alley (dark, tougher) eight kittens spread out and killed little; here a dozen with Kitten
        # Power (row 9) and Kitten Speed (row 10) bought hunt the first realm's crowd
        pre=FIELD + STARTER + ["paw.Do paw.Cheat.Catnip 3000000"] + ["paw.Row 8", "paw.Wait 2"] * 12
        + ["paw.Row 9", "paw.Wait 2"] * 2 + ["paw.Row 10", "paw.Wait 2"] * 3 + ["paw.Row 7", "paw.Wait 2"] * 14
        + ["paw.Do paw.Cheat.Speed 5"] + wait(6)
        + ["paw.Do paw.Cheat.Speed 1", "paw.Steer glide 300", "paw.Camera 1.2"] + wait(0.5),
        during=[]),
    "rider": dict(
        what="the Mythic Realm on the unicorn: the aura and the paw in a crowd",
        ui=False, seconds=12,
        # Not the Unicorn nodes: Rainbow Poop cleared the field (2026-11-25: no enemy left in the take); the last stage rides
        # the unicorn without them. Nor LATE's aura damage and multiplier: at 1.6x the aura covers most of the view, and with
        # them it killed each enemy as it spawned (21 kills a second, none alive).
        pre=FIELD + ["paw.Do paw.Cheat.UnlockStages"] + [s for s in STARTER if s != "paw.Row 8"]
        + ["paw.Own unlock_aura", "paw.Ever 1000000000", "paw.Travel 8", "paw.Do paw.Cheat.Speed 5"] + wait(6)
        + ["paw.Do paw.Cheat.Speed 1", "paw.Steer glide 380", "paw.Camera 1.6"] + wait(0.5),
        during=[]),
    # 2026-12-05 (the designer: "The pounce video has too much dead time"): Pounce's cooldown is 5 s
    # (combat_constants.pounce_cooldown_sec), so a 10 s take holds two. A long take, the key pressed every 0.3 s so each
    # Pounce fires the frame its cooldown ends; the social cut keeps the second round each one (PAW_FIELD kills).
    "pounce_long": dict(
        what="City Rooftops: Pounce every time its cooldown ends, for a cut of the Pounces alone",
        ui=False, seconds=32,
        pre=FIELD + LATE + ["paw.Own unlock_pounce", "paw.Own pounce 3", "paw.Travel 4", "paw.Do paw.Cheat.Speed 5"] + wait(6)
        + ["paw.Do paw.Cheat.Speed 1", GLIDE, "paw.Camera 1.6"] + wait(0.5),
        during=(wait(0.3) + ["paw.Pounce"]) * 105),
    # 2026-12-05 (the designer: "a video where we show different reawakens one after another"): four Reawakens in a row,
    # each from a different realm with a bigger run behind it (more Catnip granted first, so the payout grows), the
    # ceremony, a moment of the spend step, then back to the field (leaving it opens "Choose your job": Enter takes the
# focused one).
    "reawaken_chain": dict(
        what="four Reawakens one after another, each from another realm: the ceremony, the spend step, back to the field",
        ui=True, seconds=26,
        pre=["paw.AutoPick", "paw.Do paw.Cheat.UnlockStages", "paw.Travel 2", "paw.Do paw.Cheat.MaxUpgrades", GLIDE,
             "paw.Tab 2"] + wait(3),
        during=[s for realm, nip in ((5, "1e13"), (8, "1e15"), (12, "1e18"))
                for s in wait(1.0) + ["paw.Do paw.Cheat.Catnip %s" % nip, "paw.Reawaken jobs"] + wait(4.0)
                + ["paw.Leave"] + wait(0.8) + ["paw.Press Enter"] + wait(0.4) + ["paw.Travel %d" % realm, "paw.Do paw.Cheat.MaxUpgrades"] + wait(0.6)]
        + wait(1.0) + ["paw.Do paw.Cheat.Catnip 1e21", "paw.Reawaken jobs"] + wait(4.0)),
    # 2026-12-05 (the social posts lead with what only this game has): the cat through all seven stages, Tiny Kitten to The
    # Last Unicorn, one boss's worth (paw.Cheat.AdvanceStage) every 1.6 s, the camera close on the cat.
    "evolve_v": dict(
        what="the cat through all seven evolution stages, one every 1.6 s (vertical cut: PAW_CAM)",
        ui=False, seconds=11.5,
        pre=FIELD + STARTER + ["paw.Do paw.Cheat.Speed 5"] + wait(4) + ["paw.Do paw.Cheat.Speed 1", "paw.Steer glide 300",
                                                                      "paw.Camera 2.0"] + wait(0.5),
        during=(wait(1.6) + ["paw.Do paw.Cheat.AdvanceStage"]) * 6),
    # The unicorn's Rainbow Poop (cooldown 8 s, 3 s puddles: combat_constants). Without a Reawaken multiplier the puddle
    # killed almost nothing in realm 8 (2026-12-05); with paw.Ever 1e9 (as rider) it clears where it lands.
    "poop_v": dict(
        what="the Mythic Realm on the unicorn with Rainbow Poop (vertical cut: PAW_CAM)",
        ui=False, seconds=16,
        pre=FIELD + ["paw.Do paw.Cheat.UnlockStages"] + [x for x in STARTER if x != "paw.Row 8"]
        + ["paw.Own unlock_unicorn", "paw.Own unlock_poop", "paw.Own unicorn 3", "paw.Ever 1000000000", "paw.Travel 8",
           "paw.Do paw.Cheat.Speed 5"]
        + wait(6) + ["paw.Do paw.Cheat.Speed 1", "paw.Steer glide 380", "paw.Camera 1.6"] + wait(0.5),
        during=[]),
    # 2026-12-05 (the designer: "We should create a reawaken, buy upgrades and go back to the game"): one Reawaken whole,
    # the ceremony, the spend step's buys, leaving it (Choose your job: Enter) and the new run on the field.
    "reawaken_flow": dict(
        what="a Reawaken start to end: the ceremony, skills bought, back to the field",
        ui=True, seconds=22,
        pre=["paw.AutoPick", "paw.Do paw.Cheat.UnlockStages", "paw.Travel 3", "paw.Do paw.Cheat.MaxUpgrades", GLIDE,
             "paw.Tab 2"] + wait(3),
        during=wait(1.0) + ["paw.Reawaken jobs"] + wait(4.4) + ["paw.Zoom 0.4"] + wait(0.4)
        + [s for b in ("claws", "instinct", "unlock_aura", "aura_damage", "fortune", "unlock_pounce")
           for s in ["paw.Buy %s" % b] + wait(0.35)]
        + wait(0.5) + ["paw.Leave"] + wait(0.8) + ["paw.Press Enter"] + wait(4)),
    # 2026-12-05 (the designer: the cards video "stops at 3 seconds"): four level ups in a row instead of one hand held still.
    "cards_chain": dict(
        what="four level ups in a row: a hand of three, the keys moving, one taken",
        ui=True, seconds=20,
        pre=STARTER + [GLIDE, "paw.Do paw.Cheat.Speed 5"] + wait(10) + ["paw.Do paw.Cheat.Speed 1"] + CLEAR,
        during=(["paw.Hand"] + wait(0.9) + ["paw.Press Right", "paw.Press Right", "paw.Press Left"] + wait(0.2)
                + ["paw.Press Enter", "paw.Tab 3"] + wait(0.8)) * 4),
    # The Litter King died 2.6 s into boss2 (8e15 ever); his kill wins the game and freezes the field, so a weaker cat
    # (1e15) for a longer fight, the cut ending on the kill (PAW_BOSS down).
    "boss2_long": dict(
        what="the Litterbox Dimension: the Litter King, a longer fight (vertical cut: PAW_CAM)",
        ui=False, seconds=16,
        pre=FIELD + ["paw.Travel 12"] + wait(1) + ["paw.Do paw.Cheat.MaxUpgrades", "paw.Ever 1e15"] + CLEAR
        + ["paw.Steer boss 900", "paw.Camera 1.25", "paw.Boss"] + wait(0.1),
        during=[]),
    # The trailer's takes with the widgets: what makes it read as an idle game at a glance.
    "upgrades_ui": dict(
        what="the dock's Upgrades page: levels bought while the cat hunts",
        ui=True, seconds=7,
        pre=["paw.AutoPick", "paw.Do paw.Cheat.Catnip 6000", "paw.Tab 1", "paw.Do paw.Cheat.Speed 5"] + wait(6)
        + ["paw.Do paw.Cheat.Speed 1", GLIDE] + wait(1),
        during=[s for r in (0, 0, 0, 1, 1, 7, 8, 0, 2, 3) for s in wait(0.45) + ["paw.Row %d" % r]]),
    "cards_ui": dict(
        what="a level up: three cards, the keys moving between them, one taken",
        ui=True, seconds=6,
        # 2026-12-01: a few real level ups first (paw.Hand deals at the cat's level: "LEVEL 0" on a fresh game), then the
        # selection moves over the cards (each press waits half a second) and Enter takes the one it rests on
        # The hand dealt the moment the open ones are cleared (a level up of the cat's own in between dealt a second hand
        # over the first); after the pick the dock goes to the Realms page (the keys land on an Upgrades row otherwise,
        # and its tooltip opens over the field).
        pre=STARTER + [GLIDE, "paw.Do paw.Cheat.Speed 5"] + wait(10) + ["paw.Do paw.Cheat.Speed 1"] + CLEAR,
        during=["paw.Hand"] + wait(0.9) + ["paw.Press Right", "paw.Press Right", "paw.Press Left"] + wait(0.2)
        + ["paw.Press Enter", "paw.Tab 3"] + wait(1.0)),
    # 2026-12-01 (the designer: "it can have a transparent background and maybe a few more cards. Like balatro"): a hand
    # of five (paw.Extra 2) over the field drawn as one flat magenta (paw.Solid), keyed out to a clear background
    "cards_clear": dict(
        what="a five-card hand over a flat key colour (keyed out to a clear background)",
        ui=True, seconds=6,
        pre=STARTER + [GLIDE, "paw.Do paw.Cheat.Speed 5"] + wait(20)
        + ["paw.Do paw.Cheat.Speed 1", "paw.Extra 2", "paw.Do paw.Solid FF00FF", "paw.HudOpacity 0"] + CLEAR,
        during=["paw.Hand"] + wait(0.8) + ["paw.Press Right"] * 4 + ["paw.Press Left", "paw.Press Left"] + wait(0.2)
        + ["paw.Press Enter"] + wait(0.8)),
    "boss_ui": dict(
        what="the Park Tyrant's fight with the HUD, beaten ~9.5 s in",
        ui=True, seconds=12,
        pre=["paw.AutoPick", "paw.Do paw.Cheat.MaxUpgrades"] + CLEAR + ["paw.Steer boss 900", "paw.Boss"] + wait(0.1),
        during=[]),
    "reawaken_ui": dict(
        what="a Reawaken: the ceremony, then the skill tree's spend step, nodes bought",
        ui=True, seconds=11,
        pre=["paw.AutoPick", "paw.Do paw.Cheat.UnlockStages", "paw.Travel 3", "paw.Do paw.Cheat.MaxUpgrades",
             GLIDE, "paw.Tab 2"] + wait(4),
        during=wait(0.6) + ["paw.Reawaken jobs"] + wait(4.4) + ["paw.Zoom 0.4"] + wait(0.4)
        + [s for b in ("claws", "claws", "instinct", "unlock_aura", "aura_damage", "fortune", "vitality", "unlock_pounce")
           for s in ["paw.Buy %s" % b] + wait(0.45)]),
    "unicorn_ui": dict(
        what="Unlock Unicorn bought: the ceremony",
        ui=True, seconds=6,
        pre=["paw.AutoPick", "paw.Tab 2", "paw.Reawaken jobs"] + wait(6) + ["paw.Do paw.Cheat.Stardust 100000"] + wait(1),
        during=wait(0.4) + ["paw.Buy unlock_unicorn"]),
    # 2026-12-01 (the designer: "a gif of a zoomed out skill tree. We zoom in and hold to unlock a skill. As a separate gif
    # just the animations of unlocking 3 skills back to back").
    "tree_zoom": dict(
        what="the skill tree whole, the view eased in onto a skill, then that skill held to buy",
        ui=True, seconds=7.0,
        pre=TREE_OPEN,
        during=wait(2.4) + zoom_to("instinct", 0.5, 0.7) + wait(0.35) + hold("instinct", 1.0)),
    "tree_three": dict(
        what="three nodes held to buy, one after another, three beats apart",
        ui=True, seconds=4.8,
        pre=TREE_OPEN + zoom_in(0.3, 0.5) + wait(0.6),
        during=wait(0.2) + [s for b in ("unlock_snare", "instinct", "unlock_aura") for s in hold(b, 3 * BEAT - 1.0)]),
}

# 2026-12-05: the social cuts' vertical versions. The same takes recorded again so their logs carry PAW_CAM (where the cat is
# on screen, each frame): the 9:16 cut's square follows the cat. The store's own takes stay as they were.
for _n in ("hunt", "kittens", "rider", "aura", "boss", "boss2"):
    TAKES_LIST[_n + "_v"] = dict(TAKES_LIST[_n], what=TAKES_LIST[_n]["what"] + " (vertical cut: PAW_CAM)")

# GIFs (2026-12-01; the designer: "All their gifs are much thinner... the height should be lower"; "our gifs are low
# resolution compared to them"). Cut GIF_W wide (1170: the reference pages' width, shown at 780 in the About column: 1.5x
# sharp; Steam/05), 30 fps from the 60 fps take (every other frame: no judder), ordered dither, no lossy step. Each:
#   parts    [(take, start, end)]: joined in order; a time is seconds into the take, or (event, n, offset): the take's
#            nth "up" / "down" (PAW_BOSS: a boss comes out, dies) plus offset, or "busiest" (the start of the window of the
#            GIF's length with the most kills, PAW_FIELD) with end None
#   crop     (x, y, w, h) in the take's 1920x1080, or None: the band round the middle at GIF_W x GIF_H (1170x380)
#   palette  "frame" (a palette made for each frame: a moving camera) or "part" (one for each part: a still camera, whose
#            frames then differ only where something moves; the montages' parts are its realms)
#   frame    the light purple vignette and the rounded purple border (2026-12-01, the designer: "a purple vignette for all
#            gifs that have background... to tie it to the capsule. Or maybe just a purple border"): the capsule's sky
#            #24163A at 30 % toward the edges, a 4 px #4E3670 rim, its corners clear
GIF_W, GIF_H, GIF_FPS = 1170, 380, 30
FRAME_LOOK = dict(vignette="#24163A", strength=0.30, start=0.72, border="#4E3670", width=4, radius=16)


def biome_parts(n=12, beats_each=2):
    out, t0 = [], 0.0
    for i in range(n):
        t1 = round((i + 1) * beats_each * BEAT * FPS) / FPS
        out.append(("biomes", t0, t1))
        t0 = t1
    return out


GIFS = {
    "hunt": dict(parts=[("hunt", "busiest", None)], seconds=5.0),
    "aura": dict(parts=[("aura", 1.0, 6.0)]),
    "pounce": dict(parts=[("pounce", 1.0, 6.0)]),
    "boss": dict(parts=[("boss", 1.4, ("down", 0, 0.3)), ("boss2", 0.0, ("down", 0, 0.0))]),   # the King is the last boss: his kill wins the game and
    # the field stops (1.1 s past it froze the GIF's end), so it ends on the kill
    # a still camera: a palette per realm
    "biomes": dict(parts=biome_parts(), palette="part", fps=20, colors=112),   # 11 s: 20 fps (5 cs exact) to stay under 24 MB
    "realms": dict(parts=[("realms", 0.0, 7.0)]),
    "rider": dict(parts=[("rider", 1.0, 6.0)]),
    "kittens": dict(parts=[("kittens", 1.0, 6.0)]),
    "tree_zoom": dict(parts=[("tree_zoom", 1.4, 5.1)]),   # ends 0.6 s after the purchase (then a tooltip opens)
    "tree_three": dict(parts=[("tree_three", 0.0, 4.8)], crop=(0, 40, 1920, 700)),
}
# The card hand on a clear background (keyed: the field was one flat magenta): (take, start, end, crop).
KEYED_GIFS = {"cards": ("cards_clear", 0.05, 4.63, (150, 343, 1620, 482))}   # (x, y, w, h): the five cards alone, between
# the hand's title above (LEVEL n, ends 2 px over the raised card) and the auto-pick button below; up to the frame the hand
# closes (it loops)
UI_GIFS = {"tree_zoom", "tree_three"}
CLIPS = {
    "hunt": ("hunt", 0.5, 10.0),
    "aura": ("aura", 0.5, 10.0),
    "pounce": ("pounce", 0.5, 9.0),
    "boss": ("boss", 0.0, 10.0),
    "realms": ("realms", 0.0, 10.5),
    "rider": ("rider", 0.5, 10.0),
}
# The trailer (2026-12-01; the designer: "take into account the beats of the music and change shot changes according to
# that"): (take, start, beats). Every cut lands on a beat of the score (most on bar lines); `start` is seconds into the take,
# or (step, seconds after it, beat) to put that moment of the take ON that beat of the cut (a step's frame is read from the
# take's log: PAW_STEP). The music opens START_BEAT beats before the drop (its bar 26, where the full groove returns after
# the breakdown): the quiet breakdown carries the whole tree and the zoom, the purchase bursts one beat before the drop,
# and the drop cuts to the aura. After it, a cut every bar or two; the realms change on every other beat (biomes).
TRAILER = [
    ("hunt", 0.5, 8),
    ("upgrades_ui", 0.3, 4),
    ("cards_ui", 0.0, 6),
    ("tree_zoom", ("paw.Hold", 1.0, 9), 10),        # the hold's purchase (1 s after the press) on beat 9 of 10
    ("aura", 0.5, 4),                               # the drop
    ("pounce", 0.5, 4),
    ("kittens", 0.8, 4),
    ("biomes", 4 * BEAT, 12),                       # six realms, a change every other beat
    ("boss_ui", 1.0, 8),                            # the fight, the kill, the cat evolving
    ("reawaken_ui", 0.4, 8),                        # its last two beats fade into the end card (about 0:30)
]
# A take held on one frame from this time (s) to the end of its cut. 2026-12-02 (the designer: "after the awakening screen
# you can still see a bit of gameplay and a bit of the skill tree before the screen starts fading ... The awakening screen
# should be slightly longer so it's the one that fades"): the ceremony's HOLD_SEC is one still frame in the game (measured:
# no pixel moves from 1.2 to 2.3 s of the take; its fade-out starts at about 2.35), so holding it is the game's own picture.
HOLD_FROM = {"reawaken_ui": 2.25}
# 2026-12-02 (the designer: "at around 00:30 we can start fading out the image and add the last card ... we can make the
# video shorter since after 00:30 we just keep repeating"): the tree's three unlocks, the unicorn and the rider went (the
# end card is the rider), and the score fades in over the first bar and out from the fade to the end.
DROP_BEAT = 26 * 4
START_BEAT = DROP_BEAT - sum(b for _t, _s, b in TRAILER[:4])
END_BEATS = 8           # the end card after the body's last beat
END_FADE_BEATS = 2      # the last shot crossfades into the end card over these (the body's own last beats)
MUSIC_IN_BEATS = 4      # the score fades in over the first bar
END_LOGO_W = 0.58       # the dancing logo's drawing, a share of the width
END_LOGO_TOP = 0.06     # its resting top, a share of the height (room above for the hops)
END_HERO = dict(hero_h=0.98, hero_cy=0.645)   # the capsule's rider a little smaller and lower (1.12 / 0.6): the horn clear


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        sys.exit("store_clips: failed: %s\n%s" % (" ".join(str(c) for c in cmd[:6]), r.stderr[-2000:]))
    return r


def record(name, take):
    if "steps" in take:
        frames = take["frames"]
        steps = START + take["steps"] + ["paw.Quit"]
    else:
        frames = round(take["seconds"] * FPS)
        steps = (START + take["pre"] + ["paw.Clip %s %d%s" % (name, frames, " ui" if take["ui"] else "")]
                 + take["during"] + ["paw.Quit"])
    if SAVES.exists():
        shutil.rmtree(SAVES)
    SAVES.mkdir(parents=True)
    out = FRAMES / name
    if out.exists():
        shutil.rmtree(out)
    log = "PawStoreClips_%s.log" % name
    cmd = [EDITOR, str(ROOT / "Pawpocalypse.uproject"), "/Game/Pawpocalypse/Maps/L_Realm", "-game", "-windowed",
           "-ResX=1920", "-ResY=1080", "-unattended", "-NoSave", "-NoTutorial", "-nosplash", "-nosound", "-SCCProvider=None",
           "-UseFixedTimeStep", "-FPS=%d" % FPS, "-PawSaveDir=%s" % SAVES, "-ExecCmds=" + ",".join(steps), "-log=" + log]
    t0 = time.time()
    # The editor build's -game run crashes AFTER its log closes on every quit (0xC0000005, 2026-11-25, also with a plain
    # `quit`; KB U/18 §4) and its crash reporter then holds the process about a minute: once the log has closed, the run is
    # over. A take whose steps stall (an unknown command: a stale build) would wait forever: an hour at most, every step is
    # in the log (PAW_STEP).
    log_path = ROOT / "Saved" / "Logs" / log
    log_path.unlink(missing_ok=True)
    proc = subprocess.Popen(cmd)
    while proc.poll() is None and time.time() - t0 < 3600:
        time.sleep(1)
        if log_path.exists() and "Log file closed" in log_path.read_text(encoding="utf-8", errors="replace")[-400:]:
            time.sleep(2)
            break
    if proc.poll() is None:
        proc.kill()
        proc.wait()
    got = sorted(out.glob("f_*.bmp")) if out.exists() else []
    print("store_clips: %s: %d of %d frames in %.0f s" % (name, len(got), frames, time.time() - t0))
    warnings = [ln for ln in (ROOT / "Saved" / "Logs" / log).read_text(encoding="utf-8", errors="replace").splitlines()
                if "LogPaw: Warning" in ln and "paw.Take: no card taken" not in ln]
    for ln in warnings[:12]:
        print("   ", ln.strip())
    if len(got) != frames:
        return False
    TAKES.mkdir(parents=True, exist_ok=True)
    run([FF, "-y", "-v", "error", "-framerate", str(FPS), "-i", str(out / "f_%05d.bmp"),
         "-c:v", "libx264rgb", "-crf", "0", "-preset", "ultrafast", str(TAKES / (name + ".mkv"))])
    shutil.rmtree(out)
    (TAKES / (name + ".json")).write_text(json.dumps(dict(take, steps=steps), indent=1), encoding="utf-8")
    return True


def size_mb(p):
    return p.stat().st_size / (1024 * 1024)


def take_log(take):
    """(the clip's first frame, [boss up frames], [boss down frames], [(frame, kills)]) from the take's log."""
    import re
    log = (ROOT / "Saved" / "Logs" / ("PawStoreClips_%s.log" % take)).read_text(encoding="utf-8", errors="replace")
    clip = next(int(m.group(1)) for m in re.finditer(r"PAW_STEP frame (\d+): (\d+) ", log)
                if int(m.group(2)) == STEP_KINDS["paw.Clip"])
    ups = [int(m.group(1)) for m in re.finditer(r"PAW_BOSS up frame (\d+)", log)]
    downs = [int(m.group(1)) for m in re.finditer(r"PAW_BOSS down frame (\d+)", log)]
    kills = [(int(m.group(2)), int(m.group(1))) for m in re.finditer(r"PAW_FIELD live \d+ kills (\d+) .* frame (\d+)", log)]
    return clip, ups, downs, kills


def when(take, at, length):
    """A part's time in seconds into its take (see GIFS)."""
    if isinstance(at, (int, float)):
        return float(at)
    clip, ups, downs, kills = take_log(take)
    if at == "busiest":
        best, best_n = 0.0, -1
        for f0, k0 in kills:
            s = (f0 - clip) / FPS
            if s < 0 or s + length > TAKES_LIST[take]["seconds"]:
                continue
            k1 = max((k for f, k in kills if f <= f0 + length * FPS), default=k0)
            if k1 - k0 > best_n:
                best, best_n = s, k1 - k0
        print("  busiest %s: %.1f s (%d kills in %.1f s)" % (take, best, best_n, length))
        return best
    event, n, offset = at
    frames = [f for f in (ups if event == "up" else downs) if f >= clip]
    if len(frames) <= n:
        sys.exit("store_clips: %s has no boss %s #%d in its take (PAW_BOSS)" % (take, event, n))
    return (frames[n] - clip) / FPS + offset


def frame_files(w, h):
    """The vignette and border overlay (RGBA) and the rounded mask (the corners clear) for a w x h GIF."""
    import numpy as np
    from PIL import Image, ImageDraw
    folder = OUT / "_frame"
    folder.mkdir(parents=True, exist_ok=True)
    over, mask = folder / ("over_%dx%d.png" % (w, h)), folder / ("mask_%dx%d.png" % (w, h))
    L = FRAME_LOOK
    y, x = np.mgrid[0:h, 0:w].astype(float)
    m = min(w, h) / 2
    dx = np.maximum(np.abs(x - w / 2) - (w / 2 - m), 0) / m
    dy = np.maximum(np.abs(y - h / 2) - (h / 2 - m), 0) / m
    d = (dx ** 5 + dy ** 5) ** 0.2
    s = np.clip((d - L["start"]) / (1 - L["start"]), 0, 1)
    a = L["strength"] * s * s * (3 - 2 * s)
    rgb = tuple(int(L["vignette"][i:i + 2], 16) for i in (1, 3, 5))
    vig = Image.fromarray(np.dstack([np.full((h, w, 3), rgb, np.uint8), (a * 255).astype(np.uint8)]), "RGBA")
    k, r, bw = 4, L["radius"], L["width"]
    ring = Image.new("L", (w * k, h * k), 0)
    dr = ImageDraw.Draw(ring)
    dr.rounded_rectangle((0, 0, w * k - 1, h * k - 1), r * k, fill=255)
    dr.rounded_rectangle((bw * k, bw * k, w * k - 1 - bw * k, h * k - 1 - bw * k), (r - bw) * k, fill=0)
    col = Image.new("RGBA", (w, h), tuple(int(L["border"][i:i + 2], 16) for i in (1, 3, 5)) + (255,))
    col.putalpha(ring.resize((w, h), Image.LANCZOS))
    vig.alpha_composite(col)
    vig.save(over)
    rounded = Image.new("L", (w * k, h * k), 0)
    ImageDraw.Draw(rounded).rounded_rectangle((0, 0, w * k - 1, h * k - 1), r * k, fill=255)
    rounded.resize((w, h), Image.LANCZOS).save(mask)
    return over, mask


def cut_gif(name, spec):
    """A strip GIF (see GIFS): each part cut, framed and quantised, then joined; gifsicle drops only what repeats."""
    out = OUT / "gif" / (name + ".gif")
    out.parent.mkdir(parents=True, exist_ok=True)
    crop = spec.get("crop")
    if crop is None:
        h = round(1920 * GIF_H / GIF_W)
        crop = (0, (1080 - h) // 2, 1920, h)
    x, y, w, h = crop
    oh = round(GIF_W * h / w / 2) * 2
    over, mask = frame_files(GIF_W, oh)
    per_part = spec.get("palette", "frame") == "part"
    pieces, total = [], 0.0
    for i, (take, a, b) in enumerate(spec["parts"]):
        s = when(take, a, spec.get("seconds", 0.0))
        e = s + spec["seconds"] if b is None else when(take, b, 0.0)
        total += e - s
        piece = OUT / "gif" / ("_%s_%02d.gif" % (name, i))
        pal = ("palettegen=max_colors=%d:reserve_transparent=1:stats_mode=%s"
               % (spec.get("colors", 128), "full" if per_part else "single"))
        # 128 colours and a fine ordered dither (2026-12-01): a GIF at 255 and bayer 4 came out 27 MB for 5 s, past what
        # Google Drive previews (about 25 MB: the designer's "unsupported file type"); 21 MB this way, the same to the eye
        dither = spec.get("dither", "bayer:bayer_scale=5")
        use = "paletteuse=new=%d:alpha_threshold=128:dither=%s:diff_mode=rectangle" % (0 if per_part else 1, dither)
        graph = ("[0:v]fps=%d,crop=%d:%d:%d:%d,scale=%d:%d:flags=lanczos,format=rgba[s];[s][1:v]overlay=format=auto:shortest=1[o];"
                 "[2:v]format=gray[m];[o][m]alphamerge=shortest=1,split[a][b];[a]%s[p];[b][p]%s"
                 % (spec.get("fps", GIF_FPS), w, h, x, y, GIF_W, oh, pal, use))
        run([FF, "-y", "-v", "error", "-ss", "%.3f" % s, "-t", "%.3f" % (e - s), "-i", str(TAKES / (take + ".mkv")),
             "-loop", "1", "-i", str(over), "-loop", "1", "-i", str(mask), "-filter_complex", graph,
             "-t", "%.3f" % (e - s), "-loop", "0", str(piece)])
        pieces.append(piece)
    if total > 12.05:
        sys.exit("store_clips: %s is %.1f s (Steam's animated assets: 12 s at most)" % (name, total))
    if GIFSICLE.exists():
        run([str(GIFSICLE), "--merge", "-O3", "--loopcount=forever", "-o", str(out)] + [str(p) for p in pieces])
    else:
        sys.exit("store_clips: gifsicle is needed to join the parts (%s)" % GIFSICLE)
    for piece in pieces:
        piece.unlink()
    print("  gif   %-11s %4.1f s  %d fps %dx%d  %.2f MB" % (name, total, spec.get("fps", GIF_FPS), GIF_W, oh, size_mb(out)))
    if size_mb(out) > 95.0:
        sys.exit("store_clips: %s is over Steam's 100 MB" % out)
    return out, total


def cut_keyed_gif(name, take, start, end, crop):
    """A GIF of the widgets alone on a clear background: the take's field was one flat magenta (paw.Solid FF00FF), dimmed
    where a screen dims it. Per pixel the key's share is read from how magenta it is (min(R, B) - G against the key's own),
    the colour under it recovered, and pixels at least half the widgets kept, their soft edge blended toward the page's
    blue (tools/store_parade_gif.py writes the GIF: one-bit transparency)."""
    import numpy as np
    from PIL import Image
    sys.path.insert(0, str(ROOT / "tools"))
    import store_parade_gif as PG
    folder = OUT / "_keyed"
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)
    vf = "fps=%d" % GIF_FPS + (",crop=%d:%d:%d:%d" % (crop[2], crop[3], crop[0], crop[1]) if crop else "")
    run([FF, "-y", "-v", "error", "-ss", "%.3f" % start, "-t", "%.3f" % (end - start), "-i", str(TAKES / (take + ".mkv")),
         "-vf", vf, str(folder / "f_%04d.png")])
    frames = sorted(folder.glob("f_*.png"))
    images, boxes = [], []
    for f in frames:
        a = np.asarray(Image.open(f).convert("RGB")).astype(float)
        mag = np.minimum(a[..., 0], a[..., 2]) - a[..., 1]
        key = np.median(a[:8, :8].reshape(-1, 3), axis=0)              # the key as this frame shows it (dimmed or not)
        kmag = max(1.0, min(key[0], key[2]) - key[1])
        share = np.clip(mag / kmag, 0, 1)[..., None]                    # how much of the pixel is the key
        fg = (a - share * key) / np.maximum(1 - share, 1e-3)
        keep = (1 - share[..., 0]) >= 0.5
        rgba = np.dstack([np.clip(fg, 0, 255), keep * 255.0]).astype(np.uint8)
        im = Image.fromarray(rgba, "RGBA")
        images.append(im)
        if im.getbbox():
            boxes.append(im.getchannel("A").getbbox())
    # the widgets' extent over the whole take, with a margin, then GIF_W wide
    if not boxes:
        sys.exit("store_clips: %s: nothing but the key in the take" % name)
    bx0, by0 = min(b[0] for b in boxes), min(b[1] for b in boxes)
    bx1, by1 = max(b[2] for b in boxes), max(b[3] for b in boxes)
    pad = 12
    box = (max(0, bx0 - pad), max(0, by0 - pad), bx1 + pad, by1 + pad)
    ow = GIF_W
    oh = round((box[3] - box[1]) * ow / (box[2] - box[0]) / 2) * 2
    out = OUT / "gif" / (name + ".gif")
    PG.write_gif([im.crop(box).resize((ow, oh), Image.LANCZOS) for im in images], out, "1b2838", fps=GIF_FPS)
    shutil.rmtree(folder)
    print("  gif   %-11s %4.1f s  %d fps %dx%d  %.2f MB (clear background)" % (name, end - start, GIF_FPS, ow, oh, size_mb(out)))
    return out


def cut_clip(name, take, start, dur):
    dur = min(dur, 12.0)   # Steam's limit for an animated description asset
    folder = OUT / "steam"
    folder.mkdir(parents=True, exist_ok=True)
    src = TAKES / (take + ".mkv")
    vf = "fps=30,scale=1170:658:flags=lanczos,format=yuv420p"
    for crf_vp9, crf_264 in ((34, 23), (38, 26), (42, 29), (46, 32)):
        webm, mp4 = folder / (name + ".webm"), folder / (name + ".mp4")
        run([FF, "-y", "-v", "error", "-ss", "%.3f" % start, "-t", "%.3f" % dur, "-i", str(src), "-vf", vf, "-an",
             "-c:v", "libvpx-vp9", "-b:v", "0", "-crf", str(crf_vp9), "-row-mt", "1", "-deadline", "good", "-cpu-used", "2",
             str(webm)])
        run([FF, "-y", "-v", "error", "-ss", "%.3f" % start, "-t", "%.3f" % dur, "-i", str(src), "-vf", vf, "-an",
             "-c:v", "libx264", "-crf", str(crf_264), "-preset", "slow", "-movflags", "+faststart", str(mp4)])
        if size_mb(webm) < 3.0 and size_mb(mp4) < 3.0:
            break
    print("  clip  %-8s %4.1f s  webm %.2f MB  mp4 %.2f MB" % (name, dur, size_mb(webm), size_mb(mp4)))
    return mp4


def contact(path, name, dur):
    """Eight frames of a cut in one picture: what is looked at before anything is uploaded."""
    folder = OUT / "contact"
    folder.mkdir(parents=True, exist_ok=True)
    step = max(dur / 8.0, 0.1)
    run([FF, "-y", "-v", "error", "-i", str(path), "-vf", "fps=1/%.3f,scale=480:-2,tile=4x2" % step, "-frames:v", "1",
         str(folder / (name + ".jpg"))])


def music():
    if not MUSIC.exists():
        if not MUSIC_SRC.exists():
            sys.exit("store_clips: no score at %s" % MUSIC_SRC)
        MUSIC.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(MUSIC_SRC, MUSIC)
    return MUSIC


# PawShot.cpp's EStep values as PAW_STEP logs them (its kind number, then the step's argument).
STEP_KINDS = {"paw.Hold": 18, "paw.Release": 19, "paw.Clip": 22}


def step_time(take, step, nth=0):
    """Seconds into a take at which its nth `step` (a paw.* name in STEP_KINDS) ran: PAW_STEP frames in the take's log,
    counted from its paw.Clip step."""
    import re
    log = (ROOT / "Saved" / "Logs" / ("PawStoreClips_%s.log" % take)).read_text(encoding="utf-8", errors="replace")
    steps = [(int(m.group(1)), int(m.group(2))) for m in re.finditer(r"PAW_STEP frame (\d+): (\d+) ", log)]
    clip = next(f for f, kind in steps if kind == STEP_KINDS["paw.Clip"])
    hits = [f for f, kind in steps if kind == STEP_KINDS[step] and f >= clip]
    return (hits[nth] - clip) / FPS


def cut_trailer():
    folder = OUT / "trailer"
    folder.mkdir(parents=True, exist_ok=True)
    parts = []
    for i, (take, start, beats) in enumerate(TRAILER):
        if isinstance(start, tuple):
            step, after, on_beat = start
            start = step_time(take, step) + after - on_beat * BEAT
            if start < 0:
                sys.exit("store_clips: %s's moment comes too early in its take for beat %d" % (take, on_beat))
        part = folder / ("part_%02d.mkv" % i)
        # The frame count of each cut is rounded on its own END beat, so the cuts never drift off the grid.
        b0 = sum(b for _t, _s, b in TRAILER[:i])
        frames = round((b0 + beats) * BEAT * FPS) - round(b0 * BEAT * FPS)
        vf = "scale=1920:1080,format=yuv444p"
        if take in HOLD_FROM:
            keep = round((HOLD_FROM[take] - start) * FPS)
            if not 0 < keep < frames:
                sys.exit("store_clips: %s's hold at %.2f s is outside its cut" % (take, HOLD_FROM[take]))
            vf = "trim=end_frame=%d,tpad=stop_mode=clone:stop_duration=%.3f,%s" % (keep, frames / FPS, vf)
        run([FF, "-y", "-v", "error", "-ss", "%.3f" % start, "-i", str(TAKES / (take + ".mkv")), "-frames:v", str(frames),
             "-vf", vf, "-c:v", "libx264", "-crf", "10", "-preset", "fast", "-r", str(FPS), str(part)])
        parts.append(part)
        print("  cut   %-12s beat %3d-%3d  from %.2f s" % (take, START_BEAT + b0, START_BEAT + b0 + beats, start))
    # The end card from END_FADE_BEATS before the body's end: the last shot crossfades into it, the logo drops in on the
    # body's last beat (a bar line) and dances to the end.
    body = sum(b for _t, _s, b in TRAILER)
    body_frames = round(body * BEAT * FPS)
    fade_from = round((body - END_FADE_BEATS) * BEAT * FPS)
    total_frames = round((body + END_BEATS) * BEAT * FPS)
    end = folder / "part_end.mkv"
    end_card(total_frames - fade_from, body_frames - fade_from, end)
    listing = folder / "parts.txt"
    listing.write_text("".join("file '%s'\n" % p.as_posix() for p in parts), encoding="utf-8")
    total = total_frames / FPS
    score_from = DOWNBEAT + START_BEAT * BEAT
    out = folder / "pawpocalypse_trailer.mp4"
    graph = ("[0:v]settb=AVTB,fps=%d,format=yuv444p[a];[1:v]settb=AVTB,fps=%d,format=yuv444p[b];"
             "[a][b]xfade=transition=fade:duration=%.4f:offset=%.4f,format=yuv420p[v]"
             % (FPS, FPS, (body_frames - fade_from) / FPS, fade_from / FPS))
    music_in = MUSIC_IN_BEATS * BEAT
    music_out = fade_from / FPS
    run([FF, "-y", "-v", "error", "-f", "concat", "-safe", "0", "-i", str(listing), "-i", str(end),
         "-ss", "%.4f" % score_from, "-i", str(music()), "-filter_complex", graph, "-map", "[v]", "-map", "2:a",
         "-t", "%.4f" % total,
         "-af", "afade=t=in:st=0:d=%.4f:curve=tri,afade=t=out:st=%.4f:d=%.4f:curve=qsin"
         % (music_in, music_out, total - music_out),
         "-c:v", "libx264", "-crf", "16", "-preset", "slow", "-pix_fmt", "yuv420p", "-profile:v", "high", "-r", str(FPS),
         "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(out)])
    for p in parts + [listing, end]:
        p.unlink()
    print("  trailer  %.1f s  %.1f MB  (score from beat %d; the drop on beat %d)" % (total, size_mb(out), START_BEAT, DROP_BEAT))
    contact(out, "trailer", total)
    return out


def end_card(frames, logo_at, out):
    """The trailer's end card, `frames` long at FPS: the capsule's picture (store_art_game.py's scene at 1920x1080, the
    main capsule's shares, its logo layer left out) pushing in slowly, and from frame `logo_at` the logo
    (store_title_gif.py's dance, one loop a bar from that downbeat) dropping in with a little overshoot, then dancing."""
    import subprocess
    from PIL import Image
    sys.path.insert(0, str(ROOT / "tools"))
    import store_art_game as AG
    import store_title_gif as TG
    W, H = 1920, 1080
    scene = AG.scene(W, H, "recreated", logo_w=0.66, **END_HERO)
    scene.layers = [(n, im) for n, im in scene.layers if n != "logo"]     # its room kept (the fliers stay under it)
    bg = scene.flat().convert("RGB")
    TG.FPS, TG.LOOP_S = FPS, 4 * BEAT
    loop = list(TG.frames(1600))
    rest = loop[0].getchannel("A").getbbox()
    scale = W * END_LOGO_W / (rest[2] - rest[0])
    loop = [im.convert("RGBa").resize((round(im.width * scale), round(im.height * scale)), Image.LANCZOS).convert("RGBA")
            for im in loop]
    rest = loop[0].getchannel("A").getbbox()
    lx, ly = round((W - loop[0].width) / 2), round(H * END_LOGO_TOP - rest[1])
    ff = subprocess.Popen([FF, "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (W, H),
                           "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-crf", "10", "-preset", "fast",
                           "-pix_fmt", "yuv444p", str(out)], stdin=subprocess.PIPE)
    pop = 0.35 * FPS
    for i in range(frames):
        s = 1.0 + 0.035 * i / max(1, frames - 1)                         # the slow push-in
        big = bg.resize((round(W * s), round(H * s)), Image.BICUBIC)
        x0, y0 = (big.width - W) // 2, (big.height - H) // 2
        frame = big.crop((x0, y0, x0 + W, y0 + H)).convert("RGBA")
        j = i - logo_at
        if j >= 0:
            im = loop[j % len(loop)]
            p = min(1.0, j / pop)
            grow = 0.72 + 0.28 * (1 + 2.70158 * (p - 1) ** 3 + 1.70158 * (p - 1) ** 2)   # ease out, overshooting a little
            alpha = min(1.0, j / (0.12 * FPS))
            if grow != 1.0:
                g = im.convert("RGBa").resize((max(1, round(im.width * grow)), max(1, round(im.height * grow))),
                                                Image.BICUBIC).convert("RGBA")
            else:
                g = im
            if alpha < 1.0:
                g = g.copy()
                g.putalpha(g.getchannel("A").point(lambda v: round(v * alpha)))
            # grown about the foot's middle, so it lands on its line
            cx, fy = lx + im.width / 2, ly + rest[3]
            frame.alpha_composite(g, (round(cx - g.width / 2), round(fy - rest[3] * grow)))
        ff.stdin.write(frame.convert("RGB").tobytes())
    ff.stdin.close()
    if ff.wait() != 0:
        sys.exit("store_clips: the end card did not encode")


def cut_all():
    wanted = {part[0] for g in GIFS.values() for part in g["parts"]} | {g[0] for g in KEYED_GIFS.values()}
    missing = sorted((wanted | {t for t, _s, _d in list(CLIPS.values()) + TRAILER}) - {p.stem for p in TAKES.glob("*.mkv")})
    if missing:
        sys.exit("store_clips: no take for %s (record it first)" % ", ".join(missing))
    for old in (OUT / "gif").glob("*.gif") if (OUT / "gif").exists() else []:
        if old.stem in GIFS or old.stem in KEYED_GIFS:
            old.unlink()
    for name, spec in GIFS.items():
        if any(TAKES_LIST[part[0]]["ui"] for part in spec["parts"]) and name not in UI_GIFS:
            sys.exit("store_clips: the GIF %s is cut from a take with the widgets (no text in the GIFs)" % name)
        path, total = cut_gif(name, spec)
        contact(path, "gif_" + name, total)
    for name, (take, start, end, crop) in KEYED_GIFS.items():
        contact(cut_keyed_gif(name, take, start, end, crop), "gif_" + name, end - start)
    for name, (take, start, dur) in CLIPS.items():
        if TAKES_LIST[take]["ui"]:
            sys.exit("store_clips: the clip %s is cut from a take with the widgets" % name)
        contact(cut_clip(name, take, start, dur), "clip_" + name, min(dur, 12.0))
    cut_trailer()


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", nargs="*", help="record only these takes")
    ap.add_argument("--cut", action="store_true", help="cut only, from the takes on disk")
    ap.add_argument("--trailer", action="store_true", help="cut only the trailer, from the takes on disk")
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args(argv)
    if args.trailer:
        cut_trailer()
        return 0
    if args.list:
        for name, t in TAKES_LIST.items():
            print("%-12s %-5s %4.1f s  %s" % (name, "ui" if t["ui"] else "field", t["seconds"], t["what"]))
        return 0
    if not args.cut:
        found = unreal_procs.blocking()
        if found:
            print("store_clips: an Unreal process of this project is running; close it first")
            unreal_procs.print_blocking(found)
            return 2
        names = args.only or list(TAKES_LIST)
        unknown = [n for n in names if n not in TAKES_LIST]
        if unknown:
            sys.exit("store_clips: no take named %s (--list)" % ", ".join(unknown))
        failed = [n for n in names if not record(n, TAKES_LIST[n])]
        if failed:
            print("store_clips: FAILED takes: %s" % ", ".join(failed))
            return 1
        if args.only:
            return 0
    cut_all()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
