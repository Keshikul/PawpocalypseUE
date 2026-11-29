"""The bosses' portraits for the Summon button (D35, concept C5; playtest 2026-11-26, notes 33 and 42).

Each boss's own drawing (SourceArt/svg/bosses/boss_<id>.svg, made by make_sweet_art) set in a round sticker: a cream disc,
the whole boss fitted inside it, an ink ring. Written as ui/ui_icon_boss_<id>.svg (128 x 128), so tools/raster_svg.py's
icon group rasterises it and tools/pack_ui_atlas.py packs it with the other 128 px icons.

    import boss_portraits; boss_portraits.write(out_ui_dir, bosses_dir)   # build_art calls this after the generators

Never hand-edit the output: change this, then py tools/art/build_art.py.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import palette as PAL  # noqa: E402

BOSSES = ("park_tyrant", "rival_champion", "void_god", "factory_foreman", "litter_king")
SIZE = 128
DISC = "#FFECD6"          # the concept's warm cream behind the face (review_boss_summon.portrait)
RING_PX = 5.0
ROOT_TAG = re.compile(r"<svg\b[^>]*>", re.S)
VIEWBOX = re.compile(r'viewBox="([^"]+)"')


def visible_box(boss_svg: str, view: str) -> str:
    """The drawing's visible square, in its own units: the opaque pixels' bounds (resvg at 512 px), squared about their
    centre, with a small margin. Each boss sits differently in its canvas (the Park Tyrant low and to one side)."""
    import io
    import resvg_py
    from PIL import Image
    vx, vy, vw, vh = (float(x) for x in view.split())
    px = 512
    png = bytes(resvg_py.svg_to_bytes(svg_string=boss_svg, width=px, height=px))
    box = Image.open(io.BytesIO(png)).convert("RGBA").getchannel("A").getbbox()
    if not box:
        return view
    x0, y0, x1, y1 = box
    side = max(x1 - x0, y1 - y0) * 1.06
    cx, cy = (x0 + x1) / 2.0, (y0 + y1) / 2.0
    s = vw / px
    return "%.2f %.2f %.2f %.2f" % (vx + (cx - side / 2.0) * s, vy + (cy - side / 2.0) * s, side * s, side * s)


def portrait(boss_svg: str) -> str:
    """The round portrait around one boss drawing (its inner markup kept as drawn)."""
    head = ROOT_TAG.search(boss_svg)
    if not head:
        raise SystemExit("boss_portraits: no <svg> root")
    view = VIEWBOX.search(head.group(0))
    if not view:
        raise SystemExit("boss_portraits: the boss drawing has no viewBox")
    inner = boss_svg[head.end():boss_svg.rindex("</svg>")]
    crop = visible_box(boss_svg, view.group(1))
    c = SIZE / 2.0
    r = c - RING_PX / 2.0 - 1.0
    fit = SIZE * 0.86  # the whole boss inside the disc, a margin to the ring
    at = (SIZE - fit) / 2.0
    ink = PAL.STICKER["ink"] if hasattr(PAL, "STICKER") and "ink" in PAL.STICKER else "#2A2131"
    return (
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d">\n' % (SIZE, SIZE, SIZE, SIZE)
        + '<defs><clipPath id="disc"><circle cx="%.1f" cy="%.1f" r="%.1f"/></clipPath></defs>\n' % (c, c, r)
        + '<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s"/>\n' % (c, c, r, DISC)
        + '<g clip-path="url(#disc)"><svg x="%.1f" y="%.1f" width="%.1f" height="%.1f" viewBox="%s">%s</svg></g>\n'
        % (at, at, fit, fit, crop, inner)
        + '<circle cx="%.1f" cy="%.1f" r="%.1f" fill="none" stroke="%s" stroke-width="%.1f"/>\n' % (c, c, r, ink, RING_PX)
        + "</svg>\n")


def write(out_ui: Path, bosses: Path) -> list:
    out_ui = Path(out_ui)
    written = []
    for bid in BOSSES:
        src = Path(bosses) / ("boss_%s.svg" % bid)
        text = src.read_text(encoding="utf-8")
        dest = out_ui / ("ui_icon_boss_%s.svg" % bid)
        dest.write_text(portrait(text), encoding="utf-8", newline="\n")
        written.append(dest.name)
    return written


if __name__ == "__main__":
    root = Path(__file__).resolve().parent.parent.parent / "SourceArt" / "svg"
    print(write(root / "ui", root / "bosses"))
