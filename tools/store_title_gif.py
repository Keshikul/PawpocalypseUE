"""The Steam page's title GIF: PAWPOCALYPSE, its letters dancing, on a clear background (designer, 2026-12-01: "they are
text gifs with no background. So maybe we can animate the title text. A gif where pawpocalypse letter dance a bit");
with --text, the About section's headings in the same lettering (the reference pages' 780x100 title strips).

    py tools/store_title_gif.py [--width 780] [--matte 1b2838] [--out build/steam/clips/gif/title_dance.gif]
    py tools/store_title_gif.py --text "A CARD EVERY LEVEL" --height 100 --out .../heading_cards.gif   (flat, no paws,
                                 left-aligned in a 780 x 100 strip, a gentler dance)

The letters are the recreated logo's (Drive Logo/recreated/source/recreate.py: Boogaloo, the measured colours, the
outline, the toasted feet), each rendered ALONE on the logo's own canvas (so it sits exactly where the logo puts it),
then moved: a hop that runs along the word, a tilt that rocks alternate letters against each other on the beat, a
squash as each lands; the paw prints wave. One loop (LOOP_S) repeats seamlessly. Rendered at 2x and scaled down per
frame. A GIF has one-bit transparency: the soft edge pixels are blended toward the page's colour (`--matte`, Steam's
dark blue by default) before the cut, so no light fringe shows on the store page.
"""
import argparse
import math
import subprocess
import sys
import tempfile
from pathlib import Path

import imageio_ffmpeg
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
LOGO_SRC = Path(r"G:\My Drive\Games\Pawpocalypse\Promotional\Logo\recreated\source")
OUT = ROOT.parent / "build" / "steam" / "clips" / "gif" / "title_dance.gif"
FPS = 30
LOOP_S = 2.4          # one loop: the hop runs along the word once, the rock swings twice
HOP = 0.16            # a letter's hop, a share of the word's height
TILT_DEG = 5.0
SQUASH = 0.10
PAW_WAVE_DEG = 12.0


def load_recreate():
    sys.path.insert(0, str(LOGO_SRC))
    import recreate as R   # noqa: E402
    import compare as C    # noqa: E402
    return R, C.LOOK


def layers(scale, text=None):
    """[(name, RGBA canvas)] for each letter alone and each paw alone, all on the logo's canvas; and the whole logo. With
    text: that text in the lettering, flat (no smile warp) and without the paw prints."""
    import dataclasses
    R, look = load_recreate()
    if text:
        look = dataclasses.replace(look, word=text, paws=False, end_stretch=1.0)
    whole_mask = R.letters_mask
    full_m = whole_mask(look, scale)
    cols = np.nonzero(full_m.max(axis=0) > 0.5)[0]
    out = []
    word = look.word

    def only_letter(i):
        def mask(lk, sc):
            # the word laid out as letters_mask does, but only letter i drawn: split the full mask at the gaps between
            # letters (their columns), so the letter keeps its place and its warp
            return letter_masks[i]
        return mask
    # Split the whole word's mask into its letters by rendering the word up to each letter (the advance of each letter).
    letter_masks = split_letters(R, look, scale, full_m)
    paw_mask = R.paw_mask
    for i, ch in enumerate(word):
        if not ch.strip():
            continue   # a space: nothing to draw
        R.letters_mask = only_letter(i)
        R.paw_mask = lambda *a, **k: np.zeros((2, 2))
        out.append(("letter %d %s" % (i, ch), R.render(look, scale)))
    R.letters_mask = lambda lk, sc: np.zeros_like(full_m)
    R.paw_mask = paw_mask
    paws = R.render(look, scale)
    R.letters_mask = whole_mask
    whole = R.render(look, scale)
    if not look.paws:
        return out, whole
    a = np.asarray(paws)
    half = a.shape[1] // 2
    left, right = a.copy(), a.copy()
    left[:, half:] = 0
    right[:, :half] = 0
    out.append(("paw left", Image.fromarray(left, "RGBA")))
    out.append(("paw right", Image.fromarray(right, "RGBA")))
    return out, whole


def split_letters(R, look, scale, full_m):
    """Each letter's own unwarped mask, cut out of the word's: the word set again with only letter i drawn (the same
    font, size and advances as letters_mask), aligned to the word's mask by the word's first inked column."""
    from PIL import ImageDraw
    size = 400
    f = R._font(look, size)
    probe = Image.new("L", (size * 2, size * 2))
    ImageDraw.Draw(probe).text((size // 2, size // 2), "H", font=f, fill=255)
    hb = probe.getbbox()
    k = look.cap_mid * scale / (hb[3] - hb[1])
    f = R._font(look, max(8, round(size * k)))
    H = int(576 * scale)
    advances = [f.getlength(c) * look.width_scale + look.tracking * scale for c in look.word]
    total = sum(advances) - look.tracking * scale
    canvases = []
    whole = Image.new("L", (int(total + 200 * scale), H), 0)
    x = 100 * scale
    for c, adv in zip(look.word, advances):
        g = Image.new("L", (int(f.getlength(c) + 200 * scale), H), 0)
        ImageDraw.Draw(g).text((100 * scale, 0), c, font=f, fill=255)
        if look.width_scale != 1.0:
            g = g.resize((max(1, round(g.width * look.width_scale)), H), Image.LANCZOS)
        one = Image.new("L", whole.size, 0)
        one.paste(Image.new("L", g.size, 255), (round(x - 100 * scale * look.width_scale), 0), g)
        whole.paste(Image.new("L", g.size, 255), (round(x - 100 * scale * look.width_scale), 0), g)
        canvases.append(np.asarray(one, float) / 255.0)
        x += adv
    a = np.asarray(whole, float) / 255.0
    ys, xs = np.nonzero(a > 0.5)
    x0, x1, top = xs.min(), xs.max() + 1, ys.min()
    t = int(look.top * scale)
    rows = min(H - t, a.shape[0] - top)
    masks = []
    for one in canvases:
        m = np.zeros_like(full_m)
        m[t:t + rows] = one[top:top + rows, x0:x1]
        masks.append(m)
    # every letter's mask together is the word's (the same layout): a check that the split is the letters_mask layout
    # (compared as shapes: where two letters overlap, as T and T can, the word's mask blends their soft edges)
    if ((np.maximum.reduce(masks) > 0.5) != (full_m > 0.5)).mean() > 0.001:
        raise SystemExit("store_title_gif: the letters do not add up to the word (recreate.letters_mask changed?)")
    return masks


def crop(im):
    box = im.getchannel("A").getbbox()
    return im.crop(box), box


def frames(width, height=None, text=None, align="center"):
    """The loop's frames: the whole drawing scaled to `width` (its own aspect), or with `height` fitted into a width x
    height strip (aligned left or centred, a gentler dance for a heading)."""
    canvases, whole = layers(0.5, text)
    hop, tilt_deg = (HOP, TILT_DEG) if not text else (HOP * 0.55, TILT_DEG * 0.6)
    # the logo canvas is ~1925 px wide at scale 0.5: the output width decides the final size
    pieces = [(name, *crop(c)) for name, c in canvases]
    wb = whole.getchannel("A").getbbox()
    margin_top = int((wb[3] - wb[1]) * (hop + 0.06))
    margin_side = int((wb[3] - wb[1]) * 0.08)
    W = (wb[2] - wb[0]) + 2 * margin_side
    H = (wb[3] - wb[1]) + margin_top + int((wb[3] - wb[1]) * 0.06)
    ox, oy = margin_side - wb[0], margin_top - wb[1]
    word_h = wb[3] - wb[1]
    letters = [p for p in pieces if p[0].startswith("letter")]
    paws = [p for p in pieces if p[0].startswith("paw")]
    n = len(letters)
    if height:
        k = min(height * 0.8 / H, (width - 16) / W)
        fit = (max(1, round(W * k)), max(1, round(H * k)))
        at = (8 if align == "left" else (width - fit[0]) // 2, (height - fit[1]) // 2)
    else:
        fit, at = (width, round(H * width / W)), (0, 0)
    total = round(LOOP_S * FPS)
    for f in range(total):
        t = f / total                       # 0..1 through the loop
        canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        for side, (name, img, box) in enumerate(paws):
            ang = PAW_WAVE_DEG * math.sin(2 * math.pi * (2 * t + side * 0.5)) * (1 if side == 0 else -1)
            r = img.rotate(ang, resample=Image.BICUBIC, expand=True)
            cx, cy = (box[0] + box[2]) / 2 + ox, (box[1] + box[3]) / 2 + oy
            canvas.alpha_composite(r, (round(cx - r.width / 2), round(cy - r.height / 2)))
        for i, (name, img, box) in enumerate(letters):
            # the hop: a wave along the word, each letter in the air for 30 % of the loop
            p = (t - i / n * 0.55) % 1.0
            up = math.sin(math.pi * p / 0.3) if p < 0.3 else 0.0
            lift = hop * word_h * up
            # the landing squash just after the hop, and a little stretch in the air
            land = math.sin(math.pi * (p - 0.3) / 0.1) if 0.3 <= p < 0.4 else 0.0
            sy = 1.0 + 0.06 * up - SQUASH * land
            sx = 1.0 - 0.03 * up + SQUASH * 0.7 * land
            tilt = tilt_deg * math.sin(2 * math.pi * 2 * t + math.pi * i)     # neighbours rock against each other
            w, h = img.size
            s = img.resize((max(1, round(w * sx)), max(1, round(h * sy))), Image.LANCZOS)
            s = s.rotate(tilt, resample=Image.BICUBIC, expand=True)
            # anchored at the letter's foot: the squash keeps the foot on the line
            foot_x, foot_y = (box[0] + box[2]) / 2 + ox, box[3] + oy - lift
            canvas.alpha_composite(s, (round(foot_x - s.width / 2), round(foot_y - s.height + (s.height - h * sy) / 2)))
        frame = canvas.resize(fit, Image.LANCZOS)
        if height:
            strip = Image.new("RGBA", (width, height), (0, 0, 0, 0))
            strip.alpha_composite(frame, at)
            frame = strip
        yield frame


def write_gif(images, out, matte):
    tmp = Path(tempfile.mkdtemp(prefix="paw_title_"))
    mr, mg, mb = (int(matte[i:i + 2], 16) for i in (0, 2, 4))
    for i, im in enumerate(images):
        a = np.asarray(im).astype(float)
        alpha = a[..., 3:4] / 255.0
        rgb = a[..., :3] * alpha + np.array([mr, mg, mb]) * (1 - alpha)     # the soft edge blended toward the page
        keep = (alpha[..., 0] >= 0.5) * 255
        Image.fromarray(np.dstack([rgb, keep]).astype(np.uint8), "RGBA").save(tmp / ("f_%04d.png" % i))
    out.parent.mkdir(parents=True, exist_ok=True)
    ff = imageio_ffmpeg.get_ffmpeg_exe()
    graph = ("[0:v]split[a][b];[a]palettegen=max_colors=255:reserve_transparent=1:stats_mode=full[p];"
             "[b][p]paletteuse=alpha_threshold=128:dither=sierra2_4a")
    subprocess.run([ff, "-y", "-v", "error", "-framerate", str(FPS), "-i", str(tmp / "f_%04d.png"),
                    "-filter_complex", graph, "-loop", "0", str(out)], check=True)
    for p in tmp.glob("*.png"):
        p.unlink()
    tmp.rmdir()


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--width", type=int, default=780)
    ap.add_argument("--height", type=int, default=0, help="a strip this tall (the text fitted in it); 0: the drawing's aspect")
    ap.add_argument("--text", default="", help="a heading in the lettering instead of the logo")
    ap.add_argument("--align", default="", help="left or center (default: left for a heading, center for the logo)")
    ap.add_argument("--matte", default="1b2838", help="the page colour the soft edges are blended toward (hex)")
    ap.add_argument("--out", default=str(OUT))
    a = ap.parse_args(argv)
    out = Path(a.out)
    align = a.align or ("left" if a.text else "center")
    write_gif(list(frames(a.width, a.height or None, a.text or None, align)), out, a.matte)
    im = Image.open(out)
    print("store_title_gif: %s  %dx%d  %d frames at %d fps  %.2f MB" % (out, im.width, im.height, im.n_frames, FPS,
                                                                       out.stat().st_size / 1048576))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
