# Overnight plan, 2026-12-01 → 02

What runs unattended tonight, in order, and what waits for the designer in the morning. It starts from HANDOFF-LOG (176):
D42 (the combat look) and the Steam media are done, build 0.1.6 is packaged (its bench, PSO and language gates passed)
and on Drive, nothing is committed. The designer: "We will be creating a demo build in the near future so maybe you can
test that or do a number tests on current game or anything else you feel necessary".

## Rules for the night

- **Nothing leaves the machine:** no commit, push, package or Steam upload (CLAUDE.md: each is the designer's word).
- **No balance change to `Data/`, no new player words shipped, no translation work** (D28; text version 5 waits).
- **No demo code.** What a demo contains and how it ends are the designer's calls: tonight measures and proposes them.
- **One heavy run at a time**, chained in one script so nothing overlaps. Never close another project's editor.
- **Done means proven:** a failure that is test drift (a test that did not follow a deliberate change) is fixed and its
  sabotage re-run; a real bug is fixed with a test and a sabotage, or written down if two attempts do not fix it.

## The order

### Engine work (one chain: `build/overnight_20261201/chain.log`)

1. **Pre-flight.** No Unreal process of this project, `safe_mutate` clean, memory free.
2. **`check_all` (everyday, ~10 min).** Proves tonight's start: the capture tools, the tree screen's new `ZoomToward`
   and the realm view's `paw.Solid` changed after the last run.
3. **The 5x soak on build 0.1.6 (~45 min, `packaged_soak.py --speed 5`).** A whole game through the UI's presses with
   D42 in: does it still win, in how many game minutes, with no error, no stall, flat memory, frame p99 in budget (many
   corpses at once in the late realms)?
4. **`check_all -Full` (~10 h; the last complete one was 2026-11-11/12, owed since).** Every PawCore and game-module
   sabotage (each must be CAUGHT), the long suite, the 200,000-state mirror run, the 30,000-trial fuzz, the pad-only
   playthrough. The longest item: it runs until morning.

### Engine-free work (alongside, light on the machine)

5. **The numbers of the current game** (`tools/pawsim.py`, `tools/econ_review.py`): the game's length and milestones on
   today's data (first kitten, biome 2, first Reawaken, each boss, the end), compared with (172) (D42 changed no rule:
   they should be the same, and that is checked).
6. **The demo proposal** (`docs/DEMO-PLAN-2026-12-02.md`), for the designer to decide:
   - Steam's rules for a demo: a separate app (its own App ID, store page or attached to the game's), what Next Fest
     (February 2027) asks of it and when, its achievements and Cloud, how wishlists are asked for.
   - Where to cut it, measured with pawsim: candidates such as the first three realms and the Park Tyrant, the first
     Reawaken, a time limit; the minutes each gives a new player and what each shows (the tree, the cards, a boss).
   - How it ends (an end screen with a wishlist button), saves (their own folder; carried into the full game or not),
     what is cut from the menus.
   - The build: a demo target or a data switch (`Data/CodeConstants.csv`), what the packaged gates must add (the demo
     ends where it should, nothing past the cut is reachable by a save or a key), the upload to the demo app's depot.
   - Read for history (read only): the first try's `docs/pawpocalypse-steam-launch-plan.md` (its demo section).
7. **If time remains:** a 20x soak (the long run: memory and frame trends over a whole game) once `-Full` ends; a
   screen tour at 1280x800 and at 150 % UI of the new combat look.

### Morning report

HANDOFF-LOG (177): what passed, what failed and what was fixed, the soak's numbers, the pace, and the demo proposal's
questions.

## Waiting for the designer in the morning

- Store text version 5 (approve or change; then its translations and the Steamworks upload).
- The media on Drive (which GIF where; uploading them and the capsules is the designer's).
- The demo's decisions (the proposal's questions).
- A commit of (174)-(177), and Steam's build (still 0.1.4).

## Not tonight, and why

- A demo build: its content and its end are design decisions.
- A Steam upload, a commit, a push: the designer's word.
- New GIF takes or store tools: the designer reviews tonight's first.

## Progress (written during the night)

- 23:19 pre-flight clean (no editor, 25 GB free). 23:19-23:28 `check_all` everyday: every gate PASS but **"sabotage
  targets current"**: three realm sabotages (`view_slow_draw`, `tree_zoom_unclamped`, `tree_refit_after_zoom`) aimed at
  lines that this round's capture code repeated (`paw.Solid`'s early return; `ZoomToward`). Test drift: their targets
  now carry the line beside them (`tools/sabotage_realm.py`), `--list` clean; `-Full` runs all three (each must be CAUGHT).
- pawsim on today's data: won at 192-194 min, the bosses at 97-99 / 127 / 154 / 171 / 191 min, the same as before D42.
- The demo research found that **Valve cancelled the February 2027 Next Fest** (2026-11-30; the next is June 14-21,
  2027): `docs/DEMO-PLAN-2026-12-02.md`, written; CLAUDE.md's Q4 noted.
- 23:28-00:01 the 5x soak on 0.1.6: **PASS** (won; frame p99 20.3 ms; memory 970 -> 1024 MB; 0 refused).
- 00:01-11:05 `check_all -Full`: every gate PASS but the two sabotage gates (drift since the last -Full, 2026-11-11).
  PawCore: 11 MISSED, all fixed (filters retargeted to P4.6's test and a new "what stands in a card's way" test; the
  Pounce test's cat placed by data; the sky test exact) and **CAUGHT** (`--only`). Realm: 14 MISSED: 3 real gaps got a
  test each, 2 retargeted, all 5 **CAUGHT**; 9 retired as unreachable code (named in `tools/sabotage_realm.py`).
  The evening's three retargeted realm sabotages: CAUGHT. Details: HANDOFF-LOG (177).
- Afternoon: `check_all` everyday after the fixes: **exit 0**, every gate passed.
