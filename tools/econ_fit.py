"""Fit the curve after the first boss to D49's targets with pawsim (the night of 2026-12-16/17).

  py tools/econ_fit.py --name NAME [--iters 6] [--seeds 40] [--ttk4 0.6] [--ttk-growth 1.08] [--fight 50]
                       [--share 0.33] [--unlock-growth 1.0] [--start STATE.json]
  py tools/econ_fit.py --self-test

What it fits (D49; the rule of 2026-12-15: enemy HP is data, set from the strength the player is assumed to have on
arriving, never read from the player): each biome from the City Rooftops (tier_4) on gets the main-enemy HP that makes its
live enemies take TARGET seconds of the cat's whole single-target damage in the first minute of the first visit
(pawsim's arrival_ttk, p50 of the games): target(tier_k) = ttk4 x growth^(k-4). The first three biomes, measured on
2026-12-16, sit at 0.47 to 0.87 s (the Park 0.47); after the first boss today 0.016 to 0.2 s. Each boss after the first
gets the HP that makes its first win come FIGHT seconds into the fight clock (p50). The Backyard to the Park and the Park
Tyrant never change (econ_curve.FIRST_CHANGED).

Each iteration: a candidate Data folder (tools/econ_curve.py) -> N games (tools/pawsim_batch.py) -> HP x (target /
measured) ^ 0.7 (damped: a tougher biome is reached later, by a stronger cat), at most x20 or /20 a step. A biome that
fewer than 75 % of the games reach halves its HP and every one after it (a wall first). Results in build/econ/<NAME>/:
state_<i>.json (the HP of every biome and boss), the candidates and the pawsim sets fit_<NAME>_<i>.
"""
import argparse
import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import econ_curve  # noqa: E402
import pawsim_batch  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT.parent / "build" / "econ"
BOSS_TIERS = ["tier_6", "tier_8", "tier_11", "tier_12"]
DAMP = 0.7
MAX_STEP = 20.0
REACH = 0.75


def targets(ttk4, growth):
    return {"tier_%d" % k: ttk4 * growth ** (k - econ_curve.FIRST_CHANGED) for k in range(econ_curve.FIRST_CHANGED, 13)}


def clamp(f):
    return min(max(f, 1.0 / MAX_STEP), MAX_STEP)


def update(hp, boss, measured, reach, fights, beaten, want_ttk, want_fight):
    """One step of the fit: new biome HP and boss HP from the measured p50s (pure: the self-test checks it)."""
    new_hp, new_boss, why = dict(hp), dict(boss), []
    wall = next((t for t in sorted(hp, key=lambda t: int(t.split("_")[1])) if reach.get(t, 0.0) < REACH), None)
    for t in hp:
        k = int(t.split("_")[1])
        if wall and k >= int(wall.split("_")[1]):
            new_hp[t] = hp[t] * 0.5
            why.append("%s halved (a wall at %s)" % (t, wall))
        elif measured.get(t):
            new_hp[t] = hp[t] * clamp((want_ttk[t] / measured[t]) ** DAMP)
    for t in boss:
        if wall and int(t.split("_")[1]) >= int(wall.split("_")[1]):
            new_boss[t] = boss[t] * 0.5
        elif beaten.get(t, 0.0) < REACH:
            new_boss[t] = boss[t] * 0.5
            why.append("%s boss halved (beaten in %.0f %% of the games)" % (t, 100 * beaten.get(t, 0.0)))
        elif fights.get(t):
            new_boss[t] = boss[t] * clamp((want_fight / max(fights[t], 0.05)) ** DAMP)
    return new_hp, new_boss, why


def state_today(data):
    T, E, B = econ_curve.load(data)
    hp = {"tier_%d" % k: econ_curve.main_hp(T, E, "tier_%d" % k) for k in range(econ_curve.FIRST_CHANGED, 13)}
    boss = {t: float(B[T[t]["boss_data"]]["total_hp"]) for t in BOSS_TIERS}
    return hp, boss


def candidate(name, i, hp, boss, share, unlock_growth):
    data = ROOT / "Data"
    T, E, B = econ_curve.load(data)
    hp3 = econ_curve.main_hp(T, E, "tier_%d" % (econ_curve.FIRST_CHANGED - 1))
    order = ["tier_%d" % k for k in range(econ_curve.FIRST_CHANGED, 13)]
    steps = [hp[t] / (hp[order[j - 1]] if j else hp3) for j, t in enumerate(order)]
    # econ_curve scales a boss by its biome's HP change, then by --boss name=F: F carries the rest to the wanted HP.
    each = {}
    for t in BOSS_TIERS:
        change = hp[t] / econ_curve.main_hp(T, E, t)
        bid = T[t]["boss_data"]
        each[bid] = boss[t] / (float(B[bid]["total_hp"]) * change)
    out = OUT / name / ("cand_%d" % i)
    econ_curve.build(data, out, steps, share, unlock_growth, 1.0, each)
    return out


def measure(games):
    ttk, reach, fights, beaten = {}, {}, {}, {}
    n = len(games)
    for k in range(econ_curve.FIRST_CHANGED, 13):
        t = "tier_%d" % k
        reach[t] = sum(t in g["biome_first_min"] for g in games) / n
        ttk[t] = pawsim_batch.pct([g.get("arrival_ttk", {}).get(t) for g in games], 0.5)
    for t in BOSS_TIERS:
        beaten[t] = sum(t in g["boss_first_min"] for g in games) / n
        fights[t] = pawsim_batch.pct([g["boss_first_fight_sec"].get(t) for g in games], 0.5)
    won = sum(g["won"] for g in games) / n
    return ttk, reach, fights, beaten, won


def fit(a):
    d = OUT / a.name
    d.mkdir(parents=True, exist_ok=True)
    want = targets(a.ttk4, a.ttk_growth)
    if a.start:
        s = json.loads(Path(a.start).read_text(encoding="utf-8"))
        hp, boss = s["hp"], s["boss"]
    else:
        hp, boss = state_today(ROOT / "Data")
    for i in range(a.iters):
        data = candidate(a.name, i, hp, boss, a.share, a.unlock_growth)
        sname = "fit_%s_%d" % (a.name, i)
        _quiet_run(sname, a.seeds, a.jobs, data)
        games = pawsim_batch.load(sname)
        ttk, reach, fights, beaten, won = measure(games)
        worst = max([abs(math.log(ttk[t] / want[t])) for t in want if ttk.get(t)] +
                    [abs(math.log(max(fights[t], 0.05) / a.fight)) for t in BOSS_TIERS if fights.get(t)] + [0.0])
        rec = {"iter": i, "hp": hp, "boss": boss, "want_ttk": want, "want_fight": a.fight, "ttk": ttk, "reach": reach,
               "fights": fights, "beaten": beaten, "won": won, "worst_ratio": math.exp(worst), "data": str(data)}
        (d / ("state_%d.json" % i)).write_text(json.dumps(rec, indent=1), encoding="utf-8")
        print("iter %d: won %.0f %%, worst off by x%.2f" % (i, 100 * won, math.exp(worst)))
        for t in want:
            print("  %-8s HP %9.3g  ttk %s (want %.2f)  reached %.0f %%%s" % (
                t, hp[t], "%.3f" % ttk[t] if ttk.get(t) else "-", want[t], 100 * reach[t],
                ("  boss %.3g: fight %s s, beaten %.0f %%" % (boss[t], "%.1f" % fights[t] if fights.get(t) else "-",
                                                              100 * beaten[t])) if t in boss else ""))
        if worst < math.log(1.25) and won >= 0.95:
            print("converged at iteration %d" % i)
            break
        hp, boss, why = update(hp, boss, ttk, reach, fights, beaten, want, a.fight)
        for w in why:
            print("  " + w)
    return 0


def _quiet_run(name, n, jobs, data):
    import contextlib
    import io
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        pawsim_batch.run(name, n, jobs, [], False, data)


def self_test():
    fails = []

    def check(what, ok):
        print("%-6s %s" % ("ok" if ok else "FAIL", what))
        if not ok:
            fails.append(what)

    want = targets(0.6, 1.1)
    check("the Rooftops' target", abs(want["tier_4"] - 0.6) < 1e-12)
    check("the Litterbox's target 0.6 x 1.1^8", abs(want["tier_12"] - 0.6 * 1.1 ** 8) < 1e-12)
    hp = {"tier_4": 100.0, "tier_5": 1000.0}
    boss = {"tier_6": 1e6}
    full = {"tier_4": 1.0, "tier_5": 1.0}
    nh, nb, _ = update(hp, boss, {"tier_4": 0.06, "tier_5": 0.6}, full, {"tier_6": 5.0}, {"tier_6": 1.0},
                       {"tier_4": 0.6, "tier_5": 0.6}, 50.0)
    check("ten times too easy: x10^0.7", abs(nh["tier_4"] - 100.0 * 10 ** 0.7) < 1e-6)
    check("on target: unchanged", abs(nh["tier_5"] - 1000.0) < 1e-9)
    check("a boss ten times too short: x10^0.7", abs(nb["tier_6"] - 1e6 * 10 ** 0.7) < 1e-3)
    nh, _, _ = update(hp, boss, {"tier_4": 0.0001, "tier_5": 0.6}, full, {}, {"tier_6": 1.0},
                      {"tier_4": 0.6, "tier_5": 0.6}, 50.0)
    check("a step is at most x20", abs(nh["tier_4"] - 2000.0) < 1e-6)
    nh, nb, _ = update(hp, boss, {"tier_4": 0.6, "tier_5": 0.6}, {"tier_4": 1.0, "tier_5": 0.5}, {}, {"tier_6": 0.2},
                       {"tier_4": 0.6, "tier_5": 0.6}, 50.0)
    check("a wall halves its biome", abs(nh["tier_5"] - 500.0) < 1e-9 and abs(nh["tier_4"] - 100.0) < 1e-9)
    check("a wall before a boss halves the boss", abs(nb["tier_6"] - 5e5) < 1e-3)
    print("econ_fit self-test: %s" % ("PASS" if not fails else "FAIL"))
    return 1 if fails else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name")
    ap.add_argument("--iters", type=int, default=6)
    ap.add_argument("--seeds", type=int, default=40)
    ap.add_argument("--jobs", type=int, default=10)
    ap.add_argument("--ttk4", type=float, default=0.6)
    ap.add_argument("--ttk-growth", type=float, default=1.08)
    ap.add_argument("--fight", type=float, default=50.0)
    ap.add_argument("--share", type=float, default=0.33)
    ap.add_argument("--unlock-growth", type=float, default=1.0)
    ap.add_argument("--start")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    if not a.name:
        ap.error("--name NAME")
    return fit(a)


if __name__ == "__main__":
    sys.exit(main())
