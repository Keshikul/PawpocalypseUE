"""A square GIF that follows the cat through a recorded take (store_clips.py takes with paw.Camera: their logs carry
PAW_CAM <frame> <u> <v>, where the cat is on screen each frame). Made 2026-12-05 for the Rainbow Poop before/after.

    py tools/follow_gif.py TAKE START END OUT.gif [--box 720] [--size 600] [--fps 30]

START / END are seconds into the take. The crop's centre is the cat's place smoothed over half a second (no jitter)."""
import argparse
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

import imageio_ffmpeg
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
TAKES = ROOT.parent / "build" / "steam" / "clips" / "takes"
FF = imageio_ffmpeg.get_ffmpeg_exe()
TAKE_FPS = 60


def cam_track(take):
    log = (ROOT / "Saved" / "Logs" / ("PawStoreClips_%s.log" % take)).read_text(encoding="utf-8", errors="replace")
    track = {int(m.group(1)): (float(m.group(2)), float(m.group(3)))
             for m in re.finditer(r"PAW_CAM (\d+) ([\d.]+) ([\d.]+)", log)}
    if not track:
        raise SystemExit("follow_gif: %s's log has no PAW_CAM lines (record it with paw.Camera)" % take)
    return track


def smoothed(track, frame, half=15):
    pts = [track[f] for f in range(frame - half, frame + half + 1) if f in track]
    return sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("take")
    ap.add_argument("start", type=float)
    ap.add_argument("end", type=float)
    ap.add_argument("out")
    ap.add_argument("--box", type=int, default=720)
    ap.add_argument("--size", type=int, default=600)
    ap.add_argument("--fps", type=int, default=30)
    a = ap.parse_args()
    track = cam_track(a.take)
    tmp = Path(tempfile.mkdtemp(prefix="follow_gif_"))
    try:
        subprocess.run([FF, "-y", "-v", "error", "-ss", "%.3f" % a.start, "-t", "%.3f" % (a.end - a.start),
                        "-i", str(TAKES / (a.take + ".mkv")), "-vf", "fps=%d" % a.fps, str(tmp / "f_%05d.png")], check=True)
        frames = sorted(tmp.glob("f_*.png"))
        step = TAKE_FPS // a.fps
        first = round(a.start * TAKE_FPS)
        for i, f in enumerate(frames):
            im = Image.open(f).convert("RGB")
            u, v = smoothed(track, first + i * step)
            cx = min(max(u * im.width, a.box / 2), im.width - a.box / 2)
            cy = min(max(v * im.height, a.box / 2), im.height - a.box / 2)
            box = (round(cx - a.box / 2), round(cy - a.box / 2), round(cx - a.box / 2) + a.box, round(cy - a.box / 2) + a.box)
            im.crop(box).resize((a.size, a.size), Image.LANCZOS).save(tmp / ("c_%05d.png" % i))
        out = Path(a.out)
        out.parent.mkdir(parents=True, exist_ok=True)
        graph = ("[0:v]split[a][b];[a]palettegen=max_colors=192:stats_mode=full[p];"
                 "[b][p]paletteuse=dither=bayer:bayer_scale=5:diff_mode=rectangle")
        subprocess.run([FF, "-y", "-v", "error", "-framerate", str(a.fps), "-i", str(tmp / "c_%05d.png"),
                        "-filter_complex", graph, "-loop", "0", str(out)], check=True)
        print("follow_gif: %s  %d frames  %.2f MB" % (out, len(frames), out.stat().st_size / 1e6))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
