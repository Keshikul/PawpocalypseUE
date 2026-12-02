# 02 - Game design handoff: the whole game, every rule

> Consolidated on 2026-10-28 from the Godot project's `pawpocalypse.md` (its standing rules, re-checked against
> code 2026-09-30), `docs/pawpocalypse-gdd.md` v9 (2026-10-01/02), `docs/pawpocalypse-technical-design-doc.md`, the
> autoloads and `/data`. The numbers live in `Data/*.csv`; this doc says what they MEAN and which rules may never
> break. **Every "never" here has a measured incident behind it in the Godot history.** Since D22 (2026-11-23) this
> doc and the code are the rules: Godot is history, a rule is changed here (on the designer's yes) and in the code.

---

## 1. Identity

- **Genre**: semi-active idle/incremental cat-sim with a permanent skill tree, a per-run card layer and a finite
  ending. 2D, a fixed diorama per biome (no scrolling camera). Windows first (Steam; itch today), built to port to
  PlayStation and Xbox: **keyboard/mouse AND gamepad from day one**.
- **Pitch**: you are a small, malevolent cat. You catch mice. You get stronger, the enemies get weirder, and by the
  end you are an armoured cat riding a unicorn through the Litterbox Dimension.
- **Tone is load-bearing.** The cat is mean, not cuddly. The comedy is the gap between the sparkly presentation
  (Rainbow Poop, Stardust, unicorns) and the animal's contempt. Keep the sparkly vocabulary. **Never name anything
  cutely**; names read like a spiteful animal's idea of fun (Giblets, Rigor, Spite, Bloodlust, Rainbow Gut). The art
  is chubby and big-eyed (the "sweet" grammar): that is the FORM; expressions stay derpy and contemptuous. (The port's
  own look since D14, R5: the cat keeps its face; enemies wear the "panic" face and real anatomy, "not indistinct blobs";
  the cat is never "unimpressed", there are no grudges: designer, 2026-11-08/09.)
  Store/public copy: no "spiteful cat" phrasing (designer), keep player text short.
- **Length is an outcome, not a target** (designer, 2026-10-01). pawsim: the Litter King at ~6h 11m after 9
  Reawakens; the 5x soak of a build: ~10h game time, 10 Reawakens. Never tune toward a number of hours; the fix for
  length is content. **Since D17 (2026-11-12)**, the designer's "shorter denser game": ~1h 52m of pawsim time with waves
  (`tools/econ_review.py`), 13 Reawakens; about half of the old length was re-climbing to where the last run ended.
  **Since D24 (2026-11-24)** the designer asked for a slower pace ("The pace seems to be too fast. Slow it down.") and
  chose it from measured options: ~2h 55m of pawsim time with waves, 14 Reawakens (twice the kills a Bait, tougher
  bosses; doc 01 D24). The 5x soak plays like pawsim's player (113.6 game minutes against 113 before D24); a person is
  slower. **Since D33/D34 (2026-11-27)**, after the Steam playtest ("Slow down game even more. We should be able to
  afford a kitten at 15 min"; "our game is like a speedrun"): the first kitten at 15 min, biome 2 at 13, the first
  Reawaken at 21, the first boss at 94, the game ~3 h (177 min) for pawsim's card-seeking player, waits over 3 min 20 %
  (the late shop, the waits' cause, is an open design question: ECONOMY-REVIEW-2026-11-27 §5, §8).
- **Pillars**: escalating absurdity with serious systems; semi-active (kittens hunt alone, but aiming, Pounce timing
  and summoning a boss when strong enough beat idling); a line, not a treadmill (it ends); readable power (every buy should be NOTICEABLE, ~8%+ of
  income); no offline progress (removed 2026-09-10, a decision, not a gap).
- **Boba**, the designer's real cat ("CEO and General Manager of everything"), appears **in menus only**, never in
  play and never over the skill tree.

## 2. The core loop

1. **Hover** over mice. The **paw** strikes the mouse under the cursor at its attack speed (discrete hits, real crit
   rolls). Once bought, the **aura** damages everything inside it continuously.
2. Kills pay **Catnip** and **XP**. A mouse not killed wanders off and despawns: no penalty.
3. Spend Catnip on **fifteen shop lines**.
4. Each XP level deals **three cards, keep one**.
5. Earn Catnip this run to open the next biome; beat bosses to open the next block of biomes.
6. **Summon a boss** in its biome when strong enough (free, any time; D33); beating it raises the **evolution stage**.
7. **Reawaken**: trade the run for **Stardust**, spend it on the permanent tree, start again further along.
8. Kill **the Litter King** in biome 12: the victory screen, the end.

## 3. Combat

**No player HP, no fail state, no territory line, no knockback.** Never reintroduce them. The only loss in the game is
a boss timer running out.

**All damage is calculated in ONE place** (Godot `CombatResolver`, here `PawCore::Combat`). Callers decide WHO is hit;
the resolver decides HOW MUCH. It is stateless: it returns DPS numbers and callers apply `dps * dt`.

| Source | Rule |
|---|---|
| **Paw** | Discrete strikes on the mouse under the cursor at `strikes_per_sec = base_attack_speed (2.0) x attack_speed_multiplier`. Strike = `base_paw_damage (4.0) x paw_damage_multiplier x shred x damage_scale`. Real crit roll per strike (`crit_multiplier` 2.0). The swipe draws an ink-edged arc and three claw slashes. **Shred**: consecutive strikes on the same mouse add `shred_per_stack` each, up to `shred_max_stacks` (10), the streak decaying after `shred_stack_seconds` (2.5). The resolver is told the stack count; the realm owns the streak. Projections count shred at HALF its ceiling. At most 12 strikes resolve per frame |
| **Aura** | Continuous damage inside a radius (`base_aura_radius` 77 px, `base_damage_per_sec` 8). **Exactly 0.0 until the Aura node is bought**, deliberately zero rather than small ("you do not have this yet" must not read as "this is weak") |
| **damage_scale** | Shared by paw and aura on purpose: `evolution_multiplier x weapon_multiplier x (1 + additive_sum) x multiplicative_product x reawaken_multiplier`. Claws applies to both; splitting it made Claws worthless from Reawaken 2 on |
| **Kittens** | Real pooled entities (not an abstract DPS). Each seeks the nearest mouse within `base_kitten_detection_radius` (500) and deals continuous contact damage (`base_kitten_damage_per_sec` 5, contact radius 30). Scale with Kitten Power and Instinct's brackets (and Feral Instinct's crit
share), **never with evolution or the weapon multiplier** (`combat_resolver.gd` `kitten_dps()`; this line and the Godot GDD once
said "with evolution": the game never has, and pawsim's `kitten_dps_each` explains how that claim was invented and removed). With nothing in range they **roam** (slower than hunt speed, so "spotted something" reads with no other cue): a frozen kitten reads as broken AI. The pool **grows to what the player owns** (it was once sized from the base cap and a deep run paid for invisible kittens). Kitten share of damage: ~43% at ten minutes, ~6.5% at the end; it must never reach zero |
| **Pounce** | Active burst (LMB / RT) worth `pounce_damage_seconds` (2.0) **seconds of player DPS** (never a flat number: the curve spans ten orders of magnitude), radius 160 px, cooldown 5 s, x`pounce_vulnerable_multiplier` (5) inside an enemy's vulnerable window. **Capped on the PRODUCT** of its dials at `pounce_max_aura_multiple` (2.0) x aura DPS (uncapped it measured 90.6% of all damage); the timing bonus sits OUTSIDE the cap. The cooldown is a clock disc in the field's bottom corner opposite the dock. Pounce slams the floor and leaves a crater zone (3 s). On a pad it fires on RT's press EDGE only |
| **Rainbow Poop** | Periodic AoE ground zone (`poop_cooldown_sec` 8, duration 3, radius 250, `poop_aura_fraction` 0.35 of player DPS), its own node under the Unicorn |
| **Overkill** | A killing blow's WASTED damage splashes to the **nearest** survivor and **never chains** (late-game per-frame damage dwarfs whole HP pools; a chain would clear the board every frame). `take_damage()` returns the excess. The **Overkill bounty** pays Catnip for damage with nowhere to go, priced in the victim's own reward: `min(w, w^0.4)` times it for a surplus of `w` times the victim's HP (`overkill_bounty_exponent` 0.4: linear below 1x, sub-linear above, never switched off). `overkill_bounty_max_multiple` (4x) is read only when the exponent is 0, which does not ship (corrected 2026-11-10: this line said "capped at 4x", as Godot's GDD still does: F50) |
| **Prism** | Beams between targets; a beam kill pays a Spectrum bonus (the Prism chain under the Unicorn) |
| **Execute** | Capped additive shop line: kills below a HP fraction outright |

**Anything priced off the player's damage reads `player_dps()` (paw + aura together)**, never `aura_dps()` alone,
or it is worth nothing before the Aura node. The four effects priced "on the aura" (the Catnip bomb, Overflow, the Prism,
Critical Mass) read the aura's damage whether or not the Aura is bought (D43, 2026-12-02: `AuraPricedDps`); the aura itself
is still exactly 0 until bought.

**Brackets stay separate.** "+X% damage" effects SUM into one additive bracket; "xN damage" effects MULTIPLY on top.
Collapsing them is the single easiest way to break the economy. Same split for kitten and poop damage.

**The rule learned four times:** *a term that does not track the main damage curve does not stay small, it
disappears.* Rewards track enemy HP; kitten damage tracks paw damage; poop and Pounce track player DPS; the
Overkill bounty is priced in the victim's reward. Check every new term against it.
**And its mirror:** *a ladder that gets shorter loses its top unless you re-spread it* (the evolution base is
re-spread so stage 7 stays x128).

### 3.1 Enemies

59 enemies (`Data/EnemyData.csv`). Fields: `hp`, `reward_catnip`, `movement`, signature shields, flee/seek, speed, lifetime,
sparkle, size.

- **`reward_catnip = 0.0433 x hp`** for every enemy (`CATNIP_PER_HP`). v1 let rewards grow x1.35/tier against HP
  x3.33/tier: a 551x divergence that made the game mathematically uncompletable. Tier 1 is the one hand-authored
  exception; the **flier premium** (`1 / FLIER_CATCH_RATE`, 0.45) is the one legitimate departure (it buys back a
  measured miss rate). Any HP change re-derives rewards in the same pass.
- **Enemy HP lives only in `EnemyData.hp`**; no copy on the biome.
- **Movement verbs (append-only enum)**: `GROUND` wanders, is slowed by the aura and takes ground-zone damage.
  `FLIER` crosses in a straight line, ignores slows and takes **nothing** from ground zones (passive coverage cannot
  farm it; it asks the player to move the cursor somewhere for a reason). Chargers, splitters, ranged are named,
  undesigned.
- **Signature enemies** (tier 3 up) carry periodic invulnerability windows (`invuln_vulnerable_sec` /
  `invuln_shield_sec`) and a glow (since D31, 2026-11-27: a thin gold one, 1.10x, half alpha; it was white, 1.24x). `take_damage()` is a no-op while shielded, less what Shield Pierce buys.
  This, not "more HP", is what differentiates signature enemies and boss phases; it was asked and answered once.
- **Golden mice** spawn at the biome's `golden_chance` (raised by Fortune, clamped at `MAX_GOLDEN_CHANCE` 0.35), flee
  and time out: hard to catch, not to kill.
- **Gristle** enemies (one per biome pool), **sparkle**, `reward_exempt` and `seeks_player` flags: see
  `Data/EnemyData.csv`.
- At most **320 live enemies** (`MAX_LIVE_ENEMIES`); spawns enter from the field's edges within ~52 degrees of dead
  centre, 24 px inset.
- **Everything that walks stands on a light ground shadow** (fainter under fliers), all shadows on ONE layer under
  every creature (drawn between creatures they cost +416 draw calls in Godot).

## 4. Biomes, gates, waves, bosses

| # | Biome | Stage needed | Spawns/min | Pays x | Boss |
|---|---|---|---|---|---|
| 1 | Backyard | 1 | 60 (D33: 120 before) | 1.00 | |
| 2 | Alley | 1 | 66 | 1.40 | |
| 3 | Neighborhood Park | 1 | 69 | 1.40 | The Park Tyrant |
| 4 | City Rooftops | 2 | 162 | 1.40 | |
| 5 | Sewers | 2 | 192 | 1.57 | |
| 6 | Rival Cat Turf | 2 | 228 | 1.76 | The Rival Champion |
| 7 | Portal Zone | 3 | 270 | 1.97 | |
| 8 | Mythic Realm | 3 | 324 | 2.21 | The Void God |
| 9 | The Neighbour's Kitchen | 4 | 337 | 2.51 | |
| 10 | The Vet's Waiting Room | 4 | 350 | 2.81 | |
| 11 | The Pet Food Factory | 4 | 363 | 3.11 | The Foreman |
| 12 | The Litterbox Dimension | 5 | 376 | 3.41 | The Litter King |

- **The roster ladder** (D33 E1, 2026-11-27; playtest notes 9 and 18: "mice should be almost all of the enemies ... next
  level the rare one become common"): each biome spawns **its own common** (88), **the next biome's common as its rare**
  (8; next biome it IS the common), **its signature rarer** (4), and **from a spawn multiplier of 2 its flier** (3) and
  **from 4 its gristle** (1.5); the last biome's signature is its rare. A kind's weight is `spawn_weights x s ^
  spawn_growth` once `s >= spawn_from` (TierData; 0.6 / 0.8 / 0.5 / 0.7), where `s` is **the Spawn Rate upgrade's own
  multiplier** (PcFieldRules `RosterScale`): the rarer kinds' share increases with the player's Spawn Rate (a new game
  88 / 8 / 4 %, at x8 58 / 18 / 14 % plus fliers and gristles), never with the cat's damage, and not with passing boosts
  (Infestation, a card's cost). The first try's mix (4-6 kinds at fixed weights, the last biome's common included) is gone.
- **The spawn rate is the biome's number times the player's levers, nothing else**: `spawn_rate_per_min x
  spawn_rate_multiplier` (Spawn Rate line, Swarm, Infestation, the Ratcatcher job, card costs). **The cat's damage
  never touches it** (a DPS-coupled spawner was measured and withdrawn 2026-09-14). Every biome from the Alley on
  spawns strictly faster than the one before; the Backyard is the one exemption. No biome pays less per kill than the
  one before. `reward_multiplier` is the one term SUPPOSED to diverge from the HP curve (bounded, not derived).
- **Two independent gates open a biome**: `required_evolution_stage` in BLOCKS (1-3 stage 1, 4-6 stage 2, 7-8
  stage 3, 9-11 stage 4, 12 stage 5: a boss kill opens a whole block, an event) and `catnip_to_unlock` measured
  against **`lifetime_catnip_this_cycle`** (monotonic, so "bought once" needs no ledger; resets on Reawaken).
  Travelling backwards is never gated (since D43, 2026-12-02, in the code too: a biome at or below the deepest reached this
  run is open, `IsBiomeReached`, so a Territory start stands in an open biome and the ones behind it are open). Passage past a boss's biome asks whether that boss was beaten: **a beaten boss
  stays beaten** (D17 E1, 2026-11-12; Godot re-locked passage every cycle, so each run re-fought every beaten boss for
  40 Bait, 52 % of the game). A flat Catnip gate paces only the first run or two (income grows
  5-10x a run); biomes 10-12 are priced at ~3 minutes of income at the first Void God kill.
- **UI must say what to DO**: a locked Realms row names the boss blocking it or the Catnip still to earn, never an
  abstract "Stage 2".
- **No waves** (D34, 2026-11-27; playtest note 8, "waves do nothing", and the designer: "Remove waves completely"):
  enemies keep their HP and pay however long you stay (`wave_hp_growth` and `wave_reward_growth` 1.0; the validator's
  `tier.no_waves`). What is left of a wave is a 300-kill tick (`kills_per_wave` 300 in every biome, no growth;
  `tier.skill_tick`) that Compound Interest, Fence and Reputation count: their words say "every 300 kills". The wave bar
  went with P1.6. Without waves' x1.28 pay a wave, the Reawaken's Catnip exponent went 0.5 -> 0.7 to keep r7's pace (§8).
- **Bosses** live in `GameState.BOSS_REALMS = [tier_3, tier_6, tier_8, tier_11, tier_12]`, **the progression ladder**:
  every other progression number derives from that list, never from a tier number. There are no boss arenas.
- **Summon, no Bait** (D33 E2, 2026-11-27; playtest notes 33 and 42: "let's not make player buy bait ... strength will
  be the gate ... if it dies it dies forever. if it doesn't it goes away. and we can spawn it back any time";
  CodeConstants `boss_summon_free` 1): in its biome a boss is summoned **free, any time**; the fight has **120 s**
  (`time_limit_sec`); a boss not beaten in time **leaves** and can be summoned again at once, at full HP; **a beaten boss
  stays beaten** and cannot be summoned again. The Summon button (C5, D35) wears the boss's portrait and its own plate,
  and a **strength meter**: "Damage: {have} / {need}", the player's damage per second (the cat's paw and aura plus every
  kitten) against the boss's HP x its shield windows' cost (`BossUptimeFactor`) / its time limit; strong enough, the
  plate turns salmon and the button leans. Outside a boss biome it names where the next boss is. The Bait skills
  (Audit, Deep Pockets, Auto-Bait) are retired and refunded (`retired_branches`). The first try's Bait (40 Bait from
  `kills_per_bait`, a Catnip price, its bank kept through a Reawaken, F36's refund of a mid-fight summon) is still the
  code under `boss_summon_free` 0, which the recorded replays and old saves run.
- **Boss fights**: HP phases (`phase_hp_thresholds`) with vulnerable/shield windows, adds that heal the boss
  (`add_*`), a **time limit counted from first ENGAGEMENT** (120 s since D33). The boss is drawn at 1.8x (D35, 460 px;
  1.4x before) and **a hit counts anywhere on its body**: `boss_hit_radius_px` (130) past every reach (the paw, the aura, a
  zone, a Pounce). The Park Tyrant's HP is x0.35 (D33: strength is the gate, so he falls at ~94 min). Running out: the
  boss withdraws with its adds, nothing is lost (no Bait), the player stays where they are (tier_controller.gd `_check_boss_time_limit()`, read 2026-11-03; this line once said
  it also sent the player back a biome and switched auto-travel off, which the Godot code does not do). **Since D33 the
  boss's HP is the gate**: pawsim's player summons once the fight would end inside the time limit (`TUNE_FIGHT_SEC` =
  the limit / 3, its engage tolerance), and the Park Tyrant's HP (x0.35) sets the first boss at ~94 min. (Under Bait,
  D17 E6 / D24: boss HP set how long the FIRST fight lasted when its Bait was ready, 91-186 s.)
- **`bosses_defeated` (biome id -> bool) is the ledger.** Keys stay biome ids forever (re-keying un-clears saves).

## 5. Evolution

| Stage | Granted by | The cat | weapon x |
|---|---|---|---|
| 1 | start | Tiny Kitten | 1.000 |
| 2 | Park Tyrant | Armored Tomcat | 1.067 |
| 3 | Rival Champion | Cyber Cat | 1.133 |
| 4 | Void God | Rainbow Cavalry (on a unicorn) | 1.200 |
| 5 | The Foreman | Alicorn (wings) | 1.267 |
| 6 | Litter King (5th clear) | Void Unicorn | 1.333 |
| 7 | the same kill: `final_boss_defeated` | The Last Unicorn | 1.400 |

- `get_evolution_stage()` counts **CONSECUTIVE** clears down `BOSS_REALMS` (a cheat kill of a late boss cannot skip
  the ladder); stage 7 adds `final_boss_defeated`. **Nothing else grants a stage**: not the tree, not Reawaken.
- `evolution_damage_multiplier = evolution_damage_per_stage ^ (stage - 1)`, base **2.2449** (data), stage 7 = x128,
  computed live, never stored. Re-spread the base whenever the ladder's length changes; a test asserts the ceiling.
- **The mount follows the Unicorn node, not the ledger**: `get_visual_stage()` is at least 4 once `unlock_unicorn` is
  bought. From stage 4 the MOUNT evolves while the fat grey tabby on its back never changes (the joke).
- Weapons: a per-stage overlay (`player_weapon_stage_<n>`, art for 2-7), drawn leaning up-right and **mirrored in the
  paw** so it points away from the left-facing cat; held over the unicorn's back when mounted. `weapon_type` is
  authored and read by nothing.
- Hats (jobs) are big, two-thirds of the cat's width, with a cream sticker outline, drawn above the weapon.

## 6. The shop (Catnip, resets on Reawaken)

Fifteen lines, **not uniform** (`UPGRADE_PATHS`):
- **Multiplicative**: Paw Damage, Attack Speed, Aura Radius, Currency Find, Kitten Power, Kitten Speed, Pounce Power,
  Spawn Rate.
- **Capped additive fractions**: Crit Chance, Shred, Execute, Overkill, Shield Pierce, Pounce Recovery.
- **Capped additive integer**: Kitten Count (cap grows two kittens a biome and half a kitten a Reawaken; **one kitten a
  buy, the first 700 Catnip** since D33 E3 (playtest notes 12 and 16: "2 kittens appeared", "kittens should be more
  expensive"; two a buy from 150 since D17 E4), each next x1.35; Kitten Power x1.6 a level, growth 3.6372). Kittens move
  at **180 px/s** (D33 E3, note 13; 260 before), and **Kitten Speed is held to its cap** like every capped line (P1.15:
  a third level reached x3.996 against the 3.0 cap). **The cat outdamages its kittens until it owns a few** (the
  designer, 2026-11-26): 96 % of the damage at one kitten, 81 % at two (pawsim).
- **Spawn Rate**: x1.4 a level from 40 Catnip (D33; x1.77 from 14 before), so the first level does not double the
  Backyard straight back.
- **Hard rule: uncapped multiplicative lines must have `cost_growth > effect_per_level`** (marginal value per Catnip
  scales as `(effect/cost)^level`; Paw Damage at 1.12/1.08 drove DPS to 2.4e10). Their summed return exponent stays
  under 0.80, or the economy reaches infinity in finite time. Capped lines are exempt.
- **Caps rise with depth**: `cap_per_floor` per biome reached, `cap_per_reawaken`; never applied to cost growth.
- **Prices never scale with power**: a price is a function of level alone (the Reawaken requirement is the one
  exception).
- **Branch-gated lines are NOT SHOWN until bought** (`BRANCH_GATED_UPGRADES`): Pounce Power/Recovery need
  `unlock_pounce`, Overkill needs `unlock_overkill`, Aura Radius needs `unlock_aura`. Not shown-and-disabled: a row the
  player cannot act on is noise. Kitten Power and Speed are locked until one kitten is owned.
- **Bulk buying** (x1/x10/xMax, Q / X cycles): a bulk buy equals N singles exactly; preview equals charge; caps
  refuse rather than charge; `BULK_MAX_STEPS` 500; one save per frame however many levels.
- **Overkill, Kitten Speed, Shield Pierce and Pounce Recovery are not sustained-DPS terms**: raising their caps does not
  scale DPS.
- The shop **does not scroll** in Godot: all lines stacked; when it overflows, make rows fit. (The port's shop list
  scrolls since R4h, 2026-11-08: at 150 % UI the lines do not fit; `ShopList`, `.Layout.Dock`.)
- The step between buys is set by `tools/shop_step.py` (raises effect and growth to the same power: same curve,
  different buy size); a buy under ~8% of income is the complaint of 2026-09-14.

## 7. Cards (the choice layer, per run)

- Kills grant **XP**; each level deals a hand of **3** (`BASE_HAND_SIZE`, jobs can add) from **28** cards and the
  player keeps one. XP to next level `24 x 1.68^level` (`LEVEL_COST_BASE`/`GROWTH`; identifiers say `catches_*`,
  the player sees XP/LEVEL). A run offers ~13 picks.
- **The deck keeps 4 cards** ("keep 3" meant the pick screen).
- **Everything about cards resets on Reawaken**; permanent power is the tree's job.
- **Seven flavours** (Aura, Kitten, Pounce, Swarm, Zone, Fortune, Deck), four cards each, exactly one with a cost per
  flavour (a test asserts the shape: "the kind of rule that erodes one convenient addition at a time").
- **Six cards carry a COST** (`CardData.Cost`), 22 are pure upside. **`Cost.KITTEN_COUNT` is the only cost that
  subtracts whole units**: eligibility prices the delta and requires one kitten left over.
- **Cards only offer what the player has unlocked** (no Pounce card before Pounce).
- Card levels: taking a card you hold levels it (`level_values`). **No last level** (D33 E4, 2026-11-27; playtest note
  19: "a player should be able to take as many cards of the same type as they want"): a take past the table adds
  `level_step` again (its last step by default; `cost_step` for the cost), held at `level_limit` / `cost_limit` (a floor
  for a value that falls, a ceiling for one that rises: Catnip Bomb at every 5th kill, Rigor at x0.2, Compound Interest
  at half the bank, Dilated at 5 cards a hand, Slow Burn's spawns at x0.3, Stampede's enemies at x3). A card whose next
  take changes nothing is not dealt. The card face says "LEVEL n", no dots.
- **The Catches page lists this run's cards only** (P4.6, note 19), each with its level and **its effect's total**
  (every card sharing an effect counted: Thunderclap and Close Quarters are one total; for a "lower is better" effect,
  the best).
- **Hot Borders burns only an enemy walking out** through its nearest rim (D33 E5, note 30; `edge_burn_outward` 1; the
  first try burned every enemy in the band, where every enemy is born). **Slow Burn is its own effect** (`AFTERBURN`,
  note 40): an enemy the aura touched burns for `afterburn_sec` (3 s) after it leaves, at the card's value x aura DPS;
  its spawn-rate cost stays.
- Auto-pick is free (D29): switched on from the card screen, off in Settings or there; the Auto-Card node is retired.
- **Second Opinion** (tree): rerolls handed over **once per Catches level**, i.e. once per hand (designer, 2026-10-29; Godot
  had granted them on every kill that did not level, doc 01 §5 F1). A kill while a hand is up banks XP, levels nothing,
  grants nothing.
- Three effects are implemented with no card (`KITTEN_DRAG`, `KITTEN_FROM_SIGNATURE`, `OVERKILL_TARGETS`): port the
  effect code, keep the "no card" list in the test.
- **The deal** (`card_manager.gd`, ported as `PcCardDraw`): weighted by `CardData.weight` (cost cards are rarer), without
  replacement, from the eligible cards in deck (file) order. On a level-up, Catnip Interest pays BEFORE the hand. The hand
  opens with **Blueprint**'s promised cards (a promise, not a preview: drawn once, then dealt), the rest drawn around them
  and deduped. **Fixation** deals only owned cards while it lasts, falling back to the whole pool when too few are owned,
  and is spent on the deal, not on a reroll. Then auto-pick (node owned AND setting on) takes one at random and the screen
  never opens; otherwise **Prototype** marks one card of the hand to arrive above its level (capped at its max).
- **Taking a card**: only a card in the hand; it closes the hand, counts for Stacked Deck (`grudge_ledger`), and the deck cards act at once
  (Spite adds rerolls, Dilated SETS the extra choices, Fixation adds hands, Not That One adds banishes).
- **Reroll** spends one and re-deals; **banish** spends one, removes the card for the run and re-deals WITHOUT consuming the
  level (banishing the deck dry closes the screen). Both redo Prototype's mark on the new hand and Blueprint's promise, as
  the deal does (doc 01 §5 F11, designer 2026-11-03; they used to keep the thrown-away hand's).
- A new run keeps **Overtime**'s rerolls (a Stardust purchase) and drops everything else the deal carried.
- **Randomness**: Godot draws from the engine's global RNG, shared with the sounds' random pitch, so its hands cannot be
  replayed. The port draws from `PcRng` per deal (seed, deal number): the same rules and weights, reproducible hands (doc 01
  §5 F12).

## 8. Currencies and Reawaken

- **Two currencies, one job each. Never a third.** **Catnip** (kills; the shop; resets on Reawaken less Legacy
  carry-over). **Stardust** (Reawakening and achievements only; buys the tree; never resets).
- **Since D43 (2026-12-02) the grant subtracts only what Reawakens themselves granted**: an achievement's Stardust is not
  taken back out of the next grant (`ReawakenStardustGranted`; the first try subtracted it, so a claim before the first
  Reawaken pushed that Reawaken away). The multiplier still reads all Stardust ever granted.
- **Reawaken resets** Catnip, shop levels, cards, XP, the skills' 300-kill ticks and the job pick; **keeps** the tree,
  the boss ledger, the evolution stage and, since D17, the passage past beaten bosses. Grants
  `floor(0.125 x sqrt(lifetime_catnip_ever)) - stardust_granted_ever`.
- **`reawaken_multiplier = (1 + stardust_granted_ever / 2.5) ^ 0.5`**: soft-capped, keyed to Stardust **EVER
  granted**, never the balance (spending must never lower it). Not the old `k ^ points`. **Since D17 (E3) it multiplies
  Catnip from kills too**, to `reawaken_catnip_exponent` (**0.7 since D34**, 2026-11-27: 0.5 before; waves' x1.28 pay a
  wave went, and at 0.5 the game ran 380 min with 56 % of play waiting): x1.55 a Reawaken against damage's x1.87, first in
  `add_currency`'s product. The Reawaken tab shows both, now and after. The exponent stays below 1 (validator
  `reawaken.catnip_exponent`): at 1 Catnip feeds the Stardust grant, which feeds the multiplier (runs of 1-9 minutes).
- The first Reawaken is gated (`reawaken_min_stardust` 10); after that whenever the player likes; the game SUGGESTS
  when (the tab's star waits for the suggestion, `reawaken_min_gain_fraction`). The Reawaken tab states the payout
  BEFORE the button: progress, pending Stardust, multiplier before -> after. Pressing arms a confirm ("Ask before
  Reawakening"), then plays the Reawaken ceremony and hands the player to the tree in spend mode. **Auto-Reawaken is
  ruled out**: it is the one decision the loop asks of the player.
- **Legacy** is the only thing that changes how a run STARTS: Catnip carry-over, a floor under every shop level, a
  starting biome (clamped to what the boss ledger earned). Applied once inside `reawaken()`.
- The word **"Prestige" is never used**, in code or UI.

## 9. The skill tree (Stardust, permanent, NEVER resets)

- **87 nodes on six limbs of a hex lattice**; trunks from the hub: `instinct`, `claws`, `unlock_aura`, `fortune`,
  `unlock_unicorn`, `unlock_snare`. Every other node hangs off a parent and **needs its parent OWNED**
  (`parent_is_required`).
- **Unlocks** (one level) hand over a verb or rule; **ladders** (`x/N`) move a number, each level REPLACING the last
  (not stacking). Merged nodes carry both brackets (`claws`: additive in `level_effects`, multiplicative in
  `extra_effects.mult`; `fortune`: yield + Golden odds; `legacy`: the run accelerators).
- Limbs: **Claws** (paw damage both brackets; Pounce, Auto-Pounce, Overkill, jobs), **Instinct** (kitten damage,
  Extra Kittens (was Vitality: D-l, its icon a kitten with a Stardust plus since D35), Reputation, the three compounding
  nodes), **Aura** (the aura, power, reach), **Fortune** (yield, Golden,
  Legacy, automation: Auto-Travel; Auto-Bait, Audit, Deep Pockets and Auto-Card are retired and refunded, D29 and D33
  E2), **Unicorn** (the mount 2,500 Stardust with a ceremony and a
  rainbow pulse and, since D17 EU, x1.5 paw and aura damage in the multiplicative bracket; Rainbow Poop 600; Rainbow
  Gut; the Prism chain), **Snare** (slows: Deadweight, Funnel, Play With
  Food, Swarm; it works without the Aura since D43, 2026-12-02).
- **Nothing but a new game resets the tree.** **A node the layout does not seat cannot be bought**: a test asserts
  every data node is drawn and nothing is drawn without data (the v6 tree shipped Legacy unbuyable while every gate
  passed). Layout: even spacing by construction, no link crossing a node or another link (both measured).
- Nodes are keyed by **branch id alone** (since 2026-08-21); nothing is parsed. The old `"<branch_id>_<level>"` keys
  (`aura_power_3` parsed from the left was the Reawaken crash) survive only in v5 saves, which the save port migrates.
- **The fork**: a branch's `exclusive_with` rivals close each other, for BUYING only (a save from before the rule keeps
  what it owns); the tooltip names the rival that closed the door. A `gated_by_boss` node needs that boss beaten; Stardust
  buys what is behind it. Buying a job node hands its job over (once); buying Auto-Travel or Auto-Card switches that
  automation ON (otherwise the player buys it and nothing happens). Muscle Memory II grants levels for free (never lowers).
- Visual states: three (owned, buyable, locked); rainbow rings on verb unlocks, gold halo on buyable now, a single
  gold ring on job nodes, the Unicorn pulses rainbow. Played from keys and pad: every node reachable from where the tree
  opens, Q / X jumps to the next affordable node, right stick pans, RT/LT (= / -) zoom.
- `*_unlocked()` = the tree will sell it; `*_owned()` = bought. Shop rows key off owned; the tree keys off unlocked.
  The Reawaken-count gates exist and are all 0.

## 10. Jobs

Ten jobs, each a tree node with a gold ring that hands over a JOB: a trade worn for a run (multipliers on
paw/aura/kitten/pounce/all damage, Catnip, crit, attack speed, enemy health, spawn rate, extra cards, pounce lock),
picked once at the start of a run. Beating a boss opens the gate on its job's node (`dropped_by_biome` /
`gated_by_boss`); Stardust buys it. Each job has a ladder, a verb and a rule-changer under it. **Jobs have never been
judged as a system by the designer**: port them exactly, do not "fix" them. (One fix, D43, 2026-12-02: a job's
`aura_radius_multiplier` reaches the aura; the first try computed it and never read it.)

Rules (ported in `PcJobs`, 2026-10-29): the job IN EFFECT is the run lock (`run_job`), never the standing preference
(`current_job`, what the picker offers back as "last run"); locking sets both, `take_job` the preference only. A Reawaken
clears the lock and the second job and asks again. **Union Rules** (a tree node, share 0.5) allows a second job, never the
primary, at its share of the DISTANCE from 1.0 (x2.5 at half is x1.75); additive terms (crit chance bonus) and costs in
seconds (Pounce lock) are scaled and ADDED; extra cards are scaled and FLOORED (half a card is none). The share clamps to
[0, 1]. A stored second job pays nothing once the node is not owned. The picker asks while the run's job is unchosen and
at least one job is held (doc 01 §5 F6), and asks for a second only when another job is held.

## 11. Achievements

39 (41 until 2026-11-03, when the two counting merged-away branches were removed: F2), paying **1-12 Stardust each, claimed by hand**. A new achievement is a data row, nothing else (every metric reads
an existing counter). The list refreshes only while its tab is open. **If a system pays the player, a test asserts
the BALANCE moves** (achievement Stardust was never granted for a whole version while every gate passed). Steam
achievements later mirror these (doc 10 §5).

The rules (`achievement_manager.gd`, ported as `PcAchievements`):
- **Earning is a full re-scan** of the roster against the live counters, run after anything that can move one; nothing
  un-earns. A counter at exactly the threshold earns it (`>=`). Bosses count the permanent ledger, not this cycle's
  passage; the stage is the earned evolution stage (the Unicorn's mounted look does not count).
- **Earning and collecting are two events** (2026-08-19). A claim pays through the achievement grant (spendable Stardust
  AND Stardust ever granted, so it raises the Reawaken multiplier) and is marked before paying: a second claim pays nothing.
  Claim All takes every waiting reward in roster order.
- **An achievement that pays nothing cannot be claimed** (2026-08-20): with every reward at 0 the Claim buttons, the badge
  and Claim All disappear by themselves.
- **A load replaces both sets and re-scans** (a save restores counters without the events). A New Game and a save too old
  to keep its progress empty both sets.
- The list is in **file order** (the numbered `.tres` names), not id order.

## 12. The ending

The Litter King dies in the Litterbox Dimension, stage 7 is granted, the **victory screen** shows the first-clear time
(`final_boss_seconds` records only the first; a rematch is not a faster run). Since D33 a beaten boss cannot be summoned again (no rematch).

## 13. Presentation and UX rules

- **Layout**: the realm fills the window; the **dock is on the RIGHT by default** (designer, 2026-11-09: "mirror the
  ui"; made in Godot first, `settings_manager.gd`, uncommitted there; flippable in Settings > Controls > Menu side)
  with six icon-only tabs that fit one row: Upgrades, Reawaken, Realms, Catches, Achievements, Jobs. **Every menu is a
  tab in the dock** (no floating panels). The **status readout** (currencies, zone bar) sits at the top opposite the
  dock. Currency never goes inside a tab.
- **Badges mean something NEW** (Realms: a biome open by both gates and deeper than any reached this run; Jobs: unseen;
  Reawaken: the SUGGESTED Reawaken; Achievements: a star by its count). The selected tab survives a biome change.
- **The skill tree is its own full-screen page** (from the Reawaken ceremony, the quick-access bar or T). **Settings
  is a popup** (Audio / Video / Controls). **Pause menu** on Esc/Start.
- **Title screen**: five save slots ("played 3 days ago"), a garden scene, Boba, Report a bug (the game's Steam
  discussions, in the Steam overlay under Steam: playtest 2026-11-26, note 5; the itch board before), Discord; Exit asks
  "Quit Pawpocalypse?" as Back does (note 43). Pre-slot saves migrated once.
- **The cursor**: over open field the OS pointer hides and the cat IS the cursor; over the dock, popups or a paused
  game the pointer is the generated paw (open; closed with claws while the button is held). The cat never leaves the
  playfield: with the pointer over the dock it waits at the dock's edge, and when the pointer leaves the window (alt-tab)
  it stays where the pointer left the field, still hitting (playtest 2026-11-26, note 35; `APawRealmView::PointerStep`).
- **Tutorial** (P4.4, built 2026-11-27; playtest note 7; PawCore `PcTutorial`, `UPawTutorialOverlay`): a paw and one
  line. Eleven cues in order `card, tree, boss, reawaken, summon, travel, kitten, buy, claim, pounce, hover`; one cue at
  a time, shown once its condition held 1.5 s, 4 s quiet after one ends (not before the card hand or the tree), given
  up after 45 s (the boss 7 s); the game's paw tapping one control and one short line (TUTORIAL_*, approved
  2026-11-27). Never pauses, never takes a click or focus. A step is DONE when the game state says the lesson was
  learned (old saves and fast players skip ahead). Progress in the save (`tutorial_done`). Switch: Settings > Controls >
  Tutorial tips. Off with `-NoTutorial` (the soak, bench, tours, store shots and clips, the pad playthrough).
- **Paper look** (Godot's; the Unreal build has its own look since 2026-11-07, D14: plum panels, bone text, M PLUS Rounded 1c; the button and focus rules below still hold): Stacklands colours; panels cream `#FFF9E3`, 3 px `#1A1A1A` frame, ink text, 6-8 px radius. **An
  enabled button is the brightest thing in its panel**; disabled dims. All four button states share one silhouette.
  Focus draws a ring, not a plate. Dimming text on paper is a colour change, never a multiply (it makes ink blacker).
  Every colour from the palette, generated (doc 07 §3).
- **Floating damage numbers are ruled out** (designer, 2026-09-12).
- **Nothing important is keyboard-only**; every toggle has an on-screen affordance. **UI copy is short.**
- **Auto-travel and auto-pick-card live in the SAVE SLOT** (a new game starts with both off).
- **The Achievements list and other heavy lists refresh only while visible**; per-kill events raise dirty flags spent
  at 15 Hz; anything the player CAUSES updates immediately.
- **Animation**: single drawings with a pulse and per-instance liveliness; no run cycles. The port adds a rig (R5,
  designer 2026-11-09): enemies' wings, legs and tails are separate layers turned about a pivot (a flap, a step), a
  presentation change only (doc 07 §3).
- **Audio**: one event table; `mouse_killed` is the hottest event, capped near 9/s.
- **Report a bug** and **Discord** links are the only external links.

## 14. The rules that may never break (checklist for every PR)

1. Every tunable number in `Data/` (or in the documented code-constant list, doc 06 §5).
2. All damage through the one resolver; brackets separate; `player_dps()` for anything priced off damage.
3. Uncapped multiplicative lines: `cost_growth > effect_per_level`; summed exponent < 0.80.
4. Rewards = 0.0433 x HP (tier 1 and the flier premium excepted).
5. Two currencies; Stardust only from Reawaken and achievements.
6. The tree never resets; the multiplier reads Stardust ever granted.
7. Evolution only from consecutive boss clears; stage 7 only from the ending; the ceiling is x128.
8. The spawn rate never reads the cat's damage; the biome ladder climbs.
9. Overkill splashes once to the nearest and never chains; the bounty is capped.
10. Pounce is capped on the product; the timing bonus outside.
11. No player HP, no fail state.
12. Enums append-only and stored BY NAME (doc 06 §3).
13. A save format change is a version bump with a migration test (doc 08).
14. A rule that changes what the player can reach is taught to pawsim in the same commit.
15. Every player-facing string is FText; every control prompt is an action token, never "press E".
16. A Reawaken resets the run, never progress: a beaten boss stays beaten (D17; since D33 there is no Bait to keep).
17. The Reawaken's Catnip exponent stays below 1 (D17 E3).
