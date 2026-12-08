# Pawpocalypse (Unreal) - START HERE

> Rewritten **2026-11-24** (HANDOFF-LOG (145)) for the game as it stands. The project began 2026-10-28 as a port of the
> Godot game (`C:\Games\pawpocalypse`, itch 0.2.5) to **Unreal Engine 5.8.3**; older docs and HANDOFF-LOG entries speak of
> "the port", "parity" and "Godot, the reference": read those parts as history.

## What this is

**THIS IS THE GAME (D22, 2026-11-23, the designer: "Forget about godot. Treat this as a new game. Godot is just a first
try. This is the real version.").** This project is the source of truth for every rule, number, word and look; the Godot
game is history: nothing is matched to it, no gate or tool reads it (the Godot-reading tools were deleted 2026-11-24). What
came from it (`Data/`, the recorded fixtures `Source/PawCore/Tests/Data/*_godot.tsv`, the translations) is this game's own.

Pawpocalypse is a 2D idle/incremental cat-sim (doc 02): PC (Windows/Steam, the Steam Deck among PCs; Q1), keyboard/mouse
and pad, single player, 23 languages. The look is **Sticker Box** (D18), the text plain English (D15). Steam Next Fest
(February 2027) ships the newest build (Q4). Version 0.MINOR.PATCH, now 0.1.9 (D21; 0.1.8 is the build live on Steam).

## Reading order

| # | Doc | Read it when |
|---|---|---|
| 00 | this page | first |
| 01 | [01-port-brief-and-decisions.md](01-port-brief-and-decisions.md) | the decisions taken (D1-D43), the designer's answers (Q1-Q13), the first try's faults fixed here (F1-F60) |
| 02 | [02-game-design-handoff.md](02-game-design-handoff.md) | before any gameplay change: the whole game, every rule, every invariant |
| 03 | [03-technical-architecture.md](03-technical-architecture.md) | before any C++: modules, classes, the sim/presentation split, ticking |
| 04 | [04-2d-rendering-in-unreal.md](04-2d-rendering-in-unreal.md) | before drawing anything: 2D in Unreal, the renderer, the draw-call budget |
| 05 | [05-ui-input-controller.md](05-ui-input-controller.md) | before any widget or input action |
| 06 | [06-data-pipeline-and-simulator.md](06-data-pipeline-and-simulator.md) | before touching `Data/` or a balance number (pawsim, `econ_review`) |
| 07 | [07-art-audio-pipeline.md](07-art-audio-pipeline.md) | before importing a texture, a font or a sound |
| 08 | [08-saves-settings-localization.md](08-saves-settings-localization.md) | before saves, options or any player-facing text |
| 09 | [09-testing-and-gates.md](09-testing-and-gates.md) | before claiming anything works |
| 10 | [10-build-release-steam.md](10-build-release-steam.md) | before packaging or anything Steam |
| 11 | [11-roadmap.md](11-roadmap.md) | the phases, their exit criteria and where each stands |
| 12 | [12-pitfalls.md](12-pitfalls.md) | when something breaks, and before every phase |
| 13 | [13-research-sources.md](13-research-sources.md) | to check where a claim came from |
| | [HANDOFF-LOG.md](HANDOFF-LOG.md) | **every session's entry, newest first: where the project is and the exact next step**; (1)-(127) in [HANDOFF-LOG-ARCHIVE.md](HANDOFF-LOG-ARCHIVE.md) |
| | [CODE-REVIEW-2026-12-02.md](CODE-REVIEW-2026-12-02.md) | **the code review of 2026-12-02 (HANDOFF-LOG (181)-(184))**: 21 findings (CR-1 to CR-21), each with file, line and fix; **14 closed** (F57-F60 and D43), **7 plain bugs open** (CR-3, 5, 6, 11, 15, 17, 21); what was not read; the tests that were missing |
| | [ECONOMY-REVIEW-2026-11-12.md](ECONOMY-REVIEW-2026-11-12.md) | the economy's goals and the measurements behind D17, D19 and D24 (the pace, §10) |
| | [ECONOMY-REVIEW-2026-11-27.md](ECONOMY-REVIEW-2026-11-27.md) | **the playtest's economy pass (E1-E6), measured together**: r7, built 2026-11-27 with waves removed and two numbers moved to keep its pace (§8); the open questions (§5) |
| | [STEAM-PAGE-DRAFT-2026-11-18.md](STEAM-PAGE-DRAFT-2026-11-18.md) | the Steam page's words, signed off 2026-11-18 (every number from `Data/`) |
| | [WORKLIST-PLAYTEST-2026-11-26.md](WORKLIST-PLAYTEST-2026-11-26.md) | the designer's Steam playtest (44 notes), **every note built** (§11 says where); its plan and decisions |
| | [WORKLIST-STICKER-2026-11-17.md](WORKLIST-STICKER-2026-11-17.md) | **the look (D18, Sticker Box)**: the approved concepts' links, the look spec, S0-S7, what is left |
| | [WORKLIST-SLICE6-2026-11-07.md](WORKLIST-SLICE6-2026-11-07.md) | the Reawaken banner (6b), **not built yet**, surveyed from the first try; Boba (6c) and the tutorial (6d) built 2026-11-27 as the playtest's P4.3 and P4.4 |
| | [WORKLIST-LOC-2026-11-18.md](WORKLIST-LOC-2026-11-18.md) | localisation's decisions: the 23 languages, the variants, the translation files |
| | [WORKLIST-RESTYLE-2026-11-07.md](WORKLIST-RESTYLE-2026-11-07.md) | history: the plum look (D14, replaced by D18); its pipeline, tools and gates are still the ones in use |

Project rules for agents: [../CLAUDE.md](../CLAUDE.md) (also the list of every tool). Engine knowledge:
`C:\Games\Knowledge\INDEX.md` (read it, then only what it points to; for this game always `2D/01`, `2D/02` and
`Unreal/24-gotchas-master-list.md`).

## Where the project is (2026-12-02)

| Phase | State |
|---|---|
| 0 Setup and spikes | **Done** 2026-10-28 |
| 1 Data and rules (`PawCore`) | **Done** 2026-10-30 |
| 2 The realm (`PcField`, the renderer) | **Done** 2026-11-01 |
| 3 Progression UI | **Done** 2026-11-02 |
| 4 Title, saves, settings, pause | **Done** 2026-11-04 (every screen an editable Widget Blueprint since (38)) |
| 5 Pad and keyboard | **Done** 2026-11-05; the hand-checks on real pads and an AZERTY keyboard are the designer's |
| 6 Presentation | **Done but one of slice 6**: the art, backdrops, effects, sound, chrome, icons, motion, the Unicorn ceremony (6a), Boba in the menus (6c, P4.3) and the tutorial (6d, P4.4; both 2026-11-27). **Not built: the HUD's first-Reawaken banner (6b)** ([WORKLIST-SLICE6](WORKLIST-SLICE6-2026-11-07.md)) |
| The look (D18, Sticker Box) | S0-S5 done (palette, Nunito, chrome, every screen as the concept draws it, every creature); left: S6's card art and skill / achievement icons (drafts waiting since (127)), the props, the title font (E1), the rig (E3) |
| 7 Localisation | **Done** 2026-11-23: 22 translations complete, loaded at run time, every language checked in the package; no native reads (D20) |
| 8 Hardening and packaging | **Done but the Deck pass** (no Deck): `tools/package.py`, the bench (46.8 draw calls), the whole-game soak, the PSO check (0 misses), patch size (1.2 MiB for a one-number change) |
| 9 Release sign-off | Not started: the designer plays the game and signs it off (D22) |

**The pace (D24, 2026-11-24)**: the designer asked for a slower game; twice the kills a Bait and tougher bosses take the
game from 113 to 175 min of pawsim time for the player who buys at once (doc 01 D24, `ECONOMY-REVIEW` §10).

**The playtest (2026-11-26, 44 notes; [WORKLIST-PLAYTEST](WORKLIST-PLAYTEST-2026-11-26.md)): every note is built**
(the last on 2026-11-27, HANDOFF-LOG (165)): Phase 1's fixes, the Compass tree (D27) on the concept's dark background
(D36), translations frozen until near release (D28), free auto-pick (D29), the narrower dock (D30), the gold signature glow
(D31), **the economy pass r7 (D33)**: the roster ladder, the Backyard at 60/min, +1 kitten a buy from 700, kittens at
180 px/s, **bosses summoned free with a strength meter (no Bait)**, Hot Borders outward only, Slow Burn's afterburn, cards
with no last level; **no waves (D34)**, with the Reawaken's Catnip exponent 0.7 to keep r7's pace; C4-C6 (D35: the side-on
hard hat, the 1.8x bosses hit anywhere on the body, the Summon button with the boss's portrait, Extra Kittens' kitten
icon); the shared tooltip on the Upgrades rows, the skill tree and the achievements (P4.1); Boba (P4.3); **the tutorial
(P4.4)**; the Catches page of this run's cards with their totals (P4.6); the quit / leave questions (P4.7). pawsim: the
first kitten at 15 min, biome 2 at 13, the first boss at 94, the game ~3 h (177 min), waits over 3 min 20 %.

**The code review (2026-12-02, HANDOFF-LOG (181)-(184); [CODE-REVIEW](CODE-REVIEW-2026-12-02.md))**: the rules, the field,
the saves, Steam, the realm, audio and the UI's logic read against doc 02. Fixed: Kitten Count and Aura Radius held to
their caps, the job picker after a mid-Reawaken quit, the boss's music, a deleted slot coming back (F57-F60); and five
rules changed on the designer's answers (**D43**: achievement Stardust no longer taken out of the Reawaken's grant, a
job's aura radius applies, the Snare works without the Aura, the Catnip bomb and the Prism work without the Aura, a
biome reached this run stays open). pawsim after: 186.6 min, 14 Reawakens. **Committed and pushed (HANDOFF-LOG (185)); packaged as 0.1.9, Development, on
Drive**. 0.1.8 on Steam does not have any of it: no Steam build was made.

**Git**: `https://github.com/Keshikul/PawpocalypseUE`, LFS for binaries; the work is on the branch
`phase8-pace-media-bosses` (pushed through HANDOFF-LOG (173)); `master` holds the earlier phases. The newest entry says
what is uncommitted. Commits and pushes only at the designer's word.

**Gates**: `powershell -ExecutionPolicy Bypass -File tools\check_all.ps1`: the everyday set, ~10 min (done is exit 0; the last 2026-12-02, HANDOFF-LOG (183): `build/check_all_20261202_d43.log`); `-Full`: + the sabotages, the long suite, the pad tour (~11 h; the last 2026-12-01/02, HANDOFF-LOG (177)). The sabotages added on 2026-12-02 (21 new, 7 retargeted) were each run by name and CAUGHT; no `-Full` has run since. The packaged gates (`packaged_languages`, `packaged_bench`, `packaged_pso`, `packaged_soak`) run on a package, which is the designer's word (doc 09 §7, doc 10).

### Waiting on the designer

- **The code review (HANDOFF-LOG (184))**: (a) D43's fourth answer was read as "priced on the aura's damage whether or
  not the Aura is bought" (nothing moves for a player who owns it): say if the cat's whole damage was meant. (b) Seven
  plain bugs wait for a go (CR-3, 5, 6, 11, 15, 17, 21). (c) Two jobs changed strength (the Blacksmith, the Town Crier):
  no simulator number exists, a soak wearing each would measure it. (d) A Steam build of 0.1.9 (`package.py --config
  Shipping --steam`, then the upload), when wanted; the 5x soak was not run on 0.1.9.

- **D42 (HANDOFF-LOG (174), 2026-12-01)**: the aura on the ground and stronger, the attack arc a crescent round the cat,
  the cat's strike paw and lean, the dead turning over with X eyes: a look in play; committed in (178). Steam approved
  the store page; it goes live once the designer has made it prettier.
- **The Steam media redone (HANDOFF-LOG (175), 2026-12-01)**: the capsules (the rider larger, no weapon), 13 screenshots,
  19 GIFs (1170 px strips, the dancing title, headings, the enemy parade), the trailer on the beat (35 s, the end card,
  (176)-(178)); the store text is the designer's final English and its 23 translations (the designer's languages),
  SAVED, not published (HANDOFF-LOG (179)): the designer publishes. Build 0.1.7 on Drive. The game's languages are the
  store's since (180) (Norwegian, Romanian, Finnish in; Vietnamese, Traditional Chinese out); **0.1.8 is live on Steam
  (BuildID 27086890, 2026-12-02)**; the achievements in the same 24 languages, published.

- **Hold to buy** (HANDOFF-LOG (168), D39): skill tree nodes are held a second to buy (shake, zoom, rainbow outline, gold
  burst); a feel check in play; the legend says "{press} Hold to buy" (approved 2026-11-28, (169)).
- **The realms** (HANDOFF-LOG (166)-(167), D38): the twelve realm concepts
  (https://claude.ai/artifact/PecQKwecfTriwB18yZBcyf) are built into the game, pictures and animation; a look in the game,
  then the next package's bench and soak.
- **0.1.5 to play** (HANDOFF-LOG (172)): Drive `Builds/Pawpocalypse-0.1.5-dev-2026-11-28-playtest.zip`; the meter counts
  Shield Pierce (D41) and the 5x soak WINS at 218 game minutes (a slow first boss at 150, then four in 22 minutes);
  the two Summon lines approved.
- **The playtest's last questions** (HANDOFF-LOG (165)): D34's two compensating numbers (the Reawaken's Catnip exponent
  0.7, Kitten Count from 700; `ECONOMY-REVIEW-2026-11-27` §8), two drafted lines (BOSS_elsewhere, REALMS_hint_summon;
  `docs/TEXT-DRAFT-2026-11-27.csv`), the late shop and the game's length (§5). **The 5x soak of the built game FAILs: no
  victory in 240 game minutes** (`ECONOMY-REVIEW-2026-11-27` §8.1: stable, but the second boss was never summoned): two
  proposals wait, the strength meter counting Shield Pierce (it reads about 2x low) and the Magician's "no kittens" now
  that kittens carry the build. The store screenshots, GIFs and trailer predate D33-D35 (the Bait button, the smaller
  bosses). Setting the newest Steam build live (doc 10 §5: BuildID 26972248, 0.1.4, which predates all of (165)).
- **Steamworks (doc 10 §5.2b, HANDOFF-LOG (161)-(164))**: the store page is filled in (23 languages) and saved, not
  published; the app data (achievements, client icons, Cloud) is published (164). The designer's: the content survey's AI
  section and its publish, the price (`docs/PRICING-RESEARCH-2026-11-27.md`: US $4.99-$5.99, start at $4.99, a ~20% launch
  discount), publishing the store page, and a play of the Steam build that saves ("Files Saved to Steam Cloud").
- **To build, on a go**: the Reawaken banner (6b); the stall watchdog (a 1 s whole-process stall seen twice in 5x
  soaks, HANDOFF-LOG (144)).
- **Drafts and decisions**: the card pictures (redrawn 2026-11-28; https://claude.ai/artifact/CKAKXkbLviQy1FZDTurntQ, HANDOFF-LOG (171); the skill pictures and badges are in the game, D40); the Missing Art page;
  the title font (E1) and the rig (E3) (WORKLIST-STICKER); a menu switch for the background frame cap and "mute when
  unfocused" (new words, drafted first).
- **From the code review of 2026-11-24** (HANDOFF-LOG (145)): ~~the Controls page's "Tutorial tips" box does nothing
  until 6d~~ (the tutorial reads it since 2026-11-27); the tree's first open costs 114-127 ms (create it ahead, on a go); Report a bug opens the first
  try's itch page (Steam's discussions after the App ID); Steam integration (doc 10 §5); the deck's and the achievement
  roster's order come from the `_godot_file` paths (an explicit order column).
- **Hand-checks**: a real Xbox and PlayStation pad through Steam Input, an AZERTY keyboard, the Output device swap, the
  paw cursor in a package; a Deck-class machine (the Deck pass).
- **Release**: phase 9, the designer's playtest and sign-off.

## What is where

| Path | What |
|---|---|
| `Pawpocalypse.uproject`, `Config/` | UE 5.8.3-58210709; no Lumen / ray tracing / Nanite / Substrate / VSM, flat and unlit; the game's plugins trimmed (`tools/trim_game_plugins.py`); `ProjectVersion` (D21) |
| `Source/PawCore/` | the rules and the field simulation in plain C++17 (no engine headers but `Private/PawCoreModule.cpp`); `Tests/`: doctest L1 and the long suite, the mirror CLI, the recorded fixtures (`Tests/Data/*_godot.tsv`) |
| `Source/Pawpocalypse/` | the game module: `Core`, `Data` (DataTables -> PawCore), `Realm` (the fixed step, the view, the effects), `Render` (the instanced sprite renderer), `UI` (Common UI screens, each an editable Widget Blueprint), `Input`, `Save`, `Audio`, `Dev` (cheats, `paw.Bench`, `paw.Soak`, `paw.Shot`, ...) (doc 03) |
| `Source/PawpocalypseEditor/` | editor-only builders: the Widget Blueprint baker, the input assets, the fonts |
| `Content/Pawpocalypse/` | everything shipped (always cooked): maps, generated materials, the field and UI atlases, icons, sounds, fonts, `DT_*` (generated from CSV, never edited), `WBP_*` (the designer's to edit), the string tables and translations |
| `Data/*.csv` | the source of every number (doc 06); edited here, imported by `tools/import_data.py` |
| `tools/` | every tool and gate: the list with one line each is in `CLAUDE.md` |
| `SourceArt/`, `SourceAudio/` | the generated SVGs (committed), their rasters (gitignored), the fonts; the sounds (LFS) |
| `build/` | untracked outputs (logs, reports, packages). **Keep `build/*_godot_full.tsv`**: the long suite's full fixtures (158 MB), recorded from the first try and no longer reproducible |
| `docs/` | this handoff |
| Google Drive `My Drive/Games/Pawpocalypse` (`G:\My Drive\...` on this PC) | the final layout (2026-11-25; older versions deleted; cleaned 2026-12-07, HANDOFF-LOG (191)): `Builds/` (0.1.11, Development, runs without Steam; 2026-12-08, HANDOFF-LOG (192)), `Logs/` (empty), `Promotional/` (its `README.md` maps every file: `Steam/store-images/game-art` (13 PNG + a layered PSD each, the set on Steam), `Steam/screenshots`, `gifs`, `trailer`, `text` (the store text, version 6, in 24 languages); `Logo/recreated`; fonts and colours; the concepts and drafts in `Research`; `Social` videos; the marketing docs). The Gemini key art and logo were deleted: `tools/store_art.py` and `store_art_game.py --logo original` no longer have their inputs |
