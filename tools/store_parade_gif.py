"""The Steam page's enemy parade GIF: every enemy of the game in one line, marching across a clear background, the cat
hopping after them (designer, 2026-12-01: "we need a gif with empty background that shows the enemies in a line").

    py tools/store_parade_gif.py [--width 1200] [--height 170] [--seconds 12] [--matte 1b2838] [--out ...]

The enemies are the game's own drawings (SourceArt/svg/creatures, the Sticker Box cast) with their white die-cut rim, as
tools/pack_atlas.py rasters them, at their game sizes relative to each other (EnemyData.sprite_target_px, the largest use
of each drawing), realm by realm from the Backyard to the Litterbox Dimension, each realm's regulars, then its signature;
the fliers hover. They face left (the art's way) and march left; the line is one loop long, so the GIF repeats seamlessly
(the march's speed is the line's length over --seconds). Walkers waddle (a bob on each step and a rock), fliers bob and
flap (a squeeze). The cat (stage 1) closes the line, hopping. Rendered at 2x, scaled down per frame; the soft edges
blended toward --matte (the page's colour) and cut at half alpha (a GIF has one-bit transparency).
"""
import argparse
import csv
import math
import subprocess
import sys
import tempfile
from pathlib import Path

import imageio_ffmpeg
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import pack_atlas as PA  # noqa: E402

SVG = ROOT / "SourceArt" / "svg"
OUT = ROOT.parent / "build" / "steam" / "clips" / "gif" / "enemy_parade.gif"
FPS = 30
SS = 2   # supersampling
REALMS = ["backyard", "alley", "park", "rooftop", "sewer", "turf", "portal", "mythic", "kitchen", "vet", "factory",
          "litterbox"]


def cast():
    """[(stem, game px, flier)] in parade order: realm by realm, regulars before the signature, each drawing once."""
    rows = list(csv.DictReader(open(ROOT / "Data" / "EnemyData.csv", encoding="utf-8")))
    size, flier = {}, {}
    for r in rows:
        stem = r["texture_path"].split("/")[-1][:-4]
        size[stem] = max(size.get(stem, 0.0), float(r["sprite_target_px"]))
        flier[stem] = r["movement"] == "FLIER"
    order, seen = [], set()
    for realm in REALMS:
        mine = [r for r in rows if r["id"].startswith(realm + "_")]
        mine.sort(key=lambda r: (r["is_signature"] == "true", "gristle" in r["id"], r["id"]))
        for r in mine:
            stem = r["texture_path"].split("/")[-1][:-4]
            if stem in seen or "golden" in stem:
                continue
            if "gristle" in stem and any("gristle" in s for s in seen):
                continue   # the twelve gristles look alike: one marches
            seen.add(stem)
            order.append((stem, size[stem], flier[stem]))
    order.insert(1, ("enemy_mouse_golden", size["enemy_mouse_golden"], False))
    return order


def render(stem, px):
    folder = "player" if stem.startswith("player_") else "creatures"
    return PA.raster(SVG / folder / (stem + ".svg"), max(8, round(px)))


def frames(width, height, seconds):
    line = cast()
    biggest = max(px for _s, px, _f in line)
    k = height * SS * 0.72 / biggest                 # the biggest enemy fills 72 % of the strip's height
    sprites = [(render(stem, px * k), fl, stem) for stem, px, fl in line]
    cat = render("player_cat_stage_1", 175.0 * k * 0.62)
    gap = int(height * SS * 0.10)
    slots, x = [], 0
    for img, fl, stem in sprites:
        slots.append((x, img, fl, stem))
        x += img.width + gap
    x += gap * 2
    slots.append((x, cat, False, "cat"))
    x += cat.width + gap * 3
    loop = x                                          # the line's length: one loop
    W, H = width * SS, height * SS
    ground = H - int(H * 0.08)
    total = round(seconds * FPS)
    speed = loop / seconds
    for f in range(total):
        t = f / FPS
        canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        shift = speed * t
        for i, (x0, img, fl, stem) in enumerate(slots):
            phase = i * 0.37
            for rep in (0, 1):
                left = x0 - shift + rep * loop + W * 0.02
                if left > W or left + img.width < 0:
                    continue
                if stem == "cat":
                    hop = abs(math.sin(math.pi * (t * 2.2 + phase)))
                    lift = hop * H * 0.10
                    sq = 1.0 - 0.08 * (1 - hop) ** 6
                    im = img.resize((round(img.width * (2 - sq)), round(img.height * sq)), Image.LANCZOS)
                    tilt = 0.0
                elif fl:
                    lift = H * 0.22 + math.sin(2 * math.pi * (t * 1.3 + phase)) * H * 0.05
                    flap = 0.9 + 0.1 * abs(math.cos(2 * math.pi * (t * 3.0 + phase)))
                    im = img.resize((img.width, max(1, round(img.height * flap))), Image.LANCZOS)
                    tilt = 4.0 * math.sin(2 * math.pi * (t * 1.3 + phase))
                else:
                    step = t * 3.2 + phase
                    lift = abs(math.sin(math.pi * step)) * H * 0.045
                    tilt = 5.0 * math.sin(math.pi * step)
                    im = img
                if tilt:
                    im = im.rotate(tilt, resample=Image.BICUBIC, expand=True)
                top = ground - im.height - lift
                canvas.alpha_composite(im, (round(left - (im.width - img.width) / 2), round(top)))
        yield canvas.resize((width, height), Image.LANCZOS)


def write_gif(images, out, matte, fps=FPS):
    tmp = Path(tempfile.mkdtemp(prefix="paw_gif_"))
    mr, mg, mb = (int(matte[i:i + 2], 16) for i in (0, 2, 4))
    for i, im in enumerate(images):
        a = np.asarray(im).astype(float)
        alpha = a[..., 3:4] / 255.0
        rgb = a[..., :3] * alpha + np.array([mr, mg, mb]) * (1 - alpha)
        keep = (alpha[..., 0] >= 0.5) * 255
        Image.fromarray(np.dstack([rgb, keep]).astype(np.uint8), "RGBA").save(tmp / ("f_%04d.png" % i))
    out.parent.mkdir(parents=True, exist_ok=True)
    graph = ("[0:v]split[a][b];[a]palettegen=max_colors=255:reserve_transparent=1:stats_mode=full[p];"
             "[b][p]paletteuse=alpha_threshold=128:dither=sierra2_4a:diff_mode=rectangle")
    subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), "-y", "-v", "error", "-framerate", str(fps), "-i",
                    str(tmp / "f_%04d.png"), "-filter_complex", graph, "-loop", "0", str(out)], check=True)
    for p in tmp.glob("*.png"):
        p.unlink()
    tmp.rmdir()


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--width", type=int, default=1200)
    ap.add_argument("--height", type=int, default=170)
    ap.add_argument("--seconds", type=float, default=12.0)
    ap.add_argument("--matte", default="1b2838")
    ap.add_argument("--out", default=str(OUT))
    a = ap.parse_args(argv)
    out = Path(a.out)
    write_gif(frames(a.width, a.height, a.seconds), out, a.matte)
    im = Image.open(out)
    print("store_parade_gif: %s  %dx%d  %d frames  %.2f MB  (%d drawings)" % (out, im.width, im.height, im.n_frames,
                                                                           out.stat().st_size / 1048576, len(cast()) + 1))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
