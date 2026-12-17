"""A candidate economy as a whole Data folder (D49, 2026-12-16): the curve after the first boss, for pawsim to play.

  py tools/econ_curve.py --out DIR [--hp-steps 7,7,7,40,40,40,40,40,40] [--reward-share 0.33]
                         [--unlock-growth 1.0] [--boss-extra 1.0] [--boss name=F ...] [--from DATA]

Copies DATA (default: the project's Data) to DIR and rewrites, from the City Rooftops (tier_4) on:
  - TierData hp_multiplier, so the biome's MAIN enemy (the first of its spawn pool: EnemyData hp x hp_multiplier) rises
    by the given step from the biome before: --hp-steps are the steps into tier_4 .. tier_12 (today 7,7,7,40,40,...).
    The Backyard to the Park (and the Park Tyrant) are never touched: the demo up to the first boss kill stays (D49 T1).
  - TierData reward_multiplier, by the HP's change to the power --reward-share (pay rises by far less than HP; the
    validator's bounds: 1..200 and at most 4 x hp_multiplier); a biome that would pay as much as the next (the ceiling)
    pays the geometric middle of its neighbours, so the pay rises every biome,
  - TierData catnip_to_unlock, by --unlock-growth ^ (k - 3) for tier_k, k >= 4 (1.0: unchanged; a steady change of the
    goal's factor a biome, never one biome alone),
  - BossData total_hp of a boss after the first: by its biome's HP change x --boss-extra (x --boss name=F for one boss),
    rounded to two figures, and its reward_catnip by the HP change to --reward-share.
A cell whose value does not change keeps its text. DIR/changes.tsv lists every changed cell (file, row, column, before,
after). Enemy HP never reads the player (D49, the 2026-12-15 rule): these are data, set from the strength pawsim
measures on arrival.

  py tools/econ_curve.py --show [DATA]   # each biome's main-enemy HP, its step, pay, goal and boss
  py tools/econ_curve.py --self-test
"""
import argparse
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FIRST_CHANGED = 4  # tier_4, the City Rooftops: the first biome after the first boss (the Park Tyrant, tier_3)


def read_csv(path):
    lines = path.read_text(encoding="utf-8").split("\n")
    head = lines[0].split(",")
    rows = [l.split(",") for l in lines[1:] if l]
    return head, rows, lines[-1] == ""


def write_csv(path, head, rows):
    # Bytes, not text: text mode on Windows would write CRLF, and Data/ is LF.
    path.write_bytes(("\n".join([",".join(head)] + [",".join(r) for r in rows]) + "\n").encode("utf-8"))


def num(text):
    return float(text)


def fmt(v):
    return "%.3g" % v


def tier_no(tid):
    return int(tid.split("_")[1])


def load(data):
    th, trows, _ = read_csv(data / "TierData.csv")
    eh, erows, _ = read_csv(data / "EnemyData.csv")
    bh, brows, _ = read_csv(data / "BossData.csv")
    T = {r[th.index("id")]: dict(zip(th, r)) for r in trows}
    E = {r[eh.index("id")]: dict(zip(eh, r)) for r in erows}
    B = {r[bh.index("id")]: dict(zip(bh, r)) for r in brows}
    return T, E, B


def main_hp(T, E, tid):
    t = T[tid]
    return num(E[t["spawn_pool"].split(";")[0]]["hp"]) * num(t["hp_multiplier"])


def steps_of(T, E):
    return [main_hp(T, E, "tier_%d" % k) / main_hp(T, E, "tier_%d" % (k - 1)) for k in range(FIRST_CHANGED, 13)]


def show(data):
    T, E, B = load(data)
    prev = None
    for k in range(1, 13):
        tid = "tier_%d" % k
        t = T[tid]
        hp = main_hp(T, E, tid)
        main = t["spawn_pool"].split(";")[0]
        pay = num(E[main]["reward_catnip"]) * num(t["reward_multiplier"])
        b = B.get(t["boss_data"]) if t["boss_data"] else None
        print("%-8s %-24s HP %9.3g %-7s pay %9.3g goal %8.3g%s" % (
            tid, t["display_name"][:24], hp, ("x%.1f" % (hp / prev)) if prev else "", pay, num(t["catnip_to_unlock"]),
            ("  boss %s HP %.3g (x%.0f its biome's enemy) pays %s" % (b["id"], num(b["total_hp"]), num(b["total_hp"]) / hp,
                                                                      b["reward_catnip"])) if b else ""))
        prev = hp


def build(src, out, hp_steps, reward_share, unlock_growth, boss_extra, boss_each):
    src, out = Path(src), Path(out)
    if out.exists():
        shutil.rmtree(out)
    shutil.copytree(src, out)
    T, E, B = load(src)
    old_steps = steps_of(T, E)
    if len(hp_steps) != len(old_steps):
        sys.exit("econ_curve: --hp-steps needs %d steps (tier_%d .. tier_12)" % (len(old_steps), FIRST_CHANGED))
    changes = []
    th, trows, _ = read_csv(src / "TierData.csv")
    col = {c: th.index(c) for c in th}
    hp_change = {}
    new_hp = main_hp(T, E, "tier_%d" % (FIRST_CHANGED - 1))
    for k in range(FIRST_CHANGED, 13):
        tid = "tier_%d" % k
        new_hp *= hp_steps[k - FIRST_CHANGED]
        hp_change[tid] = new_hp / main_hp(T, E, tid)
    # The pay of each biome first, so it can be held rising: the validator's ceiling (200) can make two biomes pay the
    # same (D49's curve put the Factory on it beside the Litterbox), and the pay rises every biome (PcD46Tests).
    by_tier = {r[col["id"]]: r for r in trows}
    pay = {}
    for k in range(1, 13):
        r = by_tier["tier_%d" % k]
        old_r = num(r[col["reward_multiplier"]])
        if k < FIRST_CHANGED:
            pay[k] = old_r
            continue
        new_m = num(r[col["hp_multiplier"]]) * hp_change["tier_%d" % k]
        pay[k] = min(max(old_r * hp_change["tier_%d" % k] ** reward_share, 1.0), 200.0, 4.0 * max(new_m, 1.0))
    for k in range(11, FIRST_CHANGED - 1, -1):
        if pay[k] >= pay[k + 1]:
            pay[k] = (pay[k - 1] * pay[k + 1]) ** 0.5  # between its neighbours, on the curve's own ratio
    if any(pay[k] >= pay[k + 1] for k in range(FIRST_CHANGED - 1, 12)):
        sys.exit("econ_curve: the pay cannot rise every biome under the ceiling of 200: lower --reward-share")
    for r in trows:
        tid = r[col["id"]]
        if tier_no(tid) < FIRST_CHANGED:
            continue
        f = hp_change[tid]
        old_m, old_r, old_u = num(r[col["hp_multiplier"]]), num(r[col["reward_multiplier"]]), num(r[col["catnip_to_unlock"]])
        new_m = old_m * f
        new_r = pay[tier_no(tid)]
        new_u = old_u * unlock_growth ** (tier_no(tid) - (FIRST_CHANGED - 1))
        for c, old, new in (("hp_multiplier", old_m, new_m), ("reward_multiplier", old_r, new_r),
                            ("catnip_to_unlock", old_u, new_u)):
            if float(fmt(new)) != old:  # the written value changes (not only its text: 340000 is 3.4e+05)
                changes.append(("TierData.csv", tid, c, r[col[c]], fmt(new)))
                r[col[c]] = fmt(new)
    write_csv(out / "TierData.csv", th, trows)
    bh, brows, _ = read_csv(src / "BossData.csv")
    bcol = {c: bh.index(c) for c in bh}
    boss_tier = {t["boss_data"]: tid for tid, t in T.items() if t["boss_data"]}
    for r in brows:
        bid = r[bcol["id"]]
        tid = boss_tier.get(bid)
        if not tid or tier_no(tid) < FIRST_CHANGED:
            continue
        f = hp_change[tid] * boss_extra * boss_each.get(bid, 1.0)
        for c, g in (("total_hp", f), ("reward_catnip", hp_change[tid] ** reward_share)):
            old = num(r[bcol[c]])
            new = old * g
            if c == "total_hp" and abs(g - 1.0) > 1e-9:
                new = float("%.2g" % new)  # a changed HP is round, two figures (D46: the bosses' HP are round numbers)
            if float(fmt(new)) != old:  # the written value changes (not only its text: 340000 is 3.4e+05)
                changes.append(("BossData.csv", bid, c, r[bcol[c]], fmt(new)))
                r[bcol[c]] = fmt(new)
    write_csv(out / "BossData.csv", bh, brows)
    with open(out / "changes.tsv", "w", encoding="utf-8") as f:
        f.write("file\trow\tcolumn\tbefore\tafter\n")
        for c in changes:
            f.write("\t".join(c) + "\n")
    return changes


def self_test():
    fails = []

    def check(what, ok):
        print("%-6s %s" % ("ok" if ok else "FAIL", what))
        if not ok:
            fails.append(what)

    data = ROOT / "Data"
    T, E, B = load(data)
    today = steps_of(T, E)
    with tempfile.TemporaryDirectory() as tmp:
        same = build(data, Path(tmp) / "same", today, 0.33, 1.0, 1.0, {})
        check("today's steps change nothing", not same)
        check("TierData byte for byte", (Path(tmp) / "same" / "TierData.csv").read_bytes() == (data / "TierData.csv").read_bytes())
        check("BossData byte for byte", (Path(tmp) / "same" / "BossData.csv").read_bytes() == (data / "BossData.csv").read_bytes())
        steeper = [s * 2 for s in today]
        build(data, Path(tmp) / "x2", steeper, 0.0, 1.0, 3.0, {"void_god": 2.0})
        T2, E2, B2 = load(Path(tmp) / "x2")
        check("each step doubled", all(abs(a / b - 2.0) < 0.01 for a, b in zip(steps_of(T2, E2), today)))
        check("the Park untouched", all(T2["tier_%d" % k] == T["tier_%d" % k] for k in (1, 2, 3)))
        check("the Park Tyrant untouched", B2["park_tyrant"] == B["park_tyrant"])
        check("reward share 0: pay unchanged", all(T2[t]["reward_multiplier"] == T[t]["reward_multiplier"] for t in T))
        f6 = 2.0 ** 3  # tier_6 is three doubled steps in
        check("the Rival Champion x (its biome x8) x3",
              abs(num(B2["rival_champion"]["total_hp"]) / num(B["rival_champion"]["total_hp"]) - f6 * 3.0) < 0.05 * f6 * 3.0)
        f8 = 2.0 ** 5
        check("the Void God x (its biome x32) x3 x2",
              abs(num(B2["void_god"]["total_hp"]) / num(B["void_god"]["total_hp"]) - f8 * 6.0) < 0.05 * f8 * 6.0)
        build(data, Path(tmp) / "u", today, 0.33, 2.0, 1.0, {})
        T3, _, _ = load(Path(tmp) / "u")
        check("goal growth 2: tier_4 x2, tier_12 x512",
              abs(num(T3["tier_4"]["catnip_to_unlock"]) / num(T["tier_4"]["catnip_to_unlock"]) - 2.0) < 0.02
              and abs(num(T3["tier_12"]["catnip_to_unlock"]) / num(T["tier_12"]["catnip_to_unlock"]) - 512.0) < 5.0)
        # The Factory pushed onto the ceiling (x1000 into it, share 1): it pays between the Vet and the Litterbox.
        onto = list(today)
        onto[11 - FIRST_CHANGED] *= 1e3
        build(data, Path(tmp) / "c", onto, 1.0, 1.0, 1.0, {})
        T5, _, _ = load(Path(tmp) / "c")
        check("pay capped at 200 and 4 x HP", all(num(T5[t]["reward_multiplier"]) <= min(200.0, 4.0 * max(num(T5[t]["hp_multiplier"]), 1.0)) + 1e-6 for t in T5))
        p5 = [num(T5["tier_%d" % k]["reward_multiplier"]) for k in range(1, 13)]
        check("pay rises every biome", all(a < b for a, b in zip(p5, p5[1:])))
        check("a biome on the ceiling pays the middle of its neighbours",
              abs(p5[10] - (p5[9] * p5[11]) ** 0.5) < 0.01 * p5[10])
        nudged = list(today)
        nudged[0] *= 1.0 + 1e-7  # every biome from the Rooftops on moves by a crumb: nothing changes once written
        check("a value the same once written is left as it is", not build(data, Path(tmp) / "n", nudged, 0.33, 1.0, 1.0, {}))
        check("a changed boss HP is round (two figures)",
              all(float("%.2g" % num(b["total_hp"])) == num(b["total_hp"]) for bid, b in B2.items() if bid != "park_tyrant"))
        try:
            build(data, Path(tmp) / "w", [s * 10 for s in today], 3.0, 1.0, 1.0, {})
            check("a pay that cannot rise is refused", False)
        except SystemExit:
            check("a pay that cannot rise is refused", True)
    print("econ_curve self-test: %s" % ("PASS" if not fails else "FAIL"))
    return 1 if fails else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out")
    ap.add_argument("--from", dest="src", default=str(ROOT / "Data"))
    ap.add_argument("--hp-steps")
    ap.add_argument("--reward-share", type=float, default=0.33)
    ap.add_argument("--unlock-growth", type=float, default=1.0)
    ap.add_argument("--boss-extra", type=float, default=1.0)
    ap.add_argument("--boss", action="append", default=[])
    ap.add_argument("--show", nargs="?", const=str(ROOT / "Data"))
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    if a.show:
        show(Path(a.show))
        return 0
    if not a.out:
        ap.error("--out DIR")
    T, E, _ = load(Path(a.src))
    steps = [float(s) for s in a.hp_steps.split(",")] if a.hp_steps else steps_of(T, E)
    each = {k: float(v) for k, v in (b.split("=") for b in a.boss)}
    ch = build(a.src, a.out, steps, a.reward_share, a.unlock_growth, a.boss_extra, each)
    print("econ_curve: %s, %d cells changed (changes.tsv)" % (a.out, len(ch)))
    show(Path(a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
