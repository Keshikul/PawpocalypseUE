# The Steam page: the draft (2026-11-18)

> Written the night of 2026-11-17 (designer: "Our focus is steam page and screenshots"). **A draft for sign-off**: nothing
> here is on Steam or in the game. The words are the port's own plain English (D15: "to the point informative
> information", short sentences, real numbers, the VOCAB words: enemies, Reawaken, permanently). Every number below is
> read from `Data/` on 2026-11-17, and each is cited in the table at the end. `build/steam/text_check.txt` runs the game's
> own text rules (`tools/text_audit.py`'s sentence, vocabulary and banned-word checks) on every line.
>
> It replaces the Godot repo's `docs/store/pawpocalypse-steam-page.md` (2026-10-03). That draft was written in a voice
> ("Then it gets out of hand.", "It poops rainbows. They hurt.") before the designer asked for plain text, and three of its
> numbers are out of date: 16 kinds of enemy (now 39 drawings), 41 achievements (now 39), 6 to 10 hours (about 2 h for a
> fast player after D17; about 3 h since D24, 2026-11-24).

## Version 6 (2026-12-02): the designer's final text, in the designer's 23 languages

The designer edited version 5 on Steam: "That will be our final description and short description. Please translate it
into all the languages i ticked". The English as saved on Steam is `build/steam/localization/v6/english.json` (the source
of truth is Steamworks); the translations are `v6/<code>.json`, readable in `v6/readable/`, uploaded 2026-12-02 (saved,
not published; HANDOFF-LOG (179)). The languages are the designer's (a friend's advice): see Languages below.

## Version 5 (2026-12-01): more descriptive, lighter jokes, a DRAFT for the designer

**On Steamworks, English, 2026-12-02** (the designer: "Did you change the text for description? If not do so please"):
saved in Store Page Admin > Description, not published. The About in Steam's [h2]/[p] BBCode with the GIFs the designer
had uploaded there (Upload Custom Images, by name: `[img src="{STEAM_APP_IMAGE}/extras/<name>"][/img]`): title_dance on
top, then hunt, kittens, cards, biomes + boss + enemy_parade, tree_zoom, rider (no heading strips or tree_three: not
uploaded; the headings are text). It replaced the designer's own edit of version 4 (three GIFs: aura, pounce, rider),
kept word for word below. The other 22 languages still show version 4 until translated again (the designer's call).

<details><summary>The English on Steam before version 5 (the designer's edit, read back 2026-12-02)</summary>

Short description: Pawpocalypse is an incremental game about a small cat with a long list of enemies: geese, crocodiles, ghosts and 36 more. Bat them with your paw, buy upgrades, pick cards and summon 5 bosses. Reawaken to come back stronger. By the end, the cat rides a unicorn.

About:

```
[h2]Swap at your enemies.[/h2][p]Move over an enemy and your paw does the rest. Every kill pays Catnip.[/p][p][img src="{STEAM_APP_IMAGE}/extras/aura"][/img][/p][p][/p][h2]Buy upgrades.[/h2][p]Damage, attack speed, crits, an aura and a Pounce. [/p][p][/p][h2]Pick a card every level.[/h2][p]28 cards change how a run plays. Some have a catch.[/p][p][/p][h2]Summon 5 bosses.[/h2][p]Each one rules a realm. Beat it and your cat evolves and new realms open. Not strong enough yet? It leaves, and you can call it back later.[/p][p][/p][h2]Evolve 6 times.[/h2][p]Tiny Kitten, Armored Tomcat, Cyber Cat, then four unicorns. Every stage changes your weapon.[/p][p][img src="{STEAM_APP_IMAGE}/extras/pounce"][/img] [/p][p][/p][h2]Reawaken.[/h2][p]Trade your Catnip and upgrades for Stardust, which increases damage and Catnip permanently. [/p][p][/p][h2]Grow the skill tree.[/h2][p]Skills that never reset, and 9 jobs to unlock. Take one job into each run: each changes how your cat fights.[/p][p][/p][h2]Features[/h2][list][*][p]12 realms, from the Backyard to the Litterbox Dimension[/p][/*][*][p]39 kinds of enemy and 5 bosses[/p][/*][*][p]15 upgrades, 28 cards and 9 jobs[/p][/*][*][p]A skill tree that never resets[/p][/*][*][p]7 stages for your cat, from Tiny Kitten to The Last Unicorn[/p][/*][/list][p][/p][p][img src="{STEAM_APP_IMAGE}/extras/rider"][/img][/p][p][/p][p]Also: one of the skills is called Rainbow Poop. It hurts.[/p]
```
</details>

The designer, 2026-12-01: "redo the text. Lighter in the jokes and more descriptive. Dad puns are ok in a few places.
Again look at other games steam texts." The research (three pages the designer named, measured 2026-12-01: Scritchy
Scratchy 227 words, Bills Must Be Paid 203, Balatro 282): short headings (Scritchy and Balatro draw them as animated
title strips, Bills types them), one to three sentences under each, a clip after each, a short feature list. Bills is
plain and casual, Balatro all description and no jokes, Scritchy a joke every third line. This version sits between
Bills and Balatro: each paragraph says what you DO and what it changes; the jokes are three dad puns ("not kitten
around", "claw your way", the nine lives) and one plain fact (Rainbow Poop). No skill count (2026-11-27). English only:
the 22 store translations are redone when this is approved (the designer's call; the store page is the exception to D28).

Length: the short description 240 characters (the translations need 280 or less); About 313 words with the features.
Checked with `tools/text_audit.py`'s VOCAB and BANNED lists (no "mice", "increase" never "grow", no grudges). Every count
re-read from `Data/` on 2026-12-01: 12 realms, 39 enemy drawings, 5 bosses, 15 upgrades, 28 cards, 9 jobs (and
Unemployed), 7 stages.

Images: the headings are animated title strips in the logo's lettering (`tools/store_title_gif.py --text ...`, 780x100,
clear background); the logo strip opens the section; each clip is a 1170x380 GIF (`tools/store_clips.py`).

### Short description

> Your cat follows your cursor and swats every enemy it touches. Buy upgrades, pick a card every level, hire a kitten army
> and summon bosses across 12 realms. Reawaken for permanent power and evolve from Tiny Kitten to a cat riding a unicorn.

### About this game

`[gif: title_dance]`

Pawpocalypse is an incremental game about a cat clearing out the neighbourhood, one swat at a time. You steer, the paw
does the hitting, and the numbers keep going up.

`[gif: heading_hunt]` THE HUNT
Your cat goes wherever your cursor goes, or wherever your controller steers it. Move it into a crowd and its paw swipes on
its own. Later an aura hurts everything nearby and Pounce slams into a whole group. Every kill pays Catnip.
`[gif: hunt]`

`[gif: heading_upgrades]` UPGRADES AND KITTENS
Spend Catnip on 15 upgrades: paw damage, attack speed, crits, Shred, the aura's radius and more. Kitten Count adds kittens
that hunt beside you, and they are not kitten around.
`[gif: kittens]`

`[gif: heading_cards]` A CARD EVERY LEVEL
Each level up deals a hand of cards. 28 cards change how a run plays, from burning borders to catnip bombs and golden
kittens. Some have a catch, and every card tells you what it is.
`[gif: cards]`

`[gif: heading_realms]` 12 REALMS, 5 BOSSES
Claw your way from the Backyard to the Litterbox Dimension, past rooftops, sewers, a portal zone and a pet food factory.
Five realms have a boss. Summon it when the strength meter says you are ready. Beat it and your cat evolves.
`[gif: biomes]` `[gif: boss]` `[gif: enemy_parade]`

`[gif: heading_reawaken]` REAWAKEN STRONGER
When a run slows down, Reawaken: trade your Catnip and upgrades for Stardust, which increases your damage and Catnip
permanently. Spend it in a skill tree that never resets (hold a skill to unlock it), unlock 9 jobs and take one into each
run. A cat gets nine lives. This one gets as many as it needs.
`[gif: tree_zoom]` `[gif: tree_three]`

`[gif: heading_unicorn]` RIDE A UNICORN
Your cat evolves through 7 stages, from Tiny Kitten to Armored Tomcat and Cyber Cat, then onto a unicorn. The unicorn
fights too, and one of its skills is Rainbow Poop.
`[gif: rider]`

**Features**
- 12 animated realms, from the Backyard to the Litterbox Dimension
- 39 kinds of enemy and 5 bosses
- 15 upgrades, 28 cards and 9 jobs
- A skill tree that never resets
- 7 stages of evolution
- Steam achievements
- Keyboard and mouse or a controller, every control remappable

Spare GIFs for other places (or swaps): `aura`, `pounce`, `realms` (the cat moving through six realms).

## Version 4 (2026-11-26): warmer, a DRAFT for the designer

The designer, 2026-11-26: "It feels very stale right now. I would like it to be slightly more warm, maybe some puns. But
not too long. Research similar games descriptions again." The research: `build/steam/research/NOTES-2026-11-26-tone.md`
(26 pages read, 19 studied; Cat Quest, Little Kitty Big City, Untitled Goose Game, Nubby's Number Factory, Mewgenics,
Cookie Clicker, Gnorp Apologue, Vampire Survivors and more). What the warm pages that stay short do, and this draft does:
- **Facts first, the joke last**: 7 of the 9 short descriptions with a joke end on it. Ours ends on the unicorn.
- **One running joke**: the cat's list of enemies (the short description, then Hunt).
- **Absurd facts said plainly**: four unicorns; Rainbow Poop.
- **Side jokes hang off whole facts**, in brackets or a trailing clause, so each line still informs without them.
- **Two puns on the whole page** ("a catch", "nine lives"), none in the headings, none hyphenated, no apocalypse
  wordplay (two other store titles already pun on it). The research's well-written pages spend 0-2.
- **Every count kept**, as version 3 (the table at the end).

Length: the short description 260 characters (version 3: 242; the translations need 280 or less); About 239 words (version
3: 232).

**ON STEAMWORKS since 2026-11-27 (saved, not published; HANDOFF-LOG (161))**: English and the 20 translations, by the
Localization tab's upload (`build/steam/localization/storepage_localization.json`, itemid 1472073). Before that Steam had
**no** store text in any language (every About and short description empty: the note here that "Steam keeps showing each
language's version 3 text" was wrong). **The boss lines are true of today's game**: since D33 E2 (2026-11-27) a boss is
summoned free, leaves when the time runs out and can be called back at once, which is what the page says ("Not strong
enough yet? It leaves, and you can call it back later"); the page never named Bait. Nothing on it speaks of waves (D34) or
of a card's last level (D33 E4), so the uploaded text stands (checked 2026-11-27, HANDOFF-LOG (165)). **No skill count** (designer,
2026-11-27: "Don't give skill numbers. We might add more before release and i don't want to update steam page every
time"): it said "83 skills"; the sentence and the bullet now name the tree without a number, in every language.
**Translations**: per D28 the store translations are not redone now (open item 1: a native speaker's read).

### Short description

> Pawpocalypse is an incremental game about a small cat with a long list of enemies: geese, crocodiles, ghosts and 36
> more. Bat them with your paw, buy upgrades, pick cards and summon 5 bosses. Reawaken to come back stronger. By the end,
> the cat rides a unicorn.

### About this game

`[clip: hunt]`
**Hunt with your paw.**
Move over an enemy and your paw does the rest. Every kill pays Catnip and crosses one more name off the list.

`[clip: upgrades]`
**Buy 15 upgrades.**
Damage, attack speed, crits, an aura and a Pounce. Kittens join the hunt (they take it very seriously).

`[clip: cards]`
**Pick a card every level.**
28 cards change how a run plays. Some have a catch, and the card tells you what it is.

`[clip: boss]`
**Summon 5 bosses.**
Each one rules a realm. Beat it and your cat evolves and new realms open. Not strong enough yet? It leaves, and you can call it back later.

`[clip: evolve]`
**Evolve 6 times.**
Tiny Kitten, Armored Tomcat, Cyber Cat, then four unicorns. Every stage changes your weapon. (Yes, four unicorns.)

`[clip: reawaken]`
**Reawaken.**
Trade your Catnip and upgrades for Stardust, which increases damage and Catnip permanently. Cats get nine lives. This one takes as many as it needs.

`[clip: tree]`
**Grow the skill tree.**
Skills that never reset, and 9 jobs to unlock. Take one job into each run: each changes how your cat fights.

**Features**
- 12 realms, from the Backyard to the Litterbox Dimension
- 39 kinds of enemy and 5 bosses
- 15 upgrades, 28 cards and 9 jobs
- A skill tree that never resets
- 7 stages for your cat, from Tiny Kitten to The Last Unicorn
- Steam achievements
- Keyboard and mouse or a controller, every control remappable

Also: one of the skills is called Rainbow Poop. It hurts.

(Rainbow Poop: `Data/SkillBranchData.csv` `unlock_poop`, under the Unicorn: every 8 s a puddle that damages enemies for
3 s. The four unicorns: `Data/EvolutionData.csv` stages 4-7, Rainbow Cavalry, Alicorn, Void Unicorn, The Last Unicorn.)

## Version 3 (2026-11-18): signed off

The designer, 2026-11-18: the text and the top tags **approved**; length **left off** the page; the AI disclosure **the
designer writes**; languages: "Check all most used steam languages as translate into all of them. Also if we make changes
later make sure that we don't have to retranslate everything and just redo things we changed" (see Store localization).
Two fixes since version 2:
- **Stardust increases damage AND Catnip** in this game. Version 2 changed it to damage alone from Godot's code
  (`combat_resolver.gd`), but D17's E3 (approved 2026-11-12) made the Reawaken multiply Catnip from kills too
  (`PcEconomy.cpp` `ReawakenCatnipMultiplier`, x1.37 a Reawaken). The store describes this game, not Godot's.
- **The length line is gone** (the designer's answer).

## Version 2 (2026-11-18): what changed, and why

Version 2 follows a read of 11 comparable store pages (`build/steam/research/NOTES.md`) and a check of every claim
against `Data/` and Godot's rules.
- **Two claims were wrong in version 1.** "The cat evolves 7 times": the cat has 7 stages and starts at the first, so
  it evolves 6 times (`GameState.get_evolution_stage`: 5 bosses, then the ending). "Each stage has its own weapon":
  stages 3 and 6 share a weapon type (`EvolutionData.csv`, RAINBOW_MINIGUN); each stage changes the weapon instead.
- **"21 languages" is gone from the features.** It contradicted the Languages section (English only until phase 7).
- **The short description names what the cat hunts.** The plainest strong pages name their things ("destroying
  Asteroids, Planets, and Stars"; "Watch the frog cut grass"). "Enemies" alone said nothing. "Mice" stays out (VOCAB).
- **The genre stays in the first sentence.** 6 of the 11 pages open with it and 8 name it in their first sentence.
- **The About headings start with a verb**, as theirs do ("Hit the rock", "Cut grass", "Decorate").
- **Jobs are described as the game has them:** unlocked in the tree, one picked for each run (Godot's
  `lock_run_job`). Version 1 said "after a Reawaken".

## Short description (Steam allows 300 characters; this is 242, under the 280 the translations need)

> Pawpocalypse is an incremental game about a cat. It hunts geese, crocodiles, ghosts and 36 more kinds of enemy.
> Buy upgrades, pick cards and beat 5 bosses. Reawaken to make every run stronger. The cat evolves 6 times and ends
> up on a unicorn.

## About this game

Each block is a heading, one to three short sentences, and a clip under it: the shape of the comparable pages (Gnorp
Apologue, Rusty's Retirement, Ropuka's Idle Island, A Game About Feeding A Black Hole).

`[clip: hunt]`
**Hunt with your paw.**
Move over an enemy and your paw hits it. Every kill pays Catnip.

`[clip: upgrades]`
**Buy 15 upgrades.**
Paw damage, attack speed, crits, the aura and Pounce. Kittens hunt for you.

`[clip: cards]`
**Pick a card at every level.**
28 cards change how a run plays. Some come with a downside.

`[clip: boss]`
**Call 5 bosses.**
Buy Bait to call a boss. Each boss you beat evolves your cat and opens new realms.

`[clip: evolve]`
**Evolve 6 times.**
Tiny Kitten, Armored Tomcat, Cyber Cat, then four unicorns. Each stage changes your weapon.

`[clip: reawaken]`
**Reawaken.**
Reset your Catnip and upgrades for Stardust. Stardust increases damage and Catnip permanently.

`[clip: tree]`
**Grow the skill tree.**
87 skills in a tree that never resets. Unlock 9 jobs and pick one for each run. Each job changes how your cat fights.

**Features**
- 12 realms, from the Backyard to the Litterbox Dimension
- 39 kinds of enemy and 5 bosses
- 15 upgrades, 28 cards and 9 jobs
- 87 skills in a tree that never resets
- 7 stages for your cat, from Tiny Kitten to The Last Unicorn
- 39 achievements
- Keyboard and mouse or a controller, with every control remappable

## Description media (the clips): measured 2026-11-18

From the 11 comparable pages (`build/steam/research/media.tsv`; each file's own header read, not guessed):
- **Steam serves no GIFs any more.** Every animated piece is a webm and an mp4 of the same clip (an uploaded GIF is
  converted). Make clips as video; a GIF is only a source.
- **Widths:** 1170 px (Idle Slayer, A Game About Feeding A Black Hole; Steam scales them to its 780 px column), 780 px
  (Ropuka's Idle Island: the column itself), 616 px (Gnorp Apologue, Nodebuster, Rusty's Retirement: the pre-2025 column),
  400 px (Stacklands).
- **Shapes:** 16:9 gameplay (1170 x 658, 614 x 336) and wide strips (616 x 160 to 616 x 258, 780 x 250, 1170 x 244).
- **Sizes (webm):** 50 KB to 1 MB for clips up to 780 px; 0.7 to 2.7 MB for 1170 px gameplay; one 8 MB outlier.
- **Ours, recommended:** 1170 x 658 gameplay loops, 6 to 12 s (Steam's maximum is 12 s), under 3 MB each, webm and mp4;
  heading strips 1170 x 244 if the headings become pictures.
- **Recorded 2026-11-25 (HANDOFF-LOG (147))** in the real game, frame by frame, by `py tools/store_clips.py` (no screen
  recorder: the game writes each frame, ffmpeg from Python's `imageio-ffmpeg` encodes): six clips as webm + mp4 (1170 x 658,
  9-10.5 s, 1.5-3.0 MB: hunt, aura, pounce, boss, realms, rider), the same six as GIFs (780 px, 6-7.5 s, under 8 MB) and a
  57 s trailer (1920 x 1080, 60 fps, the first try's CC0 score). **The GIFs and clips have no text** (designer, 2026-11-25:
  "Make sure there is no text in gifs"): they are recorded without a single widget, the field drawn alone. Only the trailer
  shows the HUD (the dock, the cards, the tree, the ceremonies). Drive: `Promotional/Steam/gifs`, `screenshots`, `trailer`.
- **The store set keeps GIFs only** (designer, 2026-11-25: "for store asset gifs we only need gif formats", "for store
  assets only photoshop and png formats"): the webm/mp4 clips, the screenshots' JPG copies and the contact sheets were
  deleted from Drive; the GIFs are uploaded and Steam converts them. `store_clips.py` still renders the clips into
  `build/steam/clips/steam`; they are not carried to Drive. The trailer stays a video.
- The 9 screenshots are 1920 x 1080 (Steam's minimum is 1280 x 720; all comparable pages use 1920 x 1080); retaken
  2026-11-25 after the restyles of (120)-(126).

## Store images (the key art): 2026-11-25

The designer, 2026-11-25 (with the first try's capsule): "This is the logo that i want. It's from back in godot. Also the capsule layout and colors. Can you change everything according to that?" The 13 store, library and event images are now the first try's key art (`py tools/store_art.py`; Drive `Promotional/Steam/store-images/key-art/upload`, the layers in `source/`, a PSD of each in `psd/`), replacing the Sticker Box set of 2026-11-18 (in Drive's `_Archive`):
- **The art is AI-generated** (Gemini, 2026-11-03: the capsule, its square and 9:16 versions, the background, the character on green screen; the logo cut out of the capsule). **The logo is drawn lettering: there is no font.**
- **The layout**: the logo across the top (cream letters, a dark brown outline, a paw print at each end), the cat on the unicorn in the middle on its rainbow, the hooded crowd left, the armed kittens right, a purple sky over a green field. Main capsule and event cover cut from the 16:9; vertical and library capsules from the 9:16; the icons (the cat's face) from the square; header, library header, event header and library hero (no text) put together from the layers; the small capsule is the lettering alone, readable at 120x45; the library logo is the logo alone, transparent.
- The trailer's end card carries this logo (re-cut 2026-11-25).
- **A second set from the game's own art** (the designer, 2026-11-25: "recreate the store images using our in game enemies and player"): `py tools/store_art_game.py`, Drive `Steam/store-images/game-art/upload` (a PSD of each in `psd/`). The key art's layout with the game's cast (the stage-4 rider posed leaping from its own drawing, the enemies, the kitten army), its sky and rainbow painted, the Boogaloo logo: **no AI art**, and it shows the game's real characters (Steam asks that store art reflect the game). Which set goes up is the designer's pick.
- **It is not the game's look**: the game is Sticker Box (D18), and the key art's crowd (hooded figures, ghosts, pigs, kittens with guns and knives) is not in the game. Steam asks that store art reflect the game; the screenshots and GIFs show the game as it is.

## Tags (Steam counts the first 20; the first 5 weigh most)

Incremental, Idler, Clicker, Cats, Casual, 2D, Cute, Colorful, Funny, Singleplayer, Cartoony, Stylized, Indie,
Dark Humor, Top-Down, Resource Management, Replay Value, Arcade, Strategy, Score Attack.

The first two are what every comparable page leads with (the 2026-10-03 read of Nodebuster, Digseum, A Game About Feeding
A Black Hole, Piñata Go Boom, Max Manos, Chop Chains). "Cats" is the one that sets us apart. **Changed from the Godot
draft:** "Cute" moves up and "Colorful" stays. Sticker Box is cute and colourful, and those are the two words players
search for that look.

## Languages

**2026-12-02 (the designer, on a friend's advice; HANDOFF-LOG (179))**: English plus 23, Interface only: fr, it, de, es,
cs, nl, ko, no, pt_BR, ro, zh_Hans, sv, uk, da, fi, hu, ja, pl, pt, ru, es_MX, th, tr. Unticked: Arabic, Bulgarian, Greek,
Indonesian, Malay, Vietnamese, Traditional Chinese. The game matches since the same day (HANDOFF-LOG
(180): Norwegian, Romanian, Finnish translated in full; Vietnamese and Traditional Chinese removed). The paragraph below
is history.

The store must list only what ships ("the store and the build must agree", launch plan K). **On Steamworks since
2026-11-27 (saved, not published):** Interface for the game's 23 languages (`PcLocales.cpp`, every one in the package
since phase 7), no Full Audio or Subtitles (no spoken dialogue). Eight languages the game does not have (Arabic,
Bulgarian, Finnish, Greek, Indonesian, Malay, Norwegian, Romanian) had been ticked there; they were unticked (HANDOFF-LOG
(162)). The store text has all 23 (Dutch and Danish added 2026-11-27, HANDOFF-LOG (163)). Until the retranslation
(D28), new or changed game lines show in English in every language (the designer's "Offer them, gaps in English").
Before release: the phase-7 plan to list English only until review was overtaken by phase 7 itself (all 22 translations
shipped); whether to keep all 23 listed while the AI translations have had no native read is launch plan decision 6.

## Store localization (the page in 22 languages): drafted 2026-11-18

**Version 4, 2026-11-26** (the designer: "Good text. Create the translations and upload file for steam"; the store page is
the exception to D28's freeze, which covers the game's own text). The 13 changed fields of each language were translated
again (260 fields; the unchanged headings and features kept), by four parallel passes against
`build/steam/localization/v4/BRIEF.md`; `v4_check.py --merge` merged and stamped them, and `make_store_localization.py`
wrote the pack: **`build/steam/localization/storepage_localization.json`** (itemid 1472073, the store item: 5720010
until 2026-11-27, the App ID, which KB Steam/03 says is wrong; 23 languages since (163)) and
`readable/<lang>.txt`. Every check passes (numbers, the game's terms, Catnip and Stardust, short descriptions 108 to 277
characters) and its self-test catches each of 9 plants. The two puns per language: "a catch" as the local idiom where one
exists (Haken, hic, háček, haczyk, hake, подвох, bökkenő, letra chiquita, 猫腻 / 暗藏陷阱, 裏/表 on a card), else plainly;
"nine lives" as each culture says it (seven in German, Italian, Spanish and Portuguese; nine elsewhere), as a word. Rainbow
Poop is each language's own name from ST_Tree. **Uploaded 2026-11-27** (saved in Steamworks, not published): the English
About on Steam was empty, so the plain upload was safe. The pack's About is text only: once the GIFs go into the English
About, any later upload takes the safe route (KB Steam/05): download the Localization JSON from Steamworks, swap each text
run, keep the image tags.

**Dutch and Danish, 2026-11-27** (the designer: "Also add danish and dutch and reupload the json file with the new
translations and tick them on the page"; HANDOFF-LOG (163)): written whole from version 4 (24 fields each), in the
game's own Dutch and Danish words. Godot never had these two, so the glossary takes them from the game's translation
files (`build/steam/research/glossary_nl_da.py`, which refuses a term the game does not use). The cat's stage names
appear in no game line, so they were chosen there, in the game's sentence-case style: nl Piepklein katje, Gepantserde
kater, Cyberkat, De laatste eenhoorn; da Bitte lille killing, Pansret hankat, Cyberkat, Den sidste enhjørning. The
puns: "a catch" is nl "een addertje onder het gras", da "en hage"; "nine lives" is nine in both (negen, ni).
"Bat them": nl "Mep ze", da "Dask til dem". Short descriptions 276 (nl) and 275 (da) characters. The pack
(23 languages) passes every check; planted faults in nl and da (the Reawaken heading, a stage name, Stardust, a number,
the length) are each caught. Uploaded the same day: all 46 fields read back from Steamworks equal the file (the
English About had no image tags, so the plain upload was still safe).

**No achievement count, 2026-11-27** (HANDOFF-LOG (164); the designer, asked after D32 made 39 achievements 35: "Drop
the number"): the feature "39 achievements" is "Steam achievements" in all 23 languages (each language's own word for
achievements, as its game tab says), stamped and re-uploaded; every field read back equal.

`build/steam/localization/` holds the short description and the About section in the game's 22 languages, in the shape
Steamworks' Localization tab uploads (`storepage_localization.json`, one entry per language API name), and one readable
file per language for review.
- **Each uses the game's own words** for its terms (Catnip, Stardust, Reawaken, the stages, the realms), taken from the
  game's translations (`build/steam/research/glossary.tsv`), so the page and the game agree.
- **They are drafts:** AI-translated from version 2 above, every short description under 280 characters. Each needs a
  native speaker's read before upload, and they are uploaded only with the language itself (see Languages). A change to
  the English means a new pass.

## Content and the AI disclosure (the Steamworks content survey)

- **Content:** cartoon violence only (a cat hits enemies; they vanish). All screenshots can be marked suitable for all ages.
- **AI disclosure, pre-generated content** (draft, replaces the Godot draft's):
  > The game's art is drawn by code. AI tools helped write that code.
  > AI tools helped make the look, its concept art and the translations.
  > The design and every final decision are the developer's.
- **The store art and logo are AI-generated (2026-11-25, above)**: the disclosure the designer writes should say so (the draft above predates them).
  **2026-11-27**: the set on Steam is the game-art one (`store_art_game.py`: the game's own drawings, no AI art), so the
  AI key art is not on the page; the game's and the store page's translations are AI-made, so the survey's answer is Yes.
- Open: the music (launch plan decision 4).
- **The survey in Steamworks (2026-11-27, a draft, not published)**: Mature Content none; General Topics: Crude Humor,
  "Adult humor - Comedic references to bodily functions, death, killing..." (Rainbow Poop; the cat's list of enemies);
  Violence: Cartoon / Fantasy violence, Fights without gore or blood / display of weapons (the minigun, bombs), Killing;
  Drugs none (Catnip is the cat herb, the currency); Nudity none. **Left for the designer**: the Generative AI section
  (its text is the designer's to write) and Publish Ratings.

## System requirements (to measure, not to guess)

Not written tonight: they come from the packaged build's frame gate (`tools/packaged_bench.py`) on the low-end machine,
and packaging is the designer's call. Placeholders for the form: Windows 10 64-bit, DirectX 12, 4 GB RAM, 1 GB disk.
Confirm each with a measured build before the page goes public.

**Entered in Steamworks 2026-11-27 (minimum, Windows; saved, not published)**: OS "Windows 10 64-bit"; Memory 4 GB;
Graphics "DirectX 12 graphics card with Shader Model 6" (a fact, not a guess: `Config/DefaultEngine.ini` targets D3D12
with SM6 only, SM5 removed); DirectX 12; Disk 1 GB (the 0.1.3 package is 262.5 MB). **Processor left blank** (never
measured). Memory and the processor still wait for a measured low-end run.

## Where each number comes from

| Claim | Source (2026-11-17; the rows marked v2 checked 2026-11-18) |
|---|---|
| 12 realms | `Data/TierData.csv`, 12 rows |
| 5 bosses | `Data/BossData.csv`: Park Tyrant, Rival Champion, Void God, Foreman, Litter King |
| 39 kinds of enemy | `Data/EnemyData.csv`: 59 spawned ids drawn as 39 different enemies (the realm variants of one enemy share a drawing) |
| 15 upgrades | `Data/UpgradeData.csv`, 15 rows |
| 28 cards | `Data/CardData.csv`, 28 rows |
| 9 jobs | `Data/JobData.csv`: 10 rows, one of them Unemployed |
| 87 skills | `Data/SkillBranchData.csv`, 87 rows |
| 7 stages, 6 evolutions (v2) | `Data/EvolutionData.csv`: 7 rows, Tiny Kitten (the start) to The Last Unicorn. Godot's `get_evolution_stage`: one stage per boss of 5, one more for the ending. Stages 3 and 6 share RAINBOW_MINIGUN, so "each stage changes your weapon", not "its own weapon" |
| geese, crocodiles, ghosts (v2) | `Data/EnemyData.csv`: `enemy_park_goose`, `enemy_sewer_crocodile`, `enemy_portal_ghost`; 36 more = the other 36 of the 39 drawings |
| Stardust increases damage and Catnip (v3) | damage: `PcCombat.cpp` (`ReawakenMultiplier`, Godot's `combat_resolver.gd`); Catnip: D17 E3, `PcEconomy.cpp` `ReawakenCatnipMultiplier` (the damage multiplier to the 0.5, x1.37 a Reawaken) |
| 9 jobs unlocked in the tree, one per run (v2) | `Data/SkillBranchData.csv`: 9 GRANTS_JOB nodes plus Unemployed; Godot `lock_run_job`, "offered once per run" |
| Steam achievements (no count since 2026-11-27: the designer, "Drop the number", D32 made 39 into 35) | `Data/AchievementData.csv`, 35 rows |
| remappable controls, a controller | doc 05; `Data/InputMap.csv` (every action has a keyboard/mouse and a pad binding) |

## Open, for the designer

Answered 2026-11-18: the text approved; length off; tags approved; the AI disclosure is the designer's to write;
languages: the most-used Steam languages, all translated, changes retranslated alone. Still open:
1. The store translations: a native speaker's read each before upload.
2. The GIFs: recorded 2026-11-25 (above). Which GIF goes under which About block is the designer's pick (the About
   blocks name hunt, upgrades, cards, boss, evolve, reawaken and tree; the text-free GIFs cover hunt, boss, the aura,
   Pounce, the realms and the rider; upgrades, cards and the tree exist only with the HUD, in the trailer).
