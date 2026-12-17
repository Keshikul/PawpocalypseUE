"""pawsim's batch runner and report (D48 stage 2, 2026-12-16): many seeded games in parallel, the percentiles of every
milestone, and the smoke gate.

  py tools/pawsim_batch.py run --set NAME [--seeds 100] [--jobs N] [--logs] [--data DIR] [-- <pawsim args: --ban-card ID ...>]
  py tools/pawsim_batch.py report --set NAME            # build/econ/pawsim/NAME/report.md (+ milestones.csv, summary.json)
  py tools/pawsim_batch.py compare NAME1 NAME2 ...      # the milestones side by side (stdout, markdown);
                                                        # journal:PATH is a play journal read as one game (play clock)
  py tools/pawsim_batch.py smoke [--record]             # check_all: seed 1's first 10 game minutes = the recorded timeline
  py tools/pawsim_batch.py --self-test                  # the percentile and milestone arithmetic on made-up games

pawsim.exe is built by tools/build_pawsim.ps1 (../build/pawsim/pawsim.exe). Each game writes its JSON (pawsim --json):
milestones, boss fights, runs. Seeds: SEED_BASE + k * SEED_STRIDE (k = 1..N), like the game's clock seeds (seeds 1-8
alone played a little faster in the first biome, 2026-12-16: never read one small set).
Never beside an engine run (a soak, check_all, a sabotage run): the machine's cores are the batch's.
"""
import argparse
import concurrent.futures
import csv
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT.parent / "build"
EXE = BUILD / "pawsim" / "pawsim.exe"
OUT = BUILD / "econ" / "pawsim"
SMOKE = ROOT / "tools" / "pawsim_smoke_seed1.txt"
SEED_BASE = 22994940720363
SEED_STRIDE = 7919357
TIERS = ["tier_%d" % i for i in range(1, 13)]
BOSS_TIERS = ["tier_3", "tier_6", "tier_8", "tier_11", "tier_12"]
NAMES = {
    "tier_1": "Backyard", "tier_2": "Alley", "tier_3": "Neighborhood Park", "tier_4": "City Rooftops", "tier_5": "Sewers",
    "tier_6": "Rival Cat Turf", "tier_7": "Portal Zone", "tier_8": "Mythic Realm", "tier_9": "The Neighbour's Kitchen",
    "tier_10": "The Vet's Waiting Room", "tier_11": "The Pet Food Factory", "tier_12": "The Litterbox Dimension",
}


def seeds(n, base=SEED_BASE, stride=SEED_STRIDE):
    return [base + k * stride for k in range(1, n + 1)]


def pct(values, q):
    """Linear-interpolated percentile (numpy's default) of the values present; None when there are none."""
    v = sorted(x for x in values if x is not None)
    if not v:
        return None
    k = (len(v) - 1) * q
    lo = int(k)
    hi = min(lo + 1, len(v) - 1)
    return v[lo] + (v[hi] - v[lo]) * (k - lo)


def milestones(game):
    """One game's milestones as (key, label, value) rows; value None when the game never got there."""
    rows = []
    rea = game.get("reawaken_min", [])
    for i in range(1, 15):
        rows.append(("reawaken_%d" % i, "Reawaken %d" % i, rea[i - 1] if len(rea) >= i else None))
    first, opened = game.get("biome_first_min", {}), game.get("biome_open_min", {})
    for t in TIERS[1:]:
        rows.append(("arrive_%s" % t, "%s entered" % NAMES[t], first.get(t)))
    # D49's T2: how long a biome lasts on first arrival = from entering it to the next biome opening.
    for a, b in zip(TIERS[1:], TIERS[2:]):
        dwell = opened[b] - first[a] if a in first and b in opened and opened[b] >= first[a] else None
        rows.append(("dwell_%s" % a, "%s lasts (min, first visit)" % NAMES[a], dwell))
    won_boss = game.get("boss_first_min", {})
    fight = game.get("boss_first_fight_sec", {})
    tries = game.get("boss_fights_to_win", {})
    for t in BOSS_TIERS:
        rows.append(("boss_%s" % t, "%s boss beaten" % NAMES[t], won_boss.get(t)))
        rows.append(("fight_%s" % t, "%s boss: fight clock at the win (s)" % NAMES[t], fight.get(t)))
        rows.append(("tries_%s" % t, "%s boss: fights to the first win" % NAMES[t], tries.get(t)))
    hits, ttk = game.get("arrival_hits", {}), game.get("arrival_ttk", {})
    for t in TIERS:
        rows.append(("ttk_%s" % t, "%s: seconds to kill, first minute" % NAMES[t], ttk.get(t)))
    for t in TIERS:
        rows.append(("hits_%s" % t, "%s: paw hits a kill, first minute" % NAMES[t], hits.get(t)))
    deepest = max((int(t.split("_")[1]) for t in first), default=None)
    rows.append(("deepest", "Deepest biome entered (tier)", deepest))
    rows.append(("reawakens", "Reawakens in the game", game.get("reawakens", len(rea))))
    rows.append(("rea_after_first_boss", "Reawakens after the first boss",
                 sum(1 for m in rea if m > won_boss["tier_3"]) if "tier_3" in won_boss else None))
    after = game["game_min"] - won_boss["tier_3"] if game.get("won") and "tier_3" in won_boss else None
    rows.append(("after_first_boss", "From the first boss to the win (min)", after))
    rows.append(("won", "Won", game["game_min"] if game.get("won") else None))
    rows.append(("bomb_share", "Kills by a bomb (%)", 100.0 * game["bomb_kills"] / game["kills"] if game.get("kills") else None))
    return rows


def table(games):
    """key -> (label, p10, p50, p90, reached, n)."""
    out, order = {}, []
    for g in games:
        for key, label, value in milestones(g):
            if key not in out:
                out[key] = (label, [])
                order.append(key)
            out[key][1].append(value)
    res = {}
    for key in order:
        label, vals = out[key]
        res[key] = (label, pct(vals, 0.1), pct(vals, 0.5), pct(vals, 0.9), sum(v is not None for v in vals), len(vals))
    return res


def fmt(v):
    return "-" if v is None else ("%.1f" % v if abs(v) < 1000 else "%.0f" % v)


def journal_game(path):
    """A play journal (Dev/PawJournal.h, Saved/PawJournal/*.tsv) as one pawsim game, on the PLAY clock: run_s stops while
    a screen holds the field, as pawsim's clock does, and starts again at 0 after each Reawaken, so a line's play time is
    the runs before it plus its run_s (the session's minutes run ahead of it by the menus and the pauses). The journal has
    no "biome opened" line: entering a biome stands in for its opening (auto-travel enters at once)."""
    game = {"seed": 0, "won": False, "game_min": 0.0, "kills": 0, "bomb_kills": 0, "reawaken_min": [],
            "biome_first_min": {"tier_1": 0.0}, "biome_open_min": {"tier_1": 0.0}, "boss_first_min": {},
            "boss_first_fight_sec": {}, "boss_fights_to_win": {}, "levers": ["journal %s" % Path(path).name]}
    base, done, last = None, 0.0, 0.0
    summoned, fights = {}, {}
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        f = line.split("\t")
        if len(f) < 11:
            continue
        event, what, detail, biome = f[3], f[4], f[5], f[10]
        if event == "progress" and "played_min=" in detail:
            base = 60.0 * float(detail.split("played_min=")[1].split(";")[0])
            continue
        try:
            run_s = float(f[2])
        except ValueError:
            continue
        if base is None:
            base = 0.0
        if event == "reawaken":
            t = base + done + last
            done += last
            last = 0.0
            game["reawaken_min"].append(t / 60.0)
            continue
        last = run_s
        t = (base + done + run_s) / 60.0
        game["game_min"] = max(game["game_min"], t)
        if event == "victory":
            # The game is won here, as a pawsim game ends at its victory; what follows (the screens after it, play
            # after the ending) is not part of the game's clock.
            game["won"] = True
            game["game_min"] = t
            break
        if event == "biome" and what not in game["biome_first_min"]:
            game["biome_first_min"][what] = t
            game["biome_open_min"][what] = t
        elif event == "boss summoned":
            summoned[biome] = t
            fights[biome] = fights.get(biome, 0) + 1
        elif event == "boss beaten" and biome not in game["boss_first_min"]:
            game["boss_first_min"][biome] = t
            game["boss_first_fight_sec"][biome] = 60.0 * (t - summoned.get(biome, t))
            game["boss_fights_to_win"][biome] = fights.get(biome, 1)
    return game


def load(name):
    """A set's games; "journal:PATH" is a play journal as one game."""
    if name.startswith("journal:"):
        return [journal_game(name[len("journal:"):])]
    d = OUT / name / "json"
    games = [json.loads(p.read_text(encoding="utf-8")) for p in sorted(d.glob("seed_*.json"))]
    if not games:
        sys.exit("pawsim_batch: no games in %s" % d)
    return games


def report(name):
    games = load(name)
    t = table(games)
    d = OUT / name
    levers = sorted({lv for g in games for lv in g.get("levers", [])})
    lines = ["# pawsim: %s" % name, "",
             "%d games (seeds %d to %d), the soak's bot. Levers: %s. Game minutes; p10 / p50 / p90 of the games that got "
             "there; \"reached\" counts them." % (len(games), min(g["seed"] for g in games), max(g["seed"] for g in games),
                                                ", ".join(levers) or "none"), "",
             "| Milestone | p10 | p50 | p90 | reached |", "|---|---|---|---|---|"]
    for key, (label, a, b, c, n, total) in t.items():
        if n:
            lines.append("| %s | %s | %s | %s | %d of %d |" % (label, fmt(a), fmt(b), fmt(c), n, total))
    walls = [g["wall_sec"] for g in games]
    lines += ["", "Simulated in %.1f s a game (p50), %.0f s in all." % (pct(walls, 0.5), sum(walls))]
    (d / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    with open(d / "milestones.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["key", "label", "p10", "p50", "p90", "reached", "games"])
        for key, (label, a, b, c, n, total) in t.items():
            w.writerow([key, label, a, b, c, n, total])
    (d / "summary.json").write_text(json.dumps({k: {"label": v[0], "p10": v[1], "p50": v[2], "p90": v[3], "reached": v[4],
                                                    "games": v[5]} for k, v in t.items()}, indent=1), encoding="utf-8")
    print("\n".join(lines))
    return t


def compare(names):
    tables = [table(load(n)) for n in names]
    keys = [k for k in tables[0] if any(t.get(k, (0, 0, 0, 0, 0))[4] for t in tables)]
    print("| Milestone | " + " | ".join("%s p10 / p50 / p90" % n for n in names) + " |")
    print("|---|" + "---|" * len(names))
    for k in keys:
        label = tables[0][k][0]
        cells = []
        for t in tables:
            row = t.get(k)
            cells.append("-" if not row or not row[4] else "%s / %s / %s%s" % (
                fmt(row[1]), fmt(row[2]), fmt(row[3]), "" if row[4] == row[5] else " (%d of %d)" % (row[4], row[5])))
        print("| %s | %s |" % (label, " | ".join(cells)))


def run(name, n, jobs, extra, keep_logs, data=None, base=SEED_BASE, stride=SEED_STRIDE):
    data = Path(data) if data else ROOT / "Data"
    if not EXE.exists():
        sys.exit("pawsim_batch: build pawsim first (tools\\build_pawsim.ps1)")
    d = OUT / name
    (d / "json").mkdir(parents=True, exist_ok=True)
    for old in (d / "json").glob("seed_*.json"):
        old.unlink()
    if keep_logs:
        (d / "logs").mkdir(exist_ok=True)

    def one(seed):
        cmd = [str(EXE), "--data", str(data), "--seed", str(seed), "--json", str(d / "json" / ("seed_%d.json" % seed))]
        if keep_logs:
            cmd += ["--out", str(d / "logs" / ("seed_%d.log" % seed))]
        r = subprocess.run(cmd + extra, capture_output=True, text=True)
        if r.returncode not in (0, 1):
            raise RuntimeError("seed %d: exit %d %s" % (seed, r.returncode, r.stderr.strip()))
        return r.stdout.strip()

    todo = seeds(n, base, stride)
    done = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        for line in ex.map(one, todo):
            done += 1
            if done % 10 == 0 or done == len(todo):
                print("  %d of %d: %s" % (done, len(todo), line), flush=True)
    (d / "args.txt").write_text("--data %s %s\n" % (data, " ".join(extra)), encoding="utf-8")
    return report(name)


def smoke(record):
    """Seed 1's first 10 game minutes, line for line, against the recorded timeline (a rule or data change shows here
    first; record again with --record when the change is meant)."""
    if not EXE.exists():
        sys.exit("pawsim_batch smoke: build pawsim first (tools\\build_pawsim.ps1)")
    with tempfile.TemporaryDirectory() as tmp:
        log = Path(tmp) / "smoke.log"
        r = subprocess.run([str(EXE), "--data", str(ROOT / "Data"), "--seed", "1", "--limit", "10", "--out", str(log)],
                           capture_output=True, text=True)
        if r.returncode not in (0, 1):
            sys.exit("pawsim_batch smoke: pawsim failed: %s" % r.stderr)
        got = log.read_text(encoding="utf-8").splitlines()
    if record:
        SMOKE.write_text("\n".join(got) + "\n", encoding="utf-8")
        print("pawsim smoke: recorded %d lines to %s" % (len(got), SMOKE))
        return 0
    want = SMOKE.read_text(encoding="utf-8").splitlines()
    if got == want:
        print("pawsim smoke: PASS, %d lines" % len(got))
        return 0
    for i, (a, b) in enumerate(zip(want, got)):
        if a != b:
            print("pawsim smoke: FAIL at line %d\n  recorded: %s\n  now:      %s" % (i + 1, a, b))
            break
    else:
        print("pawsim smoke: FAIL, %d lines recorded, %d now" % (len(want), len(got)))
    print("(a meant change: py tools/pawsim_batch.py smoke --record)")
    return 1


def self_test():
    fails = []

    def check(what, got, want):
        ok = (got is None and want is None) or (got is not None and want is not None and abs(got - want) < 1e-9)
        print("%-6s %s: %s (want %s)" % ("ok" if ok else "FAIL", what, got, want))
        if not ok:
            fails.append(what)

    check("p50 of 1..5", pct([1, 2, 3, 4, 5], 0.5), 3.0)
    check("p10 of 1..11", pct(list(range(1, 12)), 0.1), 2.0)
    check("p90 interpolated", pct([0, 10], 0.9), 9.0)
    check("missing values skipped", pct([None, 4, None, 8], 0.5), 6.0)
    check("none present", pct([None, None], 0.5), None)
    game = {"seed": 1, "won": True, "game_min": 100.0, "kills": 200, "bomb_kills": 50, "reawaken_min": [10.0, 20.0],
            "biome_first_min": {"tier_1": 0, "tier_2": 5.0, "tier_3": 12.0, "tier_4": 61.0},
            "biome_open_min": {"tier_2": 4.0, "tier_3": 11.0, "tier_4": 60.5, "tier_5": 63.0},
            "boss_first_min": {"tier_3": 60.0}, "boss_first_fight_sec": {"tier_3": 90.0}, "boss_fights_to_win": {"tier_3": 3}}
    m = {k: v for k, _, v in milestones(game)}
    check("Reawaken 2", m["reawaken_2"], 20.0)
    check("Reawaken 3 never", m["reawaken_3"], None)
    check("the Alley lasts: entered 5, the Park opened 11", m["dwell_tier_2"], 6.0)
    check("the Rooftops last: entered 61, the Sewers opened 63", m["dwell_tier_4"], 2.0)
    check("the Sewers never entered", m["dwell_tier_5"], None)
    check("the first boss to the win", m["after_first_boss"], 40.0)
    check("the bomb share", m["bomb_share"], 25.0)
    check("an unwon game has no win", {k: v for k, _, v in milestones(dict(game, won=False))}["won"], None)
    t = table([game, dict(game, game_min=120.0)])
    check("the win's p50 over two games", t["won"][2], 110.0)
    # A journal: two runs (the first 600 s of play, then 0 again after the Reawaken), a card pick that held the field
    # (run_s stood still), a boss summoned twice and beaten 90 s into the second fight.
    head = "clock\tsession_s\trun_s\tevent\twhat\tdetail\tcost\tcurrency\tcatnip\tstardust\tbiome"
    rows = [("158", "", "progress", "", "as the session starts; reawakens=0; stage=1; played_min=0", "tier_1"),
            ("200", "40", "opened", "card_pick", "", "tier_1"), ("230", "40", "closed", "card_pick", "after 30 s", "tier_1"),
            ("600", "400", "biome", "tier_2", "from tier_1", "tier_2"), ("820", "600", "status", "", "dps=1", "tier_2"),
            ("830", "0", "reawaken", "", "#1, Stardust +12", ""), ("900", "60", "biome", "tier_2", "from tier_1", "tier_2"),
            ("1000", "120", "biome", "tier_3", "from tier_2", "tier_3"),
            ("1010", "130", "boss summoned", "park_tyrant", "", "tier_3"),
            ("1200", "300", "boss summoned", "park_tyrant", "", "tier_3"),
            ("1300", "390", "boss beaten", "park_tyrant", "reward", "tier_3"),
            ("1400", "450", "victory", "", "the final boss beaten", "tier_3"),
            ("1500", "550", "opened", "Pause", "", "tier_3")]
    with tempfile.TemporaryDirectory() as tmp:
        jp = Path(tmp) / "j.tsv"
        jp.write_text("\n".join([head] + ["15:00:00\t%s\t%s\t%s\t%s\t%s\t\t\t0\t0\t%s" % r for r in rows]) + "\n",
                      encoding="utf-8")
        j = {k: v for k, _, v in milestones(journal_game(jp))}
    check("journal: the Reawaken at the run's 600 s of play", j["reawaken_1"], 10.0)
    check("journal: the Alley first entered (run 1, 400 s)", j["arrive_tier_2"], 400 / 60.0)
    check("journal: the Park entered at 600 + 120 s", j["arrive_tier_3"], 12.0)
    check("journal: the Park boss beaten at 600 + 390 s", j["boss_tier_3"], 16.5)
    check("journal: the second fight's 90 s", j["fight_tier_3"], 90.0)
    check("journal: two fights to the win", j["tries_tier_3"], 2)
    check("journal: won at the victory line (600 + 450 s), not at the Pause after it", j["won"], 17.5)
    print("pawsim_batch self-test: %s" % ("PASS" if not fails else "FAIL %s" % ", ".join(fails)))
    return 1 if fails else 0


def main():
    if "--self-test" in sys.argv[1:]:
        return self_test()
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        i = argv.index("--")
        argv, extra = argv[:i], argv[i + 1:]
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("run")
    r.add_argument("--set", required=True)
    r.add_argument("--seeds", type=int, default=100)
    r.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 4) - 2))
    r.add_argument("--logs", action="store_true")
    r.add_argument("--data", help="a Data folder (default: the project's); candidates live in build/econ/overnight")
    rp = sub.add_parser("report")
    rp.add_argument("--set", required=True)
    c = sub.add_parser("compare")
    c.add_argument("names", nargs="+")
    s = sub.add_parser("smoke")
    s.add_argument("--record", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "run":
        run(a.set, a.seeds, a.jobs, extra, a.logs, a.data)
    elif a.cmd == "report":
        report(a.set)
    elif a.cmd == "compare":
        compare(a.names)
    elif a.cmd == "smoke":
        return smoke(a.record)
    return 0


if __name__ == "__main__":
    sys.exit(main())
