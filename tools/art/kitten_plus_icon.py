"""Extra Kittens' icon (D35, concept C6 option C; playtest 2026-11-26, note 38): the shop's kitten with a Stardust plus.

The skill was renamed Extra Kittens (D-l) but kept its heart. Option C says "kittens, from the tree" and stays apart from the
shop's Kitten Count line: the same kitten (ui/ui_icon_upgrade_kitten_count.svg, the Sticker Box icon) with a round Stardust
badge carrying a plus, bottom right. The achievement Big Family (br_vitality_5) takes the same picture.

    import kitten_plus_icon; kitten_plus_icon.write(out_svg_root)   # build_art calls this after the Sticker icons

Never hand-edit the output: change this, then py tools/art/build_art.py.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import palette as PAL  # noqa: E402

ROOT_TAG = re.compile(r"<svg\b[^>]*>", re.S)
VIEWBOX = re.compile(r'viewBox="([^"]+)"')
INK = "#2A2131"
PLUS = "#FFFDF6"
STAR_FILL = "#8B6BEF"   # the Stardust star's body (sticker_art's icon; the tree's price chips)


def picture(kitten_svg: str, px: int) -> str:
    head = ROOT_TAG.search(kitten_svg)
    view = VIEWBOX.search(head.group(0)).group(1)
    inner = kitten_svg[head.end():kitten_svg.rindex("</svg>")]
    stardust = STAR_FILL  # the badge in the Stardust star's own violet, so it says "Stardust"
    # The badge, in the 128 grid: the review sheet's 52 px disc at the bottom right, an ink edge, a cream plus.
    cx, cy, r = 98.0, 97.0, 24.0
    arm, bar = 13.0, 7.0
    return (
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128" width="%d" height="%d">\n' % (px, px)
        + '<svg x="0" y="0" width="128" height="128" viewBox="%s">%s</svg>\n' % (view, inner)
        + '<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s" stroke="%s" stroke-width="6"/>\n' % (cx, cy, r, stardust, INK)
        + '<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="2" fill="%s"/>\n' % (cx - arm, cy - bar / 2, 2 * arm, bar, PLUS)
        + '<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="2" fill="%s"/>\n' % (cx - bar / 2, cy - arm, bar, 2 * arm, PLUS)
        + "</svg>\n")


def write(root: Path) -> list:
    root = Path(root)
    kitten = (root / "ui" / "ui_icon_upgrade_kitten_count.svg").read_text(encoding="utf-8")
    out = []
    for rel, px in (("skills/skill_vitality.svg", 64), ("ui/achievement_br_vitality_5.svg", 128)):
        dest = root / rel
        dest.write_text(picture(kitten, px), encoding="utf-8", newline="\n")
        out.append(rel)
    return out


if __name__ == "__main__":
    print(write(Path(__file__).resolve().parent.parent.parent / "SourceArt" / "svg"))
