# Code review, 2026-12-02

> A staged review of the whole source tree (about 62,000 lines outside tests) against the game design (doc 02, §14's
> checklist), the project's hard rules (`CLAUDE.md`) and the knowledge base (`C:\Games\Knowledge`). **This file is the
> review's memory**: each stage is written here when it ends, so a session that runs out can be picked up at the first
> stage not marked done. Nothing in the code is changed by the review itself: findings carry a proposed fix and wait for
> a go.

## Status (2026-12-02, HANDOFF-LOG (184))

| | Findings |
|---|---|
| **Fixed** (F57-F60; "Fixed" below) | CR-2, CR-8, CR-14, CR-19, CR-20 |
| **Decided and built** (D43; "Decided and built" below) | CR-1, CR-7, CR-9, CR-10, CR-18 |
| **Decided, no change** | CR-16 (the biome is not saved) |
| **Settled by reading** | CR-15 (four transient clocks; a fix is proposed, not made) |
| **Open, plain bugs** | CR-3, CR-5, CR-6, CR-11, CR-15, CR-17, CR-21 |
| **Open, questions** | CR-4, CR-12, CR-13 |

The findings below are written as they were found: each says what the code did then. "Fixed" and "Decided and built", near
the end, say what it does now.

## How to resume

1. Read the stage table. The first stage whose state is not `done` is the next one.
2. Read that stage's file list, review, append its findings under "Findings" with the next free id, mark it done.
3. When every stage is done: fill in "Summary", add a HANDOFF-LOG entry.

Severity: **A** a bug the player can meet (wrong number, lost progress, crash, stuck input); **B** a rule of doc 02 §14
or `CLAUDE.md` broken or fragile, or a bug that needs unusual conditions; **C** maintainability, dead code, a doc that
disagrees with the code. Each finding says how sure it is: `confirmed` (read end to end, or reproduced), `likely`
(read, one assumption left, named), `question` (needs the designer or a measurement).

## Stages

| # | Scope | Lines | State |
|---|---|---|---|
| 1 | PawCore rules: `PcCombat`, `PcStats`, `PcEconomy`, `PcProgress`, `PcTree`, `PcJobs`, `PcCards`, `PcCardDraw`, `PcAchievements`, `PcConstants`, `PcData`, `PcRng`, `PcCheats`, `PcTutorial` | ~3,900 | **done** (CR-1 to CR-6) |
| 2 | PawCore field simulation: `PcField`, `PcFieldRules`, `PcRainbow`, `PcUnicorn`, `PcJuice`, `PcTween` | ~4,900 | **done** (CR-7 to CR-13) |
| 3 | PawCore persistence and text: `PcSave`, `PcSettings`, `PcJson`, `PcCsv`, `PcValidate`, `PcLocales`, `PcFormat`, `PcBindings`, `PcControls`, `PcDevice`, `PcPause`, `PcTitle` | ~6,000 | **done** (CR-14, CR-15; 8 files skimmed only) |
| 4 | PawCore presentation rules: `PcHud`, `PcTreeLayout`, `PcTreeText`, `PcBackdrop`, `PcBoba` | ~2,900 | **part** (CR-18; CR-6 settled; PcTreeLayout, PcTreeText, PcBackdrop, PcBoba not read) |
| 5 | Game module: `Core`, `Data`, `Save`, `Platform` (Steam), the targets and `Build.cs` | ~3,400 | **done** (CR-15 settled; no new A or B) |
| 6 | Game module: `Realm`, `Render` | ~6,300 | **done** (CR-16, CR-17; the draw code scanned only) |
| 7 | Game module: `Input`, `Audio` | ~3,000 | **done** (CR-19; `PawInputMap`, `PawKeyCodes` skimmed only) |
| 8 | UI, part 1: `PawHudScreen`, `PawSkillTreeScreen`, `PawMainMenu` | ~8,900 | **done for the logic** (CR-20, CR-21); the widget construction not read |
| 9 | UI, part 2: every other screen and piece | ~13,600 | **part**: the card pick, the pause menu, the job picker's rule; the settings dialog, the controls panel and the pieces not read |
| 10 | `Dev`, `PawpocalypseEditor`, `Config/*.ini` | ~5,300 | **part**: the Shipping guards, the debug HUD, the renderer settings; the dev tools and the editor module (neither ships) not read |
| 11 | The tests and tools, sampled: what they prove, what they cannot | sample | **done as a coverage map** (third session); `tools/*` not read |
| 12 | Summary: the findings ranked, what to fix first | | **done**; 21 findings |

## Findings

### Stage 1: PawCore rules

Read in full: `PcCombat`, `PcStats`, `PcEconomy`, `PcProgress`, `PcTree`, `PcJobs`, `PcCards`, `PcCardDraw`,
`PcAchievements`, `PcTutorial`, `PcRng`, `PcCheats`, `PcData`, `PcConstants` (the field table). Checked against doc 02
§3, §6-§11 and §14: the one damage path, the separate brackets, `PlayerDps` for everything priced off damage, the Pounce
cap on the product with the timing bonus outside, the Reawaken multiplier on Stardust ever granted, consecutive boss
clears for the stage, bulk buy as a loop of single buys. **All of those hold as written.** No `float` in these files.

**CR-1 (A, confirmed by arithmetic; a design answer is needed). A claimed achievement is taken back out of the next
Reawaken.** `GrantAchievementStardust` (`PcProgress.cpp:138`) adds the reward to `StardustGrantedEver`, and
`PendingStardust` (`PcEconomy.cpp:251`) is `floor(coef x sqrt(lifetime Catnip)) - StardustGrantedEver`. So every Stardust
an achievement pays lowers the next Reawaken's grant by the same amount: over the game the 35 achievements' 107 Stardust
add nothing to the total, they only arrive earlier. Two things the player can see: (a) claiming "+4 Stardust" makes the
Reawaken tab's pending number fall by 4; (b) before the first Reawaken the gate is `pending >= 10`, so a player who
claims 5 Stardust of early achievements needs `(15/0.125)^2 = 14,400` lifetime Catnip instead of 6,400 for the first
Reawaken: claiming rewards more than doubles the wait, and the player who never opens the Achievements tab Reawakens
first. `ReawakenRequirementCatnip` (the bar) moves the same way. pawsim copies the rule
(`credit_achievement_stardust`), so its pace numbers already include it. *Proposed fix*: the grant subtracts only what
Reawakens granted: `StardustGrantedEver - (sum of the claimed achievements' rewards)`; that sum is derivable from
`AchievementsClaimed`, so no save change. The multiplier keeps reading the whole `StardustGrantedEver` (doc 02 §11).
It is a balance change (+107 Stardust over a game, the first Reawaken a little earlier for claimers): pawsim numbers
first, then the designer.

**CR-2 (B, confirmed). Kitten Count is the one capped line read without its cap.** `KittenCount`
(`PcStats.cpp:214`) uses `EffectTotal`, every other capped line `CappedEffect`. A buy is refused at the cap, but
Legacy's starting levels are written with no clamp (`PcProgress.cpp:448`, "the cap is on the EFFECT"), and for this line
nothing is on the effect. Legacy level 6 starts a run with 15 kittens against a cap of `10 + 0.5 x Reawakens` in the
Backyard; level 10 with 26. It is the same fault as P1.15 (Kitten Speed, fixed in D33) one line over. pawsim clamps
(`kitten_count` -> `u.clamped`), so the game and the simulator disagree (doc 02 §14 rule 14). Reachable only with a
deep Legacy (22,200 Stardust for level 6), so late. *Proposed fix*: `floor(CappedEffect(...))` in `KittenCount`, a test
with Legacy 10 at Reawaken 0, a sabotage.

**CR-3 (B, likely; needs Blueprint owned). A promised card is dealt without being checked again.** Blueprint's promise
is drawn while a hand is up, from a pool that includes that hand's cards (`PromiseNextHand` -> `DrawHand`);
`OfferHand` (`PcCardDraw.cpp:137`) then puts the promised ids into the next hand unfiltered. If the player takes card
X from the current hand and that take brings X to where "the next take changes nothing" (`IsCardMaxed`: Dilated at 5
cards, Rigor at x0.2 ...), a promised X is still dealt, against doc 02 §7 ("a card whose next take changes nothing is
not dealt"); taking it spends the level for nothing (and counts for Stacked Deck). The same hole lets a promised
kitten-cost card through after another card took the spare kitten (`CostLeavesSomething`). *Proposed fix*: filter the
promised ids through `IsCardEligible` in `OfferHand`; test: promise X, max X, deal.

**CR-4 (C, confirmed). Second Helping makes the wallet fractional.** `Reawaken` halves the grant
(`PcProgress.cpp:435`): an odd grant lands as x.5 Stardust in `Stardust` and `StardustGrantedEver`; the deferred half is
floored when paid. Nothing is lost for good (the next grant's subtraction is 0.5 smaller), but the wallet holds half a
Stardust: whether the HUD shows 2 or 3 for 2.5, one of them is wrong at a 3 Stardust price. *Proposed fix*:
`Deferred = floor(Gained / 2)`.

**CR-5 (C, confirmed). `BranchEffect` clamps its index with the wrong array.** `PcStats.cpp:130`:
`LevelEffects[min(Level, LevelCosts.size()) - 1]`. Safe only because the validator refuses a branch whose two lists
differ in length (`PcValidate.cpp:511`); the channel branch four lines up clamps with its own array. One-word fix.

**CR-6 (C, to settle in stage 9). A second job with no first job is half applied.** `RebuildStats` applies the job's
damage terms only inside `if (EquippedJob(D, P))` (`PcStats.cpp:343`), while attack speed, crit, Catnip, enemy health
and the spawn rate go through `JobTerm`, which applies a second job at its share even when the first is empty.
`LockRunJobSecond` allows that state (it refuses only a second equal to the first). Whether the picker can produce it
is checked with the UI.

Looked at and fine: the tutorial's order and give-up times match doc 02 §13; the deal is without replacement and
reproducible per (seed, deal); `PurchaseUpgrade` holds every rule the shop's buttons hide; `RefundRetiredBranches`
refunds what was paid and walks to retired parents; `MarkBossDefeated` records only the first final-boss time.

### Stage 2: the field simulation

Read in full: `PcField.cpp` (2,753 lines), `PcField.h`, `PcFieldRules.cpp`. **Not read line by line**: `PcRainbow`,
`PcUnicorn`, `PcJuice`, `PcTween` (UI motion maths; scanned for `float` and unguarded divisions only, none found).
Holds as doc 02 says: Overkill splashes to the nearest and never chains (`SplashOverkill` calls `Hit`, never itself);
the spawn rate reads the Spawn Rate line, cards, the job, Swarm and Infestation and nothing of the cat's damage; rewards
ride the victim's own reward; a slot's serial guards every stale reference (kittens, the Shred streak); the dead are
swept before the spawner can reuse a slot; every draw is `(seed, step, entity, salt)`, and the seed changes per travel
(`PawRealmSim.cpp:13`), so hands do not repeat.

**CR-7 (A, confirmed by search). A job's aura radius never reaches the aura.** `RebuildStats` folds
`aura_radius_multiplier` into `PcCombatStats::AuraRadiusBranchMultiplier` (`PcStats.cpp:268`, `:347`), and nothing
reads that field: `AuraRadius` (`PcFieldRules.cpp:399-408`) is the shop line, Carry, Aura Reach and the card cost. So
the **Blacksmith** never pays its cost (aura radius x0.5: it gets Hammerfall's lane and keeps the whole aura) and the
**Town Crier** never gets what it pays for (radius x1.6 against aura damage x0.65: only the cost applies). The recorded
fixture `radius_mult` agrees with the code, so the first try had the same hole. *Proposed fix*:
`AuraRadiusMultiplier` times `JobTerm(D, P, &PcJob::AuraRadiusMultiplier)`, the dead field removed; a test per job; teach
pawsim. Balance moves for two jobs (doc 02 §10: "port them exactly, do not fix them" was written before D22): the
designer's yes.

**CR-8 (A, confirmed). Aura Radius is a capped line read without its cap.** `AuraRadiusMultiplier` uses
`EffectTotal` (`PcFieldRules.cpp:402`); the line's cap is 3.0 (+0.15 a biome, +0.2 a Reawaken). Two effects: (a) the
last buy overshoots: level 5 is x3.24 in the field while the shop's tooltip (`CappedEffect`, `PcHud.cpp:139`) says
x3.0; (b) Legacy's starting levels are not clamped (CR-2's cause): Legacy 3 starts the run at x4.1, Legacy 4 at x8.3
(a 640 px aura), Legacy 5 at x16.8, which covers the whole field, on every later run. pawsim clamps this line
(`pawsim.py:1351`), so it never saw it. Same family as P1.15. *Proposed fix*: `CappedEffect` here; and one test that
walks **every** capped line with Legacy 10 and asserts the effect read by the game is at most `EffectiveCap` (it would
have caught P1.15, CR-2 and this). Note: **Pounce Power**'s cap (4.0) is inert the same way (`PcStats.cpp:274`, level
3 is x6.5), but Pounce's product cap bounds the result and pawsim agrees, so that one is a data question, not a bug.

**CR-9 (B, confirmed; pinned by a test). The Snare does nothing until the Aura is bought.** The Snare's slow, Gridlock
and with them Traps are applied inside `ResolveAuraContact`, after its `if (!F.Stats.bAuraOwned) return;`
(`PcField.cpp:1357`). `unlock_snare` is its own trunk (35 Stardust; the Aura is 20) and its text says "Ground enemies
move 40% slower everywhere". `PcFieldAuraTests.cpp:112` asserts the dependence ("not even the Snare's slow"), so it
was carried over on purpose, but nothing tells the player. *Proposed fix*: the Snare and Gridlock before the early
return; the test line flipped. (Or the tree makes the Aura the Snare's parent: the designer's choice.)

**CR-10 (B, confirmed). Four effects are priced on the aura alone and are worth nothing without it** (doc 02 §14 rule
2: "`player_dps()` for anything priced off damage"). `DetonateCatnipBomb` (`PcField.cpp:1888`: the cards Catnip Bomb
and Stampede, which need nothing to be dealt, and the node Overflow), `PrismBeamDps` (`PcFieldRules.cpp:590`) and
Critical Mass (`PcField.cpp:2064`) all multiply `AuraDps`, which is exactly 0 before `unlock_aura`. The Prism's text
says "35% of your aura damage", so that one is at least stated; the bomb cards say nothing and can be dealt to a
player with no aura. *Proposed fix*: `PlayerDps` for the bomb (as Pounce, the zones and the poop do), or the cards
require the Aura (`CardEffectRequirement`).

**CR-11 (C, confirmed). Sleight of Hand's kill overshoots 999 times by construction.** `TickSleightOfHand` hits for
`Hp x 1000` (`PcField.cpp:1957`), and the kill goes through `OnKilled`, so every vanish pays the Overkill bounty at
`999^0.4` = 15.8 x the reward x the Overkill fraction, Cat Burglar's Cut at its maximum ratio, and with Overflow drops
a Catnip bomb every time. *Proposed fix*: hit for exactly `Hp` (the shield is already pierced in full).

**CR-12 (C, question). Rainbow Poop damages fliers.** `ResolvePoopZone` (`PcField.cpp:1679`) has no flier test;
`ResolveDamageZones` has. Doc 02 §3.1 says a flier "takes nothing from ground zones" and calls the poop a ground zone.
One of the two is wrong.

**CR-13 (C, confirmed). Gameplay numbers written in the code** (hard rule 1), none in `CodeConstants.csv`: the golden
roll's ceiling `0.5` (`PcField.cpp:2124`, `:2146`, above `max_golden_chance`), a signature's 2 XP (`:227`), the trail's
half radius (`:1504`), the flee and seek steer rates `6.0` and `2.0` (`:2269`, `:2284`), the bounce's `0.92` (`:2339`),
Second Helping's half (`PcProgress.cpp:435`), Body Count's 10,000 (`PcStats.cpp:67`, `PcProgress.cpp:168`). Whether
the L0 lint is meant to allow these was not checked (stage 11).

Smaller, no action proposed: the boss's fight clock starts on the cat's nearness or a Pounce only
(`PcField.cpp:627`, `:1771`), so a poop or a trail zone can damage it from 210-380 px without starting the clock; by
the numbers (poop is 13 % of the player's damage, the adds heal 2.5 % every 8-16 s) this cannot win a fight the meter
calls too hard. `BossDefeated`'s travel checks the Auto-Travel setting but not the node (`:402`).

### Stage 3: PawCore persistence and text

Read in full: `PcSave.cpp/.h`, `PcFormat.cpp`, `SettingsLoad` and the number writers of `PcSettings.cpp`, the number
paths of `PcJson.cpp`, `PcValidate.cpp`'s rule list (58 rules) and its boss-phase check. **Not read line by line**:
the rest of `PcSettings`, `PcJson`'s parser, `PcCsv`, `PcLocales`, `PcBindings`, `PcControls`, `PcDevice`, `PcPause`,
`PcTitle` (pure tables and small state machines with fixture tests; a later pass if wanted).
Holds: the file is `PAWSAVE <format> <crc32> <length>` with the body checked for length, checksum, JSON and type before
anything is applied; a newer format is refused, never overwritten; doubles are written with the shortest text that reads
back exactly, non-finite numbers read as 0; branch levels are clamped to the branch, card levels to the card; the
validator covers §14's data rules (reward scaling, the runaway rule and the exponent budget, the stage ladder, the
ceiling, the Reawaken exponent, the boss phase arrays the field indexes).

**CR-14 (B, confirmed in the rule and in the HUD's one caller). Quitting during a Reawaken's spend step locks last
run's job without asking.** `Reawaken` clears the run's job but keeps `CurrentJob` as the picker's default
(`ClearRunJobs`). A save written then (the one `bReawakenInProgress` exists for) holds `run_job ""`,
`run_job_chosen false`, `current_job "x"`. `ApplySave` (`PcSave.cpp:406-407`) reads an empty `run_job` as "a save from
before the run lock" and sets `RunJob = CurrentJob`, `bRunJobChosen = true`. On resume the spend step ends in
`ReturnToStartingBiome` (`PawHudScreen.cpp:3491`), which opens the picker only if `ShouldAskForJob`, now false: the
run starts in last run's job and the player is never asked. *Proposed fix*: the fallback only for a file with no
`run_job_chosen` key (the reader knows whether the key was there), or never when `reawaken_in_progress` is true; a
test: Reawaken with a job held, capture, apply, `ShouldAskForJob` is true.

**CR-15 (C, to settle in stage 5). A load leaves what the file does not carry "as it was in memory".** Not in the
file: the biome the player stands in, Reputation's count (`WavesHere`), Fence's window, Infestation's bonus, the
Compound Interest clock, the cat's stillness clocks; and with `run_cards_saved` false the run's cards. That is safe
only if every load is preceded by `NewGame` or happens in a fresh process: checked with the save subsystem.

Smaller: a load floors branch, card and shop levels but not `reawaken_count`, `lifetime_kills`, `catnip` or
`stardust` at 0, and does not check `run_job` / `run_job_second` against `jobs_held` (only a hand-made file with a
recomputed checksum can hold such values). `ShortAmount` shows a value just under a rounding step as four digits
("100.0K" for 99,960), as the first try did.

### Stage 5: the game module's core, saves and Steam

Read in full: `Save/PawSaveSubsystem.cpp`, `Save/PawSaveStorage.cpp`, `Platform/PawSteam.cpp`,
`Platform/PawPlatformSubsystem.cpp`, `Core/PawGameSubsystem.cpp`, `Core/PawGameInstance.cpp`, `Pawpocalypse.cpp`,
`Pawpocalypse.Build.cs`, the three targets, the title's slot press (`PawMainMenu.cpp:1133-1180`). **Not read**:
`Save/PawSettingsSubsystem.cpp`, `Data/PawDataAdapter.cpp` and the generated row structs, `PawGameMode`,
`PawPlayerController`.
Holds, against KB U/10: a write is temp, read back and compared, backup of the slot only if the slot reads, then the
slot; a start finishes an interrupted write from the verified temp, else the backup, and says so on the title; a slot
that does not read is kept as `_corrupt` before anything replaces it; a newer build's slot is never loaded and never
written over (the writer itself refuses); every read is preceded by a flush of the one-at-a-time writer; a write's
ticket lets "Saved" be said only for a write that happened; automated runs get no storage unless handed one; the
discard reloads the slot. Steam: only `PawSteam.cpp` includes the API; it is off in automated runs; the callbacks run
on the game thread; shutdown order is input, then the API.

**CR-15, settled (C).** `LoadGame` applies a save over the game in memory without `NewGame` first
(`PawSaveSubsystem.cpp:622`). What survives from the game played before, in one session: Infestation's bonus, the
Compound Interest clock, the cat's stillness and Long Lunch's bank (at most one Long Lunch payout carried into the
other slot). Everything else is either in the file or rebuilt by `BeginBiome`. *Proposed fix*: `Pc::NewGame` before
`ApplySave` in `LoadGame` (the old-version path, which keeps Catnip and shop levels from the file, reads them from the
file anyway).

Smaller, no action proposed: the save digest that triggers a write (`SaveWorthyDigest`) leaves out the second job,
the tutorial's progress and the slot's two automation switches, so those wait for the 30 s autosave. A Steam
achievement id that Steamworks does not know makes `SyncAchievements` retry once a second for the whole session
(cheap, logged once). `DiscardUnsaved` on a slot with no file starts a new game without emptying the achievements
(the title's own new game does empty them); a slot the title created always has a file, so this needs a failed write.

### Stage 6: the realm and the renderer

Read in full: `Realm/PawRealmSim.cpp`, `Realm/PawRealmSubsystem.cpp`, `Realm/PawRealmView.cpp` lines 1-420 (set-up,
input sampling, the frame, the events) and its cell caches, the HUD's `ReadFieldEvents`. **Scanned only** (for loads,
object creation and string work per frame; none found outside set-up and change-driven caches): the rest of
`PawRealmView.cpp` (the draw), `PawVfx.cpp`, `PawAmbient.cpp`, `Render/*`.
Holds: one fixed step of 1/60 s with an accumulator, a cap on steps a frame and a count of dropped ones; the view
interpolates from a snapshot taken before each step and never across a reused slot (the serial is compared); travel is
`BeginBiome` + `BeginField` in memory, no level load; each biome visit has its own seed; the view guards every event's
slot before indexing; atlas cells are looked up once per data set, stage or job, not per frame; actions are found once
and held in `UPROPERTY`s.

**CR-16 (B, confirmed; a design answer is needed). Every load starts in the Backyard.** The save does not carry the
biome the player stands in (doc 08 §1: "NOT saved, exactly as in Godot"); `ApplySave` clears `CurrentBiomeId`
(`PcSave.cpp:400`) and `FPawRealmSim::Start` then begins the first biome (`PawRealmSim.cpp:23`). A player who quits in
biome 9 comes back to biome 1 with a late-game cat and must walk the Realms tab again (Auto-Travel, if bought and on,
climbs one biome per poll, each a fresh field). Since D22 "as in Godot" is no longer a reason. *Proposed fix*: save
`current_biome` (a new key, default "": no format bump is needed for a missing key) and start there if it is still
open (`IsBiomeUnlocked`), else the deepest open one.

**CR-17 (B, likely; one assumption). The ending is shown only if the HUD ticks on the frame the Litter King dies.**
`ShowVictory` is called from `ReadFieldEvents` (`PawHudScreen.cpp:2360`) on the `BossDefeated` event with the
`Victory` flag; the sim's `FrameEvents` are cleared at the next `Advance`. The rule side cannot repeat it: the boss is
beaten for good (`CanSummonFieldBoss`). So if the HUD does not tick that frame the game is won and the victory screen
never appears, in that session or any later one (a load does not raise it either: quit or crash between the kill and
the screen has the same result). The assumption: a UMG widget's `NativeTick` does not run while the window is
minimised (Slate does not paint it), while the world keeps ticking; not measured here. *Proposed fix*: make it state,
not an event: the slot remembers the ending was shown (`tutorial_done`-style key), and the HUD raises it whenever
`bFinalBossDefeated` is set and it has not been.

Smaller: `ReadFieldEvents` skips a frame when the field's step count equals the last one it read
(`PawHudScreen.cpp:2327`); a travel restarts that count at 0, so the first frames after a travel can collide with the
remembered number and that frame's boss messages are dropped (nothing important is sent on those steps today).
`EvaluateAchievements` runs a full roster scan every step (35 rows; cheap, and the bench passes).

### Stage 4: PawCore presentation rules (part)

Read: `PcHud.cpp` lines 1-640 (the shop rows and tooltip, the plates, the tabs, the Realms rows, the Summon button,
the Reawaken page, the Catches and Achievements pages), `JobPicker` and `PickJob`. **Not read**: the rest of `PcHud`,
`PcTreeLayout`, `PcTreeText`, `PcBackdrop`, `PcBoba`.

**CR-18 (B, confirmed). A Territory start locks the biomes behind it, and the biome you stand in reads "earn more
Catnip".** Legacy's `biome` channel starts a run in biome 2 from Legacy level 1 (155 Stardust), up to biome 6. The run
arrives there with `LifetimeCatnipThisCycle` 0. `RealmRow` (`PcHud.cpp:344-356`) tests the Catnip gate before "you are
here", and every gate is `IsBiomeUnlocked`, whichever way the player travels. So with Territory at biome 4: the rows
for biomes 2, 3 and 4 all say how much Catnip is owed and are disabled; the zone plate counts toward biome 2; and a
player who goes back to the Backyard cannot return to the biome the run started in until its gate is earned again.
Doc 02 §4: "Travelling backwards is never gated". The existing test (`PcHudTests.cpp:547`) covers "here" only when the
boss passage is shut. *Proposed fix*: a biome at or below `DeepestBiomeIndex` is open (in `IsBiomeUnlocked` or beside
it, so the rows, the plate and auto-travel agree), and "here" is tested first; pawsim taught the same.

**CR-6, settled (B, confirmed).** The picker always offers "No job" for the first pick (`PcHud.cpp` `JobPicker`,
`Add(std::string())`), and `PickJob` then asks for a second whenever Union Rules is owned and any job is held. So "No
job" first, a job second is reachable: that job's attack speed, crit, Catnip, enemy health, spawn rate, extra cards
and Pounce lock apply at the share, its paw, aura, kitten, Pounce and all-damage terms do not, and no hat is drawn.
*Proposed fix*: drop the `if (EquippedJob(D, P))` guard in `RebuildStats` (`JobTerm` is already 1 with no job).

Smaller: the buy sizes are x1 / x5 / x10 / xMax (`BuyMultipliers`), doc 02 §6 says x1 / x10 / xMax. The Reawaken
page's "total after" adds the whole pending Stardust, of which Second Helping lands half now. The shop tooltip shows
the capped number for Aura Radius, Kitten Count and Pounce Power while the game uses the uncapped one (CR-2, CR-8).

### The game module, scanned (stages 7-10, not a read)

One pass of searches over `Source/Pawpocalypse` outside the tests, for the hazards KB U/02 lists. Found **none** of:
a timer (`SetTimer`: no use at all); a delegate bound with a raw lambda outside `Dev` (`AddWeakLambda` / `AddUObject`
everywhere); a function-static or global strong object pointer; a `check()` with a side effect; a `UObject*` member
that is not a `UPROPERTY` (two plain pointers, both transient views inside a frame). Every `Dev` file but the debug HUD
is inside `#if !UE_BUILD_SHIPPING`. `DefaultEngine.ini` has Lumen, reflections, ray tracing, Substrate, Nanite, distance
fields, auto exposure, bloom and motion blur off, as the standing rules ask. Read in these stages: the HUD's Reawaken
flow (`PawHudScreen.cpp:3372-3545`), its field events, the title's slot press. Command-line switches that still work in
a Shipping build: `-NoSave`, `-PawSaveDir=`, `-PawNoSteam`, `-NoTutorial`, `-PawDraftLanguages`, `-PawUsKeyboard`
(harmless to a player; listed so it is a choice).

**Still to read after the second session** (about 16,000 lines): the widget construction of the screens, `PawSettingsDialog`, `PawControlsPanel`, the UI pieces, `Input/PawInputMap` and `PawKeyCodes`, `Dev/*`, `PawpocalypseEditor/*`, the tests and tools.

### Stage 7: input and audio

Read in full: `Audio/PawAudioSubsystem.cpp`, `Input/PawInputDeviceSubsystem.cpp`, `Data/AudioMusic.csv`. **Not read line
by line**: `Input/PawInputMap.cpp`, `Input/PawKeyCodes.cpp` (tables and conversions under 3,500 lines of tests),
`PawHalfAxis`, `PawNavigationConfig`.
Holds: the sixteen voices and two music players are made once and reused (KB U/14: a persistent 2D component has no
world); the test log is bounded; events are rate-limited on real time; a load does not replay the "bought" and "earned"
sounds (the progress epoch); the input observer holds its owner weakly, is registered first and is removed on shutdown;
held keys are forgotten when the window loses focus; the paw cursors are loaded once.

**CR-19 (B, confirmed by reading; not listened to). The boss track never ends by itself, and it plays through the last
four biomes.** `OnFieldEvents` starts the track `boss` on a summon (`PawAudioSubsystem.cpp:509`) and nothing but a
biome's own track replaces it: not the boss's defeat (`:514`), not its leaving on the timer (the comment at `:517`
keeps the first try's behaviour), only a travel to a biome that has a track, or a Reawaken with the boss up
(`OnBossDismissed`). Biomes 9 to 12 have no track (`AudioMusic.csv` ends at `tier_8`), and `PlayMusic` leaves
"whatever plays" for a missing one. So: (a) since D33 a failed fight is ordinary ("if it doesn't die it goes away"),
and after each one the boss music stays on over ordinary play; (b) after the Void God falls in biome 8, the boss track
plays without a break through biomes 9, 10, 11 and 12, the rest of the game, unless a Reawaken intervenes.
*Proposed fix*: on `BossDefeated` and `BossTimeout`, play the biome's track, or for a biome without one the last
track a biome had (remember it in `SetRealmTier`); a test with the fake sink.

Smaller: a pad that disconnects while a button or stick is held leaves that key in `HeldKeys` / `AxisNow`
(`ObserveConnection`, `PawInputDeviceSubsystem.cpp:413`, clears neither), so the dock's held-key repeat would keep
scrolling until the window loses focus; whether XInput sends the release itself on a disconnect was not checked.
`PlaceFocusPrompt` (`:635-642`) builds a type-name string and searches the window's widget tree for the focused button
on every frame in which a pad was the last device used; `FSlateUser::GetFocusPath` would give the same path without a
search (cost not measured; the packaged bench is not pad-driven). `ApplyVolumes` sets every playing voice's volume
every frame whether or not it changed.

### Stages 8 and 9: the UI (second session)

Read: `PawHudScreen.cpp` lines 1417-1512 and 1691-3642 (the tab, buy, key and quick-button handlers, the tick, the
tutorial, every page's refresh, the claims, the Reawaken flow), `PawSkillTreeScreen.cpp` lines 1694-2153 (the purchase,
hold to buy, leaving, activation, the tick), `PawCardPickScreen.cpp`'s activation and guard, `PawPauseMenu.cpp`'s leave
and quit paths, `PawMainMenu.cpp`'s continue, slot press, delete and exit. **Not read**: the widget construction in
each (about half of every file: layout that the Widget Blueprints own since the bake), `PawSettingsDialog`,
`PawControlsPanel`, `PawJobPicker`'s widget half, the ceremonies, the tooltip, the pieces (`PawButton`, `PawWidgets`,
`PawUiKit`, `PawIcons`, `PawGlyphs`, `PawPrompts`, `PawText`, `PawBoba`, `PawGarden`, `PawLayoutCheck`).
Holds: every purchase goes through the PawCore rule and then tells the realm (stats, kittens) and refreshes on the same
frame; the tree buys only in the spend step and never under the Unicorn ceremony; a hold never outlives the screen;
each screen takes and gives back only its own pause hold; confirm dialogs hold their opener weakly; "Saved" follows the
write's ticket; the card pick's guard refuses the press that dealt the hand.

**CR-20 (B, confirmed by reading). Deleting the slot that is in memory does not stick.** The title's Delete
(`PawMainMenu.cpp:1192-1211`) calls `UPawSaveSubsystem::DeleteSlot` (`PawSaveSubsystem.cpp:409`), which removes the
files and nothing else. The game loaded from that slot at startup (the last slot used always is) stays in memory with
`ActiveSlot` pointing at it. Exit (`PressExit`, `:1118`) saves whatever has progress, and the close button autosaves
(`Deinitialize`, `PawSaveSubsystem.cpp:195`): either writes the deleted game back. So "delete my save, quit" brings
the save back at the next start; only starting a new game in that slot first prevents it. *Proposed fix*: deleting the
active slot also resets the game in memory (`NewGame`, the achievements emptied, the digest reseeded), as
`DiscardUnsaved` does for a slot with no file; a test: load, delete, exit, the slot stays empty.

**CR-21 (C, confirmed). The status plate shouts "Summon" whatever the strength.** `BaitIsCalling`
(`PcHud.cpp:178`) is "a boss here, not up, not beaten" under the free summon, and `ZonePlate` turns that into the
rainbow outline and the jitter on the status panel (`PcHud.cpp:210-218`, `PawHudScreen.cpp:2494`). The Summon button
itself leans only when the meter says strong enough (`BaitButton`, `bCalling = bEnabled && bStrongEnough`). With the
first boss at about 94 minutes and its biome reached long before, the panel jitters for most of that hour. *Proposed
fix*: under `boss_summon_free` the plate calls when the button does.

**A note on CR-1, from the tree.** `PressNode` buys only in the spend step (`PawSkillTreeScreen.cpp:1698`), so Stardust
from a claim cannot be spent until the next Reawaken, the same Reawaken whose grant it is subtracted from. Until CR-1 is
decided, an achievement's reward changes the multiplier a little earlier and nothing else.

Smaller: `RefreshAchievements` and `RefreshJobs` set two brushes on every row at 15 Hz whether or not anything changed
(`PawHudScreen.cpp:3154`, `:3172`, `:3265`), only while their tab is open; `RefreshCatches` rebuilds each row's icon name
by walking the deck. Not measured. `T` (the tree, read-only) can be pressed during the Reawaken ceremony; the spend step
then waits for that tree to close, which works but is an odd detour. The settings file's three volumes are clamped when set from the menu but not when
read from the file (`SettingsLoad`); only a hand-edited file can hold a value outside 0..1.

### Stage 10 and 11 (not done)

`Dev/*` (inside `#if !UE_BUILD_SHIPPING`, checked), `PawpocalypseEditor/*` and the tests and tools were not read. One
thing the two sessions do say about the tests: of the 21 findings, at least five sit under a passing test or fixture
that asserts the faulty behaviour (CR-7 `radius_mult`, CR-9 `PcFieldAuraTests.cpp:112`, CR-18 `PcHudTests.cpp:547`
covering only half the case, CR-1 and CR-2 mirrored or contradicted by pawsim). The sabotage suite proves each
assertion can fail; it cannot say the asserted rule is the right one. A pass of the PawCore tests against doc 02, rule
by rule, is the stage 11 worth doing.

### Third session: the settings, the dev guard, and what the tests cover (stages 9-11, part)

Read: `Save/PawSettingsSubsystem.cpp` lines 40-335 (start-up, storage, the background frame cap, video, language),
the debug HUD and where the game mode installs it, the names of all 280 PawCore test cases and the uses of ten rule
functions in the tests. **Still not read**: the widgets' construction, `PawSettingsDialog`'s and `PawControlsPanel`'s
widget code, the UI pieces, `Input/PawInputMap` and `PawKeyCodes`, `PcTreeLayout`, `PcTreeText`, `PcBackdrop`,
`PcBoba`, `PcBindings`, the rest of `Dev/*`, `PawpocalypseEditor/*`, `tools/*`.
Holds: the resolution list is fitted to the monitor's work area and fullscreen is the borderless kind at the monitor's
own size, so no setting can produce a picture the player cannot see (no keep / revert step is needed); the monitor is
the one holding the window; the editor's language and window are never touched; a culture the package has no data for
is refused and logged; the debug readout is installed only outside Shipping (`PawGameMode.cpp:19`).

No new numbered finding. Smaller: every video setting goes through `ApplyVideo`, which in windowed mode also re-centres
the window (`PawSettingsSubsystem.cpp:290`), so switching V-Sync or the frame cap moves a window the player had placed.
A Pounce passes no Shield Pierce to the boss (`PcField.cpp:1770`, `0.0`) while it does to enemies (`:1750`), and the
strength meter prices the whole fight at the player's Shield Pierce.

**What the tests cover, against doc 02 §14.** 280 PawCore cases, 185 engine tests, about 700 one-line sabotages. The
PawCore cases are mostly of two kinds, by their own names: "matches Godot on N random states" (a recorded fixture) and
"rules from the Godot comments". That is why the findings of this review passed every gate: the fixture is the first
try's behaviour. Rules of §14 with **no test that states the rule itself** (searched by name and by the function that
implements it):

| §14 rule | What exists | What is missing |
|---|---|---|
| 8: the spawn rate never reads the cat's damage | `SpawnRatePerSec` used in 2 files, as a number | a property test: change every damage input, the rate does not move |
| 3: caps (and `cap_per_floor`, `cap_per_reawaken`) bound what the player reaches | `EffectiveCap` in 3 files; Kitten Speed since D33 | every capped line, at a level far past its cap, read through the game's own reader (CR-2, CR-8) |
| §8 Legacy "a floor under every shop level" | `StartingUpgradeLevel` as a fixture number | what those levels DO: a Reawaken with Legacy at each level, then the stats and the kitten count |
| §4 "travelling backwards is never gated" | the Realms rows with every gate shut or open | a Territory start; a return to the first biome and back (CR-18) |
| 5 and §11: an achievement pays the player | "the balance moves" | the next Reawaken's grant with and without the claim (CR-1) |
| §10 a job is what its data says | the job fixtures | each `JobData` column changes the thing it names in the field (CR-7: `aura_radius_multiplier` changes nothing) |
| §9 a trunk works alone | the Snare with the Aura | each trunk bought alone does what its text says (CR-9) |
| 2: `player_dps()` for anything priced off damage | Pounce, zones, poop | every damage source at "no Aura" is above zero, or its card requires the Aura (CR-10) |

Those eight tests are the review's findings turned into gates; each would fail today.

### Fixed, 2026-12-02 (the designer: "Go")

| Finding | What changed | Proof |
|---|---|---|
| **CR-2, CR-8** | `KittenCount` and `AuraRadiusMultiplier` read their line through `CappedEffect`. CodeConstants `capped_lines_held` 1; 0 is the first try's rule, which the recorded replays run (two fixture tests asserted the uncapped numbers) | PawCore "Review CR-2 / CR-8" (two cases: every capped line at levels 1, 5, 26, 200 and Reawakens 0, 3, 14; a Reawaken with Legacy at its top). Seen to fail first: 26 kittens against 10, a x454 aura against 3.2. Sabotages `kitten_count_uncapped_again`, `aura_radius_uncapped_again`: CAUGHT |
| **CR-14** | `PcSaveState::bHasRunLock` (set by `CaptureSave`, and by the reader when the file has `run_job_chosen`); `ApplySave` falls back to the preference only without it | PawCore "Review CR-14" (seen to fail first). Sabotages `save_run_lock_fallback_always`, `save_run_lock_never_read`, `save_old_file_loses_its_job`: CAUGHT; `load_run_job_not_seeded` retargeted, CAUGHT |
| **CR-19** | `OnFieldEvents`: `BossDefeated` and `BossTimeout` call `OnBossDismissed`, which plays the biome's track or, for a biome with none, the last biome track that exists (`BiomeTrack`) | `Pawpocalypse.Audio.When` (the line that asserted "a timeout leaves the boss's music on (as Godot)" replaced). Sabotages `audio_boss_music_survives_timeout`, `..._defeat`, `audio_no_carried_track`: CAUGHT |
| **CR-20** | `UPawSaveSubsystem::DeleteSlot` of the active slot resets the game in memory (`NewGame`, achievements emptied, the digest reseeded) | `Pawpocalypse.Save.DeleteActive` (new). Sabotages `save_delete_keeps_memory`, `save_delete_resets_any_slot`: CAUGHT; `delete_keeps_temp` retargeted, CAUGHT. `Pawpocalypse.UI.Title.MatchesGodot` emptied the slots after setting up its game: reordered |
| rule 8 | no code change | PawCore "Review: the spawn rate never reads the cat's damage" (new; passes). Sabotage `spawn_rate_reads_damage`: CAUGHT |

Gates: **exit 0, every gate passed** (`build/check_all_20261202_review2.log`). Recorded as F57-F60 in doc 01 §5.

**Not fixed, waiting for a decision** (they change balance or a rule the player sees): CR-1, CR-7, CR-9, CR-10, CR-16, CR-18.
**Not fixed yet, plain bugs**: CR-3, CR-5, CR-6, CR-11, CR-15, CR-17, CR-21.

**pawsim on the three balance findings** (`econ_review` with waves as the game has them; today's baseline 186.6 min, 14
Reawakens, the first Reawaken at 23.6 min, waits over 3 min 23 %):

- **CR-1** (the grant stops subtracting achievement Stardust), run in memory under two models of when achievements pay
  (pawsim's own, a share per boss beaten; and the real roster's kill, Catnip, Reawaken and boss rows at their
  thresholds): 186.6 -> 186.6 min and 187.5 -> 188.3 min, 14 Reawakens either way, waits 23-25 %. **The pace does not
  move.** pawsim cannot show the other half, because its player's first Reawaken does not go through the gate the game
  uses: by the rule's arithmetic, each Stardust claimed before the first Reawaken raises the Catnip it needs from
  `(10/0.125)^2` = 6,400 to `((10+n)/0.125)^2` (four early rows claimed: 12,544, about twice).
- **CR-7** (a job's aura radius): **pawsim has no jobs**, so it has no number for this. The 5x soak with the Blacksmith
  or the Town Crier worn would be the measurement.
- **CR-18** (a Territory start): pawsim's player never travels backwards, and its Territory start already ignores the
  Catnip gate (`starting_biome`), so its pace is unchanged by the fix; the change is what the Realms page says and
  allows.

One thing the baseline run showed: `econ_review` on today's `Data/` gives 186.6 min, where doc 00 and doc 02 quote 177
(2026-11-27). Not caused by this session (pawsim reads none of the lines changed here); not looked into.

### Decided and built, 2026-12-02 (D43)

The designer's answers: "1 yes. 2 yes. 3 on its own. 4 on its own. 5 dont save biome. 6 at."

| Finding | Decision | Built as | Proof |
|---|---|---|---|
| **CR-1** | yes | `PendingStardust` and `ReawakenRequirementCatnip` subtract `ReawakenStardustGranted` (Stardust ever granted less the claimed achievements' rewards) | PawCore "D43 CR-1"; sabotages `d43_claim_taken_back`, `d43_claim_moves_the_gate`, `d43_claims_granted_twice`: CAUGHT |
| **CR-7** | yes | `AuraRadiusMultiplier` times the job's `aura_radius_multiplier` | "D43 CR-7" (every job whose column is not 1); `d43_job_radius_dead_again`: CAUGHT |
| **CR-9** | the Snare on its own | `ApplySnare` runs before the aura's early return | "Aura: contact damage ..." (its "not even the Snare's slow" line flipped); `d43_snare_needs_the_aura`: CAUGHT |
| **CR-10** | on their own | `AuraPricedDps`: the aura's DPS by its formula, bought or not, for the Catnip bomb, Overflow, the Prism and Critical Mass. **A reading of "on its own"**: nothing moves for a player who owns the Aura, and the Prism's words stand. (Pricing them on the whole player's damage would have made all four stronger for everyone.) | "D43 CR-10" (the rule, and a bomb in the field with no Aura); `d43_bomb_on_the_aura_alone`, `d43_prism_on_the_aura_alone`: CAUGHT |
| **CR-16** | do not save the biome | no change. Since CR-18 a loaded game can travel straight back to any biome it had reached this run | |
| **CR-18** | at or below the deepest reached | `IsBiomeReached` in `IsBiomeUnlocked` and `RealmRow` | "D43 CR-18"; `d43_start_biome_not_reached`, `d43_reached_row_still_owes`, `d43_backwards_gated`: CAUGHT |

One switch, CodeConstants `d43_rules` 1; 0 is the first try's rules, which the recorded replays run (`extras_godot.tsv`'s
test sets it; the recorded data has it at 0). Four older sabotages whose lines moved were retargeted and are CAUGHT.
pawsim after: 186.6 min, 14 Reawakens, the first at 23.6 min, waits over 3 min 25 %. Gates: **exit 0, every gate passed** (`build/check_all_20261202_d43.log`).

**Still open, plain bugs**: CR-3, CR-5, CR-6, CR-11, CR-15, CR-17, CR-21.

<!-- next stage's findings go above this line -->

## Summary

**What was read** (two sessions): all of the PawCore rules and the field simulation (stages 1-2), the save file and its subsystem, Steam (3, 5), the realm's fixed step and frame (6), audio and the input device subsystem (7), the HUD's rule half (4, part), and the logic of the HUD, the skill tree, the card pick, the pause menu and the title (8, 9). **What was not**: the widgets' construction, the settings dialog, the controls panel and the UI pieces, the dev tools, the editor module, the tests and tools (10, 11). A search of the whole game module for known hazards came back clean.

The code is careful where earlier reviews went: memory and lifetime, the save file, the fixed step, the one damage
path. What this pass found is mostly of one kind: **rules that the first try had and the port copied faithfully, tests
and fixtures included, which are wrong for the game as it is now described** (D22). Several are pinned by a test or a
recorded fixture, so a fix edits those too.

| Order | Finding | Why here |
|---|---|---|
| 1 | **CR-8** Aura Radius ignores its cap (Legacy 4 starts every run with a 640 px aura) | grows with play; the shop's tooltip says otherwise |
| 2 | **CR-7** a job's aura radius never applies (Blacksmith pays nothing, Town Crier gets nothing) | two of ten jobs are not what their data says |
| 3 | **CR-1** an achievement's Stardust is taken back out of the next Reawaken; claiming delays the first Reawaken | every player meets it early |
| 4 | **CR-18** a Territory start locks the biomes behind it | from Legacy level 1 |
| 5 | **CR-14** quit during the Reawaken's spend step: the job picker never opens | a small fix in `ApplySave` |
| 6 | **CR-16** every load starts in the Backyard | every session, late game most |
| 7 | **CR-17** the ending shows only on the frame of the kill | rare, but it is the ending; one assumption not measured |
| 7b | **CR-20** deleting the slot in memory does not stick (quit and it is back); **CR-19** the boss track never ends and plays through biomes 9-12 | both met by an ordinary player |
| 8 | **CR-9** the Snare needs the Aura; **CR-10** the Catnip bomb and the Prism are worth nothing without the Aura | a purchase or a card that does nothing |
| 9 | **CR-2** Kitten Count over its cap with a deep Legacy; **CR-6** a second job with no first; **CR-3** a promised card past its limit | need late or unusual states |
| 10 | **CR-4, CR-5, CR-11, CR-12, CR-13, CR-15, CR-21** | small |

**CR-1, CR-7, CR-9, CR-10, CR-16 and CR-18 change balance or a rule the player sees**: by the standing rules they go
to the designer, with pawsim numbers where balance moves, before any code. **CR-2, CR-3, CR-5, CR-6, CR-8, CR-11,
CR-14, CR-15, CR-17, CR-19, CR-20, CR-21** are bugs against the rules as written and can be fixed with a test and a sabotage each. One test
would have caught three of them: walk every capped shop line with Legacy at its top level and assert the number the
game uses is at most `EffectiveCap` (CR-2, CR-8, and P1.15 before them).

The third session added no finding and a list of eight missing tests (above): the findings turned into gates.

Nothing was changed in the code, the data or the tests by this review.
