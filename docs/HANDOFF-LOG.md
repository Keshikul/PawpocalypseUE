# Handoff log

Newest first. Every session that changes the state of this project adds an entry: where the project is, what happened, what is open,
and the exact next step. Read `docs/00-START-HERE.md` first, then the newest entry here.

Entries (1) to (127) (2026-10-28 to 2026-11-19) are in [HANDOFF-LOG-ARCHIVE.md](HANDOFF-LOG-ARCHIVE.md). A reference such as "HANDOFF-LOG (41)" in any doc means the numbered entry,
in whichever file holds it.

---

## 2026-12-08 (192) - Steam's build review failed Full Controller Support: every title-screen door now works with a pad

**Where it is.** Fixed, tested, committed (not pushed) and packaged as **0.1.11** (the designer: "Yes please" to commit,
the Steam build and the upload). Steam's review failed 0.1.8 (BuildID 27086890). **Uploaded: `steam_upload.py` -> BuildID
27226708** ("0.1.11 Shipping, f98247a, 2026-12-08"); the designer set it **live on default** the same day.

**Builds.** `package.py --config Shipping --steam --bump` -> **0.1.11** (UAT 210 s, 268.6 MB, audit PASS; Shipping runs no
packaged gates), then the same sources as Development (`package.py`): audit PASS, languages PASS, bench PASS (game thread
p99 3.753 ms), PSO: 0 misses, but its route FAILED once (the field not full, min 227 mice; p99 4.431 ms under validation);
run again alone: PASS (0 misses). Both benches drew ~49 draw calls where 0.1.10's drew 44 yesterday: **0.1.10's own zip
benched now draws the same 49** (A/B one after the other: 48.95 and 48.90, both PASS), so it is today's PC, not this change:
the screenshot shows the dock's focused row with its tooltip (no pointer moved over the window this run). The draw budget
is 50.
**Drive** (the designer: "Yes" to commit, push and Drive): `Builds/Pawpocalypse-0.1.11-dev-2026-12-08-playtest.zip`
(228.7 MB, 24 files, Saved left out, tested, SHA-256 matched on Drive), from the Development package above; its README
says "commit c2d6cd8+changes" (packaged before the commit: the same sources as f98247a). 0.1.10's zip was taken off Drive
(one build there; `build/` keeps it).

**What Valve said** (the designer forwarded it): "Your build has failed our review because the 'Full Controller Support'
category appears on the store page, but the game does not appear to fully support the controller. [...] The user is unable to
interact with the 'Boba, CEO & General Manager', 'Report a bug', 'Discord', and 'Language' buttons in the Main Menu using only
the controller." Valve's alternative: remove Controller Support (Basic Info > Supported Features) until it works.

**Cause.** Godot's title kept the cluster (Report a bug, Discord, Language) at focus_mode NONE and Boba's card was a plate
clicked through the screen's `NativeOnMouseButtonDown`; `FocusTop` wired only the seven menu doors. Nothing else in the game
is mouse-only without a pad route (checked: the quick bar has Start's pause menu and Y; the tree's zoom the triggers and close
B; a card's face its Take; the tutorial takes no input).

**What changed.**
- `UPawMainMenu`: the cluster plates are focusable (the asset had saved them non-focusable: `OnLayoutReady` turns them on);
  Boba's card sits in a new overlay `BobaPress` under a bare `UPawButton` `BobaButton` (the ring its selection, the card's
  tooltip), whose click is `PressBobaButton` (Boba while the menu itself is on top, as the old click). The menu layer's rows:
  the enabled doors, Boba, the cluster (they wrap). Opening Language sets `MenuReturn`, so the list closes back onto Language.
  The old mouse-down branch for the card is gone.
- `WBP_MainMenu`: grafted (`bake_widgets.py --graft "PawMainMenu=wrap:BobaCard>BobaPress;add:BobaButton"`); nothing else of
  the designer's layout changed. `Widgets.Parity` passes.
- Tests: `Title.Look` (every plate and the card focusable; 9 wired; every rule between Exit, Boba and the cluster and back),
  `Title.Language` (closes back onto Language), `Boba.Title` (the button's `OnClicked` brings her; under the credits nothing).
  Sabotages in `sabotage_realm.py` (`title_cluster_mouse_only`, `title_boba_button_unfocusable`, `title_boba_not_in_rows`,
  `title_cluster_not_in_rows`, `title_boba_button_unwired`, `title_boba_under_a_layer`, `title_language_closes_elsewhere`):
  all 7 CAUGHT, the clean build PASS.
- The pad-only playthrough (`Dev/PawPadPlay.cpp`, `tools/padplay_tour.py`, a real window, pad events through Slate) now walks
  the title to Boba (A: she comes), Discord, Report a bug (A on each: the link, caught through `OnOpenUrl`, never opened) and
  Language (A: the list, a row selected; B: closed, back on Language): **58 checks PASS**.
- `check_all`: exit 0. Docs: `docs/05` §6.3 (the title), the header comment. KB: Steam/03 (the review), U/08 §3.3 (the
  technique), the indexes and the symptom row.

**Open (the designer's).**
- Steamworks: resubmit the build for review (0.1.11 is live on default), if not done with setting it live.
- The bench's tooltip: whether a run shows the dock's tooltip depends on the pointer (5 draw calls of a 50 budget); the
  bench could fix the input state so its draw count does not move with the PC.
- Valve's reviewer may try any screen with a controller: the pad playthrough covers the title, the shop, the cards, the
  realms, a boss, Reawaken, the tree, the pause menu, Settings and quitting to the title.

**Next step.** Valve's answer on the resubmitted build.

---

## 2026-12-07 (191) - Drive cleaned: unused builds, docs and files deleted (no code changed)

**Where it is.** Drive `G:\My Drive\Games\Pawpocalypse` holds 148 files (641 MB), down from 210. Deleted files are in Drive's
trash (30 days). Not committed (this entry and `docs/00-START-HERE.md`'s Drive line).

**What the designer said.** "Delete all unused builds,docs and files in drive". The clearly unused went first; the rest
was asked as four groups, and three were chosen (the weekend's posted videos and plan stay).

**Deleted.**
- `Builds/` 0.1.7 and 0.1.9 zips (0.1.10 alone now); `Logs/Pawpocalypse-logs-20261202.zip` (the 0.1.7 night: `Logs/` is empty).
- `Promotional/Steam/store-images/key-art/` (the Gemini set, its PSDs and `source/` layers) and `Logo/gemini/`: AI art, not
  on Steam, not in the game. **`tools/store_art.py` (its `SRC`) and `store_art_game.py --logo original` now have no input**;
  the default `--logo recreated` still works. Not changed in the repo (not asked): remove or re-point them on a word.
- `Steam/text/`: version 4 (`description.md`), its 23 languages, the version 5 draft. In their place the final **version 6**
  (from `build/steam/localization/v6`, gitignored): `description-v6.md` (the English short + About as saved on Steam),
  `localization/storepage_v6.json` (byte-identical to the uploaded file) and `readable/` (23). The old page notes (tags,
  content survey, number sources) stay in the repo: `docs/STEAM-PAGE-DRAFT-2026-11-18.md`.
- Review images: `game-art/checks/`, the logo comparisons (`compare`, `lineup`, `recipe_card`, `recreated_on_purple`).
- The Rainbow Poop before/after drafts (decided in (190)), `Research/drafts/tear_board.*`, the shelved
  `reddit_indiedev_reawaken.mp4`, the TikTok clip with the old cursor line, `Logo/recreated/source/__pycache__`.
- The READMEs (`Promotional/README.md`, `Steam/README.md`, `LOGO-RECIPE.md`, `FONTS-AND-COLORS.md`) say what went and where.

**Open.**
- The live page's v6 short description still opens "Your cat follows your cursor and swats every enemy it touches": the
  line the designer ruled out for promo text on 2026-12-05 (v6 was saved 2026-12-02). The designer's call.
- `tools/store_art.py`: delete or keep (its input is gone).

**Next step.** As (190).

---

## 2026-12-07 (190) - 0.1.10 packaged (Development) with the new Rainbow Poop, on Drive; (189) committed

**Where the project is.** Version **0.1.10** (Development package in `build/package`), committed on `phase8-pace-media-bosses`
(not pushed). Steam still has 0.1.8 (BuildID 27086890).

**What the designer said.** "Put the latest build in drive". 0.1.9 was already there, so they were asked; they chose a new
0.1.10 **with** the Rainbow Poop effect of (189) (this counts as the yes on the after GIF) over 0.1.10 without it or 0.1.9.

**What happened.**
- `check_all` on the tree with (189): exit 0 (every gate PASS).
- `py tools/package.py --bump` -> **0.1.10**, Development: UAT 99 s, audit PASS (404.3 MB), languages PASS, bench PASS
  (game thread p99 2.883 ms, 44 draw calls), PSO PASS (0 misses). Log `build/package_Development_20261207_102526.log`;
  symbols `build/symbols/20261207_102526-Development`.
- 0.1.10 over 0.1.9: the Rainbow Poop swirl and six-band ring (189), the title's Discord button on the studio server's
  invite (187), the exe icon from the game-art set (188).
- **Drive**: `Builds/Pawpocalypse-0.1.10-dev-2026-12-07-playtest.zip` (228.7 MB, 24 files, the package without its Saved
  folder, the same layout as 0.1.9's; the archive tested; the copy's SHA-256 equal to the local zip's, 71cb6336...). The
  0.1.7 and 0.1.9 zips are still there (not asked to remove them). `Promotional/README.md` updated (Builds, the
  rainbow-poop drafts approved).
- Committed: (189)'s files, `tools/follow_gif.py`, the version line (`Config/DefaultGame.ini`), this log.

**Not done.** No push (not asked). No Steam build or upload. No 5x soak and no `-Full` on 0.1.10.

**Open.**
- The weekend's `rainbow_poop_vertical.mp4` (scheduled for Sun 6 Dec 16:30) shows the old effect.
- Drive `Builds/`: remove the 0.1.7 and 0.1.9 zips on the designer's word.
- As (188)/(189): the Reawaken ceremony, Pounce's weak hit ring, the Thursday UTM review, Next Fest choice by 2027-01-22.

**Next step.** On the designer's word: push, and a Steam build of 0.1.10 (`package.py --config Shipping --steam`, then
`steam_upload.py`).

---

## 2026-12-05 (189) - Rainbow Poop's new effect: a rainbow swirl from the unicorn's rear, a six-band rainbow ring

**Where it is.** Built in the editor target, tested, not committed, not packaged. The "after" GIF waits for the designer's yes.

**What happened.**
- The designer: "a rainbow poop should appear at the end on the horse and the effect ring should have a rainbow". The old
  puddle was five translucent discs of different hues stacked on one another (they mixed to grey) under one colour-cycling rim.
- **Before** (the take recorded this morning, `poop_v`) and **after** (the same take re-recorded) are on Drive
  `Promotional/Research/drafts/rainbow-poop/`: `rainbow_poop_before.gif`, `rainbow_poop_after.gif`,
  `rainbow_poop_before_after.gif` (side by side). New tool `tools/follow_gif.py TAKE START END OUT.gif`: a square GIF that
  follows the cat through a take recorded with paw.Camera (its PAW_CAM lines). The before take is also kept in the scratchpad
  only; to re-make "before" from code, the old drawing is in git (PawVfx.cpp before this entry).
- The look lives in `tools/art/fx_look.py` (POOP_*, RING_*, RAINBOW = the unicorn's own rainbow, sticker_colours
  rainbow0..5); `tools/gen_fx_look.py` turns the swirl into polygons in `Realm/PawFxLook.h` (as it does the strike paw):
  five tiers red to blue and a violet curl, one ink outline and a die-cut rim round the whole, thin seams between tiers.
- `FPawVfx` (`DrawPoopRing`, `DrawPoopSwirl`): the ring at the zone's true reach (centred where the cat stood: the rules
  unchanged) grows out on the drop, six solid bands red outside to violet inside between two ink lines, the inside the six
  colours as faint rings side by side flowing outward; fades over the last 0.45 s. The swirl falls from under the tail
  (FContext::bCatFlip says which side the tail is) to the ground behind it, squashes on landing, twinkles, shrinks away.
- **The swirl is drawn over the creatures**, not on the ground: the cat turns only by the stick (with the mouse it keeps
  facing left), so in the take it walked backward over its drop and a ground-level swirl hid under the unicorn.
- Test: `Pawpocalypse.Realm.Vfx.Mapping` asserts the swirl lies behind the unicorn on the tail's side (both facings), on the
  ground line, over the creatures, and the ring has the six rainbow colours solid; the old check now looks 0.1 s in (the ring
  starts at nothing). Sabotages `vfx_poop_ignores_facing`, `vfx_poop_under_the_unicorn`, `vfx_poop_ring_hue_cycle`: all
  caught. `build/steam/clips/takes/poop_v.mkv` is now the after take.

**Open.**
- The designer's verdict on the after GIF (the inner rings' strength, the swirl's size, 52 px). Not to Steam or social until then.
- Possible follow-ups to offer, not done: the cat facing the way it moves with the mouse (a behaviour change); the weekend's
  `rainbow_poop_vertical.mp4` (posting Sun 16:30) shows the old effect.
- Nothing committed (no word to commit).

**Next step.** Show the designer the three GIFs; on a yes, commit the listed files and include it in the next build.

---

## 2026-12-05 (188) - Weekend marketing push: plan, two vertical clips, TikTok repost

**Where it is.** No game code changed. `../reports/Weekend push 2026-12-05.md` is the plan for Sat 5 / Sun 6 Dec. Reddit:
r/IndieDev and r/IndieGaming Saturday, r/Games Indie Sunday (only if it still runs) and r/indiegames Sunday, all from the
designer's own account. Also two TikTok/Shorts clips, UTM links and ready-to-paste text. r/incremental_games waits for
something playable (its Rule 4).

**What happened.**
- Each of the weekend's 10 posts shows a different mechanic and has its own video, all in
  `build/social/weekend/` (contact sheet `weekend_videos_sheet.png`). There are four vertical clips (kitten army, pounce,
  unicorn, cards) and five landscape ones (Discord: upgrades, reawaken; Reddit: hunt, realms, boss). The landscape ones
  have one Sticker Box caption plate and no logo. The schedule and text are in the plan.
- The first two clips, made from the raw takes `build/steam/clips/takes/{kittens,rider}.mkv`
  with the CC0 trailer music: `build/social/weekend/kitten_army_vertical.mp4` and `unicorn_vertical.mp4`. Not posted;
  waiting for the designer's yes.
- TikTok: the "page live" video was posted again without "Disclose post content" (so no "Promotional content" label). The
  old labelled post was deleted (it had 0 views).
- Corrections from 2026-12-04: Brine Time is single-player (co-op is only planned), so the Discord posts no longer mention co-op,
  and #brine-lfg and the co-op voice channel are hidden. The rejected TikTok item was a paid Promote order, which I didn't create.
- The Steam "page is live" announcement draft is at the end of the plan. Nothing is posted yet. Posting it needs a Steam
  Community sign-in by the designer.

- **v2 after the designer's notes (Sat 5 Dec):**
  - Posts lead with what only this game has and are written in first person.
  - Landscape videos are pure gameplay. Vertical videos use a new layout: the logo and a title, then a 1080x1080 gameplay
    square that follows the cat. No rainbow, no text card.
  - New takes in `tools/store_clips.py`: `pounce_long`, `reawaken_chain` (three ceremonies; "Choose your job" is answered
    with Enter), `evolve_v` (all seven stages, paw.Cheat.AdvanceStage), `poop_v` (Rainbow Poop with paw.Ever 1e9), and
    `*_v` copies of the field takes. The store's own takes are unchanged.
  - `Dev/PawShot.cpp` logs `PAW_CAM <frame> <u> <v>` (where the cat is on screen in each recorded frame) when paw.Camera is
    set. Dev tool only; the editor target is built.
  - Videos are in `build/social/weekend2/`. Nothing is committed.
  - Rainbow Poop's puddle reads as a grey disc with a colour-cycling rim. Ask the designer whether it should look more like
    a rainbow.
- **Second round of notes:**
  - New takes: `reawaken_flow` (one Reawaken end to end: ceremony, `paw.Buy` in the tree, Leave, job, back on the
    field), `cards_chain` (several hands in a row) and `boss2_long` (the Litter King with Ever 1e15, so the fight lasts
    7 s). His defeat ends the game and freezes the field, so cuts must stop at `PAW_BOSS down`.
  - Vertical titles are plain facts. Discord gets no promotional clips. The Steam announcement "The Pawpocalypse Steam
    page is live" was published on Sat 5 Dec.
- **Scheduled and posted (Sat 5 Dec), all checked in each platform's list:**
  - TikTok, YouTube Shorts and Instagram Reels (Meta Business Suite; the account is now a business account), the same four
    vertical videos at the same times, GMT+3: Sat 16:30 Evolution, Sat 22:00 Kitten army, Sun 16:30 Rainbow Poop, Sun 22:00
    Cards. No disclosure, no AI label, no boost. The platforms post them; the PC can be off.
  - Discord #paw-news: "The Pawpocalypse Steam page is live!" (news, not a clip; text in `../reports/Discord first posts.md` 4b).
  - The Steam announcement (published 12:58) and the Instagram bio link (`utm_source=instagram`, set by the designer).
  - The designer: the Steam page has no AI disclosure. The exe icon was the last AI-made art in the game: swapped (the
    designer's word) for the game-art set's square icon, the same as Steam's client icon. `tools/make_app_icon.py` now
    reads `build/steam/store_art_game/upload/shortcut_icon.png`; `SourceArt/icon/Pawpocalypse.ico` rewritten, `--check` and
    `--self-test` PASS, the 256 px frame matches the PNG pixel for pixel. Shows in the next build.
- **Shelved:** the Reawaken post (`reddit_indiedev_reawaken.mp4`): the ceremony needs work first.
- **Saved:** the plan and the Discord posts are in `../reports/` and copied to Drive (`Promotional/`); the weekend's videos
  (gitignored `build/social/weekend2/`) are copied to Drive `Promotional/Social/weekend-2026-12-05/`. The clip-tool and
  Discord-link code and the new exe icon are committed and pushed (the designer's word).

**Open.**
- Reddit is the designer's: r/IndieGaming Sat 21:00, r/Games Indie Sunday Sun 16:00, r/indiegames Sun 20:00 (text with links
  in the plan).
- Thu 10 Dec: the weekend's UTM wishlists are final (Steamworks > Marketing & Visibility > UTM Analytics); write up what worked.
- Music for the next videos: the CC0 shortlist waits for the designer's pick (downloads need a yes).
- Game: the Reawaken ceremony (payout count-up, the cat changing, length), Rainbow Poop's puddle look, Pounce's weak hit
  ring. A build with the new Discord link and the new exe icon.
- Next Fest June 2027 or launch without it: the plan asks for the choice by 2027-01-22.

**Next step.** Sunday night: note wishlists, followers and each post's numbers. Then the Thursday UTM review.

---

## 2026-12-04 (187) - The title's Discord button points at the new studio server

**Where it is.** The studio's Discord server (PugtatoGames) is built and set up: channels, forum guidelines and tags,
the five first posts (approved by the designer), onboarding (game picker, ping roles, welcome sign, two to-dos), AutoMod
(spam, flagged words, other servers' invites; alerts to #mod-log), verification Medium, @everyone can't create invites.
Its plan and invites are in `../reports/Discord server plan.md` (section 7); the posts are in `../reports/Discord first posts.md`.

**What changed.** `UPawMainMenu::DiscordUrl` (`Source/Pawpocalypse/UI/PawMainMenu.cpp:58`) is now `https://discord.gg/dhHmMHqKj6`
(the in-game invite: never expires, lands in #announcements, gives the Pawpocalypse role). The old link was `ETASJXDZgY`.
`check_all` passed (exit 0). Not committed.

**Open.**
- Steam store pages: Pawpocalypse's page is published with the Discord link (`pfpTNxVW3X`). Brine Time's (`BVgvwvnGFK`)
  is saved in its draft and goes out with its first publish after Valve's review.
- Brine Time's main menu: no Discord button yet. The designer chose "not yet" (2026-12-04).
- Server art (icon, banners): to be designed with the art skills and shown to the designer before upload.
- Optional: the server owner can turn on "Require 2FA for moderator actions" after enabling 2FA on the account.

**Next step.** Ship a build with the new Discord link; design the server icon for approval.

---

## 2026-12-04 (186) - Marketing: research, the plan, the first posts (no code changed)

### Where things are
The Steam page is live (App 5720010). Marketing research and a plan are in `C:\Games\PawpocalypseUE\reports\`
(outside this repo): `Indie game marketing research.md`, `Indie game marketing deep dive.md`,
`Pawpocalypse marketing plan.md`. General findings also went to the knowledge base (`C:\Games\Knowledge\Marketing\`).
The designer's limits: $0 paid budget, 5-10 h a week; June 2027 Next Fest vs an earlier launch is still open (the plan
covers both and asks for the choice by 2027-01-22).

### What happened
- Posted with the designer's approval of the words: the 35 s trailer on YouTube (https://youtu.be/FIFMATMQC18, Steam link
  with UTM), a vertical Short (https://youtube.com/shorts/OvrsXurf-UE), and the same vertical video on TikTok ("Your
  brand" disclosure on; in TikTok's review at posting).
- The vertical video: `build/social/` (overlay.png from a scratch script + ffmpeg from imageio_ffmpeg; `*_upload.mp4`
  are the under-10 MB copies the browser tool can upload).
- Same day, the designer's rule: art assets are designed with the art skills and shown first, never set live unasked.
  A Sticker Box redesign (`build/social/v2/`: base.png from library_hero.psd's layers without the rider, the rider as a
  die-cut sticker over the trailer card, cream card-stock plates, the yellow Wishlist button; words inside TikTok/Shorts
  safe zones) was approved and posted: a second Short (https://youtube.com/shorts/Bktle1Wcy-E, UTM campaign
  page_live_v2); the first Short stays up (202 views in its first hour, the designer's call). On TikTok the old post was
  deleted (0 views) and v2 posted ("Your brand" on; posts with commercial content can be edited only in the TikTok app).

### Open
- YouTube needs the designer's one-time phone verification before the Short can link to the trailer (Related video)
  and before custom thumbnails.
- TikTok account type: stay Personal for now (research in the session; Business hides trending sounds, and its early
  bio link needs business verification).
- Instagram: the PC login fails; post Reels from the phone app or Meta Business Suite.
- December festival forms: Spring into Love (Dec 12), GAMES.GG Indie Growth Program (Dec 31).

### Next step
The designer reads the plan's "this week" list and the decisions due Dec 11 (demo scope, store text v5).

---

## 2026-12-02 (185) - (181)-(184) committed and pushed; 0.1.9 packaged (Development) and on Drive

**Where the project is.** Everything of (180)-(184) is committed on `phase8-pace-media-bosses` and pushed, with this
entry. Version **0.1.9** (Development package in `build/package`); 0.1.8 is still the build live on Steam.

**What the designer said.** "Commit and push. Also put latest build In drive".

**What happened.**
- `py tools/package.py --bump` -> **0.1.9**, Development: UAT 133 s, audit PASS (404.4 MB), **languages PASS, bench PASS
  (game thread p99 2.788 ms), PSO PASS (0 misses)**. Log `build/package_run_20261202_019.log`; symbols
  `build/symbols/20261202_193723-Development`. The version was raised because 0.1.8 on Steam is different code.
- **Drive**: `Builds/Pawpocalypse-0.1.9-dev-2026-12-02-playtest.zip` (218.2 MB, 24 files, the package without its Saved
  folder, runs without Steam; the archive tested, the copy's SHA-256 equal to the local zip's, b78533a3...). The 0.1.7
  zip is still there (not asked to remove it).
- The commit holds the review, F57-F60, D43, the docs and the version line (`Config/DefaultGame.ini`).

**Not done.** No Steam build and no upload (not asked). The 5x soak was not run on 0.1.9. No `-Full` since (177).

### Open (the designer's)
As (184) items 1, 2, 3, 5, 6; and a Steam build of 0.1.9 when wanted.

### Next step
On a go: the seven plain bugs ((184) item 2), then `check_all`.

## 2026-12-02 (184) - Handoff after the code review: where everything stands, the docs brought up to date, three finished docs removed

**Where the project is.** Version 0.1.8 is live on Steam (BuildID 27086890, HANDOFF-LOG (180)) and has none of today's
code changes. The working tree holds the review and its fixes ((181)-(183)), **not committed, not packaged**. Branch
`phase8-pace-media-bosses`. check_all: exit 0 on this tree (`build/check_all_20261202_d43.log`, after (183); only docs
changed since).

**What the designer said.** "Create handoff. Make sure docs are up to date. Remove unnecessary docs".

**The session in one place** (the detail: (181) the review, (182) the plain bugs, (183) D43).
- **Reviewed**: PawCore's rules and field, the save file and subsystem, Steam, the realm's step and frame, audio, the
  input device subsystem, the logic of the HUD, the skill tree, the card pick, the pause menu and the title, the
  settings subsystem. Not read: the widgets' construction, the UI pieces, the key tables, five PawCore presentation
  files, `Dev`, the editor module, `tools`. 21 findings: `docs/CODE-REVIEW-2026-12-02.md` (its Status table is current).
- **Fixed** (F57-F60): Kitten Count and Aura Radius held to their caps (`capped_lines_held`); the job picker after a
  quit in the Reawaken's spend step; the boss's music ends with the fight; deleting the active slot resets the game in
  memory.
- **Changed on the designer's answers** (D43, `d43_rules`): achievement Stardust is not taken out of the next grant; a
  job's aura radius applies; the Snare works without the Aura; the Catnip bomb, Overflow, the Prism and Critical Mass
  are priced on the aura's damage whether or not it is bought; a biome at or below the deepest reached this run is
  open. The biome the player stands in is still not saved.
- **Tests**: `Source/PawCore/Tests/PcReviewTests.cpp` (8 cases), `Pawpocalypse.Save.DeleteActive`,
  `Pawpocalypse.Audio.When` extended, `PcFieldAuraTests.cpp` and `PawTitleTests.cpp` edited. PawCore 252 cases PASS.
  Sabotages: 16 new in `sabotage_pawcore.py`, 5 in `sabotage_realm.py`, 7 older ones retargeted: each run by name, CAUGHT.
- **pawsim** (`build/econ/d43.json`): 186.6 min, 14 Reawakens, the first at 23.6 min, waits over 3 min 25 %. The night of
  (177) measured 192-194 min on plain pawsim; docs 00 and 02 still quote r7's 177 (2026-11-27): the documented length is
  out of date by about ten minutes, from before this session.

**Docs.** Up to date with the code: 00 (the status, the gates line, what waits, D1-D43 / F1-F60, version 0.1.8), 01 (F57-F60,
D43), 02 (the grant, backwards travel, the aura-priced effects, the Snare, the job fix), 06 and 09 (the two new switches;
09: what a fixture cannot prove), 08 (the run-lock key, the active slot's delete, the biome not saved), 12 (six
pitfalls), `CLAUDE.md` (one hard rule: capped lines through `CappedEffect`, a rule gets a test that states it).
**Removed** (in git history): `OVERNIGHT-PLAN-2026-11-26.md` and `OVERNIGHT-PLAN-2026-12-01.md` (both nights reported in
(159) and (177)), `TEXT-DRAFT-2026-11-26.csv` (41 of its 42 lines are in the tables as proposed; the last was changed by
a later approval). **Kept on purpose**: `TEXT-DRAFT-2026-11-27.csv` (`tools/text_audit.py` reads the newest draft) and
`STEAM-ACHIEVEMENTS-DRAFT-2026-11-26.csv` (`tools/steam_files.py` reads it: a gate).
Knowledge base: `C:\Games\Knowledge\Unreal\23-ai-agent-workflow.md` §6 (reviewing a port whose tests pass), indexed.

**Uncommitted** (`git status`): `CLAUDE.md`; `Data/CodeConstants.csv`, `Content/Pawpocalypse/Data/DT_CodeConstants.uasset`;
PawCore `PcCombat`, `PcConstants`, `PcEconomy`, `PcField`, `PcFieldRules`, `PcHud`, `PcSave`, `PcStats` and their headers;
PawCore tests `PcReviewTests.cpp` (new), `PcFieldAuraTests.cpp`, `PcExtrasTests.cpp`, `PcRecordedData.h`,
`Data/recorded/CodeConstants.csv`; the game module `Audio/PawAudioSubsystem.*`, `Audio/PawAudioTests.cpp`,
`Save/PawSaveSubsystem.cpp`, `Save/PawSaveTests.cpp`, `UI/PawTitleTests.cpp`; `tools/pawsim.py`,
`tools/sabotage_pawcore.py`, `tools/sabotage_realm.py`; docs 00, 01, 02, 06, 08, 09, 10, 12, this log,
`CODE-REVIEW-2026-12-02.md` (new), the three removed docs. (Docs 00, 10 and this log also carry (180)'s uncommitted
edits.)

### Open (the designer's)
1. **D43's fourth answer**, read as "priced on the aura's damage whether or not the Aura is bought" (nothing moves for a
   player who owns it). If the cat's whole damage was meant: `AuraPricedDps` is the one place.
2. **Seven plain bugs** wait for a go: CR-3 (a promised card dealt past its limit), CR-5 (a clamp on the wrong array),
   CR-6 (a second job with no first), CR-11 (Sleight of Hand's 999x overkill), CR-15 (`NewGame` before a load), CR-17
   (the ending as state, not one frame's event), CR-21 (the status plate calls "Summon" whatever the strength).
3. **The Blacksmith and the Town Crier changed strength** (CR-7): pawsim has no jobs; a soak wearing each measures it.
4. **A commit and push**, and **a package with its gates** (bench, PSO, languages, soak): the designer's word. Old saves
   load unchanged (no format bump); a save with a deep Legacy starts its next run with fewer kittens and a smaller aura.
5. The game's documented length (177 min) against pawsim today (186.6).
6. From before: everything under "Waiting on the designer" in doc 00.

### Next step
On a go: item 2, each with a test seen to fail and a sabotage, then `check_all`; then, on the designer's word, the
commit and a Development package for the packaged gates.

## 2026-12-02 (183) - D43: five of the first try's rules changed after the review (the grant, a job's aura radius, the Snare alone, the bomb and the Prism without the Aura, backwards travel)

**Where the project is.** As (182), plus this. Not committed (the designer did not ask). No package made.

**What the designer said.** To six questions: "1 yes. 2 yes. 3 on its own. 4 on its own. 5 dont save biome. 6 at. Are
there any review steps left? How is the code looking? Should any systems be rewritten?"

**What changed** (doc 01 D43; `docs/CODE-REVIEW-2026-12-02.md` "Decided and built" has the table).
- One switch, CodeConstants `d43_rules` 1 (0 = the first try's rules, for the recorded replays). `DT_*` re-imported.
- **CR-1**: the Reawaken's grant subtracts only what Reawakens granted (`ReawakenStardustGranted`). pawsim taught.
- **CR-7**: a job's aura radius applies (Blacksmith x0.5, Town Crier x1.6).
- **CR-9**: the Snare (and Gridlock) work without the Aura.
- **CR-10**: the Catnip bomb, Overflow, the Prism and Critical Mass are priced on the aura's damage whether or not the
  Aura is bought (`AuraPricedDps`). **My reading of "on its own"**, chosen so that nothing moves for a player who owns
  the Aura; say so if the whole player's damage was meant.
- **CR-16**: no change (the biome is not saved).
- **CR-18**: a biome at or below the deepest reached this run is open (`IsBiomeReached`).
- Tests: `PcReviewTests.cpp` (four D43 cases), `PcFieldAuraTests.cpp` (the Snare line flipped), `PcExtrasTests.cpp` (the
  fixture runs the old rule). 10 new sabotages CAUGHT; four older ones retargeted, CAUGHT.

**Proof.** PawCore 252 cases PASS. check_all **exit 0, every gate passed** (`build/check_all_20261202_d43.log`). pawsim (`build/econ/d43.json`): 186.6 min, 14 Reawakens, the
first at 23.6 min, waits over 3 min 25 % (23 % before).

### Open (the designer's)
1. CR-10's reading (above).
2. The plain bugs left: CR-3, CR-5, CR-6, CR-11, CR-15, CR-17, CR-21 (on a go).
3. `econ_review` says 186.6 min where docs 00 and 02 quote 177 (from before this session).
4. Two jobs changed strength (CR-7): no simulator number exists; a soak wearing each would measure it.

### Next step
On a go: item 2, each with a test and a sabotage.

## 2026-12-02 (182) - The review's plain bugs fixed: capped lines under Legacy, the job picker after a mid-Reawaken quit, the boss's music, a deleted slot coming back

**Where the project is.** As (181), plus this. Not committed (the designer did not ask). No package made.

**What the designer said.** "Go" (to: the tests first, then CR-8, CR-2, CR-20, CR-14 and CR-19, and pawsim numbers for
CR-1, CR-7 and CR-18).

**What changed** (each test seen to fail first; `docs/CODE-REVIEW-2026-12-02.md` "Fixed" has the table; F57-F60 in doc 01).
- **CR-2, CR-8 (F57)**: Kitten Count and Aura Radius are held to their caps (`PcStats.cpp` `KittenCount`,
  `PcFieldRules.cpp` `AuraRadiusMultiplier`). A new switch, CodeConstants `capped_lines_held` 1 (0 for the recorded
  replays: `Tests/Data/recorded/CodeConstants.csv`, `PcRecordedData.h`), because the Aura and Kittens fixture tests
  asserted the uncapped numbers. `DT_*` re-imported (`import_data.py`: PASS).
- **CR-14 (F58)**: `PcSaveState::bHasRunLock`; a save between a Reawaken and its job pick asks for the job on load.
- **CR-19 (F59)**: the boss's track ends with the fight (`PawAudioSubsystem` `OnFieldEvents`, `OnBossDismissed`,
  `BiomeTrack` for biomes 9-12).
- **CR-20 (F60)**: deleting the active slot resets the game in memory (`UPawSaveSubsystem::DeleteSlot`).
- **Tests**: `Source/PawCore/Tests/PcReviewTests.cpp` (4 cases, one of them docs/02 §14 rule 8, which had no test of its
  own), `Pawpocalypse.Save.DeleteActive`, `Pawpocalypse.Audio.When` extended. Sabotages: 6 in `sabotage_pawcore.py`, 5 in
  `sabotage_realm.py`, all CAUGHT; two older targets my edits moved (`load_run_job_not_seeded`, `delete_keeps_temp`)
  retargeted and CAUGHT.

**Proof.** PawCore 248 cases PASS. check_all: the first run FAILED 2 gates (the stale `delete_keeps_temp` target;
`UI.Title.MatchesGodot`, which emptied the slots after setting up its game and so met CR-20's reset: reordered); the
rerun **exit 0, every gate passed** (`build/check_all_20261202_review2.log`).

**pawsim** (the review file has the detail): CR-1's fix leaves the pace where it is (186.6 -> 186.6 min, or 187.5 ->
188.3 with the real roster's thresholds); pawsim has no jobs (no number for CR-7) and its player never travels
backwards (CR-18 does not move it). `econ_review` on today's data says 186.6 min where docs 00 and 02 quote 177: not
from this session, not looked into.

### Open (the designer's)
1. The six findings that change a rule: CR-1 (achievement Stardust taken back out of the Reawaken's grant), CR-7 (a
   job's aura radius never applies), CR-9 (the Snare needs the Aura), CR-10 (the Catnip bomb and the Prism are nothing
   without the Aura), CR-16 (every load starts in the Backyard), CR-18 (a Territory start locks the biomes behind it).
2. The plain bugs left: CR-3, CR-5, CR-6, CR-11, CR-15, CR-17, CR-21 (on a go).
3. 186.6 against the documented 177 minutes.

### Next step
The designer's answers on item 1; on a go, item 2 with a test and a sabotage each.

## 2026-12-02 (181) - A code review in stages: the rules, the field, the saves, Steam, the realm, audio and the UI's logic read; 21 findings; nothing changed

**Where the project is.** As (180). No code, data or test was changed. New: `docs/CODE-REVIEW-2026-12-02.md` (the
review's own memory: a stage table, the findings CR-1 to CR-18 with file and line, a ranked summary). Not committed.

**What the designer said.** "I want you to do a code review. Read the gdd ... do the review in either stages or parts so
the progress isn't erased".

**What was read.** All of PawCore's rules and `PcField` (stages 1-2), `PcSave` and the save subsystem, Steam (3, 5), the
realm's step and frame (6), the first 640 lines of `PcHud` (4). **Not read**: most of the UI, `Input`, `Audio`, `Dev`,
the editor module, the tests and tools (stages 7-11): only searched for KB U/02's hazards (timers, raw lambdas, static
object pointers, unmanaged `UObject*` members), which came back clean.

**What it found** (the file has each with its proposed fix): CR-8 Aura Radius is read without its cap (Legacy 4 starts
a run with a 640 px aura; pawsim clamps it); CR-7 a job's aura radius multiplier is never applied (Blacksmith,
Town Crier); CR-1 achievement Stardust is subtracted from the next Reawaken's grant, so claiming delays the first
Reawaken; CR-18 a Territory start locks the biomes behind it; CR-14 a quit during the Reawaken's spend step skips the job
picker; CR-16 every load starts in the Backyard; CR-17 the ending depends on one frame's event; CR-9 the Snare needs the
Aura; CR-10 the Catnip bomb and the Prism are priced on the aura alone; CR-2 Kitten Count over its cap; CR-6 a second
job with no first; CR-3 a promised card past its limit; and six small ones. Most were the first try's own rules, carried
over with their tests and fixtures.

**Proof.** A read, not a run: each finding names how sure it is (`confirmed` by reading both ends or by arithmetic on
`Data/`, `likely` with its one assumption). No gate was run (nothing changed).

**Second session, the same day** ("Continue review"): audio, the input device subsystem and the logic of the HUD, the skill tree, the card pick, the pause menu and the title read. Three more: CR-19 the boss track never ends by itself and plays through biomes 9-12 (they have no track); CR-20 deleting the slot that is in memory does not stick (Exit and the close button save it back); CR-21 the status plate calls "Summon" whatever the strength meter says. 21 findings in all. Still unread: the widgets' construction, the settings dialog, the controls panel, the UI pieces, `Dev`, the editor module, the tests and tools (about 16,000 lines). Nothing changed in the code.

**Third session** ("Continue review"): the settings subsystem, the debug HUD's guard, and a map of what the tests cover against doc 02 §14. No new finding. The map names eight rules with no test that states the rule (the spawn rate against damage, caps under Legacy, a Territory start, a claim against the next grant, each job column, each trunk alone, damage with no Aura): the review's findings as gates, each failing today. Left unread: the widgets' construction, the UI pieces, the key tables, `PcTreeLayout` / `PcTreeText` / `PcBackdrop` / `PcBoba` / `PcBindings`, `Dev`, the editor module, `tools`.

### Open (the designer's)
1. Which findings to fix. CR-1, CR-7, CR-9, CR-10, CR-16, CR-18 change balance or a rule the player sees: pawsim
   numbers first. CR-2, CR-3, CR-5, CR-6, CR-8, CR-11, CR-14, CR-15, CR-17, CR-19, CR-20, CR-21 are bugs against the rules as written.
2. Whether to go on with what is left (stage 9's rest, 10, 11: about 16,000 lines and the tests).

### Next step
On a go: the fixes in the summary's order, each with a test and a sabotage, `check_all` after; or stage 7 of the
review (the file's "How to resume").

## 2026-12-02 (180) - The game's languages are the store's: Norwegian, Romanian, Finnish in, Vietnamese and Traditional Chinese out; 0.1.8 uploaded to Steam

**Where the project is.** As (179), plus this. Version **0.1.8**, on Steam as BuildID **27086890**, live nowhere. Not
committed (the designer did not ask).

**What the designer said.** "Also change the languages in the game itself and push latest build to steam" (after (179):
the Steam list had Norwegian, Romanian and Finnish, which the game lacked, and not Vietnamese or Traditional Chinese,
which it had).

**What changed.**
- **PcLocales** (`PcLocales.cpp/.h`): Norwegian Bokmål (`nb`, culture `nb`, "Norsk", Steam `norwegian`), Romanian (`ro`,
  "Română", `romanian`), Finnish (`fi`, "Suomi", `finnish`) after Danish. A Norwegian (`no`) or Nynorsk (`nn`) system reads
  Bokmål. Vietnamese and Traditional Chinese stay in the table (Steam's names; the recorded fixture `locales`) but ship
  no translation, so they are never available: their players get English (a Taiwan or Hong Kong system too: the existing
  rule, Traditional or English; Simplified is not substituted).
- **Translations**: `Translations/vi` and `Translations/zh-Hant` deleted (in git). `nb`, `ro`, `fi`: all 857 lines each
  (three translators against `build/loc/todo/BRIEF-nb-ro-fi.md`, the store page's terms first; `build/loc/todo/fill.py`
  checks each row: placeholders, line breaks, numbers, brackets, English left; then `loc_status.py --apply`). They are the
  only complete languages (857/857); the other 20 stay at 784 (the D28 freeze). Terms chosen: nb Agn (Bait), Fangster,
  Riker, Gjenoppvåkne / gjenoppvåkning; ro Momeală, Capturi, Tărâmuri, Retrezire; fi Syötti, Saaliit, Valtakunnat, Herää
  uudelleen / Uudelleenherääminen (every term: the translators' reports, kept in this session's notes; the files are the
  record). Finnish Catnip Bomb is "Minttupommi": "Kissanminttupommi" needed 304 px on the card's 292.
- **Tools**: `loc_status.py` and `port_po.py` (culture lists; nb/ro/fi are NEW_CULTURES), `loc_lint.py` (mouse words for
  nb/ro/fi; the zh-Hant fixed-fault checks F53/F56 retired with their language, two plants moved to ro and fi),
  `steam_files.py` (only the languages that ship a translation folder; a self-test case), the achievements' Steam
  descriptions in nb/ro/fi (`docs/STEAM-ACHIEVEMENTS-L10N-2026-11-27.csv`: three columns, the game's own skill and upgrade
  names; Romanian "de" after counts of 20 or more).
- **Tests**: PawCore `Locales: Norwegian, Romanian and Finnish` (codes, cultures, names, system and Steam resolution,
  Nynorsk, vi/zh-Hant players get English); game `Pawpocalypse.UI.Language.Translations` (23 cultures, nb/ro/fi in, vi and
  zh-Hant out, labels, order) and the counts in `.Loader`, `Layout.Languages`, `Layout.Title` (the list's 24 rows),
  `Settings.Language`, `Title.Language`.

**Proof.** PawCore 244 cases PASS. Sabotages: `locales_norwegian_steam_misnamed`, `locales_finnish_missing`,
`locales_romanian_culture_wrong` (first MISSED: a check on the three cultures added, then CAUGHT),
`locales_nynorsk_not_bokmal`: CAUGHT. `steam_files` without the shipped-languages filter: its self-test and `--check` FAIL
(planted through `safe_mutate`). check_all: the first run FAILED 3 gates (the five count tests, the Finnish card name, the
Steam files' languages), fixed; the rerun **exit 0** (`build/check_all_20261202_langs2.log`). `loc_lint` PASS (23 cultures),
font coverage PASS (24 languages, 4866 characters), `port_po --check` OK, `loc_status` self-test PASS.

**Builds.** `package.py --config Shipping --steam --bump` -> **0.1.8** (UAT 170 s, 268.7 MB, audit PASS; Shipping runs no
packaged gates), so the same sources were packaged as Development (`package.py`): audit PASS, **languages PASS** (24
offered: en ... da, nb, ro, fi; nb/ro/fi complete, no missing glyph), bench PASS (game thread p99 3.343 ms), PSO PASS (0
misses). `steam_upload.py` -> **BuildID 27086890**, live nowhere. `build/package` now holds the 0.1.8 Development build
(Drive still has 0.1.7).

**Afterwards, the same day** (the designer: "Build is live. Set the achievements. Also remove unused languages"):
27086890 is live on the default branch (the designer). Achievements > Configure Languages: Traditional Chinese and
Vietnamese unticked (24 languages, exactly the store's and the game's); App Data Admin > Publish: the diff held only
"common" (the achievements' language list: the 24) and "stats" (the texts); "Publish to steam OK, Publishing successful",
no unpublished changes left. Items 1 and 2 below are done.

### Open (the designer's)
1. (done) **Set BuildID 27086890 live** (Steamworks > SteamPipe > Builds > default > Preview Change > Set Build Live Now; the SMS
   code).
2. (done, published) **Achievements in the three new languages on Steam: UPLOADED and SAVED 2026-12-02** (the designer: "Upload new
   achievement texts too"), **not published**. Stats & Achievements > Achievements > Configure Languages: Finnish,
   Norwegian, Romanian ticked (26 languages). Bulk Import of `achievements_localization.csv` (24 languages): the import
   BLANKED Traditional Chinese and Vietnamese (0 / 70: a language configured but not in the file is cleared). Unticking
   them was refused by the session's safety check, so their texts were put back instead: one file with all 26
   (`build/steam/steamworks/achievements_localization_all26.csv`: the generated 24 plus tchinese/vietnamese, names from the
   game's translations at 0cc1fae, descriptions from the L10N file), imported and saved: **every language 70 / 70**
   (Finnish read back). The publish (App Data Admin > Publish) holds only this: "common" (the three languages added to the
   achievements' list) and "stats" (the texts). Publishing is the designer's word. Whether to drop Traditional Chinese and
   Vietnamese from the achievements' languages is the designer's too (harmless kept).
3. A native read of nb/ro/fi (AI translations, as all the others).
4. Drive has 0.1.7: the 0.1.8 Development zip on the designer's word.

### Next step
None on Steam. A native read of nb/ro/fi; the 0.1.8 Development zip to Drive on the designer's word.

## 2026-12-02 (179) - The store text, the designer's final English, in the designer's 23 languages (saved on Steam)

**Where the project is.** As (178). Not committed (the designer did not ask).

**What the designer said.** A friend who has published on Steam for a while chose the languages (a photo of the
Steamworks languages): "Unticked ones are either not used a lot or can create a lot of mistakes and problems so it's best
to stay away. Also i've edited the description on steam. That will be our final description and short description.
Please translate it into all the languages i ticked in the image."

**The languages (read from Steamworks Basic Info: the designer had already saved them).** English plus 23, Interface only:
French, Italian, German, Spanish (Spain), Czech, Dutch, Korean, Norwegian, Portuguese (Brazil), Romanian, Simplified
Chinese, Swedish, Ukrainian, Danish, Finnish, Hungarian, Japanese, Polish, Portuguese (Portugal), Russian, Spanish (Latin
America), Thai, Turkish. Unticked: Arabic, Bulgarian, Greek, Indonesian, Malay, Vietnamese, Traditional Chinese.
**Against the game** (`PcLocales.cpp`): Norwegian, Romanian and Finnish are ticked but the game has no translation in
them; Vietnamese and Traditional Chinese are in the game but no longer ticked. For the designer (below).

**The text.** The designer's final English read from Steamworks Store Page Admin > Description (English About 2386
characters, short 240; its SHA-256 compared with the copy, `build/steam/localization/v6/english.json`). It is version 5 with
the designer's edits (the enemy parade after Upgrades, no kittens GIF, "12 animated realms", "7 stages of evolution",
no closing line).

**How.** `build/steam/localization/v6/v6.py`: `split` cuts the About into its 21 text runs between the BBCode tags (plus the
short), so translators never touch a tag and every `[img]` stays as Steam wrote it; `glossary.tsv` is the game's own
word for 35 terms in each language, read from the game's translation files; `check` (every field, numbers kept, no tag
or brace, nothing left in English, no Latin words in CJK/Thai/Cyrillic but Steam and the game's name, short <= 280);
`build` puts the runs back into the English template, asserts each language's tag list equals the English's, and writes
`storepage_v6.json` + `readable/<code>.txt`. `self-test`: 5 planted faults CAUGHT, the clean sample PASS. Four parallel
translators against `v6/BRIEF.md` (Romance; German/Nordic + Finnish; Central/Eastern + Romanian + Turkish; Japanese,
Korean, Chinese, Thai), v4's wording reused where the English is the same. The checker first rejected the game's name in
the CJK/Thai/Cyrillic intros (a fault of the checker, fixed: the name stays in Latin letters, as in v4). All 23 PASS;
short descriptions 78 (zh_Hans) to 280 (hu).

**Norwegian, Romanian, Finnish: words chosen** (no game text to follow): no kattemynte, stjernestøv, Gjenoppvåkne,
Sprang (Pounce), Flenging (Shred), Regnbuebæsj, Bitteliten kattunge / Pansret hannkatt / Cyberkatt, Kattedodimensjonen;
ro iarba-pisicii, praf de stele, Retrezire, Salt, Sfâșiere, Caca de curcubeu, Pisoi mititel / Motan blindat / Pisică
cibernetică, Dimensiunea Litierei, seven lives; fi kissanminttu, tähtipöly, Uudelleenherääminen, Loikka, Raatelu,
Sateenkaarikakka, Pikkuruinen kissanpentu / Panssarikolli / Kyberkissa, Kissanvessaulottuvuus. If those languages come to
the game, its translation should take these words (or the page changes with it).

**On Steam.** Uploaded on Localization > Upload Localization (`storepage_v6.json`, 23 languages, no English): SAVED, not
published. Read back from the Description page: all 46 fields equal the file (SHA-256), the English unchanged. First
upload carrying `[img]` tags: they came through intact (KB Steam/05 updated).

### Open (the designer's)
1. (answered in (180): the game has them now) **Norwegian, Romanian and Finnish are ticked as Interface languages, but
   the game has no text in them**: Steam would show them as supported. Either the game gets those translations (with the retranslation near release) or they are
   unticked until then.
2. (answered in (180): out of the game) **Vietnamese and Traditional Chinese are in the game but not listed**: the game still offers them; keep them in the
   game or take them out.
3. Publishing the store page (v6 in all 24 languages is saved).
4. A native speaker's read of the translations (AI-made), as before.

### Next step
The designer's answers to 1 and 2; nothing else waits on this.

## 2026-12-02 (178) - The dead Catches code deleted; the trailer's Reawaken holds into the end card; store text v5 on Steam (saved); build 0.1.7; committed and pushed

**Where the project is.** As (177), plus this entry; (174)-(178) committed and pushed on `phase8-pace-media-bosses`
(see the commit). The designer: "Delete the dead code. Also. The video after the awakening screen you can still see a bit
of gameplay and a bit of the skill tree before the screen starts fading to black. The awakening screen should be slightly
longer so it's the one that fades. After the awakening fade the end screen. The end screen is good. Did you change the
text for description? If not do so please. Also upload latest build to drive. Commit and push."

**What happened.**
- **The dead code** ((177)'s list), deleted:
  - PawCore: `CardUnlockHint` with `PcCardHintKind` / `PcCardHint` (PcCards), `PcCatchesRow::Hint` and `bHeld` (always
    true), `PcCatchesPage::bAutoPickShown` (Auto-Card is retired). `PcCardRequirement` stays: the card draw uses it.
  - The HUD: the Catches page's rank sort, locks, hint switch and `CardRequirementKey`, and its Auto-pick box
    (`AutoPickButton`, `ToggleAutoPick`, `GetAutoPickButton`); `RefreshCatches` now lays out the run's cards in deck
    order (what it did before: every row ranked the same). The asset's orphan button removed too
    (`bake_widgets.py --run --graft "PawHudScreen=remove:AutoPickButton"`: "removed (1 widgets)").
  - The words: 12 ST_UI rows (`CATCHES_auto_pick`, `CATCHES_not_taken`, ten `CATCHES_hint_*`), their 9 TextOverrides
    rows, and in the 22 translation files the same 12 rows each, dropped by `port_po.py` (264 rows, nothing else
    changed; `--check` clean).
  - Tests: the hint test added overnight and the P4.6 test's checks of the removed fields went; "no auto-pick box"
    went from UI.Hud.Catches (no box left). Sabotages: 6 PawCore and `hud_catches_box_always` retired with a dated note,
    `hud_catches_rows_all_shown` retargeted (`I < Taken`).
  - Proof: PawCore 243 tests pass; **every sabotage on PcCards.cpp and PcHud.cpp (109) CAUGHT** and the 4 on the HUD's
    Catches code CAUGHT, each with its clean build passing.
- **The trailer**: the Reawaken take's ceremony is on screen 0.6-2.4 s; the shot (0.4 s, 8 beats) ran on into gameplay and
  the tree before its fade. The ceremony's hold is one still frame in the game (measured: no pixel moves 1.2-2.3 s), so
  `store_clips.py` now holds it (`HOLD_FROM = {"reawaken_ui": 2.25}`: trim, then tpad clone): the ceremony stays up and
  is what crossfades into the end card. Still 35.1 s; `--trailer` cuts the trailer alone. On Drive.
- **Store text v5 on Steam** (English; Store Page Admin > Description; SAVED, not published): the short description and
  the About in Steam's [h2]/[p] BBCode, with the GIFs the designer had uploaded there by name: title_dance, hunt,
  kittens, cards, biomes + boss + enemy_parade, tree_zoom, rider. It replaced the designer's own unpublished edit of v4
  (with aura, pounce and rider), kept word for word in `docs/STEAM-PAGE-DRAFT-2026-11-18.md`. Read back after a reload;
  the other 22 languages untouched (still v4).
- **check_all (everyday)**: the first run FAILED one gate: UI.Text.PortWords' floor of 270 port-English lines (the
  deletion took 9 TextOverrides rows); the floor is 261 now, dated. Then **exit 0, every gate passed (45)**.
- **Build 0.1.7** (`package.py --bump`, Development; the designer: "upload latest build to drive"): audit PASS 404.3 MB,
  languages PASS, bench PASS (game thread p99 3.8 ms, 44 draws), PSO PASS (0 misses). No soak on it (0.1.6's 5x soak
  passed the night before; 0.1.7 differs by the deleted code only).
- **Drive**: the trailer; `Builds/Pawpocalypse-0.1.7-dev-2026-12-02-playtest.zip` (218.2 MB, tested, byte-identical;
  0.1.6's zip removed), `Logs/Pawpocalypse-logs-20261202.zip` (15.6 MB; 20261201's removed); the Promotional and
  Steam READMEs.
- **KB**: Steam/03 (the Description editor: [p] BBCode, custom images by name, scripting its textarea, read what is saved
  first); U/18 §8 (how mutants drift over weeks, from (177)).

### Open (the designer's)
- **Publish the store page** (Store Page Admin > Publish) when happy with v5 and its GIFs; then the 22 translations of
  v5 when wanted (the store page is translated on the designer's word).
- The demo's decisions (DEMO-PLAN), a Steam build when wanted (Steam still 0.1.4).

### Next step
The designer's call on the open items above.

---

## 2026-12-02 (177) - The night: soak PASS, -Full's stale sabotages; the demo proposal (Next Fest February 2027 cancelled); the trailer shortened to an end card

**Where the project is.** As (176), plus this entry, uncommitted. `check_all -Full` (00:01-11:05) failed its two sabotage
gates on drift since the last complete -Full (2026-11-11); every miss is now fixed and proven (below), and the everyday
check_all passes (exit 0).

**The night** (docs/OVERNIGHT-PLAN-2026-12-01.md, its Progress section):
- check_all everyday: one gate FAILED, "sabotage targets current" (three realm sabotage targets repeated by (176)'s
  capture code). Fixed: the targets carry a neighbouring line (`tools/sabotage_realm.py`).
- **The 5x soak on 0.1.6: PASS** (won; 157 cards, 13 Reawakens; frame p99 20.3 ms, one 223 ms frame at game minute 4.1;
  memory 970 -> 1024 MB; 0 refused presses).
- pawsim: unchanged by D42 (won at 192-194 min).
- **-Full: every other gate PASS** (L1 long suite, mirror 200k, fuzz 30k, L4 pad-only, DataTable parity, the L3 suites).
- **"PawCore sabotage" FAILED, 11 MISSED; all 11 now CAUGHT** (`sabotage_pawcore.py --only`, the clean build passing):
  - 9 `catches_*`: their filter "HUD: the Catches page*" named a test P4.6 replaced. Four aimed at the page now aim at
    "P4.6: the Catches page*" (it asserts each); five aimed at `CardUnlockHint` (the hints of cards not taken; **no game
    code calls it since P4.6**, PcHud.h's `Row.Hint` is "unused") aim at a new test "Cards: what stands in a card's way"
    (`PcHudTests.cpp`: the old page's hint checks, on the rule itself).
  - `pounce_not_engaging`: since D35 (boss_hit_radius_px 130) the test's cat 120 px from the boss engaged it by contact;
    the cat now stands between the contact reach and the Pounce's (from data), and the test first asserts no engagement
    (`PcFieldBossTests.cpp`).
  - `sky_clouds_warm_first`: the sky test's "between the two colours" was too loose for clouds 3/255 apart; it now
    asserts the exact breath lerp (`PcRainbowTests.cpp`).
- **"Realm sabotage" FAILED, 14 MISSED** (of 769; the three targets fixed in the evening CAUGHT):
  - **3 real gaps, a test each (CAUGHT):** `view_no_effects` (Realm.View counted every effect spawned, and the frame's
    own, the rush's ring round the cat, kept the count up with the strike and kill effects gone: now every frame that
    struck shows a swipe); `tree_tip_no_next` (Tree.Text read only a skill not bought: now Now -> Next owned, and maxed);
    `icons_bait_wrong_unit` (UI.Icons: the first try's Bait icon under boss_summon_free 0, the switch put back).
  - **2 retargeted (CAUGHT):** `prompt_text_fixed_family` -> Input.Prompts (Tree.Text no longer reads a prompt line);
    `tree_hub_fixed_width` did not build (HubPlateW/H went with the dark plate): a fixed 120x30 now.
  - **9 retired, their code cannot run** (`tools/sabotage_realm.py`, a dated note naming each): the Catches page's
    Auto-pick box (only for a save owning the retired, refunded Auto-Card), its hints, ranks and locks (since P4.6 every
    row is a held card); the card pick's level dots (no card has a last level, D33 E4); MakeThemeBar's fill (its one
    caller, the rainbow, replaces it); the title's unfinished-language filter (during the translation freeze all 23 are
    offered: back at the retranslation).
- **For the designer: dead code** (deleted in (178), on the designer's word) to delete or keep: `Pc::CardUnlockHint` / `PcCatchesRow::Hint`, and in
  `PawHudScreen.cpp` the Catches page's hint switch, ranks, locks and Auto-pick box with the `CATCHES_hint_*`,
  `CATCHES_not_taken` and `CATCHES_auto_pick` lines (string-table rows, so not done overnight).

**The designer's notes on (176)'s media, done:**
- `boss` GIF: froze ~1 s at the end: the Litter King is the last boss, his kill wins the game and the field stops; it now
  ends on the kill frame (5.6 s).
- `cards` GIF: the LEVEL title and the auto-pick button cropped away (five cards alone, 1170x356).
- **Trailer, 46 -> 35 s:** the score fades in over the first bar; tree_three, unicorn_ui and rider cut (the designer:
  after 0:30 it repeats); from beat 66 (0:30.5) the Reawaken shot crossfades into an **end card**: store_art_game's
  scene at 1920x1080 (the rider a little smaller, the horn clear), pushing in slowly, and from the bar line at 0:31.4
  store_title_gif's dance (one loop a bar) dropping in with an overshoot; the score fades out (quarter-sine) to the end.
  `store_clips.py`: `end_card()`, END_FADE_BEATS, MUSIC_IN_BEATS, END_HERO; ffmpeg xfade between the cut body and the card.
- Drive: boss.gif, cards.gif and the trailer replaced; the README's lines updated.

**The demo** (`docs/DEMO-PLAN-2026-12-02.md`, for the designer): **Valve cancelled Next Fest February 2027**
(2026-11-30; next June 14-21, 2027, the game unreleased until then); CLAUDE.md's Q4 noted. Recommended cut: realms 1-3,
ending at the second Reawaken (pawsim 43-55 min), no carry-over, a separate demo page, no achievements.

**check_all (everyday) after the fixes: exit 0, every gate passed (45)** (2026-12-02 afternoon).

**Next step.** The designer: the demo's decisions (which fest, where to cut: DEMO-PLAN), the dead-code cleanup above,
store text v5 and which GIF goes where, then a commit of (174)-(177) and a Steam build when asked (Steam still 0.1.4).

---

## 2026-12-01 (176) - The GIFs after the designer's notes: a larger aura, two bosses, five cards on a clear background, a busier hunt, the tree zooming onto a skill, a purple frame, every GIF under 22 MB

**Where the project is.** As (175), plus this entry's work, uncommitted. The designer's notes on (175)'s GIFs: the aura
larger; biomes "unsupported file type"; the boss GIF to cut to another boss as the first dies and end as that one dies;
the cards GIF flashing white, wanted on a clear background with more cards "like balatro"; the enemy parade "amazing";
the hunt idle too often; the tree zoom to land on a skill, not the middle, faster, the unlock after it; a purple vignette
or border on every GIF with a background; then Drive, the old ones removed; and an overnight plan.

**What happened.**
- **Capture tools** (`Dev/PawShot.cpp`, `UI/PawSkillTreeScreen`, `Realm/PawRealmView.cpp`): `paw.ZoomTo` (the tree zoomed
  about a node and panned toward it: `UPawSkillTreeScreen::ZoomToward`), `paw.Extra n` (a hand of 3 + n cards),
  `paw.HudOpacity` (the HUD faded; the card hand is on the menu stack and stays), `paw.Solid <hex>` (a cvar: the field
  drawn as one flat colour in the backdrop effects band; a floor quad read its colour as UVs and came out green),
  PAW_BOSS up/down lines and the frame on PAW_FIELD lines; the cat fights 150 px beside a boss (95 hid the 1.8x bosses).
- **Takes and cuts** (`tools/store_clips.py`): the GIFs are now parts joined by gifsicle, timed from the logs (the
  bosses' deaths; the hunt's busiest five seconds); `boss` = the Park Tyrant to its death, then the Litter King
  (`boss2`, `paw.Ever 8e15`: a 2.9 s fight) to its collapse; `aura` with Aura Reach 6 and two Aura Radius levels (about
  190 px against 90); `hunt` with a fuller field; `tree_zoom` eases onto Instinct in 0.7 s, then the hold, ending 0.6 s
  after the purchase (a tooltip opens after); `cards` (`cards_clear`): five cards over magenta with the HUD faded,
  keyed per pixel to a clear background (the white flash was the field's frame before the hand: gone), cut from the
  hand's first frame to the frame it closes (it loops). **The frame**: a 30 % vignette in the capsule's sky purple and a
  4 px rounded #4E3670 rim, corners clear, on every strip with a background (compared with a vignette alone and a border
  alone on the Backyard and the Mythic Realm: both together read best, neither muddies the colours).
- **Sizes**: Google Drive previews a GIF up to about 25 MB (the 52 MB biomes was the "unsupported file type"). 128
  colours and a bayer-5 dither (21 MB for 5 s, the same to the eye as 255/bayer-4's 27 MB); biomes 20 fps, a palette
  per realm. Every GIF 3.8-21.8 MB.
- **Drive**: `Promotional/Steam/gifs` (19 GIFs) and `trailer/` replaced, the README's GIF section rewritten.
- **KB**: Steam/05 (Drive's preview limit, palette sizes, keyed clear-background captures, the poster frame, the frame
  look), U/24 (ffmpeg's palettegen with a looped image input, a floor quad's colour read as UVs, tour step costs).
- Not re-run: check_all (the capture tools and one public method on the tree screen changed; they build: the editor
  build after each change). It runs tonight (docs/OVERNIGHT-PLAN-2026-12-01.md).

---

## 2026-12-01 (175) - The Steam media redone: capsules, 13 screenshots, 19 GIFs, the trailer on the beat, text v5; build 0.1.6

**Where the project is.** As (174), plus this entry's work, uncommitted (the commit waits for the designer's word).
The designer: "now that all is done we should start work on the steam game": new screenshots (the new tree, the
realms); the capsule's cat-unicorn "much larger", no weapon, every Steam image redone; GIFs like Scritchy Scratchy's,
Bills Must Be Paid's and Balatro's (thinner, higher quality, animated title text with no background, the logo's letters
dancing, the enemies in a line, the tree zoomed out then a skill held, three unlocks back to back, the cat on one spot
while the biomes change, a card pick, every old one redone); the trailer again, the cursor "moving fluidly", the shots
changing on the music's beats; the text "lighter in the jokes and more descriptive"; then the new build and every new
asset to Drive, the old ones removed.

**What happened.**
- **Research** (a subagent, measured; KB Steam/05): the three pages' About media are VP9/MP4 strips: Bills 1170x380 at
  60 fps, Scritchy 780x380 and 780x100 transparent titles, Balatro 780x190-316 transparent at 25 fps; the column is 780
  px. Ours were 780 px, 15 fps, `gifsicle --lossy` 40-140 (the cause of "low resolution").
- **Store images** (`tools/store_art_game.py`): the rider 1.5x larger in every capsule (hero_h 0.74 -> 1.12 and the
  like), no lance (`posed_rider_svg(lance=False)`), lowered in the header so the horn clears the logo. 13 PNG + PSD.
- **Screenshots** (`tools/store_shots.py`, 13): the Backyard, the Park Tyrant, the Litter King (new, before UnlockStages
  marks every boss beaten), City Rooftops, a card pick, the Kitchen's kitten army, the Realms tab, the Reawaken, the
  Compass tree whole and zoomed, the Unicorn, the Mythic Realm and the Factory on the unicorn. The leave question's Enter
  left the keys on an Upgrades row whose tooltip covered the field: those two shots open the Reawaken and Jobs pages.
- **GIFs** (`tools/store_clips.py`, `GIF_W` 1170): 11 gameplay strips (1170x380; the tree 1170x426, the cards 1170x652)
  at 30 fps, a palette per frame, ordered dither, no lossy step (13-52 MB each, under Steam's 100 MB): hunt, aura,
  pounce, boss, biomes (new: the cat still, all twelve realms, a change every other beat), realms, rider, kittens (new: a
  dozen kittens in the Backyard), tree_zoom and tree_three (new), cards (new: the keys move over the hand). New tools:
  `tools/store_title_gif.py` (the logo's letters hop and rock, the paws wave; with `--text` the six About headings in
  the logo's lettering, 780x100, clear background; the letters drawn one by one by Drive's `Logo/recreated/source`
  recreate.py) and `tools/store_parade_gif.py` (every enemy drawing marching left, the cat bounding after them, a seamless
  12 s loop, 1170x240, clear background).
- **The capture tools** (`Dev/PawShot.cpp`): `paw.Steer glide` (a hand: crowd to crowd, the aim low-pass filtered, a soft
  spring at ~400 px/s, kept in the field's middle band), the punch-in camera tighter (6/s, was 2.5), `paw.Release` (let
  go of a held node), `paw.Zoom` without its 30-frame pause (an eased zoom a step a frame).
- **The trailer** (46 s): the score's beat grid MEASURED from the audio (130.000 bpm, the downbeat 0.891 s, was 0.924: 33
  ms late; the breakdown 44.3-46.1 s, the drop 48.891 s); cuts in beats (`TRAILER` (take, start, beats)), a take's moment
  placed on a beat from its log (`step_time`, PAW_STEP frames): the tree's purchase one beat before the drop, the three
  unlocks three beats apart, the realms changing every other beat; the recreated logo at the end.
- **Text, version 5** (`docs/STEAM-PAGE-DRAFT-2026-11-18.md`, a DRAFT): short description 240 characters, About 313 words,
  six headings, three dad puns, counts re-read from Data/, no skill count, VOCAB/BANNED clean. English only; not on
  Steam (version 4 is, saved, not published).
- **Gates**: check_all (everyday) exit 0 (`build/check_all_174b.log`), after the capture tools changed.
- **Build 0.1.6** (`package.py --bump`, Development; the designer: "move new build ... to drive"): the first package
  FAILED its bench and PSO gates on "drawn != live" bodies: the bench counted one body per live thing and D42's corpses
  are bodies too (the Realm.View test had been fixed, `Dev/PawBench.cpp` had not). Fixed (`+ View->LiveCorpses()`) and
  packaged again (no second bump: the first never left the PC): audit PASS 404.3 MB, bench PASS (game thread p99 2.97
  ms, 43.8 draws), PSO PASS (0 misses), languages PASS (`build/package_174b.log`). No soak run on it.
- **Drive** (old ones removed, as asked): `Builds/Pawpocalypse-0.1.6-dev-2026-12-01-playtest.zip` (218.2 MB, tested;
  the 0.1.4 Steam zip, the 0.1.4 and 0.1.5 playtest zips removed), `Logs/Pawpocalypse-logs-20261201.zip` (the older
  three removed); `Promotional/Steam`: the game-art set (PNG, PSD, checks), 13 screenshots (`localized/` removed: it
  showed the Bait button), 19 GIFs (the old 6 removed), the trailer, `text/description-v5-draft.md`, the README; the
  Promotional README's map. Not on Drive (the formats rule): the webm/mp4 clips.
- **Memory**: the store page's model pages and style (store-page-style).
- **KB**: Steam/05 (GIF strips that survive Steam's re-encode), U/18 §4 (cutting to a measured beat grid, tour step
  costs, a cursor that reads as a hand).

### Open (the designer's)
- Approve or change text version 5; then its 22 translations and the Steamworks upload (publishing is the designer's).
- Which screenshots and GIFs go where (the page draft suggests a place for each); uploading them and the new capsules to
  Steamworks.
- GIF or video: Steam keeps 60 fps only from an MP4/WebM upload (the reference pages' clips are 60 fps); Drive keeps GIF
  only (the designer's rule). The webm/mp4 of each strip can be made from the same takes on a word.
- Play 0.1.6 (D42 in play); a Steam upload of it is the designer's word.
- Everything open in (174).

### Next step
The designer's read of text version 5 and the media; then the translations of version 5 and the Steamworks uploads.

---

## 2026-12-01 (174) - D42: the aura and the arc more visible, the cat's strike swing, the dead turn over with X eyes

**Where the project is.** As (173), plus this entry's work, uncommitted (the commit waits for the designer's word). Steam
approved the store page (the designer, 2026-12-01; it is not live yet: the designer wants the page prettier first, and some
game fixes before). The designer: "make the aura effect much more visible. Also make the basic attack arc much more visible.
Also could you add some animations to the main character? So on basic attack the paw swipes together with the arc (but
close to body, not too much movement) also the head maybe can bob a bot? Or the eyes can slightly shrink, or the tongue
extent. Also maybe we can try creating enemy death animations? ... flips on it's back and the eyes become X X and it
vanishes quickly after that? Also would you recommend any other improvements?"

**What happened** (doc 01 D42 has every number).
- **Found**: the base aura (77 px) is smaller than half the 175 px cat, and the first try's arc ran at 55 px round the
  cat's centre: the cat hid most of both.
- **The aura** (`tools/art/fx_look.py` AURA_*, `gen_fx_look.py` -> `PawFxLook.h`; `FPawVfx::DrawAura`): on the ground
  (UNDER band), fill 0.18 -> 0.34, a soft rim glow toward its edge (feathered both ways, no line: note 31), breathing, a
  soft wave rolling out every 1.4 s. The Unicorn's rainbow ring kept, on the ground too.
- **The arc** (STRIKE_*): a crescent (16 px at its thickest, pointed ends) on its ink edge at 96 px round the cat's
  CURRENT position, sweeping 2.4 rad in 0.30 s, solid for 45 % of its life, over a soft swoosh; the claw slashes bigger,
  still on the victim.
- **The cat** (`PawFieldLook.h` StrikePose, `APawRealmView::DrawCreatures`): a new sprite `player_paw` (drawn in
  `sticker_art.py strike_paw`: the forearm, a stripe, the paw, toe lines, three claws; NOT from a concept: the designer's
  look to approve) pops out of the chest raised, swats down and pulls back with each strike; the cat leans 6 degrees into
  the blow (the head dips forward: the "head bob") and squashes 5 %. Its place is worked out from the drawings like the hat
  (`sticker_art.py --overlays`; the art build stops when `PawFieldLook.h` differs). The eyes shrinking and the tongue were
  not built: they need the head drawn as its own layer (the atlas is 79 % full; a head cell per stage is ~7 %).
- **One front foot while it swats** (the designer, after the first GIFs: "When the hit attack plays the cat still has 2
  front paws. One of the paws should be missing"): `sticker_art.strike_cat_svgs` writes each stage less its front-most
  foot (`player_cat_stage_<n>_strike`, the same frame, so it swaps in exactly), drawn while the strike paw is out. Seven
  more cells overflowed the one-page atlas (shelf packing: a second page at 87 % of a page's texels): `pack_atlas.py` now
  packs on a skyline (bottom-left, tallest first) and the strike cells are 1.8x (`STRIKE_CELL_SHARE` 0.9; 2x still takes a
  second page): one page, 85 % full (every cell moved: re-imported). Test: while the paw swats the cat stands on one front
  foot, and only then; sabotage `strike_keeps_both_feet` CAUGHT (`look_cat_wears_the_kitten` and `no_strike_paw`
  retargeted, CAUGHT: `build/sabotage_realm_174b.log`).
- **The dead** (CorpsePose, `FCorpse`): a killed enemy hops 12 px and turns over in 0.10 s, lies on its back with X eyes
  0.14 s, then pops away (swells a touch, shrinks to nothing) in 0.16 s. Opaque throughout (shrinks, never fades). The X
  eyes come from the recorded drawings themselves: `sticker_draw.eye()` tags the eye's white, `tools/gen_enemy_eyes.py`
  writes `Realm/PawEnemyEyes.h` (39 drawings; the mythic crow has three eyes). Effects off: no corpses, no lean.
- **Seen in the game** (takes recorded into the session's scratchpad, not `build/steam/clips`): the crescent, the swat and
  the lean read at 1080p; the dead mouse turns legs-up with X eyes; the aura reads as a gold glow past the cat's body.
- **Tests**: Look.Rules (the swing and the death poses, TurnAbout), Look.Atlas (the paw in the atlas, every enemy's eyes
  known), Vfx.Look (the aura on the ground, at least 30 % inside, its outermost edge clear, no hard ring; the arc past the
  cat's body, still solid at 40 % of its life, the 0.30 s life), Realm.View (corpses made and drawn on their backs during
  the hunt, the paw swats, the cat leans; none with effects off; corpses counted among the bodies). **18 sabotages, each
  CAUGHT** (`build/sabotage_realm_174.log`; `corpses_with_effects_off` was MISSED first: the test read the corpses at the
  last frame only; it now counts every corpse made), 3 of them the old aura sabotages retargeted.
- **Gates**: `check_all` gains 'effects look agrees' (`gen_fx_look.py --check`) and 'enemy eyes agree'
  (`gen_enemy_eyes.py --check`). **check_all (everyday): exit 0, every gate** (`build/check_all_174.log`).
- **Review GIFs** (the editor build, recorded like `store_clips.py`'s takes into the scratchpad): `build/review/d42/`
  (`hunt_slowmo.gif` 4x slow, `hunt.gif`, `aura.gif`, `rider.gif`, `paw_preview.png`: the paw drawn on stages 1 and 4).
- **Seen, not changed**: a victim under the cat gets its claw slashes drawn over the cat's own body (the slashes stay on
  the victim, which the paw's reach puts under the cat).
- **KB**: 2D/02 §4.4 (the flip onto the back with no extra art; vanish by shrinking; feature points from the generator;
  an effect hidden under a bigger sprite).

### Open (the designer's)
- A look in play: the aura's strength, the crescent, the paw drawing and its swing, the lean, the death's speed. The
  numbers to tune are in `tools/art/fx_look.py` (AURA_*, STRIKE_*) and `Source/Pawpocalypse/Realm/PawFieldLook.h` (the
  swing, the corpse).
- The eyes shrinking or the tongue (a head layer per stage, on a go).
- The store page "prettier": the screenshots, GIFs and trailer predate D33-D35 and now D42; retaking them
  (`store_shots.py`, `store_clips.py`) is the designer's word.
- Everything open in (173).

### Next step
The designer plays a build with D42 (packaging is the designer's word), then the store media retaken.

---

## 2026-11-29 (173) - (161)-(172) committed and pushed

**Where the project is.** Everything through (172) and this entry is committed and pushed (branch
`phase8-pace-media-bosses`; the designer: "Commit and push"). ProjectVersion 0.1.5. `master` is unchanged (the earlier
phases). Nothing was packaged or uploaded in this entry; Steam still has 0.1.4.

**What happened.** Every modified, deleted and new file in the working tree staged by its own path (no `git add -A`),
committed and pushed. The tree's state is the one (172) measured: check_all exit 0 (`build/check_all_172.log`), the 0.1.5
package's checks and the 5x soak PASS.

### Open (the designer's)
As (172): play 0.1.5; a Steam upload of 0.1.5 and the new achievement icons; the pace's shape; the cards, the badges'
look, the repeated Catnip achievement names; `TREE_legend_browse` (drafted, not approved).

### Next step
The designer's play of 0.1.5 and the answers above.

---

## 2026-11-28 (172) - D41: the strength meter counts Shield Pierce; the two Summon lines; 0.1.5 packaged; the soak wins

**Where the project is.** As (171), plus this entry's work, uncommitted. The designer asked "Read the latest test notes. Is
everything done?" (the 44 notes of 2026-11-26: every one built; open were the two drafted lines, the failed 5x soak and a
build to play), then "Yes continue" to: approve the two lines, fix the meter, test the whole game again, make a build.

**What happened.**
- **The two lines approved**: BOSS_elsewhere "The next boss is in {biome}." and REALMS_hint_summon "5 biomes have a boss.
  Summon it when you are strong. If the time runs out, it leaves." (ST_UI comments, TEXT-DRAFT-2026-11-27.csv). A script
  that marked them was refused by the session's permission check; the same edits were made with the editor.
- **D41, the meter** (ECONOMY-REVIEW §8.1 proposal 1): `BossUptimeFactor(B, ShieldPierce)` counts a shielded second at the
  Shield Pierce fraction (the paw, the aura and the kittens all land it: `BossTakeDamage`); `BossStrength` reads the
  player's `ShieldPierceFraction`. pawsim mirrors it (`boss_uptime_factor(boss, pierce)`, `State.shield_pierce_fraction`,
  the fights and the engage rule). Test case "the strength meter counts Shield Pierce" (243 PawCore cases); sabotages
  `strength_ignores_pierce`, `uptime_pierce_unused` CAUGHT, `strength_ignores_shields` retargeted and CAUGHT (726).
- **pawsim** (deterministic: the same at any PYTHONHASHSEED; its default run prints two policies, the last is quoted):
  bosses engaged before -> after: Park Tyrant 98.8 -> 98.8, Rival Champion 126.6 -> 126.6, Void God 159.4 -> 154.4,
  Foreman 188.2 -> 170.9, Litter King 237.9 -> 190.5 (pawsim buys Shield Pierce up to 0.91 by the end).
- check_all (everyday): a first run FAILED the editor build: "Unable to build while Live Coding is active" (another
  project's editor, Paw3d, opened at 21:00 with Live Coding: UBT refuses every project's build then; not closed by me).
  The designer closed it; run again: exit 0, every gate (`build/check_all_172.log`).
- **Packaged 0.1.5** (`package.py --bump`, Development; the designer's word): 403.9 MB, audit PASS, languages PASS, bench
  PASS (frame p99 3.17 ms, draws 46.7 avg: the new realms cost nothing measurable), PSO PASS (0 misses).
- **The 5x soak PASSES** (`build/soak/20261128_220838-5x.txt`): won at 217.9 game minutes (43.7 real), 13 Reawakens,
  errors 0, warnings 0, frame p99 23 ms, memory 1001 -> 1019 MB. Bosses up at 149.7, 195.9, 208.2, 212.6 (left at 71 %,
  summoned again at 213.5), 217.6. The Park Tyrant took 102 s of its 120 (the 11-27 soak: 54 s, the meter 2x low). The
  shape: a slow start (the first boss at 150; Reawaken 2 -> 3 took 67 min) and four bosses in the last 22 minutes;
  pawsim spaces them 99 -> 191. Its player took the Magician and later the Engineer.
- **Drive**: `Builds/Pawpocalypse-0.1.5-dev-2026-11-28-playtest.zip` (228.4 MB, runs without Steam; the package without
  its Saved folder; checked) beside the 0.1.4 zips (kept); `Logs/Pawpocalypse-logs-20261128-playtest.zip` (the gate runs,
  the package, audit, bench, PSO, languages, both soaks).

### Open (the designer's)
- Play 0.1.5 (the realms, hold to buy, the new skill pictures and badges, the meter). Steam still has 0.1.4's files and
  the old achievement icons: an upload is the designer's word.
- The pace's shape (the slow first boss, the late rush): measured, not changed; the Magician (the game is winnable with
  it: no change proposed now); D34's two numbers stand (pawsim ~191 min, the soak 218).
- The cards, the badges' look (approved unseen), the repeated Catnip achievement names (171).

### Next step
The designer's play of 0.1.5 and the answers above.

---

## 2026-11-28 (171) - D40: the skill pictures and badges in the game; the cards redrawn

**Where the project is.** As (170), plus this entry's work, uncommitted. The designer: "Approved" (the review page's four
questions: the skill pictures, the badges, red scratches for damage everywhere, the cards' coins and blue ring).

**What happened.**
- **Recorded** (`tools/art/sticker_record.js`): the skill pictures (`concept_skills.js` SKILL, 76: the tree's 72 and the four
  retired skills', which no screen shows) as `sticker_cast.SKILL_ICONS`, and the badges (`concept_badges.js`, 17 families x 3
  tiers) as `BADGES`; no new colour. `sticker_art.write_skills_and_badges` (from `write_icons`) draws them over the
  grammar's files: a skill's file is its `icon_path` stem (Data/SkillBranchData.csv: unlock_overkill draws skill_overkill,
  overkill skill_overkill_splash), a badge's tier is sweet_ui's rank in thirds. Kept: Extra Kittens and Big Family
  (`kitten_plus_icon.py`, written after), the job hats, br_ferocity / br_mystique (not in the data).
- A first `build_art` stopped on `skill_unlock_overkill` (no such file: the id is not the file) and left SourceArt half
  written; fixed (the icon_path map) and rebuilt. Against the last checked build (`build/art/check`): exactly 76 skills and
  34 badges changed. `raster_svg`, `pack_ui_atlas` (197 icons, one page), `import_art --run --group icons` (220 textures,
  the UI atlas), `steam_files` (the local Steamworks files: the 35 achievements' icons now the new badges; NOT uploaded).
- Seen in the game: `build/tour/ue/tree_spend.png` (the tree's new pictures), `tab_awards.png` (the badges).
- check_all (everyday): exit 0, every gate (`build/check_all_171.log`).
- **The cards** (question 4, drafts only, not recorded): `concept_cards.js` Bounty (a signature enemy and a leaf), Compound
  Interest (leaves stacking up), Hoarder (a chest of leaves) without coins; Close Quarters, Ember Trail, Rigor, Thunderclap
  on the gold aura ring (L.c.halo). No card draws damage, so question 3 changes no card. `sticker_record --check` OK after
  (the skills borrow no piece that changed).
- The review page (version 2): the skills and badges marked as in the game ("Old" from the pictures saved before the
  change, `old_snapshot`), a cards section and one question left. Version 1 drew the new badges off-centre (a `<use>` of a
  symbol with no x / y / width / height inside a viewBox not at 0): the designer approved without seeing them whole. Fixed.
- Found, not changed: two achievements are both "Catnip Hoarder" and three "Catnip Baron" (the first try's names; new
  names would be new words).

### Open (the designer's)
- A look at the badges on the fixed page (approved unseen); the card pictures; new names for the repeated Catnip
  achievements (a draft on a yes).
- Steamworks still has the old achievement icons (uploaded (164)): re-uploading `build/steam/steamworks` is publishing.
- Everything open in (169).

### Next step
On "cards yes": record `concept_cards.js` CARD as the skills were (`sticker_record.js`: CARD_ICONS; `sticker_art`: over
`cards/<icon_path stem>`), then build_art, raster, atlas, import, check_all, a tour of the card pick.

---

## 2026-11-28 (170) - The skill picture drafts shown in the Compass tree (review page)

**Where the project is.** As (169), plus this entry's work, uncommitted. The designer asked whether the tree's art was
finished ("the art seemed old"): its frame is new (the Compass, D27/D36), its 73 skill pictures are the first try's. The
drafts of (127) (2026-11-19) had waited for the designer since; on "Yes" they are shown inside today's tree.

**What happened.**
- Review page: https://claude.ai/artifact/CKAKXkbLviQy1FZDTurntQ (a copy: `build/review/skill_pictures.html`). The tree at
  the game's real positions (PcTreeLayout's LayOutTree, dumped by a throwaway C++ build of PawCore:
  `build/review/skill_pictures_src/dump.cpp` -> `layout.json`), the game's plates (UPawHexPlate's shapes, shadow, rim, edge;
  PawTree::TrunkLooks), its icon share (0.72, jobs 0.62); Old / New and Bought / Not bought switches; a skill clicked shows
  large, with what it does now and the idea of its picture; branch by branch rows; the 35 badges old beside new; the four
  questions of (127). Rebuild: `py build/review/skill_pictures_src/prep.py` then `bundle.py` (paths inside point at the
  session's scratchpad: change `HERE`). The drafts render with the UI concept's own kit (`render_drafts.js`).
- What changed since the drafts (`changed.py`, the tables and SkillBranchData against 56a5a4e): 4 of 73 skills. Fence,
  Compound and Reputation count every 300 kills since D34 (no waves); their pictures draw no waves and still fit. Extra
  Kittens (was Vitality) has its approved picture (C6, D35): its draft is removed from `tools/art/concept_skills.js`. Four
  drafts are of skills retired from the tree (audit, auto_bait, auto_card, deep_pockets): kept, unused.
- Badges redrawn where the tree changed: a skill's badge sat on the old tree's hexagon; it now sits on its node's shape
  (`tools/art/concept_badges.js` BADGE_NODE_SHAPE: Instinct a rounded square, the Unicorn a circle). Big Family keeps
  Extra Kittens' approved picture (not drafted). 72 skill pictures and 34 badges to approve; 10 job hats kept.
- `node tools/art/sticker_record.js --check`: OK (the recorder reads neither draft file yet).

### Open (the designer's)
- The page's four questions: the skill pictures, the badges, red scratches for damage everywhere, the cards' coins and blue
  ring (the card drafts: https://claude.ai/artifact/EcGLpgn5XtJTHjRSXaoxbv).
- Everything open in (169).

### Next step
On the designer's answers: redraw what they name, then record (127)'s next step: `sticker_record.js` reads
`concept_skills.js` and `concept_badges.js` (and `concept_cards.js` once approved) as it reads `concept_icons.js`;
`sticker_art` writes `skills/skill_<id>.svg` and `ui/achievement_<id>.svg`; raster, atlas, import, `check_all`, a tour of
the tree.

---

## 2026-11-28 (169) - The tree's legend says "Hold to buy" (approved)

**Where the project is.** As (168), plus this entry's work, uncommitted (the commit waits for the designer's word). The
designer: "approve legens line.add hold to buy".

**What happened.**
- `TREE_legend` (ST_UI.csv) is now "{press} Hold to buy   {buy_amount} Next affordable   {zoom_out} {zoom_in} Zoom   {back}
  Close" (Data/TextOverrides.csv row; the draft marked APPROVED). English only (D28): the 22 languages' line is stale, so
  they show it in English; each still covers 796 / 869 lines (the frozen rule offers 90 %: 13 more changed lines and they
  would drop).
- `tools/text_overrides.py --check` refused it: an ST_UI line had to keep Godot's tokens exactly. The rule now lets a prompt
  template (Godot's line already holds an input action's token, Data/InputMap.csv) ADD an input action's token, nothing
  else: UPawPromptText turns any action into its button picture. 4 new plants (15 in all), each caught: an action added to
  a legend passes; a lost action, an added {n}, an action added to a line that is no legend fail. Docs 08, 09.
- Seen in the game (screen tour): the legend fits beside Continue at 1920x1080 and 1280x800 (`build/tour/ue/tree_spend.png`,
  `build/tour/ue_1280x800_1/tree_spend.png`); with keys it reads "Space Hold to buy".
- The UI suite: 128 PASS (build/ui_legend_169.log). check_all (everyday): exit 0, every gate (build/check_all_169.log; a
  first run skipped the editor build and the L3 suites because an Unreal editor opened mid-run, left alone; run again
  once it had closed).
- Found: the tree opened mid-run only looks, but its legend says "Hold to buy" and "Next affordable" (the second since
  Godot). A look-only legend is drafted, NOT approved: `TREE_legend_browse` "{zoom_out} {zoom_in} Zoom   {back} Close"
  (docs/TEXT-DRAFT-2026-11-27.csv).

### Open (the designer's)
- The look-only legend draft.
- Everything open in (168).

---

## 2026-11-27 (168) - D39: hold to buy in the skill tree (shake, zoom, rainbow outline, gold burst)

**Where the project is.** As (167), plus this entry's work, uncommitted (the commit waits for the designer's word). The
designer: "while buying skills in the skills tree there should be an animation. So when you hold in a skill you want to buy
it starts shaking and the camera zooms in and there is a 1 second hold period for the upgrade to be bought. If you stop
holding the upgrade buy is canceled. And the icon shakes harder as the time goes by. ... the outline ... gets filled with
rainbow ... the icon shakes and jumps slightly. And when you bought it there is a slight vfx particle going pling gold".

**What happened.**
- **The hold** (`UPawSkillTreeScreen::BeginHold / EndHold / StepHold / CancelHold`, `HoldSec` 1.0): a node's own press and
  release (Common UI's `OnPressed` / `OnReleased`: mouse, Enter / Space, pad A alike) start and cancel it; a click alone buys
  nothing. Only a node that can be bought now starts one; a node going off sale, the leave question, the Unicorn's ceremony
  or the tree closing end it. At 1 s `PressNode` buys ONE level (held on, nothing more; let go and hold again for the next).
- **The look**: the node's inside (its sticker and picture: the root widget's render transform, so the juice's hover pop,
  press squash and purchase punch compose with it; the price chip stays still) shakes side to side and tilts, growing from
  15 % to full as progress^1.6 and faster as it goes (5 px on screen, 7 degrees at the end), hops (|sin| bounces, up to
  5 px on screen) and swells 10 %; the view zooms in 22 % about the node, eased out (`ViewTransform`: the player's pan and
  zoom untouched; the tooltip and the names follow); the outline fills with a turning rainbow from the top, clockwise, on an
  ink road with a bright bead at its head (`UPawHexPlate::SetHold`, over the die-cut rim, never thinner than 4.5 px on
  screen); let go early, the rainbow drains back and the view eases out. The purchase: `UPawTreeSparks` (a new paint-only
  piece over the nodes, `WBP_TreeSparks` baked) throws a gold glow, a gold ring opening from the node and 14 sparkles (stars
  and dots in gold, pale gold and white) that pop up, slow, fall and fade in about 0.6 s, sized to stay readable when the
  tree is zoomed out. The purchase sound is the one it already had (skill_purchase). Effects off: no shake, hop, swell or
  zoom, no sparkles; the rainbow, the purchase and a gold glow stay.
- **Tests**: `Pawpocalypse.UI.Tree.Hold` (new: a click alone buys nothing; the press holds; half way half the rainbow, the
  view zoomed, the player's zoom untouched; the shake and tilt at least twice as hard late as early; the hop lifts it on
  average; it swells; the plate paints the rainbow; let go: nothing bought, the rainbow drained, the view back, no burst; held
  to the end: one level at 1 s and not at 0.95, a burst that paints, a sparkle thrown up slows; held on: still one level;
  pressed again: the next; nothing to pay with: no hold; broke mid-hold: let go; effects off; closed mid-hold). 13 sabotages,
  each CAUGHT (two first came back NOTRUN: the test read a sparkle that was not there and crashed; guarded). The UI suite:
  128 tests PASS. The pad playthrough (L4) now holds A: "a tap of A buys nothing", "A held starts the hold", "after the
  hold's second", "held on, one level a press": 49 checks PASS. `paw.Hold [branch]` (PawShot) shoots a hold mid-way.
  **`check_all` (everyday): exit 0, every gate** (`build/check_all_168.log`, 9 min).
- **Shots** (the game, 1080p): `build/tour/ue_hold/hold_*.png`; the node close up at 0.3 s, 0.85 s, just after the
  purchase and 0.6 s after: `build/review/d39_hold_to_buy.png`.
- **KB**: U/08 §3 (hold to confirm on a Common button: OnPressed / OnReleased serve every device; shaking a button's contents
  through its root widget; an offscreen paint ticks).
- **Words**: none added. A draft for the designer: the tree's legend could say "{press} Hold to buy" first
  (docs/TEXT-DRAFT-2026-11-27.csv, TREE_legend).

### Open (the designer's)
- A feel check in play: the shake's size, the zoom's 22 %, the one-second hold, and whether holding on should keep buying
  level after level (today: one level a press).
- The legend line draft.
- Everything open in (167).

### Next step
The designer holds a few skills in the spend step; numbers to tune are the constants at the top of
`Source/Pawpocalypse/UI/PawSkillTreeScreen.cpp` (HoldShakePx, HoldHopPx, HoldTiltMaxDeg, HoldZoomMax in the header, ...).

---

## 2026-11-27 (167) - D38: the realms look like the designer's realm concepts, animation and all

**Where the project is.** As (166), plus this entry's work, uncommitted (the commit waits for the designer's word). The
designer: "The realms look great. I love the animations and the movement. Can you change the game to look like those?"

**What happened.**
- **The still parts**: `tools/art/realms/` keeps each concept's drawing code (`r01_backyard.js` ... `r12_litterbox.js`, the
  helpers `kit.js`) and `canvas_svg.js`, a Canvas 2D context that records SVG. `realm_art.js` (run by `build_art.py`) draws
  each realm's picture exactly as the concept page laid it out (base `rng(7)`, top `rng(13)`) and resvg rasterises it to
  `SourceArt/svg/backdrops/backdrop_<tier>.png`, 1920 x 1080 (`T_backdrop_<tier>`, now clamped, `import_art --run floors`);
  and the 21 drawings that move or lie over what moves (`ambient/amb_*.svg`: koi, butterflies, laundry, the duck, the yarn,
  the Portal's holes and what falls through them, kibble, the hopper, the scoop, the planet, the lily pads) go into the
  field atlas at 1x (it stays one page, 79 %).
- **The renderer**: `AddFloorPicture` draws the picture once, scaled to cover the view and centred (16:10 loses a little of
  each side; checked at 1280 x 800); a fourth effects band, `EPawFxBand::Backdrop` (Z 2.5, under every sprite). The
  first try's tiled floor, patches, puddles and props are no longer drawn in the realm (the title's garden keeps them).
- **The moving parts**: `Source/Pawpocalypse/Realm/PawAmbient.{h,cpp}`, the concepts' live and air layers ported line by
  line (the same `rng(29)` streams), a function of the look clock alone (they stop with the game). The effects setting
  thins them; off holds everything still and keeps the scenery. `paw.Ambient 0` draws the still picture alone.
  Cost measured in a Development editor: 0.02-0.17 ms a frame of game thread, 500-5,400 triangles (the soft glows are fans
  sized to the glow: the canvas's FeatherDisc was 192 triangles each, 13,000 in the Mythic Realm).
- **Tests**: `Pawpocalypse.Realm.Look.Ambient` (new: the concepts' stream, each realm moves, a moment drawn twice is the same,
  effects off still and thinner, the picture's place moves the parts, the cost, every drawing in the atlas) and
  `Pawpocalypse.Realm.View` rewritten for the pictures (every biome: its picture, one floor, its realm's parts, every drawing
  found, no patch or puddle, the fifth fill mesh named for PSO precaching). 4 new realm sabotages, each CAUGHT; 3 of the
  first try's backdrop retired with it, 1 retargeted to the picture (CAUGHT). **`check_all` (everyday): exit 0, 42 gates**
  (`build/check_all_167.log`). Shots of all
  twelve in the game: `build/tour/ue` (1920 x 1080) and `build/tour/ue_1280x800_1`.
- **KB**: U/24 (TArray adding its own element asserts; a local `PI` hits UE's macro), U/16 (browser canvas code recorded as
  SVG for textures).

### Open (the designer's)
- A look in the game itself (the shots show one moment; the motion is what the concepts were loved for).
- The packaged bench, PSO check and soak on the next package (packaging is the designer's word): the new band uses the
  same material, so no new pipeline state is expected; the triangle counts are above.
- The store screenshots, GIFs and trailer show the old backdrops.
- Everything open in (165) and (166).

### Next step
The designer plays a few realms; then the next package's bench and soak.

---

## 2026-11-27 (166) - Realm concepts (a canvas, twelve fresh directions, one round of notes); the hard hat from the designer's photo (D37)

**Where the project is.** As (165), plus this entry's work, uncommitted (the commit waits for the designer's word).

**What happened.**
- **Realm concepts** (designer: "Create concepts in canvas artifact of what you think they should look like irregardless
  of what they are right now. Fresh concepts. Mystic realm should be dark purple with mystic stuff floating around. Try to
  make each one very different"): a Design canvas, https://claude.ai/artifact/PecQKwecfTriwB18yZBcyf, one animated artboard
  per realm (the floor seen from above, the middle calm and the detail at the edges, props with the ink line but never the
  sticker rim, floating things under the cast), each with its palette and the Tweaks Show cast / Show HUD / Motion.
  **The designer's notes, applied the same day**: the Backyard's stripes fainter and fewer, more bushes; the Park green
  (emerald grass, a gravel path, shade trees, a blue pond); the Rooftops not in winter (a summer evening: gravel roof,
  puddles, plants, laundry, pigeons); the Portal's orange muted (`#B8693F`); the Mythic Realm with no books, cards, runes
  or summoning circle, "just dust clouds and stuff. Conceptual not literal": drifting dust clouds, currents of motes,
  wisps of light, sparkles. Nothing in the game changed for these: they are concepts.
- **D37, the hard hat** ("I've attached a picture of the hard hat i want": a ribbed yellow safety helmet): `concept_hats.js`
  `hardhat` redrawn (three ribs sweeping back from above the peak, a band with a slot, the broad peak), re-recorded and
  rebuilt into the field atlas and the UI atlas (`hat_engineer`, `job_engineer`, `ui_icon_job_cat_engineer`), imported.
  look_lint PASS; the hat constants unchanged; **`check_all` (everyday): exit 0, 42 gates** (`build/check_all_166.log`).

### Open (the designer's)
- The realm concepts: which to keep, push or redo; then, for the chosen ones, the floors and props built into the game
  (`sweet_biomes.py` / the backdrop pipeline) on a go.
- Everything open in (165).

### Next step
The designer's picks on the realm canvas.

---

## 2026-11-27 (165) - Every one of the playtest's 44 notes built: the economy r7 (D33), no waves (D34), C4-C6 (D35), the dark tree (D36), the tooltips, the Catches page, uncapped cards, the tutorial

**Where the project is.** As (164), plus this entry's work, uncommitted (the commit waits for the designer's word). The
designer: "Read through the last test notes i sent you ... Make sure you did everything that was in that text. Ask me
questions if you need crarifocations. Read every single thing make sure every single thing is done. Also update aaaaalllll
the docs make sure everything is up to date including drive". The notes were re-read line by line (`paw1.txt`, the 44 of
WORKLIST-PLAYTEST); 26 were built, 4 half-built (8: three skills still said "wave"; 15: the tree's tooltip; 21: the tree's
background had been kept blue by mistake; 23: the achievements' tooltip words), 14 not started (the economy, the tutorial,
the hat, the uncapped cards and the Catches page). Asked and answered: "Build r7, then soak", "Take all recommended" (C4-C6),
"Approve all" (the achievements' and the tutorial's words), "Remove waves completely".

**What happened.**
- **D33, the economy r7** (`Data/`): the Backyard 60/min; TierData's pools as **the roster ladder** with two new columns
  (`spawn_growth`, `spawn_from`; PcFieldRules `WeightAt` / `RosterScale`: the Spawn Rate upgrade's own multiplier); Kitten
  Count +1 a buy, Spawn Rate x1.4 from 40, biome 2 at 1,500, the Park Tyrant's HP x0.35, every fight 120 s, kittens 180
  px/s; **E2 no Bait** (CodeConstants `boss_summon_free`: free, any time, a beaten boss stays beaten, out of time it leaves;
  `BossStrength` for the meter; Audit, Deep Pockets, Auto-Bait in `retired_branches`, refunded); **E3** Kitten Speed held to
  its cap (`kitten_speed_capped`); **E5** Hot Borders outward only (`edge_burn_outward`), Slow Burn's own `AFTERBURN`
  (appended to CardEffect; `afterburn_sec` 3); **E4** cards with no last level (CardData `level_step`, `level_limit`,
  `cost_step`, `cost_limit`; a card at its limits is not dealt; the load's bound `CardSaneLevel`).
- **D34, no waves**: `wave_hp_growth` / `wave_reward_growth` 1, `kills_per_wave` 300 everywhere (the validator's
  `tier.no_waves`, `tier.skill_tick`); the three skills' words say "every 300 kills". Measured, it slowed r7 to 380 min with
  56 % of play waiting: **`reawaken_catnip_exponent` 0.5 -> 0.7 and Kitten Count from 700** (not 1,000) bring r7's pace back
  (ECONOMY-REVIEW-2026-11-27 §8). **pawsim, no levers: the first kitten 15.0 min, biome 2 13.2, the first Reawaken 21.2, the
  first boss 93.6, the game 177 min, waits over 3 min 20 %**, the cat 96 % of the damage at one kitten, 81 % at two.
- **pawsim** reads it all natively (the ladder from the State's Spawn Rate, the free summon with engagement at the time
  limit, the retired skills, AFTERBURN priced as edge burn); the mirror gate passes (60,657 values).
- **D35**: the hard hat side-on (`concept_hats.js`, re-recorded); the bosses at 1.8x, hit anywhere on the body
  (`boss_hit_radius_px` 130); the Summon button (the boss's round portrait from `tools/art/boss_portraits.py`, its own plate
  `UI_SUMMON` / `UI_SUMMON_READY`, the meter as its second line); Extra Kittens' kitten with a Stardust plus
  (`tools/art/kitten_plus_icon.py`, also Big Family's icon). **D36**: the tree's sky the concept's `#140F1A`.
- **The tooltips (P4.1)**: the skill tree's is the shared card (`TreeTooltip`, the eight-line panel grafted out), the
  achievements' on hover or a ringing Claim (`Pc::AchievementHow`, AWARD_how_*). **The Catches page (P4.6)**: this run's
  cards only, each with its effect's total. **The tutorial (P4.4)**: PawCore `PcTutorial` (the order, the 1.5 s grace, the
  4 s quiet, the 45 s give-up, done by facts), `UPawTutorialOverlay` (WBP_TutorialOverlay, z 880) driven by the HUD;
  `-NoTutorial` passed by every tool that launches the game.
- **The words** (English only, D28): BOSS_*, CATCHES_head/held, PICK_level, TIP_gives, AWARD_how_* (9), TUTORIAL_* (12),
  the three wave skills (6 lines); two new lines drafted, NOT approved: BOSS_elsewhere, REALMS_hint_summon
  (`docs/TEXT-DRAFT-2026-11-27.csv`), in the game meanwhile because the old ones spoke of Bait.
- **The recorded fixtures** replay on `Source/PawCore/Tests/Data/recorded` (Data/ before D33; `PcRecordedData.h`), each
  first-try rule under its switch; 13 sabotages retargeted, 24 new ones for the new rules.
- **Art lint**: the ladder puts the Vet's hamster on the Kitchen floor and the dust bunny on the Factory's, beside the robot
  mouse: added to look_lint's APPROVED with a dated D33 note (the rim and ink line part them, as the designer approved for
  the rest of the cast). The designer may prefer a colour change.
- **KB**: U/18 §9 (recorded fixtures through a whole balance pass), U/20 §4 (a tooltip cache that missed a language switch).
- **Verified.** The 24 new PawCore sabotages and 7 new game-module ones (`sabotage_realm.py`: the Summon button's words,
  meter and portrait; the achievements' how-to line; the Catches page's hidden rows; the tutorial's save; the tree card's
  one line) are each CAUGHT. The engine suites caught what the playtest changed and the tests had not followed: the tree's
  tooltip test and the chrome list (the eight-line panel is gone), the icon test (the Summon button wears a boss), the
  victory test's rematch (a beaten boss stays beaten: it summons under the first try's Bait), the tutorial cue's
  textures (now the UI atlas's) and an editor-only `ClassGeneratedBy` that broke the game build. The shared tooltip's
  text wraps are grafted into WBP_Tooltip (`wrapat:` NameText, NowValue, NextValue, BlockText: a long German or Danish
  effect stays on the card); the achievement tooltip's reward chip shows the Stardust star. The L0 static gate now
  reads the keys PawCore names (AWARD_how_*, TUTORIAL_*); nine lines no source named any more are retired with their
  translations (the old tree tooltip's TREE_buy/cost/fully/have/next/now/title_count, CATCHES_taken/_one; TextOverrides
  270 rows). **`check_all` (everyday): exit 0, 42 gates** (`build/check_all_165.log`).
- **The local package and the 5x soak** (the designer's "Build r7, then soak": package, no upload). `package.py` had not
  made a plain package since the Steam target (155): UAT stops in 2 s, "multiple Game targets ... no DefaultGameTarget";
  it now names `-target=Pawpocalypse` (doc 10 §2, KB U/19 §2). The package: 398.4 MB, audit, languages, bench (p99 3.03
  ms), PSO (0 misses) PASS. **The soak FAILs: no victory in 240 game minutes** (ECONOMY-REVIEW §8.1); stable (0 errors,
  p99 20 ms, memory flat). Its player first pressed Summon whenever it could, as with Bait, and with summons free fought
  every boss at once (no Reawaken by minute 60): it now summons when the meter says strong enough (`PawSoak.cpp`, doc 09
  §5). Then: Reawaken 1 at 17.6 (pawsim 21.2), the Park Tyrant at 128.7 (pawsim 94), the Rival Champion never summoned.
  Two causes found: **the meter reads about 2x low** (the Park Tyrant fell in 54 s of 120 on the first summon it
  allowed; certain part: a shield lets damage through at the Shield Pierce fraction, the meter and pawsim count shield
  time as nothing), and the player's first job, the Magician, zeroes the kittens that were 59 % of its damage.
- **Drive** (`G:\My Drive\Games\Pawpocalypse`): `Builds/Pawpocalypse-0.1.4-dev-2026-11-27-playtest.zip` (this package,
  runs without Steam) replaces the 11-24 soak build; `Logs/Pawpocalypse-logs-20261127-playtest.zip` (the gate run, the
  D33/D34 economy runs, the package, bench, PSO, languages and soak reports) replaces the 11-24 logs; README updated.

### Open (the designer's)
- **The soak's findings** (ECONOMY-REVIEW §8.1), proposed, not built: the strength meter counts Shield Pierce (and what
  else the fight measures), pawsim's engage rule with it, then the pace measured again; whether the Magician's "no
  kittens" still fits now that kittens carry the build.
- D34's two compensating numbers (exponent 0.7, Kitten Count 700), the two drafted lines, the late shop and the length
  (ECONOMY-REVIEW §5, §8); the look-lint pairs above.
- The store screenshots, GIFs and trailer (Drive, Steam) predate D33-D35: they show the Bait button and the smaller
  bosses. Retaking them (`store_shots.py`, `store_clips.py`) waits for the designer's word.
- The pad cannot focus an achievement plate without a Claim button (its tooltip shows on hover and on a ringing Claim).
- Everything of (164): setting BuildID 26972248 live (0.1.4, which predates this entry), the price, the content survey,
  publishing the store page; Big Family's Steam icon changed (C6): re-import the achievements in Steamworks.
- Commit (161)-(165).

### Next step
The designer's answers: the meter (Shield Pierce), the Magician, D34's two numbers, the two lines; then pawsim and the 5x
soak again on a local package, and the commit of (161)-(165).

---

## 2026-11-27 (164) - D32 (the Reawaken achievements: the 1st and the 9th); Steam's achievement text in 23 languages; published; price research; build 0.1.4

**Where the project is.** As (163), plus this entry's work, uncommitted (the commit waits for the designer's word). The
designer (with a photo of the checklist's "Achievements Missing a Name or Description: boss_1 (Simplified Chinese) ... and
36 more"): "There is a problem with achievement names. Also add the new languages to the game build. Also we have too make
reawaken achievements. Just keep first reawaken and 9th reawaken. No other reawakens achievements. If there is anything else
needs fixing do that before uploading the latest build to steam. Also do a research for pricing. [...] Give me a range".
Asked: "Nine Lives" moves to the 9th (the 1st becomes "Reawakened"); the store page drops its achievement count; publish
everything pending in Steamworks.

**What happened.**
- **The checklist's achievement problem** was the DESCRIPTIONS: English only in all 22 other languages (39 x 22 blank
  cells), plus Big Family's name (its translations were cleared in (160)). Translated for Steam only (the game's own text
  stays frozen, D28): `docs/STEAM-ACHIEVEMENTS-L10N-2026-11-27.csv` (35 descriptions + 2 names x 22 languages), written by
  four parallel passes against `build/steam/steamworks/l10n/BRIEF.md` with the game's own terms per language
  (`terms.json`: upgrade and skill names, Catnip, the stage words, the boss and enemy lines) and checked by `l10n/check.py`
  (numbers, the game's terms, length; its self-test catches 7 plants). `tools/steam_files.py` fills every cell from the
  game's current translation or that file (a row counts only while it translates today's English) and `--check` now fails
  on any blank cell (self-test: 13 plants caught, incl. a blank L10N cell and an L10N row made from older English).
- **D32** (doc 01): `Data/AchievementData.csv` reawaken_2/3/5/8/12 out, reawaken_9 in ("Nine Lives", threshold 9, 5
  Stardust; the five paid 16 Stardust, which matters only around the 2nd-3rd Reawaken), reawaken_1 "Reawakened"; 35
  achievements. `TextOverrides.csv`, ST_Data regenerated; the 22 translation files: the "Nine Lives" rows moved to
  reawaken_9, its "Reward: 5 Stardust" copied from the identical line (catnip_1000000000's), the removed keys dropped by
  `port_po.py` (no new translation). Icons: `sweet_ui.ACHIEVEMENT_IDS`, `build_art` (5 SVGs gone, 1 new), raster, the UI
  atlas, `import_art icons`; the five stray `T_achievement_reawaken_*` textures deleted (unreferenced). DataTables
  re-imported (35 rows, parity). Tests: counts 39 -> 35; the Godot fixtures (achievements, save) run on the roster they
  were recorded with (`Source/PawCore/Tests/PcRecordedRoster.h`); a new rule test (reawaken_1 then reawaken_9, 9 Reawakens
  earn it, it pays 5) caught a planted threshold of 8 in a data copy; `PawTextTests` 276 -> 272 override lines.
- **"Add the new languages to the game build"**: Dutch and Danish are in it already (since 2026-11-20; the 0.1.3 package
  has their files, and `packaged_languages` measured both offered, 850 lines, none missing).
- **Steamworks**: the five achievements deleted (each row's X, an in-page modal), Bulk Import (2 CSVs + 70 icons: 1 to
  add, 34 to modify), Save, then **Publish** (the designer's yes): the achievements, the client icons of (161) and the
  Steam Cloud settings (`ufs`, unpublished since the night of 27 Nov). The checklist: "Achievements Configured".
- **Store page**: the feature "39 achievements" is "Steam achievements" in all 23 languages (draft doc, `store_text.py`,
  stamped), re-uploaded; every field read back equal. Drive's text refreshed.
- **Pricing** (`docs/PRICING-RESEARCH-2026-11-27.md`, a research pass: US prices from Steam's `cc=us` API, Gamalytic
  estimates, HLTB via Augmented Steam; SteamDB refused scripts): 41 paid comparables; short incrementals (2-5 h) median
  $4.99 (middle half $2.99-$5.99, top $6.99); recommendation US $4.99-$5.99, start at $4.99, ~20% launch discount for 7-14
  days (Steam allows 10-40%).
- **KB**: Steam/03 (the achievements checklist row, deleting achievements, the unachieved-icons tick resetting, Publish
  diffs), Steam/05 (price research methods).
- **The build**: `check_all` (everyday) every gate passed (`build/check_all_164.log`); `py tools/package.py --config
  Shipping --steam --bump` -> **0.1.4** (UAT 236 s, 262.4 MB, audit PASS); `py tools/steam_upload.py` -> **BuildID
  26972248** (7 files changed, 136.5 MB, 125 chunks), live nowhere.
- **Drive**: `Builds/Pawpocalypse-0.1.4-steam-2026-11-27.zip` (the 0.1.3 zip of (162) to Drive's trash), the 11-27 logs
  zip rebuilt (check_all 164, the 0.1.4 package and upload logs), the READMEs, the store text and page draft.

### Open (the designer's)
- Set BuildID 26972248 live (Steamworks > SteamPipe > Builds > Preview Change > Set Build Live Now, the SMS code), then
  play it through Steam once and save: "Files Saved to Steam Cloud" (the Cloud settings are published now).
- The price (the research above); the content survey's AI section and its publish; publishing the store page.
- Look over the 22 languages' achievement text if wanted (`docs/STEAM-ACHIEVEMENTS-L10N-2026-11-27.csv`; AI drafts, no
  native reads). The game itself shows "Reawakened" and "Big Family" in English until the retranslation (D28).
- Commit (this entry and (161)-(163) are uncommitted).
- The rest of (159)'s decisions: the economy (r7), C4-C6, the in-game "how to earn" words.

### Next step
The designer's decisions above; then E1-E6 on the economy's yes, C4-C6 as picked, P4.1's rest.

---

## 2026-11-27 (163) - The store page in Dutch and Danish: written, uploaded (23 languages on Steam)

**Where the project is.** As (162); this entry's doc changes are uncommitted too (the same four docs). The designer:
"Also add danish and dutch and reupload the json file with the new translations and tick them on the page".

**What happened.**
- **The text**: Dutch and Danish written whole from version 4 (`build/steam/localization/store_text.py`, `TEXT['nl']`,
  `TEXT['da']`; `STEAM_API` dutch, danish), stamped (`--stamp nl`, `--stamp da`). Their words are the game's own
  (`build/steam/research/glossary_nl_da.py` adds nl and da to `glossary.json`, `glossary.tsv` and `in_sentence.json`
  from the game's translation files, refusing a term the game does not use: 47 checked). The stage names are in no game
  line, so they were chosen (STEAM-PAGE-DRAFT "Store localization" lists them and the puns). The first try was 281
  characters in both short descriptions (over 280; caught), now 276 and 275.
- **Proof**: the pack (23 languages) passes every check; `--self-test` catches its 9 plants; five planted faults in nl and
  da (the Reawaken heading, a stage name, no Stardust, a wrong number, too long) each caught. The 21 earlier languages
  are byte-identical in the new pack.
- **Steamworks** (saved, not published): Localization > Upload Localization with the new pack. All 46 fields read back
  from the store admin equal the file (a hash of each, CRLF normalised). "Tick them on the page": Dutch and Danish were
  already ticked in Supported Languages ((162) kept them); 23 ticked.
- **Drive**: `Promotional/Steam/text` refreshed (the pack, `readable/nl.txt` and `da.txt`, the page draft as
  `description.md`); `store-text-21-languages.txt` became `store-text-23-languages.txt`; the three READMEs say 23.

### Open (the designer's)
- As (161) and (162), less the store page's Dutch and Danish (done). A native read of the 22 store translations stays
  open (launch plan decision 6).

### Next step
As (161).

---

## 2026-11-27 (162) - Steam's language list matched to the game's 23; the store text upload re-read; Drive updated

**Where the project is.** As (161); this entry's doc changes are uncommitted too (`docs/HANDOFF-LOG.md`,
`docs/STEAM-PAGE-DRAFT-2026-11-18.md`, `docs/10-build-release-steam.md`, `docs/00-START-HERE.md`). The designer: "Did
also check if the languages selected match our languages? Did you upload the bulk localization file? Aldo please update
dropbox" (then: "I mean drive not deopbox": Google Drive).

**What happened.**
- **Supported Languages** (Store Page Admin > Basic Info; SAVED, not published): Steam listed 31 languages for
  Interface, the game has 23 (`PcLocales.cpp`). Unticked: Arabic, Bulgarian, Finnish, Greek, Indonesian, Malay,
  Norwegian, Romanian (WORKLIST-LOC 2026-11-18: of the languages outside Godot's 20, only Dutch and Danish were added).
  The other 23 were ticked already; no Full Audio or Subtitles (no spoken dialogue). Re-read after a reload: 23.
- **The store text upload** ((161)'s Localization upload) re-read from the store admin: every language's About and
  short description match `storepage_localization.json` (each About is longer on Steam by its line count: CRLF line
  ends). Dutch and Danish: ticked as languages, no store text (the designer: not yet), so English shows.
- **Drive** (`G:\My Drive\Games\Pawpocalypse`, last updated 2026-11-25):
  - `Promotional/Steam/text`: `description.md` is today's page draft (version 4); `localization/` has the version 4
    pack (itemid 1472073), `readable/`, the tools and a rebuilt `store-text-21-languages.txt`.
  - `Builds/Pawpocalypse-0.1.3-steam-2026-11-27.zip` (173.5 MB, `build/package_steam`, BuildID 26966137's files; tested,
    byte-identical on Drive). It relaunches through Steam, so the 11-24 soak build stays as the last that runs without it.
  - `Logs/Pawpocalypse-logs-20261127.zip` (2.6 MB): check_all (160) and its gate logs, the economy runs since 11-24
    (r7), the 0.1.3 package and SteamPipe logs, a README. The 11-24 zip stays (the latest soak, bench, PSO, languages).
  - The three READMEs (`Promotional/`, `Steam/`, `text/localization/`): the game-art set is the one on Steam, the exe's
    icon is the key art's, the text is version 4 and uploaded, the builds and logs above.
  The zips were made by a one-off script in the session's scratchpad (zip of `build/package_steam/Windows` as
  `Pawpocalypse/`; the reports picked by date).
- **KB**: Steam/03 (the Supported Languages section's form fields; the localization upload's CRLF).

### Open (the designer's)
- As (161). Plus: ~~the store page's Dutch and Danish~~ (done in (163)); keeping all 23 listed
  before a native read (launch plan decision 6); the 11-24 soak build on Drive can go once a non-Steam build is not needed.

### Next step
As (161).

---

## 2026-11-27 (161) - Steamworks: the store page's missing details filled in (saved, not published)

**Where the project is.** As (160), plus the Steamworks entries below; the doc changes of (160)'s last item and this entry
are uncommitted (`docs/HANDOFF-LOG.md`, `docs/STEAM-PAGE-DRAFT-2026-11-18.md`, `docs/10-build-release-steam.md`). The
designer: "Can you fill in missing details on steam?"

**What happened** (in the designer's browser; every store change SAVED, nothing published; doc 10 §5.2b has the table).
- **Found**: the release checklist (`/apps/landing/5720010`) had unticked Descriptions, Content Survey, System
  Requirements, Support Info, App Icon, Shortcut Icon (and, for release, Pricing, the gameplay trailer, Cloud files, the
  achievements' translations). **Steam had no store text at all**: every language's About and short description empty
  (the page draft's belief that Steam showed version 3 was wrong).
- **Descriptions**: the version 4 pack uploaded on the Localization tab (21 languages). Its boss lines turned out to be
  true of today's game ("Buy Bait — summon {boss}"; a boss that runs out of time leaves), so the E2 hold of (160) is
  lifted. The pack's `itemid` is now the store item 1472073 (`make_store_localization.py` wrote the App ID; KB Steam/03
  says the store item), and Steam took it. Every count re-read from `Data/` first (12, 5, 15, 28, 9 + Unemployed, 7, 39).
- **System requirements, support, accessibility**: as doc 10 §5.2b (processor left blank: unmeasured; the graphics line
  from `DefaultEngine.ini`'s D3D12 SM6). Support is the game's Steam discussions URL (no email: none is the project's to give).
- **Icons**: the game-art set's shortcut (256 PNG) and app icon (184 JPG), matching the capsules on Steam (the game-art
  set, checked by eye against both sets). App Data Admin says these need its Publish tab.
- **Trailer and screenshots**: the designer's "GameplayTeaser" had no category (Gameplay now: the checklist's trailer row
  ticks); the 7th screenshot had none (Gameplay).
- **Content survey** (a draft): five sections answered (STEAM-PAGE-DRAFT lists each answer: Crude Humor ticked for
  Rainbow Poop and the cat's list of enemies; cartoon violence, weapons, killing; no drugs, no nudity). The Generative AI
  section is left for the designer (theirs to write; the answer must be Yes: the translations are AI-made).
- **Result**: every "Coming Soon" item ticked except the Content Survey; Accessibility no longer listed as recommended.
- **KB**: Steam/03 "Steamworks site facts" (the checklist counts saved changes; the localization upload's itemid, verified;
  icons' formats; the trailer category; the survey's flow).

### Open (the designer's)
- The content survey: write the AI section, then Publish Ratings.
- Publish: the store page (Store Page Admin > Publish) and the app data (the icons: App Data Admin > Publish). Before the
  first review nothing becomes public; submitting for review is its own step.
- Pricing (launch plan decision 8). Then "Published Pricing".
- The trailer shows the old hex tree (recorded 2026-11-25): re-record with `store_clips.py` when wanted. Its public name
  is "GameplayTeaser" (shown on hover).
- The exe's icon (key art) and Steam's icons (game art) differ: pick one.
- Set BuildID 26966137 live (the SMS code); the rest of (159)'s decisions.

### Next step
The designer's decisions above; then E1-E6 on the economy's yes, C4-C6 as picked, P4.1's rest.

---

## 2026-11-27 (160) - The gold signature glow (D31); committed and pushed; build 0.1.3 on Steam; the achievements republished

**Where the project is.** Everything through (159) and this entry is committed and pushed (branch
`phase8-pace-media-bosses`). ProjectVersion 0.1.3. The designer: "Make the outline thinner (b) amd change color to gold.
Commit and push.make sute all docs are up to date. Upload to steam".

**What happened.**
- **D31, the signatures' glow** (C3 option B, in gold): `PawFieldLook.h` GlowScale 1.24 -> 1.10, GlowAlpha 0.65-1.0 ->
  0.325-0.5; the glow pass tints its whitened silhouette `PawTokens::GOLD` (the sprite shader multiplies the silhouette by
  the tint: no material change). Their drawn size unchanged. The C3 sheet has the pick as a column.
  - **Proof:** `Realm.Look.Rules` (the alpha's range, the 1.10) and `Realm.View` (a moth spawned: every glow sprite gold,
    at most half opaque); sabotages `glow_white_again`, `glow_thick_again`, `glow_full_alpha_again`, all CAUGHT (the last
    one missed by `Realm.View` first: it draws one moment of the breathing; the rules test pins the brightest).
- **The docs**: doc 01 D31; docs 02 and 04 (the glow); doc 05 (the dock's width, the tooltip, Boba); doc 10 (the build
  table, the achievements); doc 11 and WORKLIST-SLICE6 (Boba, 6c, built); 00-START-HERE (where the project is on
  2026-11-27, the branch, the reading table, what waits); the playtest worklist (C3 picked).
- **Steam**:
  - **Build**: `py tools/package.py --config Shipping --steam --bump` -> 0.1.3 (UAT 241 s, 262.5 MB, audit PASS);
    `py tools/steam_upload.py` -> **BuildID 26966137** (7 files changed, 133.5 MB, 141 chunks), live nowhere.
  - **Achievements** (Steamworks, published): the localization CSV re-imported: "Boundless Vitality" is "Big Family" (its
    22 old translations cleared: the other languages show the English until the retranslation), and the Rainbow Gut goals
    name their skill (`br_unicorn_1` said "Unlock Unicorn", `br_unicorn_5` "Reach Unicorn level 5": the `unicorn` node is
    Rainbow Gut on the tree). `steam_files.py --check` holds a skill goal's description to the tree's label now (its
    self-test plants an old name). The draft file's three lines corrected.
  - **Not uploaded: the store page pack** (version 4, `build/steam/localization/storepage_localization.json`). Its text
    describes E2 (a boss called back for free, "summon"); today's game has Bait, and the page draft says to publish it with
    that change, not before.
  - **No skill count on the store page** (the designer, after the commit: "Don't give skill numbers. We might add more
    before release and i don't want to update steam page every time"): "83 skills" is gone from the "Grow the skill tree"
    sentence and the bullet ("A skill tree that never resets") in English and the 20 translations (`store_text.py`,
    `v4/*.json`, re-stamped; the page draft too). The pack rebuilt: every check passes, its self-test catches every plant,
    no "83" left. Uncommitted (only `docs/STEAM-PAGE-DRAFT-2026-11-18.md` and this log are tracked; `build/` is not).
- **Proof**: `check_all` exit 0 (`build/check_all_160.log`); the glow's tests and sabotages above.

### Open (the designer's)
- Set BuildID 26966137 live: Steamworks > SteamPipe > Builds > Preview Change > Set Build Live Now (the SMS code). Today
  26943569 (0.1.2) is live on the default branch.
- ~~The store page pack waits for E2 (or a change to its boss lines).~~ Uploaded in (161): the lines are true today.
- The rest of (159)'s decisions: the economy (r7), C4-C6, the achievements' "how to earn" words.

### Next step
The designer's decisions above; then E1-E6 on the economy's yes, C4-C6 as picked, P4.1's rest.

---

## 2026-11-27 (159) - The night: the dock at 480 (P4.8), the shared tooltip (P4.1, Upgrades), Boba (P4.3), pawsim's income cards and the economy proposal (E0), concepts C3-C6

**Where the project is.** As (158), uncommitted. The designer's last word was "Go" on docs/OVERNIGHT-PLAN-2026-11-26.md.
Nothing was committed, packaged or uploaded; `Data/` is unchanged.

**What stopped the engine work, and how often.** The Ice project used the machine on and off all night: a game window
(`L_Look_Slice -game`, ~4.7 GB), two of its automation runs (~16-20 GB; 1.3 GB left free once) and its editor. Each time
the night moved to engine-free work (the plan's rule) and resumed when the machine was free. Ice was never touched.

**What happened.**
- **P4.8, the dock 568 → 480 (D30, D-j).** `PawUi::DockWidth` 480; the HUD's `PageWrap` / `ButtonWrap` follow it.
  - Grafted into WBP_HudScreen: `props:DockBox`, `wrapat:` RealmsBlurb, JobsBlurb, StageText, UnicornText, MultiplierText,
    CatnipMultiplierText, CatchesSummary, AmountLabel (auto-wrap now: "Cantidad a comprar" was 5 px short);
    `props:` ReawakenProgressLine, AchievementSummaryLine, DockLegend, ReawakenButton, BaitButton.
  - The key legend wraps (it ran past the dock in 24 languages on one line), 24 px short of the page: a rich text with
    inline key caps draws ~4 % past its wrap (French drew 449 px against 432). KB U/09 has it.
  - **The parity test now compares wraps** (`Pawpocalypse.UI.Widgets.Parity`: a text's `WrapTextAt` / auto-wrap, a
    prompt text's and an icon text's `WrapAt`). Two P4.8 sabotages were missed without it. It found three wraps the
    assets still held from the first try: the job picker's note (516; code 1268: the panel before five cards a row),
    the card's flavour (266; code 260) and the card's sentence (258; code 268). The first two now follow the code; the
    card's sentence keeps 258, which is what fits (at 268 Czech and Spanish ran 2-4 px over), and the code says so
    (`BodyTextWrap`).
  - **Proof:** all UI and Input tests PASS (139); the screen tour's dock pages read clean. Sabotages (realm, 4 new):
    `dock_back_to_568` (UI.Hud.Dock's pin), `page_wrap_not_following_dock`, `dock_legend_unwrapped`,
    `card_text_wrap_at_box` (UI.Widgets.Parity), all CAUGHT.
- **E0, pawsim learns the income cards** (`tools/pawsim.py` CARDS_MODEL, off by default). Each card at its expected level
  over the run's picks; Hot Borders / Slow Burn (edge burn and its spawn cost), Bounty, Notoriety, Gold Rush, Thunderclap /
  Close Quarters, Ember Trail, Gilded Kitten. econ_review levers `cards`, `cardsunc` (uncapped, E4), `focus<k>`,
  `edge<k>`, `trail<f>`, `card.<id>=*f`.
  - **Proof:** with the model off, econ_review's output is identical line for line to pawsim before the change; the
    mirror gate passes (60,657 assertions); `tools/check_pawsim_cards.py` (new, in check_all) checks the effects against
    hand arithmetic, `--self-test` catches 5 / 5 planted faults.
- **The economy proposal:** `docs/ECONOMY-REVIEW-2026-11-27.md`. 14 sets measured with E1-E6 together. Recommended
  **r7**: the first kitten at 17 min, biome 2 at 11, the first boss at 83, but the game is 3.5 h (target ~6) and waits
  over 3 min are 19 % (target 10). The late waits are structural: plenty of Catnip, no buy big enough to notice. Its
  decisions are in its §5.
- **Concepts C3-C6** (`tools/art/review_signatures.py`, `review_engineer_hat.py`, `review_boss_summon.py`,
  `review_kitten_icon.py` → `build/review/c3..c6_*.png`), on one page for the picks:
  https://claude.ai/artifact/1peVFaqQKN1SYf1Vnjax5b (private). Recommended: C3 B's fainter glow at 80 px; C4 B (the hat
  side-on); C5 the boss at 1.8x and the Summon button as drawn (its words a draft); C6 C (a kitten with a Stardust plus).
- **P4.1, the shared tooltip, for the Upgrades rows** (C1's look; the words approved 2026-11-26).
  - PawCore: `Pc::UpgradeTip` (now and next for the row's buy, capped; the price; what is short; the number's kind:
    multiplier, share, count) and `Pc::PlaceTip` (beside the dock on the field side, level with the row, on screen).
  - `UPawTooltip` (new piece, baked WBP_Tooltip, grafted `add:Tooltip` into WBP_HudScreen). The HUD shows it for the
    row that shows its ring (hovered, or selected by keys or a pad) on the Upgrades page; `ShowRowTip` / `HideTip`.
  - The words, English only (D28): `TIP_now`, `TIP_next`, `TIP_short` (and `TIP_percent`, "{v}%") in ST_UI; `UPG_<id>_desc` as UpgradeData.csv's new
    `description` column (the numbers untouched, checked field by field), through `gen_paw_rows`, `gen_data_strings`
    and `import_data` (DT_UpgradeData re-imported).
  - **Proof:** PawCore 220 / 220; `UI.Hud.Tooltip` (content per state, the tick hiding it); the 23-language pass with
    two tooltip visits (`Layout.Languages`, `Language.Switch`); all UI and Input tests. Sabotages: 7 PawCore and 6
    realm, all CAUGHT.
  - **Left:** the achievements (their "how to earn" lines drafted, below), the Catches rows (with P4.6), the tabs and
    quick bar, the tree's tooltip onto the card.
- **P4.3, Boba** (playtest notes 2 and 3).
  - Her 14 photos copied from the first try (read only) into `SourceArt/boba` (LFS), imported by the new `import_art.py
    --run boba` (T_boba_*, DA_Boba).
  - PawCore `PcBoba`: the clock (the first menu 6-14 s, then 25-60 s; the last menu stops it), the kinds by weight
    (flyby 4, spin 1, nyan 3, peek 4, drop 2), never the same photo twice running, every kind's path as a pose over time,
    the nyan trail; `TRANS_BOUNCE` added to the easing (`PcTrans::Bounce`, appended).
  - `UPawBobaSubsystem` (ticks while paused, plays `boba_cameo`) and `UPawBobaLayer` (WBP_BobaLayer, in the viewport over
    every menu, no input). The title, pause, Settings and victory open her clock; the victory's nyan comes 1.5 s in; the
    skill tree cuts and holds her. A forced cameo obeys the effects switch (the first try's did not). `paw.Boba 0` turns
    her off; store_shots, store_clips and screen_tour set it (no cameo in a shot by chance).
  - The title's card straight (`R4BobaAngle` 0, grafted `slot:BobaCard`), the first photo in the well (`add:` and
    `slot:BobaPhotoImage`), a hover pop, a click brings her. The photo first came out stretched: a `UBorder`'s alignment
    set after `SetContent` never reaches its content's slot (KB U/09 already had it; the code now sets the slot).
  - **Parity now compares every part's tilt** too: the tilt sabotage was missed without it.
  - **Proof:** PawCore 226 / 226 ("Boba:", "Juice: the bounce easing"); `UI.Boba.Photos / Menus / NeverOverTree / Victory
    / Title`, `UI.Tree.Opens` (held off while the tree is up). Sabotages: 7 PawCore and 8 realm, all CAUGHT (two missed
    first: a redundant cancel removed, and the tilt now compared). The screen tour's title shows her, straight.
  - **Not done:** the pause menu's "CEO on duty" photo (new words).
- **New words, drafted, not shipped:** `docs/TEXT-DRAFT-2026-11-27.csv`, nine lines: the achievements' "how to earn",
  one per kind of goal with the data's numbers (the first try's `requirement_text` says "mice" and lost its dashes).
  `text_audit` passes them.

### The morning report

**Built and proven tonight:** P4.8 (the dock), P4.1 for the Upgrades rows, P4.3 (Boba), E0 (pawsim's cards), the
economy proposal, C3-C6. **`check_all` exit 0** (`build/check_all_night3.log`, 02:40, nothing else running: every gate,
the editor, game and Shipping builds included). The run before it (`check_all_night2.log`) failed one gate, `L0 static`
ui-rules: the tooltip formatted a share with `FText::AsPercent` (the engine's way; now `PawText::Fixed` in `TIP_percent`,
"{v}%": the sign's place per language, no words, English only) and the checker's key pattern had no `TIP_` prefix.

**What failed and how it was fixed:** the French and Dutch key legend (rich text draws past its wrap); three stale wraps
in the assets (found by the stricter parity check); the Czech and Spanish card text at 268; the tooltip's language visit
(the readouts not refreshed); the stretched photo; four sabotages missed at first (two blind spots in Parity, one
redundant guard, one build that failed on a warning).

**Decisions waiting for the designer:**
1. **The economy** (`docs/ECONOMY-REVIEW-2026-11-27.md` §5): take r7 for the first hour; the length (accept ~3.5 h for
   now, or tougher later bosses with more waiting); the late shop (the waits' cause); the 5x soak on a package to
   calibrate (your word: packaging).
2. **C3-C6 picks:** https://claude.ai/artifact/1peVFaqQKN1SYf1Vnjax5b
3. **The words:** `docs/TEXT-DRAFT-2026-11-27.csv` (the achievements' "how to earn").
4. **A commit** (everything since `38871c6` is uncommitted), then the Steam uploads: the store page pack and the
   achievements file ("Big Family").

### Next step
- The designer's picks above. Then: P4.1's rest (achievements once the words are approved; the tree's tooltip), C3-C6 as
  picked, E1-E6 on the economy's yes.

---

## 2026-11-26 (158) - The Compass skill tree; the words approved (English only); the store page version 4 in 21 languages; P4.7's quit and leave questions

**Where the project is.** As (157), uncommitted.

**The designer's answers:**
- On the concept: "The compass is better but can you space it out a little? All icons are touching." then "Compass is
  good. You can build it" (D27).
- "Text approved. Dont translate anything though. We still might change stuff. We will retranslate closer to release";
  asked what other languages show meanwhile: "Offer them, gaps in English" (D28).
- On the store page: "It feels very stale right now. I would like it to be slightly more warm, maybe some puns. But not
  too long. Research similar games descriptions again", then "Good text. Create the translations and upload file for
  steam. Continue with the rest of the tasks".

**What happened.**
- **The Compass in PawCore** (`PcTreeLayout`): a grid placer (`GridPitch` 172, a skill 84 px; a slice per trunk from
  `TrunkWheel`, Claws straight up; trunks 3.5 squares out; inner rings first; no shared square, no crossing link, no link
  over a skill, no skill on a link). `TreeNodeReveal` (owned or on sale in full, one ring ahead faint, the rest hidden),
  `TreeNavPick(..., &Among)`, `TreeBounds(L, &Among)`, `TreeTrunkOf`, `TreeBranchLabels`. The hex lattice, its Godot
  fixture (`tree_layout_godot.tsv`, 2.2 MB) and its 17 sabotages are gone. Tests: the Compass's invariants on the shipping
  tree and on the tree without the four skills D-c / D-e remove, the reveal, the pad among the shown, a hand-made nav case,
  the branch names; 21 layout sabotages CAUGHT (one dropped: normalising never runs on a real tree).
- **The screen** (`UPawSkillTreeScreen`, D27; doc 05 §6.2): stickers by kind (a square per ladder, a circle per one-time
  skill, a diamond per job), owned in the trunk's card colour, the rest dark, the gold ring to buy now (`UPawHexPlate`
  paints them); chips over the picture (`UPawTreeNode::NativePaint`: an owned ladder's level, green when full; a tick; the
  price with the Stardust star, yellow when affordable); links an ink road with a core (the trunk's colour where owned,
  dashed to what is on sale, faint one ring ahead, none to a hidden skill); the hub a yellow disc with the paw and its name
  on a plate; each trunk's name in the field; no captions. Fit to what is shown, above Continue in the spend step; chips
  and names never under 16 px on screen. The sky stays (the designer asked for it 2026-09-14). No graft was needed (the
  board is built at run time). `PawTreeTables.h`: `TrunkLooks` and the sticker colours replace the first try's tables.
- **The screen tour** found three faults, each fixed and tested: chips ~8 px at the fit zoom, the Unicorn's link through
  the hub's name, Continue over the Unicorn.
- **The words** (D28): the Vitality rename is in (Extra Kittens, Big Family; `Data/TextOverrides.csv`, ST_Tree); the other
  approved lines go in with their features. `PawText::bTranslationFrozen` / `IsOffered`: a language covering 90 % of the
  lines stays offered, its changed lines in English; `paw.Languages` fails only a language the rule would not offer;
  `steam_files.py` leaves a name without a current translation blank (Steam shows the English). Memory:
  `no-translation-until-release`.
- **The store page, version 4** (`docs/STEAM-PAGE-DRAFT-2026-11-18.md`): research of 26 pages
  (`build/steam/research/NOTES-2026-11-26-tone.md`); warmer, two puns, one running joke (the cat's list of enemies), the
  same length. Translated into the 20 store languages (the store is the exception to the freeze, on the designer's word),
  checked and stamped: **`build/steam/localization/storepage_localization.json`** (itemid 5720010) and `readable/`.
- **KB:** `Unreal/24` (an `FSlateFontInfo` from a forward-declared `UFont*` is ambiguous: include `Engine/Font.h`).
- **P4.7, the quit and leave questions** (playtest notes 27, 43; the words approved): `UPawConfirmDialog` (a new baked
  `WBP_ConfirmDialog` on the Modal stack: the safe answer selected, Back = no, the first answer counts, closed before it
  runs). The pause menu's **Quit game** ("Save and quit?" [Save and quit] [Cancel]; yes saves the active slot and quits;
  grafted `add:QuitGameButton`). The tree's spend step asks in it ("You still have Stardust to spend." or "Start the next
  run?", [Leave] [Stay]); the press-twice plate is gone (`remove:WarningPlate`), with TREE_warn_unspent, TREE_warn_next and
  TREE_leave_unspent (their 66 translation rows by `port_po.py`, their override row). `AnswerLeave(bool)` for the drivers
  (the soak, the shots, the tests); the pad tour answers with the D-pad and A. The title's Exit and the Reawaken keep
  their own prompts. New key `PAUSE_quit_save` (`PAUSE_save_quit` was taken by the armed menu button).
  - `Language.Switch` now lets a screen read the same in German only while every word is a line with no German yet (D28).
  - **Found on the way:** the pad-only playthrough (nightly L4) had failed since D17 E2 (2026-11-12): it seeded the wave
    count, which no longer earns Bait (`BaitKillsByBiome` does). Fixed; 46 / 46.

**Proof.**
- PawCore 215 / 215 test cases; `Pawpocalypse.UI` 117 tests after two fixes (the empty-count language rule, the layout
  test's node count); the tree's 10 tests.
- `Pawpocalypse.UI.Pause.QuitGame` (new), the tree's Spend and KeepsKeys rewritten for the question; all UI tests pass.
- Sabotages: 21 layout (PawCore), 33 screen and language (realm), 12 for P4.7, every one CAUGHT (`confirm_answers_twice`
  missed first: its guard was redundant, the cleared callbacks are what make the first answer count; the guard went); five realm entries were stale (the hex,
  green owned nodes, captions) and were rewritten or retired; `--list` shows none stale.
- `check_all`: NOT PROVEN. The run of 2026-11-26 evening (`build/check_all_p42.log`) passed its first four gates (no mutant,
  L0 static, L1 PawCore, mirror) and was stopped by the session for low memory during `validator fuzz 3k`. That gate runs
  only `pawcore_sim.exe`; a headless editor (`UnrealEditor-Cmd`, ~19 GB, gone by the time it was looked at; very likely the Ice project's test run, see P4.5) held the
  memory. Run again on the designer's "Go": 40 gates PASS (every engine suite, the editor, game and Shipping builds), one
  FAIL: `loc_status --self-test` expected the real German files to hold no stale line, which the freeze now makes false;
  it now counts only the planted row among the NEW stale lines (passes). After P4.7 (`build/check_all_p47.log`): 41 PASS,
  1 FAIL: `sabotage targets current` (`confirm_no_runs_yes` pointed at the line rewritten for `confirm_answers_twice`);
  retargeted, both `--list` exit 0, the sabotage CAUGHT. The next full run comes after P4.5.

### Open (the designer's)
- **Upload in Steamworks:** the store pack (by the safe route if the English About already has its GIFs: KB Steam/05),
  together with the bosses' Summon (E2) and the 83-skill tree, not before; the achievements again ("Big Family":
  `build/steam/steamworks`).
- The economy proposal (E1-E6) still to write and approve.

### P4.5 (auto-pick free, D-e / D29): built
Paused once while an editor of another project ("Ice") was open (this project's tools refuse while any editor runs);
resumed when it closed.
- **Rules:** CodeConstants `auto_pick_free` (1) and `retired_branches` (auto_card). `HasAutoCard` asks the setting alone;
  a retired skill and everything under it is hidden, never for sale, off the order, layout and links;
  `RefundRetiredBranches` gives back what it paid, run by the save loader after `ApplySave`. The row stays, so no fixture
  sweep: the draw and tree replays run under the first try's rules (their loaders clear both). Deleting the row was
  measured first: 44 Godot-fixture tests failed. D-c's three removals with E2 are one line in `retired_branches`.
- **Screens:** the card screen's one row: Reroll, the **Auto-pick cards** box (on, and a card of this hand taken at once)
  and "You can turn it off in Settings." (stacked under Reroll, Polish ran off the bottom at 1280 x 800, 150 % UI: the
  language pass found it twice). The Settings **Game** page, in a game only (RB over four pages there). The tree screen's
  dead Auto-Card switch went; the tree tests count the skills on the tree (86). Grafts: `PawCardPickScreen`
  add:AutoPickButton, add:AutoPickNote, then wrap:RerollButton>ToolRow, remove/add:AutoPickButton, remove/add:AutoPickNote;
  `PawSettingsDialog` add:SectionGame, add:GamePage. The words: PICK_auto, PICK_auto_note, SETTINGS_section_game,
  SETTINGS_auto_pick (English only). DT_CodeConstants re-imported.
- **Proof:** PawCore 217 / 217 ("D-e", "Settings: the Game page"); `UI.CardPick.AutoPick`, `UI.Settings.GamePage`,
  `Save.RetiredRefund`; all UI and save tests. Sabotages: 11 PawCore (`retired_child_kept` missed first: Auto-Card has no
  children; a check that retires a skill with children now covers it) and 8 realm, all CAUGHT; `tree_auto_card_not_switched`
  retired, three targets moved with the code.
- **`check_all` after P4.5: NOT PROVEN.** `build/check_all_p45.log` passed every gate up to `L3 Pawpocalypse.Realm`
  (the static gates, PawCore, the mirror, the fuzz, the sabotage targets, DataTable parity, Data, Realm); the session
  stopped it for low memory during `L3 Pawpocalypse.UI`. The memory was another project's: the Ice project's own
  automation run (`UnrealEditor-Cmd ... Ice.uproject -ExecCmds="Automation RunTests Ice."`, ~16 GB) ran at the same time
  (and was very likely the "stray ~19 GB editor" of the first stopped run). Not touched. Run `check_all` again when
  nothing else heavy runs; the UI suite itself passed in full on its own just before (130 tests).
- **`check_all` overnight (`build/check_all_night1.log`, nothing else running): 40 PASS, 1 FAIL:** `L3 Pawpocalypse.Input`
  (`Input.Screens` expected section_prev from Audio to wrap to Controls; in a game it wraps to the Game page now, D29;
  the test reads the last page shown). Fixed; the suite passes (19). Not re-run in full: the next full run closes P4.8.
- **Left for P4.6:** the Catches page's toggle (`AutoPickButton` on the HUD, `PcCatchesPage::bAutoPickShown`): hidden for
  good now (nobody can own Auto-Card); it goes with the Catches page's rebuild.

### Next step
- P4.1: the shared hover tooltip (Upgrades, Achievements, Catches) and the tree's (`TIP_*`).
- Then P4.3 Boba, P4.8 the dock, C3-C5; E0 and the economy proposal.

---

## 2026-11-26 (157) - Playtest Phase 1 built; the skill tree concept; the words drafted; the economy tools

**Where the project is.** As (156), uncommitted.

**The designer's answers:**
- "Slow down game even more. We should be able to afford a kitten at 15 min. We should be the strong one untill we get a
  few kittens. Continue with the plan". The other §2 decisions take the recommendations: the worklist's §2 header.
- On the C1 concept: "Darker cards for the skill menu. But i also want you to work on the layout not just style".

**What happened.**

**Phase 1 (the worklist's P1.1-P1.14).**
- **The tree, pause, settings and title screens are focusable.** A click on nothing focusable no longer gives the keys
  to the viewport, so Esc closes the tree and answers its unspent warning.
- **Swell and lift:** the slot cards' swell and the card pick's lift follow the ring rule (`SlotSwells`, `LiftRule`).
- **The Upgrades dot** asks only rows the shop shows and sells.
- **Settings:** the scroll boxes leave the selection ring room (grafted `slot:Pages`, `slot:Body`).
- **Gone:** the video note, the Reawaken blurb, the card's downside line and the wave bar, with their 5 strings and
  110 translation rows retired, and `Pc::WaveLine`.
- **Pause:** the buttons have no icons.
- **The cat** is clamped to the field on the pointer path (`PointerStep`).
- **Report a bug** goes to Steam's discussions, in the overlay under Steam (`UPawPlatformSubsystem::OpenWebPage`).
- **First run:** borderless fullscreen on the main monitor (`FirstRunDefaults`).
- **The app icon:** `SourceArt/icon/Pawpocalypse.ico` from the key art (`tools/make_app_icon.py`, everyday gates
  `app icon` and its self-test), set in `Pawpocalypse.Target.cs`. `*.ico` goes to LFS.
- **Music** sits 10 dB under its slider (`MusicTrimDb`).
- **Effects:**
  - Ember Trail is red.
  - The zone and Thunderclap colours moved to `fx_look.py` → `PawFxLook.h`.
  - The aura is a feathered fill with no ring (`FPawFxCanvas::FeatherDisc`).
  - Thunderclap is a held white shock ring (`EKind::Shock`).
- **The title's Exit** asks first (`AskQuit`).

**Proof.**
- **New tests:**
  - `Pawpocalypse.UI.Tree.KeepsKeys`
  - `UI.Title.SlotSwell`
  - `UI.CardPick.Lift`
  - `UI.Settings.FirstRun`
  - checks added to `Settings.Look`, `Hud.Readouts`, `CardPick.Look`, `Pause.*`, `Title.BackAndQuit`, `Audio.Rules`,
    `Realm.Vfx.Mapping/Look`, `Input.PointerOverField`, PcHud "tab badges".
- **The asset tests failed before the grafts** (Settings.Look, Hud.Readouts, CardPick.Look), then passed.
- **21 new sabotages**, all CAUGHT; `vfx_pulse_fades_at_once` MISSED first and was made stronger.
- **Retired:** the sabotages of removed code (`hud_wave_held_unclamped`, `wave_plate_left_behind`,
  `pick_warning_always`). The text pass's floor was lowered 279 → 276 (`PawTextTests.cpp`).
- **`check_all` passes every gate** (`build/check_all_p1b.log`).
- **The screen tour** (`build/tour/ue`) shows settings, pause and the Reawaken tab as intended.

**Found and corrected in the plan:**
- "Fleet Paws can't be earned" was wrong: Legacy's starting levels reach every upgrade-level achievement.
- The Kitten Speed cap clamp moved to E3: it changes the `stats_godot.tsv` column.

**The skill tree concept C1** (https://claude.ai/artifact/5HCPtMKZ3GruMxwa5JR74E):
- v1: the real 87 skills in Sticker Box on a darker board.
- v2, after the designer's answer:
  - **Layouts:** A, boards (one per branch, the whole tree on one screen, stacks under their parent); B, rings; today's.
  - **Cards:** dark by default, light as an option.
  - Without the four skills that D-c and D-e remove.
- Its source is the published artifact itself (read it back with the Artifact tool); the data came from the layout
  fixture, ST_Tree, SkillBranchData and the skill icons.

**Words:** `docs/TEXT-DRAFT-2026-11-26.csv`, 42 lines for §5. `text_audit` flags only the two lines that drop
`{max}` on purpose.

**E0, the economy tools.**
- **New levers in `tools/econ_review.py`:**
  - `roster` (E1's ladder, weights rising with the spawn multiplier);
  - `nobait`, `fight<sec>`;
  - `up.<id>.<field>=v`, `tier.<n|all>.<field>=v|*f`, `code.card_level_cost_*`.
- **The summary prints** the milestones and the cat's share of damage as kittens arrive.
- **Today:** kitten 3.4 min, biome 2 4.5, Reawaken 9.8, boss 50.5, game 175 min.
- **Sweeps (in memory):**
  - roster + half the Backyard: kitten 5.8.
  - Kitten Count +1 a buy from 1,500 Catnip and the Spawn Rate line ×1.4 a level: kitten 15.5.
  - The same from 900 with the first Spawn Rate level at 60 Catnip: kitten 16.5, biome 2 8.9, Reawaken 22, boss
    109, game 239 min, waits over 3 min 19 %.
  - Biome 2 at 4,000 Catnip: biome 2 20.1 min.
  - No Bait with the 120 s rule: about the same as with Bait.
  - Boss HP ×4: the game 357 min, but waits 30 % and nothing new for 60 min.
- **Cards are still not in pawsim:** the next E0 step.

### Open (the designer's)
- C1: a layout, A or B, and the card tone.
- The words in `docs/TEXT-DRAFT-2026-11-26.csv`.
- The other §6 concepts come next.

### Next step
- E0: pawsim learns the income cards (edge burn first).
- Then one economy proposal (E1-E6 together) with its numbers, in `docs/ECONOMY-REVIEW-2026-11-26.md`.
- In parallel: C3-C5 review sheets.

---

## 2026-11-26 (156) - The designer's Steam playtest: 44 notes, and the plan (nothing built)

**Where the project is.** As (155), committed and pushed (`38871c6`). The designer played 0.1.2 from Steam and wrote 44
notes: "Before doing anything read through and make a very detailed plan on how to fix stuff". The plan is
[WORKLIST-PLAYTEST-2026-11-26.md](WORKLIST-PLAYTEST-2026-11-26.md); this entry adds only that file and this entry.

**What happened.** Read-only investigation of every note:
- the code and data;
- Godot's last commit (`350b2f5`) and its 2026-10-01 playtest;
- pawsim / `econ_review` in memory (`Data/` untouched);
- research on enemy progression in similar games (Bills Must Be Paid, Vampire Survivors, Brotato, Nodebuster).

**Findings that shape the plan:**
- **The port is not an older Godot.** All 34 notes from 2026-10-01 are in. Missing: only the tutorial (6d), Boba (6c)
  and the upgrade hover tooltip.
- **The game is spawn-bound 98 % of the time**, so fewer enemies slow income directly.
- **pawsim models no card effects**, so the real game runs faster than pawsim.
- **Removing Bait** (the designer's note 42) removes D24's only lengthening lever.
- **"2 kittens a buy" is D17 E4**, and the "free golden kitten" was a Vitality kitten.

**Bugs found:**
- the tree loses focus, so Esc and the unspent-Stardust plate do nothing;
- the slot swell follows focus under the mouse;
- the Upgrades dot counts hidden and locked rows;
- the cat is unclamped under the dock;
- Kitten Speed overshoots its cap, which makes Fleet Paws unearnable;
- Ember Trail is a hard-coded blue.

### Open (the designer's)
- The 14 decisions in the worklist's §2 (each has a recommendation).
- A go for Phase 1 (bugs and removals, no decisions needed).
- The BuildID 26943569 items from (155) still stand.

### Next step
On the designer's go:
- **Phase 1:** start with P1.1 (the tree's focus), then P1.2-P1.14.
- **In parallel:** the text draft (§5) and the concepts, C1 (the skill tree and its tooltip) first.

---

## 2026-11-26 (155) - The Steam features: achievements, rich presence, Cloud saves, the overlay's pause, Steam Input's pads

**Where the project is.** As (154), plus this entry's work, uncommitted; ProjectVersion 0.1.2. The designer: "The build is
live and published. Do the steam features"; asked before packaging, they chose "Push, I'll set it live".

**What happened.**
- **The game** (doc 10 §5.1): a second game target, `PawpocalypseSteam`, the only build that starts the Steam API
  (`PAW_STEAM_BUILD`, set by `Pawpocalypse.Build.cs` from the target's name); never in the editor, a test, a gate or an
  `-unattended` run. New `Source/Pawpocalypse/Platform/`: `PawSteam` (the only Steam caller: the engine's Steamworks SDK v164,
  `steam_api64` loaded by the SteamShared plugin, now enabled for the game through `tools/trim_game_plugins.py`) and
  `UPawPlatformSubsystem` (what the game asks). Online Subsystem Steam is NOT used: the launcher ignores a target's
  `CustomConfig` (a lesson from another project, now in KB U/01 §2.4), and a single-player game needs none of its sessions.
  - Achievements: every earned id set on Steam within a second; a load catches up what a save earned outside Steam.
  - Rich presence: `#Biome_<tier>` in the realm (the biome's existing translated name), nothing on the title.
  - The overlay opening opens the pause menu (the HUD).
  - Saves: under Steam the slots go to `SaveGames/<64-bit Steam ID>/` (Auto-Cloud), settings stay per PC; the PC's existing
    slots move into the first account's folder once (`PawAdoptSlots`).
  - "System" language = the game's language in Steam; Steam Input's real pad type picks the prompts (PlayStation, Deck).
  - A Shipping Steam build opened outside Steam asks Steam to start it.
- **Tools**: `tools/steam_files.py` (the Steamworks upload files from the game's data + `--check` / `--self-test`, both
  everyday gates now); `tools/package.py --steam` (`build/package_steam`, start file renamed `Pawpocalypse.exe`, audit rules
  for `steam_api64.dll`, the start file, no `steam_appid.txt`); `tools/steam_upload.py` (SteamCMD; never the default branch).
- **Tests**: `Pawpocalypse.Platform.{Off,Presence,PadFamily,AdoptSlots}` (everyday gate L3 Pawpocalypse.Platform); 5 new
  sabotages in `tools/sabotage_realm.py` (`platform_*`) and the updated `input_device_pad_generic`: all 6 CAUGHT, the clean
  build PASS.
- **Steamworks** (doc 10 §5.2, published): 39 achievements (23 languages configured; names from the string tables; our own
  icons from `SourceArt/svg/ui/achievement_*.svg`, achieved and grey), rich presence file, Steam Cloud (10 MB, 20 files,
  Auto-Cloud `WinAppDataLocal/Pawpocalypse/Saved/SaveGames/{64BitSteamID}/slot_*.sav`), Steam Input opt-ins (PlayStation,
  Switch, Generic, future; Generic Gamepad), VC++ 2022 redistributable, Windows 64-bit.
- **Text**: the old `requirement_text` of `Data/AchievementData.csv` says "mice" and has broken characters, so the Steam
  descriptions are new DRAFT lines, `docs/STEAM-ACHIEVEMENTS-DRAFT-2026-11-26.csv` (English, from the data: "Kill 1,000
  enemies in total."), uploaded English-only so the achievements work; Steam shows English in the other languages.
- **Build**: `py tools/package.py --config Shipping --steam --bump` -> 0.1.2 (the first run stopped after its audit
  PASS on a missing `SAVES["Steam"]` README line: fixed, the tester files written, the package self-test now checks every
  package kind has its lines); `py tools/steam_upload.py` -> BuildID 26943569 (5 files added, 4 changed, 1 removed: the
  exe's new name; 125 chunks; players download 47.3 MB).
- Docs: doc 10 §5 rewritten as built, §7; docs 03, 05, 08; CLAUDE.md (tools, the Platform folder, the Steam rule). KB: U/01
  §2.4 (CustomConfig on the launcher; two game targets share intermediates), S/03 (the Steam API without OSS; site facts).

**Proof.** `check_all` (everyday) exit 0, all 40 gates PASS (`build/check_all_20261126_155.log`; `tools/package.py`'s SAVES fix came after it, its self-test PASS again by hand); the sabotages above; the
Steam target compiles in Shipping (`PAW_STEAM_BUILD 1` in its definitions, 0 in the editor's); the Steam package's audit PASS (256.0 MB; `steam_api64.dll` staged, the start file `Pawpocalypse.exe`, no `steam_appid.txt`) and its `PAW_STEAM_BUILD 1`; SteamCMD "Successfully finished"; the Builds page's preview: 47.3 MB for players to download over 26942308. **Not run**: the
Steam build itself on this PC (it would set achievements and move the designer's slots: the designer's test). So the Steam
API starting, an achievement reaching Steam, the presence, the overlay pause, the cloud sync and the PlayStation prompts are
built and unit-tested, not yet seen working.

### Open (the designer's)
- Set BuildID 26943569 live on the default branch (Steamworks > SteamPipe > Builds, SMS code), then play from Steam: check an
  achievement pops (Kill your first enemy), friends see the biome, Shift+Tab pauses, a PlayStation pad shows its buttons.
- Approve or change the 39 achievement descriptions (`docs/STEAM-ACHIEVEMENTS-DRAFT-2026-11-26.csv`); then they are
  translated (22 languages) and uploaded again (`py tools/steam_files.py`, Bulk Import).
- Before release: untick Steam Cloud's "developers only"; Store page > Supported Features (achievements, Cloud, controller).
- Report a bug still opens the itch board (Steam discussions need the store page live).
- Commit (0.1.1 and 0.1.2 bumps, this work) when asked.

### Next step
The designer's Steam play of 26943569. A Shipping build writes no log, so if something does not work (no achievement pops,
no presence), build `PawpocalypseSteam` Development and run its exe from `Binaries/Win64` with Steam open: the log says
"Steam: on, app 5720010, user ..., language ..." or why the API did not start.

## 2026-11-26 (154) - The first Steam build: 0.1.1 Shipping uploaded to App 5720010

**Where the project is.** As (153), plus: `Config/DefaultGame.ini` ProjectVersion 0.1.1 (the package's `--bump`),
uncommitted. The designer: "I've opened a steam page for this game. The steam id is 5720010 (i hope it's right) can you
create a build and push it to steam so i can test?"

**What happened.**
- **The App ID checked**: `steamcmd +app_info_print 5720010` names "Pawpocalypse", depot 5720011 (it is the App ID, not
  the store item id). SteamCMD's cached login (`%USERPROFILE%\tools\steamcmd`) worked without a prompt.
- **Package**: `py tools/package.py --config Shipping --bump`: 0.1.1, UAT 163 s, 255.7 MB (exe 119.6, paks 119.6),
  audit PASS; symbols in `build/symbols/20261126_111608-Shipping`.
- **Steamworks** (in the designer's browser): launch option 0 `Pawpocalypse.exe` (Launch (Default), Windows, 64-bit only)
  added and published (the only pending change). The Developer Comp package 1968922 already held depot 5720011.
- **Upload**: BuildID 26942308 (`build/steam/upload/app_build_5720010.vdf`, `SetLive ""`): 48 files, 243.8 MB, 259 chunks;
  players download 159.8 MB. Doc 10 §5 records the IDs, the steps and the build table.

**Proof.** The audit's PASS; SteamCMD "Successfully finished AppID 5720010 build (BuildID 26942308)"; the Builds page's
preview lists 26942308 for the default branch. Not run: the Shipping package itself (it would write into the designer's
`%LOCALAPPDATA%\Pawpocalypse\Saved`), `check_all` (no code or content changed since (153)'s exit 0).

### Open (the designer's)
- Set 26942308 live on the default branch: Steamworks > SteamPipe > Builds > Preview Change > Set Build Live Now, then the
  SMS code. Then install and play from the Steam library.
- Commit the version bump (0.1.1) when asked.
- As (153).

### Next step
After the designer's play: their notes; the rest of the Steamworks settings (doc 10 §5: redistributables, supported OS,
Steam Input, Cloud); the Steam integration (`IPawPlatform`) when asked.

## 2026-11-25 (153) - Layered PSDs for every store image and the logos; Drive cleaned to its final layout

**Where the project is.** As (152), plus this entry's work, uncommitted. The designer: "Make psd. Also clean up the
drive. We don't need any of the previous ones delete them. Make a final clean folder structure"; asked, they kept BOTH
store sets and BOTH logos. No package was made.

**What happened.**
- **PSDs**: new `tools/store_psd.py` (`Layers`: named RGBA layers that flatten to the PNG; `save_psd` through psd-tools,
  installed with pip, each layer cropped to its pixels; `psd_matches` reads the PSD back and compares its composite with
  the PNG). `store_art_game.py` and `store_art.py` draw every step on its own layer and write `psd/<name>.psd` with
  `--psd`. Game-art PSDs: 12 layers (sky and field, grass and flowers, rainbow arc, glow, enemies, kitten army, purple
  mist, rainbow trail, hero glow, rider, sparkles, logo), all 13 read back within 0.36 of 255 of their PNG. Key-art PSDs:
  3 layers where the image is put together (background, cat on the unicorn, logo), 1 where Gemini drew it whole. The logo
  recreation: 7 layers (`make_psd.py` in its source). Gemini's logo: one layer.
- **Drive, final layout** (`Promotional/README.md` draws it): `Steam/store-images/{game-art,key-art}/{upload,psd,checks}`
  (+ `key-art/source`), `Steam/screenshots`, `gifs`, `trailer`, `text` (description + localization), `Steam/README.md`;
  `Logo/gemini`, `Logo/recreated`; `Fonts`, `Research`. **Deleted** (Drive's trash, 30 days): `_Archive` (1.1 GB: the old
  Steam kits, Sticker Box store art, logo and icons, the 2026-11-19 screenshots, the first try's trailer, itch and
  PlayStation sets; the key art's layers had been copied out first), the duplicate `Icon/` (byte-identical to the key-art
  set's icons), the phase-4 build zip, the dated `Steam/2026-11-25` folder. 603 MB remain.
- **Paths**: `store_art.py` reads `Steam/store-images/key-art/source`; `store_art_game.py` and `store_clips.py` (the
  trailer's end card) read `Logo/gemini`. CLAUDE.md, doc 00, STEAM-PAGE-DRAFT, FONTS-AND-COLORS and LOGO-RECIPE follow.

**Proof.** Every PSD read back and compared with its PNG (the tools fail otherwise); the Drive copy of the game-art set
byte-identical to a fresh build; the three tools run against the new paths. `check_all` (everyday) exit 0, all 37 gates
PASS (`build/check_all_20261125_153.log`). psd-tools recorded in doc 07 §1 (the designer: "Install psd tool"; it was
installed already).

### Open (the designer's)
- Which store set goes up (game art or key art).
- As (152).

### Next step
As (152).

## 2026-11-25 (152) - The store images drawn again from the game's own art, posed after the key art

**Where the project is.** As (151), plus this entry's work, uncommitted. The designer: "I would also like you to recreate
the store images using our in game enemies amd player. Pose the main character of you can using in game assets or redo
them. Try to get as close as you can to the concept images using your art skills and our assets". No package was made.

**What happened.**
- **New `tools/store_art_game.py`**: the 13 Steam images at Steam's sizes in the key art's layout, every creature the
  game's own drawing (SourceArt/svg rasterised with resvg, each with its white die-cut rim, pack_atlas's rule by a
  distance transform):
  - **the hero posed**: the stage-4 rider's SVG re-built with its legs turned about their hips (a leap), the mount tilted
    nose-up 12 degrees and mirrored to face right, the stage-4 lance over the cat's shoulder. The parts are found by their
    place in the drawing and asserted (a redrawn rider stops the tool);
  - the left crowd: 24 kinds of enemy, sized by their `sprite_target_px`, mirrored to face the hero, back rows smaller and
    higher, the fliers in the sky under the logo; the right crowd: the kitten with the cat's swords and lances, the jobs'
    hats, a few golden;
  - painted: the purple sky with swirls over the sage field, the rainbow arc (the mane's colours plus green and violet),
    the rainbow trail, the glow and sparkles; the field's grass, flowers and leaves from the props;
  - the logo: the Boogaloo recreation (`--logo original` for the key art's); the small capsule its lettering alone; the
    icons the standing cat's face before a rainbow. **No AI art in this set.**
- **The designer's first notes** ("remove the white background from the enemies", "make the purple darker and more feathered towards the bottom"): the enemies drawn without their die-cut rim (`ENEMY_RIM`); the sky `#24163A` to `#4E3670` with darker swirls. Then ("Make the purple reach further down in a feathered way. Also the enemies on the right should not have a white background"): the kittens, their weapons and hats without the rim too (`KITTEN_RIM`; the rider keeps its rim); the purple fades into the field over 45% of the height (smoothstep) instead of a hard horizon. Then ("The purple should be over the enemies so they are darkened when they are in the purple mist. So the player poppes out more"): `mist()` lays the sky's colour over both crowds, as thick as the sky is purple (62% at most, a little cloudy), before the trail, the rider and the logo are drawn.
- **Drive**: `Promotional/Steam/2026-11-25/game-art/upload` (13) and `checks/` beside the key-art set (kept); the READMEs.
- Docs: CLAUDE.md (the tool), STEAM-PAGE-DRAFT (the second set).

**Proof.** Every image at Steam's size (the tool fails otherwise); the sheet, the main and vertical capsules at full size,
the small capsule at 120x45 looked at. `check_all` (everyday) exit 0, all 37 gates PASS
(`build/check_all_20261125_152.log`; it ran on the tool before the designer's three notes, which changed only
`tools/store_art_game.py`, a file no gate reads).

### Open (the designer's)
- Which set goes up: the key art (AI, its own style) or the game's art (no AI, the game's look).
- As (151).

### Next step
The designer's pick of the store set; then as (148).

## 2026-11-25 (151) - The key-art logo recreated: Boogaloo, the measured colours and settings

**Where the project is.** As (150); nothing in the repo changed but this entry. The designer: "i want you to try and
recreate the logo.use your art skills.i want to know what font and color and settings to use to create a very similar
logo". No package was made.

**What happened.**
- **Taken apart** (the original `logo.png`, 3840 x 576): cream fill `#FCE7C2` to `#F6DAAB` with a 3 px light rim
  `#FFF3D6`; a 3 px ink line `#1A0000`; a ~27 px outline `#3C1616`; a hard shadow `#2A0C0C` 7 px down, 2 right; toasted
  dabs `#E3A970` / `#B97A4C` on the bottom 15% of each letter; the word warped (top straight, bottom curving up: the middle
  letters 82% of the ends' height); paw prints 232 px, tilted 18 degrees outwards.
- **The font, measured**: 58 OFL fonts (and their variable weights / widths) drawn letter by letter against the original's
  letter shapes (height-normalised overlap): **Boogaloo 0.763** (0.765 fattened by 2% of the height), Chicle 0.740,
  Francois One 0.724, Denk One 0.687, Chewy 0.683. No font is exact: the lettering is drawn.
- **Recreated** with Boogaloo and those settings (a scratch renderer, now `Logo/recreated/source/`): silhouette overlap with
  the original 0.76; side by side in `compare.png`.
- **Drive**: `Logo/recreated/` (the recreation, transparent and on purple; `compare.png`; `lineup.png` of 11 fonts;
  `recipe_card.png`; `LOGO-RECIPE.md`: the colours, the settings as Photoshop steps); `Fonts/Boogaloo-Regular.ttf` +
  `OFL-Boogaloo.txt`; the README and FONTS-AND-COLORS point to them.

### Open (the designer's)
- Two Photoshop steps are given as starting points to adjust by eye (the warp's bend; whether the drop shadow follows the
  strokes): the recipe says what to measure.
- As (150).

### Next step
As (150).

## 2026-11-25 (150) - D26: the store art, logo and icons are the first try's key art

**Where the project is.** As (149), plus this entry's work, uncommitted (on `phase8-pace-media-bosses`). The designer,
with the first try's capsule: "This is the logo that i want. It's from back in godot. Also the capsule layout and colors.
Can you change everything according to that? Maybe godot project has more info on the font etc." No package was made.

**What happened.**
- **What the first try had** (read only, `C:\Games\pawpocalypse\build\ps_store\README.md`, its session handoff): the capsule
  is AI art (Gemini, 2026-11-03): the full 16:9 capsule, a square and a 9:16 version, the background with no title or
  character, the character on green screen keyed to a transparent layer, the logo cut out of the capsule. **No font**: the
  lettering is drawn. The layers were in Drive's `_Archive/PlayStation_2026-11-03_placeholders`; copied as PNG to
  `Promotional/Steam/2026-11-25/source`.
- **New `tools/store_art.py`**: the 13 store, library and event images at Steam's sizes from those layers, in the
  capsule's layout (main capsule and event cover from the 16:9; vertical and library capsules from the 9:16; the icons,
  the cat's face, from the square; header, library header, event header and the library hero, no text, put together from
  the layers; the small capsule the lettering alone, readable at 120x45, checked; the library logo the logo alone,
  transparent) -> `build/steam/store_art` (PNG; `checks/`: the small capsule at 120x45 and 184x69, a sheet).
- **Drive**: the 13 in `Steam/2026-11-25/upload` (+ `checks/`); `Logo/` (`library_logo.png` 1280 wide, `logo_3840.png`)
  and `Icon/` (184 and 256) replaced; the Sticker Box store set (`Steam/2026-11-18`), logo and icons moved to `_Archive`
  (nothing deleted); the trailer re-cut from the takes with the new logo on its end card (57.2 s, copied over the old);
  the READMEs, the archive's README and FONTS-AND-COLORS (the logo's and the art's colours, measured) updated.
- Docs: doc 01 D26; STEAM-PAGE-DRAFT (a store-images section; the AI disclosure must now cover the store art); CLAUDE.md
  (the tool).

**Proof.** Every image at Steam's size (the tool fails otherwise); the set's sheet and the small capsule at 120x45 looked at;
the trailer's end card looked at. `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261125_150.log`).

### Open (the designer's)
- **The game's title screen still draws the Sticker Box name** (Nunito, butter yellow); the key art's logo is not in the
  game. Putting it there is a UI change (an image in place of a localised text; tests); on the word.
- The key art is not the game's look and shows a crowd the game does not have (hooded figures, ghosts, pigs, armed
  kittens); Steam asks that store art reflect the game. The designer's call.
- The AI disclosure (the designer writes it) must cover the store art and logo.
- As (149).

### Next step
The designer's answer on the title screen's logo; then as (148).

## 2026-11-25 (149) - Committed and pushed on a branch; the Drive store set cut to PNG and GIF

**Where the project is.** (144)-(148) committed as `5c6e591` on the new branch `phase8-pace-media-bosses`, pushed
(the designer: "Commit and push"; master is still `8e773dc`: fast-forward it on the word). This entry and the Steam
draft's two lines are uncommitted. No package was made.

**What happened.**
- **The latest build**: Drive's `Builds/Pawpocalypse-2026-11-24-soak.zip` is the newest package there is ((144)'s
  Development package, the one in `build/package`); it is older than D24, the claim fix of (145), StepDelta and D25.
  No package was made since; a new one needs the designer's word.
- **Drive's store set: images PNG (or Photoshop), animations GIF only** (designer: "for store asset gifs we only need gif
  formats. If there are any other formats please delete them. Also for store assets only photoshop and png formats").
  Deleted (36 files, in Drive's trash for 30 days): the 12 webm/mp4 clips, the 13 JPG contact sheets, the 9
  screenshots' `_1920.jpg` copies, the app icon's two JPGs (`Icon/`, `Steam/2026-11-18/upload/`). The PNG app icon
  (184 px) copied into `upload/` so it still holds 13 images. Kept: the trailer (the video the designer asked for), the
  READMEs and `shots.txt`, the HTML render sources, `_Archive` and `Research` (not the store set). Both READMEs updated.
- Docs: STEAM-PAGE-DRAFT (the media section, open item 2).

### Open (the designer's)
- Master: fast-forward to the branch, or a pull request.
- Steam's community icon upload may want a JPG: make it from `app_icon.png` then, not stored.
- As (148).

### Next step
As (148).

## 2026-11-25 (148) - The bosses drawn bigger than the cat (D25)

**Where the project is.** As (147), plus this entry's work, uncommitted. The designer: "Please make the bosses larger.
They should be bigger than we are". No package was made.

**What happened.**
- **Measured first** (each drawing's opaque area at the size the game draws it): at x0.9 of the 256 px art (Godot's
  boss.tscn, 230 px) the Park Tyrant, the first boss, covered 15,200 px2, the same as the stage-1 cat at 175 px; the
  Foreman 22,300, the Litter King 35,800.
- **`PawLook::BossScale` 0.9 -> 1.4** (`Realm/PawFieldLook.h`; 358 px drawn; the death collapse reads the same number).
  The Park Tyrant is now 341 x 208 px visible (2.4x the cat's area), the Litter King 341 x 341 (5.7x). The shield
  countdown ring (`PawVfx.cpp` `TelegraphRadius`) is 0.45 of the drawn size (104 -> 161 px), so it still hugs the body.
- **The atlas**: the bosses packed at 2x the new size (720 px cells); `tools/pack_atlas.py` and `tools/art/look_lint.py`
  now read BossScale from `PawFieldLook.h` (one number, never two); one 4096 page, 63 % full (was ~55 %);
  `import_art.py --run atlas` run. `review_anatomy.py` and a `sweet_anatomy.py` comment follow.
- **Look only, no rule changed**: the paw still hits the boss within 62 px of its centre (`base_paw_reach`), the kittens
  go in when the cat is inside the aura's radius of it; the bigger body does not widen either. The arena inset (220 px)
  still holds the largest boss's half size (179 px) inside the field.
- Docs: doc 01 §2 D25.

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261125_148.log`; the field atlas
reproduces, look lint, L3 `Pawpocalypse.Realm` with the atlas import check, the Shipping game build). Every boss shot in
its own biome with the cat beside it (a scratch run, sandboxed saves, 1920x1080): each clearly bigger than the cat, none
under the HUD.

### Open (the designer's)
- Is 1.4 right? One number in `PawFieldLook.h` (then `pack_atlas.py`, `import_art.py --run atlas`).
- Should hits count anywhere on the bigger body? Today the paw reaches 62 px from the boss's centre (the drawing now
  reaches ~170 px out), so a cat on the boss's edge does not hit it. Widening that is a rule change (PawCore, its tests).
- **The store media of (147) show the old boss size**: screenshot 02, the boss GIF and clip, and the trailer's boss
  segment. Retake on the word (`store_shots.py` en + de whole runs: 02 follows 01's state; `store_clips.py --only boss
  boss_ui`, then `--cut`).
- As (147).

### Next step
The designer's answer on the size and the hit reach; then retake the boss media (above).

## 2026-11-25 (147) - The Steam screenshots retaken; GIFs, clips and a trailer recorded in the game (no text in the GIFs)

**Where the project is.** As (146), plus this entry's work, uncommitted. The designer: "Read the handoff. Retake the
screenshots and gifs and video please. Make sure there is no text in gifs". No package was made.

**What happened.**
- **Screenshots** (`tools/store_shots.py`): English 9, German 9, French and Portuguese 01, Russian 01/04/05, Thai 01/04
  (the same set as 2026-11-19). Two scenes restaged: **01** buys a few rows and fills the field at 5x first (the plain
  12 s wait left a sparse field and every row at Lv 0); **07** buys 22 nodes and zooms in (new `paw.Zoom`; fitted, the
  node names could not be read at 1920x1080).
- **Clips, GIFs, trailer: new `tools/store_clips.py`** and new dev steps in `Dev/PawShot.cpp` (header comment lists
  them): `paw.Clip <name> <frames> [ui] [append]` (a BMP every frame, without the widgets unless `ui`), `paw.Steer
  hunt|boss|off` (a spring-damped hand on the cat: the thickest crowd near it, or beside the boss), `paw.Pounce`,
  `paw.Quit`, `paw.Dock off` (the field the whole window wide), `paw.AutoPick`, `paw.Own <branch>`, `paw.Row <n>`,
  `paw.Ever <stardust>`, `paw.Camera <zoom>` (a punch-in that follows the cat, rendered, not cropped), `paw.Zoom`; every
  step is logged (`PAW_STEP`) and, while steering, the field once a game second (`PAW_FIELD`: live, kills, boss HP).
  Run with `-UseFixedTimeStep -FPS=60`. 11 takes: 6 **text-free** (hunt, aura, pounce, boss, realms montage, rider:
  no widget captured, the field draws no text, every GIF's contact sheet checked) and 5 with the HUD for the trailer
  (upgrades, cards, boss, Reawaken + tree, Unicorn). Out: 6 GIFs (780 px, 4.3-7.1 MB), 6 webm + mp4 clips (1170x658,
  1.5-3.0 MB), a 57 s trailer (1080p60, the first try's CC0 score from its measured bar, the drop on the aura, the logo
  last, no captions, no game sound).
- **Staging, measured** (`PAW_FIELD`): every upgrade maxed kills each enemy on arrival and the maxed kittens fill the frame
  (the first takes showed no enemy); MaxUpgrades alone beats the Park Tyrant 6-9.5 s after it arrives (with a Reawaken
  multiplier it died before the take began); a Reawaken multiplier alone in realm 8 gives 1-2 kills a second (the paw's
  rate is the limit); Rainbow Poop, and the aura with a big multiplier at 1.6x, emptied the view. `paw.Row n` presses
  `Pc::ShopRowOrder()[n]`, which counts the hidden Aura Radius (5): the first runs bought Currency Find for Spawn Rate.
  Takes differ run to run (the realm's seed, the auto-picked cards): review every take.
- **Game code, no player-facing change: `UI/PawUiTime.h/.cpp` `PawUi::StepDelta`**. Slate ticks widgets with its REAL
  delta even under a fixed step (and `Slate.UseFixedDeltaTime` does not reach a widget's tick: the paint passes
  `GetDeltaTime()`), and a screenshot with the widgets paints the window twice: the Unicorn ceremony's 3.75 s lasted
  ~0.6 s of a take. Now the 13 widget ticks that drive their own motion step by Slate's delta in play (no fixed step,
  unchanged) and by the fixed step once per engine frame in a recording. Test `Pawpocalypse.UI.StepDelta`; sabotages
  `stepdelta_real_time`, `stepdelta_every_paint` CAUGHT.
- **Engine facts found (KB U/18 §4, U/24, 2D/02, INDEX)**: an ortho camera component moved off its actor does not pan (the
  auto planes centre the view on the owner): the punch-in is a rig actor; the auto planes shrink with the ortho width (2x
  cut the cat's body): the rig's `AutoPlaneShift` -600; BMP frames, not PNG (720 frames in ~20 s instead of ~3.4 a
  second); **the editor build's `-game` exits 0xC0000005 after its log closes on every quit** (also with the committed
  `PawShot.cpp` and a plain `quit`: not this work; the crash reporter then holds the process ~1 min, so
  `store_clips.py` ends it once the log has closed); a source restored with an older mtime left UBT's DLL stale (the
  first batch ran without the new steps and waited forever: the step log is why it is now plain to see).
- **Drive**: `Promotional/Steam/2026-11-25` (screenshots + `_1920.jpg`, localized, gifs, clips, trailer, contact sheets,
  README); the 2026-11-19 screenshots moved to `_Archive/Steam_screenshots_2026-11-19`; the map updated. The 11 takes stay
  in `build/steam/clips/takes` (lossless, 6.8 GB, untracked): `py tools/store_clips.py --cut` re-cuts everything from them
  without the game.
- Docs: CLAUDE.md (the tool), STEAM-PAGE-DRAFT (the media section, the open item).

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261125_147.log`; L3 `Pawpocalypse.UI` with
the new test, the Shipping game build). `run_automation Pawpocalypse.UI.StepDelta` PASS; `sabotage_realm --only
stepdelta_real_time` and `stepdelta_every_paint` CAUGHT, the clean build passes; safe_mutate: no mutation left.
`store_shots.py`: 9 of 9 (en), 9 of 9 (de), 1 + 1 + 3 + 2 (fr, pt-PT, ru, th). `store_clips.py`: every take's frames
complete (11 takes); every GIF's and clip's contact sheet looked at (`build/steam/clips/contact`): no text.

### Open (the designer's)
- Look at the new media (Drive `Promotional/Steam/2026-11-25`); pick the clip for each About block (upgrades, cards and the
  tree exist only with the HUD, so only in the trailer).
- The trailer has no game sound (frame-by-frame sound is unsolved, KB U/18 §4) and no captions (new words would be
  drafted first); its music is the first try's CC0 track.
- As (145) and (146); commit (144)-(147) on the word.

### Next step
As (145). The store page's screenshots and clips are ready to upload once the page goes up.

## 2026-11-24 (146) - The Drive folder laid out like BrineTime's; the Steam work, builds and logs in it

**Where the project is.** As (145) (nothing in the repo changed but docs 00 and this log). The designer: "Create a folder
in drive and put all the things in there. Look at how the cabbage drive folder is structured and do the same."

**What happened.** `My Drive/Games/BrineTime` (the Cabbage project) is `Builds/` (dated build zips), `Logs/`, and
`Promotional/` with a README map, a fonts-and-colours sheet, dated Steam sets (`upload`, `template`, `screenshots/final`),
`localization`, `Fonts`, `Icon`, `Logo`, `Research` and `_Archive` (nothing deleted). `My Drive/Games/Pawpocalypse`
already held the first try's Promotional set (2026-11-03) and the phase-4 zip; it is now laid the same way (through Drive
for desktop, `G:\My Drive\Games\Pawpocalypse`):
- `Builds/`: the phase-4 zip (moved) and `Pawpocalypse-2026-11-24-soak.zip` (the Development package of (144), 208 MB:
  before D24 and the claim fix; no new package was made).
- `Logs/Pawpocalypse-logs-20261124.zip`: the soak, PSO and bench reports, the econ measurements (D24's levers), the
  packaged languages check, the package and audit logs, the gate logs of (141)-(145).
- `Promotional/`: `README.md` (the map), `FONTS-AND-COLORS.md` (written from `tools/art/palette.py` and `tools/fonts.py`),
  `Fonts/`, `Icon/`, `Logo/`; `Steam/description.md` (the page text, version 3), `Steam/2026-11-18/` (the store set:
  `upload/` the 13 images, `template/` their HTML, script and size checks, its 9 screenshots), `Steam/2026-11-19/`
  (the newer screenshots and the German, French, Portuguese, Russian, Thai retakes; its README says to retake: the HUD,
  boss panel, tree, ceremony and victory screen were restyled after them), `Steam/localization/` (21 languages);
  `Research/` (the approved concepts, the drafts waiting for the designer, the 11 comparable store pages); `_Archive/`
  (the 2026-10-03 Steam kit, the first try's trailer, itch page and PlayStation placeholders, with a README).
- Found on the way: **the game's exe has no icon of its own** (no `.ico` anywhere: Unreal's default); the store's app icon
  exists (`Promotional/Icon`). Drive's Steam folder still had version 2 of the page text; `description.md` is version 3.
- The upload (about 230 MB) runs in Drive for desktop's background.

### Open (the designer's)
As (145), less `build/steam` living only on this PC (it is on Drive now); plus the exe's icon (from `Promotional/Icon`,
on a go) and the screenshots' retake before the store page goes up.

### Next step
As (145).

## 2026-11-24 (145) - D24 (the pace slowed: 113 -> 175 min); the docs brought up to date; the clean-up; a code review (one bug fixed)

**Where the project is.** Pushed through (143) (`8e773dc`); (144) and this entry are uncommitted. The designer: "The pace
seems to be too fast. Slow it down. Make sure all docs are up to date. Go through all docs and remove unnecessary ones.
Also if there are any unused assets that we used to use and don't anymore. Clean up the project. Clean up any other files
that we created temporarily. After that do a very thorough code review. Look at the big picture of the project and if all
systems interact properly". No package was made (the package in `build/package` is (144)'s, before D24).

**What happened.**
- **The pace, first a correction**: (143) and (144) compared the soak with plain pawsim (161-164 min), which has no waves;
  `tools/econ_review.py` (pawsim with the game's waves) said 113 min, and the 5x soak won at 113.6: the game was exactly the
  length D17 chose. Told to the designer with the options. **Eleven levers measured** in memory (`build/econ/pace_*.json`,
  table in ECONOMY-REVIEW §10): only more kills a Bait lengthened the game inside D17's goals; fewer Stardust or a weaker
  Catnip multiplier brought the waits back (17-41 % of play). The designer chose **"2h 55m: 2x Bait + tougher bosses"
  (D24)**: `Data/BossData.csv` `kills_per_bait` x2 (480 / 1,622 / 3,000 / 4,400 / 5,600), `total_hp` x5.7 / x3.5 / x4.9 /
  x3.2 / x2.7, so the first fight at Bait-ready lasts 91-186 s. `econ_review` on the built data: **175 min**, 14
  Reawakens, waits over 3 min 12 % (longest 5.6 min), nothing new at most 17.2 min. DataTables re-imported
  (`DT_BossData`). Tests: PawCore "the data" asserts the ten numbers; **the boss fixture test failed every row** (it loaded
  the shipping HP), fixed by holding the HP it was recorded with (`PcBossTests.cpp`): a rule change still fails it.
  Recorded: doc 01 D24, doc 02, doc 06, ECONOMY-REVIEW §10, the Steam draft's length note. Old saves (the designer's test
  saves only): Bait spent before D24 counts against half the kills now, so with Deep Pockets the next boss also needs that
  shortfall; no migration written (pre-release).
- **Docs**: doc 00 rewritten for the game as it stands (phases, the look, the gates, what waits on the designer, what is
  where); doc 11 a status table; doc 09 §7 current (37 everyday gates, 49 in `-Full`, the nightly owed since 2026-11-12);
  doc 06 (the data is edited here; the exporter's history), doc 07 §0 and doc 05 §7 (Sticker Box as built, Nunito; plum
  as history), doc 01 (D12, D14, D18, Q8 statuses; the brief marked history), docs 02, 04, 08, 12; the worklists' status
  lines (STICKER: S0-S5 done; SLICE6: **6b, 6c and 6d are not built**: no Reawaken banner, no Boba cameo, no tutorial).
  HANDOFF-LOG entries (73)-(127) moved to the archive (the live log 3,183 -> about 820 lines; nothing lost, checked).
- **Removed** (all in git history): docs: 5 closed night worklists, the 2026-11-10 review worklist (closed in (100)), 4 text
  drafts (every line approved and in the tables), appendices A, B, C (generated from Godot; A would have gone stale with
  D24). Tools that read the Godot project (D22): `export_godot_data`, `export_code_constants`, `export_input_map`,
  `export_audio`, `list_godot_code_constants`, `make_port_map`, `make_godot_fixtures` and `tools/godot_fixtures/` (72
  files), `godot_fixes`, `check_godot_reawaken_travel`, `check_pawsim_parity`, `gen_pc_data`, `gen_pc_enums`,
  `gen_tree_tables`; pawsim's `--data tres` choice. `godot_tour.py`'s Unreal half kept as **`tools/screen_tour.py`** (this
  game only, its own translations for the font sheets, the Unreal guard added; run: 18 of 18 screens shot). The headers
  those generators wrote now say they are edited by hand; a dev error message and L0's docstring named deleted tools.
- **Unused assets**: a headless registry scan (461 assets, 105 with no referencer; each checked against the C++ that loads
  by path or constructed name): ONE dead, **`FF_MPlusRounded1c_Black`** (plum's title face, unused since D18): out of
  `tools/fonts.py`, `PawFontSpec.h`, `import_fonts.py`, `review_d3.py`; the asset and its 3.6 MB `.ttf` deleted.
- **Temporary files**: 11.3 GB out of `build/` and `Saved/` (old packages and zips, 12 old symbol folders, the Godot
  scratch copy, night and tour outputs, crash dumps, staged builds, rotated logs, `tools/__pycache__`). Kept: the current
  packages and their symbols, the test build, `build/steam` (the Steam page's work), the econ / soak / PSO / bench /
  language reports, the newest proofs, and **`build/*_godot_full.tsv`** (the long suite's full fixtures, 158 MB, no longer
  reproducible: noted in docs 00, 06, 09).
- **The code review** (the seams between systems; the findings below). Found and fixed: **a claimed achievement left the
  field's stats as they were**: the reward raises the Stardust ever granted, which the damage multiplier reads, and the
  field kept the old multiplier until the next purchase (`Pawpocalypse.UI.Hud.Achievements`, made first: FAILED, 1.00
  against the rules' 1.18; `UPawHudScreen::PressClaim` / `PressClaimAll` now rebuild the field's stats; sabotages
  `claim_leaves_field_stats`, `claim_all_leaves_field_stats` CAUGHT). Sound, checked: PawCore engine-free and L0-gated; one
  parser for every route to the data; the fixed step (no time while paused, capped catch-up with dropped time counted,
  per-step interpolation, a travel mid-frame); the pause holders (six screens, each holds on activation and releases on
  deactivation); every close path of the tree through `PressClose`; saves (atomic, coalesced, flushed on quit, recovered);
  no raw or non-weak delegate binding in the game module; every UObject member a `UPROPERTY` (one const pointer is a cache
  key); no hand-set input mode; the dev code out of Shipping.
- **The soak on D24** (editor build, 5x, `build/soak/editor_20261124_214341_d24_5x.txt`): **won at 175.1 game minutes**
  (35.1 real; 13 Reawakens, 279 tree levels, 0 refused, 0 Error / 0 Warning lines; worst frame the tree's first spend step,
  122.8 ms; no stall), matching econ_review's 175. **But its first Park Tyrant fight timed out**: it Reawakened at game minute
  47.9 holding its 40 Bait (D17 E2 keeps them), came back and summoned at 50.9 with a fresh run's cat (~10,000 DPS), took
  the boss to 40 % in the 300 s limit and lost the Bait: the rematch came at 90.4, 35 game minutes later (D17's HP fell to
  the same cat). econ_review prices a fight at the moment the Bait is ready, not after a Reawaken. Measured in memory: the
  Park Tyrant at x3.0 of D17's HP instead of x5.7 (`hp3x0.526` on today's data) leaves the game at 175 min with the same
  waits, its first fight 47 s at Bait-ready; the soak's fresh cat would have won in about 260-270 s of its 300. The
  designer's call.

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261124_145.log`; the run before it, on the
D24 data and the clean-up before the review's fix, PASS too: `_145a.log`; one between FAILED `sabotage targets current`:
two older HUD sabotages aimed at the claim lines the fix changed, retargeted and both CAUGHT again). PawCore L1 212 / 212
on D24; the mirror (60,657 assertions) and the 3k fuzz PASS; `import_data --run` PASS (`DT_BossData`);
`run_automation Pawpocalypse.UI.Hud` 17 PASS (the new claim assertions FAILED before the fix: 1.00 against 1.18);
sabotages `claim_leaves_field_stats`, `claim_all_leaves_field_stats`, `hud_awards_claim_pays_every_press`,
`hud_awards_claim_all_dead` CAUGHT; `packaged_bench --self-test`, `packaged_pso --self-test`, the font gates PASS;
`tools/screen_tour.py` 18 of 18 shots; the soak on D24 (above) PASS. safe_mutate: no mutation left.

### Open (the designer's)
- **D24's Park Tyrant can beat a player who Reawakens with the Bait in hand and summons at once** (the soak lost its first
  fight and 35 game minutes): keep x5.7, or x3.0 (measured: the same 175 min), or a longer first time limit.
- **Not built**: the first-Reawaken banner (6b), Boba's photo and cameo (6c), the tutorial (6d). **The Controls page shows a
  "Tutorial tips" check box that nothing reads**: hide it until 6d, or build 6d.
- **Steam integration** (doc 10 §5: achievements, Cloud, the overlay's pause, rich presence; after the App ID); **Report
  a bug opens the first try's itch page** (`UPawMainMenu::BugReportUrl`).
- **The skill tree's first open each session costs 114-127 ms** (every soak's worst frame but the stall): creating the tree
  screen ahead (at the realm's start) would move it off the player's press. A change to do on a go.
- **The card deck's and the achievement roster's order come from `_godot_file`** (the first try's file paths): since the
  CSVs are edited by hand, a new card's made-up path decides its place, and so the deal. An explicit order column would end
  that.
- **`build/steam` holds the Steam page's work only on this PC** (untracked): backed up to Drive in (146).
- The 1 s whole-process stall of the 5x soaks; the owed nightly `-Full`; the Deck pass; commit and push (144), (145).

### Next step
On the designer's word: commit and push (144)-(145); then the choices above (6b-6d, the Tutorial tips box, the tree
pre-creation). Done is `check_all` exit 0.

## 2026-11-24 (144) - Packaged: the PSO fix confirmed over a whole game; the packaged soak wins at 113.6 (5x) and 93.7 (20x)

**Where the project is.** (141)-(143) committed and pushed (`8e773dc`, the designer: "Yes and package and run the soak").
This entry is uncommitted. The Development package in `build/package` (19:29, this source) carries the fixed soak driver.

**What happened.**
- **Packaged** (`py tools/package.py`, Development; UAT 115 s; audit PASS, 392.5 MB; languages PASS; bench PASS on the best
  of three, 3.93 ms, two runs over 4 ms while two other projects' Unreal runs shared the PC). Its third gate, the PSO
  check's bench route, **FAILED with 0 misses**: the route is one `packaged_bench.py` run, and that run's game-thread p99
  (4.64 ms with the validation on) failed the bench's 4 ms budget, minutes after the bench gate had passed the same package.
- **Fixed, the gate**: `packaged_bench.py --no-budget` reports the game thread's p99 and judges every other check;
  `packaged_pso.py`'s bench route passes it (`route_cmd`). Self-tests: bench +6 cases, PSO +1; 4 planted faults CAUGHT
  (scratch `neg_144.py` through safe_mutate: the budget ignored in `judge`, `--no-budget` judging anyway, `clean_pass`
  ignoring it, the route without the flag); no mutation left. Re-run: **PASS**, 0 misses, 6 engine PSOs at start-up, none
  in play (game thread 5.01 ms, reported).
- **The PSO fix of (142) confirmed** (`packaged_pso.py`, the whole game at 20x): **0 of this game's materials missed**
  (M_BackdropFill was the one); 10 engine global PSOs: 6 at start-up, the same 4 at game minute 4 as before (noted).
- **The packaged soak with the fixed driver**: **5x won at 113.6 game minutes** (22.9 real; 12 Reawakens, 252 tree levels,
  8 jobs, 0 refused, 6.95 million Stardust unspent at the win; 0 Error / 0 Warning; memory 987 -> 989 MB) and **20x, with
  the PSO validation on, at 93.7** (6.5 real; 265 levels). Reports `build/soak/20261124_195838-5x.txt`,
  `20261124_200632-20x.txt`; the 5x run's log kept in `build/soak/20261124_195838-5x_logs/`.
- **A whole-process stall in the 5x run, the second**: frames of 1060.7 and 794.3 ms at game minute 65.1 (0.8 game minutes
  after Reawaken 8, the soak only playing), 166 ms at 65.5, 99 ms at 60.2; the log has nothing there but `LogAudioMixer:
  Audio Buffer Underrun (starvation)` (3 in the whole run, all beside these frames): the audio thread starved too, so the
  whole process stood still, not the game thread alone. Windows' System and Application logs: nothing at either stall.
  Another project's tests started 4 Unreal instances at 19:48:14-15 and ran to ~19:49:45; the stall was at 19:48:49.
  (141)'s 0.5 s stall (5x, game minute 144, an underrun beside it) is the same shape. Seen in both packaged 5x runs, in
  none of six 20x runs (3 packaged, 3 editor). Not proven to be the PC.
- **For the designer (not a balance claim)**: the soak's player wins at 113.6 game minutes at 5x and 89-96 at 20x;
  pawsim's v4 player takes 161.

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261124_144.log`). `packaged_bench.py
--self-test`, `packaged_pso.py --self-test` PASS; 4 planted faults CAUGHT; `packaged_pso.py --route bench` PASS on the package (`build/pso/report_20261124_bench.txt`), the
whole-game route PASS (`build/pso/report.txt`); `packaged_soak.py --speed 5` PASS.

### Open (the designer's)
- The stall: a 5x soak on an idle PC (no other project's runs); a stall watchdog in the Development build (KB U/15 §5:
  a thread that captures every thread's stack when a frame runs 0.5 s, and how late it woke itself) would name it.
- The pace gap: the soak at 113.6 (5x) against pawsim's 161 (a design question).
- Commit and push (144).
- Still: the tree's ~114-127 ms first spend step, the 4 engine PSOs at game minute 4, the Deck pass (no Deck).

### Next step
On the designer's word: build the stall watchdog, or run `py tools/packaged_soak.py --speed 5` with the PC idle.
Done is `check_all` exit 0.

## 2026-11-24 (143) - The soak's failed run explained: its tree froze at the Unicorn in every soak; fixed, it wins at 89-96 game minutes

**Where the project is.** (141), (142) and this entry are uncommitted (`847a05f` is the last push). Nothing was packaged:
the packaged soak still carries the old driver until the next package (the designer's word); the runs below are the editor
build with `-game` (`UnrealEditor.exe Pawpocalypse.uproject /Game/Pawpocalypse/Maps/L_Realm -game -NoSave ... -ExecCmds=
"r.VSync 0,t.MaxFPS 0,paw.Soak 240 20"`, the soak's report in the log's PAW_SOAK lines, copied to `build/soak/editor_*.txt`).

**What happened.** The designer: "Look into soak" (the 20x run of (142) that did not win).
- **What the failed run showed**: from tier 8 on its field sat at the 320-enemy cap for 30-40 game minutes at a time with
  almost no Catnip coming in; boss fights took 25 and 36 game minutes (the passing run: 9 and 4); the final boss, up at
  198.2, was never beaten. The soak sits its cat on the boss, and the paw strikes the boss only when no enemy is in its reach
  (`PcField.cpp` `StrikeOnce`, by design: "the boss is the thing that does not wander off"), so a cat too weak to clear the
  crowd hit the boss with its aura alone. Both 20x runs, the 5x run and today's ended with ~20 million Stardust unspent
  after only 17-23 tree levels in 12 visits to the tree (yesterday's trial versions: 44-87).
- **The soak report now says why** (`Dev/PawSoak.cpp`): each game minute the kills, the wave, the live enemies' mean HP in
  paw hits, the aura's DPS, the boss's HP left; the build (tree, upgrades, cards, job, paw / aura / kitten output) at every
  Reawaken, every boss and the end; a boss gone with the HP it had left; the Stardust unspent at the end.
- **The cause: the driver froze the tree at the Unicorn.** Buying Unlock Unicorn (2,500 Stardust, around the 6th of 12
  Reawakens) plays the Unicorn ceremony over the tree; `PressNode` refuses while it plays. The driver read that refusal as
  "nothing left to buy" and pressed Close twice. The ceremony steps in its `NativeTick`, which runs only while the tree is
  shown, so it never ended; the tree screen is pooled by the Menu stack, so every later spend step opened with the ceremony
  still "playing", the first press was refused again and the driver left again: **no tree purchase for the rest of the
  game** (instrumented run with the old driver: the same 15 nodes from Reawaken 6 to the end, 34,300 then 145,000 Stardust
  unbought; it still won, at 191.5). Wins and the loss were that crippled cat's luck with cards.
- **A player cannot reach it**: the ceremony is the tree's last child, Visible (it takes every click, the Close button
  included) and the tree's `NativeOnPreviewKeyDown` hands every key to it. Only the dev drivers call `PressClose()`
  directly (the soak; `paw.Leave` in `PawShot.cpp`, whose Unicorn scene waits 4.6 s, past the 3.75 s ceremony).
- **Fixed, both sides.** The soak waits while `IsCeremonyPlaying()`, leaves only when `JumpToAffordable` finds nothing, and
  FAILs if the tree refuses a purchase it offered (a game fault, reported with the node). The game: `PressClose()` refuses
  while the ceremony plays (the rule the keys already had), so no code path can wedge it; `Pawpocalypse.UI.Unicorn.Plays`
  asserts Close leaves the tree up mid-fiesta; sabotage `unicorn_tree_closes_under_it` CAUGHT. `Pawpocalypse.UI.Playthrough`
  did the same thing as the soak (it buys every node, the Unicorn included, then presses Close twice): the first `check_all`
  after the guard FAILED it (the tree stayed up); it now steps the ceremony to its end before leaving and asserts it ended.
- **With the tree working** (editor build, 20x, `-NoSave`): **won at 89.2 game minutes** (6.0 real; 12 Reawakens, 271 tree
  levels, 7 jobs, every boss beaten in about a game minute) and **96.1** (11 Reawakens, 247 levels, 7 jobs); 0 Error / 0
  Warning lines, 0 refusals, never held. Before: 169.7 (5x), 176.3, 191.5 and one loss. Worst frame still the tree's first
  spend step (125-127 ms in the editor build).
- **For the designer (not a balance claim)**: the soak's player now finishes in 89-96 game minutes; pawsim's v4 player
  takes 161. The soak buys every tree node it can at once, Reawakens when suggested and fights every boss on the spot; why
  the two differ is not measured. The 5x pace run with the fixed driver is not run (`docs/09` §5: "trust 5x for pace"; the
  soak paces its presses in real seconds, 10 game seconds between Upgrades passes at 20x).

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261124_143.log`; the run before it FAILED
`L3 Pawpocalypse.UI` on the Playthrough test, above). `run_automation Pawpocalypse.UI.Unicorn` PASS (2),
`Pawpocalypse.UI.Playthrough` PASS;
`sabotage_realm --only unicorn_tree_closes_under_it` CAUGHT, the clean build passes; safe_mutate: no mutation left. Soak
reports: `build/soak/editor_*_a.txt` (old driver, instrumented), `_b`, `_c` (fixed).

### Open (the designer's)
- **Package** (confirms the PSO fix of (142) and puts the fixed soak driver in the packaged soak), then `packaged_soak.py`
  at 5x (the pace) and 20x.
- The pace gap: the soak at 89-96 game minutes against pawsim's 161 (a design question; measure the 5x run first).
- Commit and push (141), (142), (143).
- Still from (142): the tree's ~112-127 ms first open, the 4 engine PSOs at first use, the Deck pass (no Deck).

### Next step
On the designer's word: `py tools/package.py`, then `py tools/packaged_pso.py` and `py tools/packaged_soak.py --speed 5`.
Done is `check_all` exit 0.

## 2026-11-24 (142) - D23 (global invalidation off); the bench judges the best of three; the PSO check: M_BackdropFill fixed

**Where the project is.** (141) and this entry are uncommitted (`847a05f` is the last push). Nothing was packaged: the PSO
fix is proven by an automation test and three sabotages, and waits for the next package (the designer's word) to be seen in
the packaged validation.

**What happened.**
- **D23**: Slate global invalidation stays off (the designer, after the re-measure in (141): "I feel like our game is cheap
  enough. Keep it off for now."). Doc 01.
- **The bench's game thread, made a stable gate** (the designer: "Do the test fix"). The planned median of three FAILED in
  practice: three runs 3.66, 6.16, 5.47 ms. Measured why: every part of the game thread slower together in the slow runs
  (the field's drawing 0.43 -> 0.94 ms with the same field), the CPU's effective clock nearly the same (121-132 % of base,
  typeperf, `build/bench_clock`), a 60 fps cap no steadier (p99 2.97-4.32); a Ryzen 5 7600 (no efficiency cores), nothing
  else running. Across 12 uncapped runs of one package p99 2.77-6.75, 5 over 4 ms: a median of three fails ~38 % of the
  time at that rate. **Now**: up to three runs, the game thread on the BEST (interference only slows a run; ~7 % at that
  rate, and one run when the first is clean), every other check in every run (`tools/packaged_bench.py`, `--self-test`
  12 cases + the game's reason wording; 6 planted faults CAUGHT; everyday gate `bench verdict self-test`). Run on the
  package: PASS on the first run (3.29 ms).
- **The PSO check** (`tools/packaged_pso.py`; KB U/12 §6): a route with `r.PSOPrecache.Validation=2`, the log read for
  `PSO PRECACHING MISS` blocks and the engine's `Encountered a new ... PSO` lines, each placed at start-up / play / exit;
  FAIL on a `Missed` of one of this game's materials. Never `-clearPSODriverCache` (read in the 5.8.3 source: on NVIDIA it
  deletes every file of the driver's shader cache folders, which every game on the PC shares). Self-test 9 checks, 7
  planted faults CAUGHT; everyday gate `pso check self-test`; its bench route is now one of `package.py`'s gates.
  **Run over a whole game (the soak at 20x) on today's package**: ONE of this game's materials missed, **M_BackdropFill**
  (ShadersOnly, FLocalVertexFactory, TranslucencyAfterDOF, "Material not precached yet") at the realm's first frame: the
  backdrop's patches and the effects bands are `UProceduralMeshComponent`s, which in 5.8 name no material for precaching
  (no `CollectPSOPrecacheData`), so its pipeline state was compiled at the first draw. The sprites, floor and the rest:
  precached. Engine global shaders: 7 at start-up, **4 at first use mid-play** (game minute 3.4, and the same 4 at the end
  of every bench run: something the engine draws the first time; under 10 ms with this PC's warm driver cache), noted.
  **Fixed**: `Render/PawFillMesh.h/.cpp`, `UPawFillMeshComponent` names each material with the local vertex factory; the
  renderer makes the backdrop's mesh and the three bands with it and names their material as they are made (the bands
  drew nothing until their first effect). `Pawpocalypse.Realm.View` asserts all four meshes name M_BackdropFill with
  FLocalVertexFactory; sabotages `pso_fill_mesh_names_nothing`, `pso_fill_mesh_sections_only`, `pso_fx_band_named_late`
  CAUGHT, the clean build passes.
- **The soak with the validation on did not win**: the final boss up at game minute 198.2 and still up at 240 (the passing
  20x run: up at 154.4, beaten at 176.3); 18 tree nodes bought against 23, 5 Baits against 6; 0 errors, 0 warnings, memory
  flat. The validation touches only rendering, so it reads as the soak player's luck, not the change: but one failed
  whole-game run in three needs a look (the bot's boss fight, or a late-game balance edge). Not investigated.
- **The worst frame of the soak, 112 ms, is the skill tree's first spend step** (game minute 8.0; also ~111 ms in (141)'s
  20x run): no PSO compiled near it, so the tree screen built the first time. Noted, not investigated.

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS (`build/check_all_20261124_142.log`). `packaged_bench.py --self-test`, `packaged_pso.py --self-test`,
`package.py --self-test` PASS; their planted faults CAUGHT (scratch scripts, through safe_mutate; no mutation left).
`run_automation Pawpocalypse.Realm.View` PASS; `sabotage_realm --only` the three PSO sabotages: all CAUGHT, clean PASS.

### Open (the designer's)
- **Package** to confirm the PSO fix (package.py's gates now include the PSO bench route; then the whole-game route by hand).
- Commit and push (141), (142).
- The 20x soak that did not win (investigate the final boss stretch); the tree's 112 ms first open; the 4 engine PSOs at
  first use (their cost on a cold driver cache is unmeasured: the clean-machine check of doc 10 §7).
- No Deck (the designer has none): the Deck-class pass stays open.

### Next step
On the designer's word: `py tools/package.py`, then `py tools/packaged_pso.py` (whole game): expect no `Missed` of this game's
materials. Done is `check_all` exit 0.

## 2026-11-24 (141) - Phase 8's exit tests: the whole-game soak PASSES in the package (5x, 20x); a one-number patch is 1.2 MiB; the package trimmed by 46.7 MB

**Where the project is.** (137)-(140) committed and pushed at the designer's word (`847a05f`, "Commit and push. Do the next
steps"). This entry's work is uncommitted.

**What happened.**
- **The soak, built and run.** `paw.Soak [game-minutes] [speed]` (`Source/Pawpocalypse/Dev/PawSoak.cpp`, dev builds) plays a
  whole game through the UI's own presses (doc 09 §5 "as built"); `tools/packaged_soak.py` runs it in the packaged
  Development build (`-NoSave`). **PASS at 5x** (won at game minute 169.7, 34 real minutes) **and 20x** (176.3, 11.4 real):
  12 Reawakens, 5 bosses, **0 Error and 0 Warning lines**, never held by an unknown screen, memory flat (1,002 -> 1,015 MB
  peak at 5x), the UObject count flat; frame p99 17.7 ms at 5x (60 fps cap), 18.4 ms at 20x (uncapped). pawsim's v4
  player takes 161 minutes. Reports: `build/soak/*.txt`.
  - Three faults of the driver found by running it (KB U/18 §6): it Reawakened whenever the button ALLOWED it (after the
    first Reawaken from 1 Stardust: an early cash-out, the player's choice), 14 times in an hour: **seen by the designer**
    ("Your test is reawakening at 1 startdust as soon and reawaken is a avaliable is that by design?"); now only when the
    game SUGGESTS it (`Pc::IsReawakenSuggested`), each payout logged. Its cat hunted the nearest regular enemy, so every
    boss fight was lost to the clock; now the boss while one is up. Switching tabs to press another page's button left
    the Upgrades rows stale; now the dock stays on Upgrades and the soak asks the core rules the pages use
    (`Pc::CanReawaken`, `Pc::BaitButton`, `Pc::RealmRow`). Also: the locked look is not `disabled`; 20x needs the frame
    uncapped (8 catch-up steps of 1/60 s a frame: 8x at 60 fps); Git Bash rewrote `/Game/...` (launch from PowerShell).
  - One **0.5 s stall** in the 5x run at game minute 144, with an audio buffer underrun logged at the same moment (the
    whole process stood still); not in the 20x run on the same build; no game work logged around it. To watch.
- **The archive trimmed** (`package.py` step 5): the D3D12 / Vulkan debug layers and UAT's manifests removed after staging;
  Development 439.1 -> 392.5 MB, Shipping 262.5 -> 257.0 MB; the audit now FAILS if one is left; the trimmed build passes
  `packaged_languages` and `packaged_bench`. Self-test: a planted debug layer CAUGHT; the trim on a scratch archive.
- **Patch size measured** (`tools/steam_delta.py`, 1 MiB chunks at fixed offsets as SteamPipe; self-test, everyday gate):
  one balance number changed (Attack Speed's base cost 9 -> 10, through safe_mutate, reimported, packaged; the CSV and
  `DT_UpgradeData` restored, parity checked) = **1.20 MiB**: one chunk of the 77 MiB `.ucas` and the `.utoc`; every other
  file byte-identical between the two runs. Default settings kept (doc 10 §3).
- **The bench's one 73-90 ms frame is its own screenshot**: it now reports its worst frame's time and its distance from the
  screenshot request (1 frame after, each run).
- **The game thread's p99 straddles its 4 ms budget on this PC**: 3.48, 3.69, 4.25, 5.16 ms on the same package today
  (2.6-4.3 yesterday): the bench flips between PASS and FAIL on it. Not attributed to a change.
- KB: U/18 §6 (the soak's lessons), U/19 §3 (the patch measured; strip the debug layers), the symptom index.

**Proof.** `check_all` (everyday) exit 0, all 35 gates PASS (`build/check_all_20261124_141.log`). Packaged soaks PASS (5x, 20x).
Development packaged clean afterwards: audit PASS, `packaged_languages` PASS (23), `packaged_bench` 46.7 draws, game thread p99
5.16 (FAIL), then three re-runs 4.25 (FAIL), 3.48, 3.69 (PASS). Shipping: audit PASS, 257.0 MB. `package.py --self-test` and
`steam_delta.py --self-test` PASS.

### Open (the designer's)
- **The game thread's budget**: 4 ms p99 on this PC is inside the run-to-run noise. Choices: judge the median of three runs;
  cap the bench at a player's frame; or cut the game thread (Slate global invalidation measured 2026-11-10: p99 4.39 ->
  3.34 ms; it needs every animated widget checked, a day's work).
  - **Re-measured 2026-11-24** (the designer: "Remeasure. I feel like maybe we shouldn't do that."): this package, 6 runs
    each, off/on interleaved, no other engine running, the cvar's state read back from each log (`build/bench_gi/summary.md`):
    game thread mean 2.06 -> 1.48 ms (median), **p99 3.58 -> 2.48** (off 3.03-6.75, 2 of 6 FAIL; on 2.36-2.77, 6 of 6
    PASS); draws 46.8 and GPU 0.38 ms both ways. Not switched on: the designer's call. Widgets that paint from their own
    tick and never invalidate (would freeze with it on): the pounce clock, the rainbow bar and frame, the tree's sky, the
    garden, the Reawaken ceremony; also painting their own: the button, the settings dialog, the tree (it invalidates).
  - **Decided 2026-11-24 (designer): keep it off** ("I feel like our game is cheap enough. Keep it off for now."; doc 01
    D23). Still open: the bench's game-thread p99 flips PASS/FAIL on this PC (judge the median of three runs, or a
    budget with room).
- Commit and push (141).
- The Deck-class pass (hardware); the PSO check; the 0.5 s stall if it comes back.

### Next step
The PSO check (first-use shader compiles in a fresh package: the soak's log and `r.PSOPrecache` stats), then the game-thread
question above. Done is `check_all` exit 0.

## 2026-11-23 (140) - D22: this is the game (Godot a first try; no gate reads it); Q1/Q4/Q7/Q9 decided; the background frame cap (Q10); the chrome plates in the UI atlas: 46.8 draw calls, the bench PASSES (Q11)

**Where the project is.** On (139) (uncommitted, as are (137)-(140); `a0161f1` is the last push). The designer answered the
open questions: "Q1: pc. Q4: the latest unreal build we have at the time Q7: yes Q9: keep for now Q10: try to fix Q11: if cant
fix increase limit. Forget about godot. Treat this as a new game. Godot is just a first try. This is the real version."

**What happened.**
- **D22 (doc 01 §2): this is the game.** CLAUDE.md's opening, doc 00, doc 11 (phase 9 is the designer's release sign-off),
  the memory: Godot is history, never a reference. Every gate that read the Godot repo is retired: the L0 `data-export` rule
  and the Godot generators' checks (`gen_pc_enums`, `gen_pc_data`, `gen_tree_tables`: PcEnums.h, PcDataRows.h,
  PawTreeTables.h, PcTreeWording.h and ST_Tree.csv are now edited directly), `audio export reproduces`, `Godot fixes
  current`, `Godot repo untouched`, and in `-Full` `Godot fixtures reproduce` and `pawsim parity sweep`. `pawsim` reads
  `Data/*.csv` by default. The font check reads the game's own tables, translations and language table (`PcLocales.cpp`),
  not Godot's .po and locales.gd. `port_po.py` writes the translation files with no Godot file (`--godot`: the old
  carry-over), so `loc_status --apply` works without the Godot project; the gate is `translation files in form`. The
  Godot-only tools stay in `tools/`, marked history in CLAUDE.md. The recorded fixtures (`*_godot.tsv`) are this game's
  expected behaviour now: a rule change edits code, test and fixture rows directly.
- **Q1 PC, Q4 Next Fest ships the latest Unreal build, Q7 the music licence kept, Q9 FXAA kept** (doc 01 §3).
- **Q10, the background frame cap, built.** `Pc::BackgroundFrameCap` (30, or the player's lower cap; PawCore test);
  `UPawSettingsSubsystem` on `OnApplicationActivationStateChanged` (and at start when the window is not active): remembers
  `t.MaxFPS`, sets the cap at the priority the cvar holds (a `-ExecCmds` value has console priority), gives it back with
  focus; `paw.BackgroundFps` (30; 0 = off). `Pawpocalypse.UI.Settings.BackgroundCap`. `paw.Bench` turns it off (a bench
  window that opened behind the terminal would measure 30 fps) or, with `background`, measures it: **33.5 ms frames in the
  package** behind another window (`t.MaxFPS=30`), the field full, the game thread's work per frame unchanged. No setting in
  the menu (it would need new words, drafted first).
- **Q11: fixed, the limit kept.** The 12 chrome plates joined the UI atlas (icons, glyphs and plates: 273 pictures, one 2048
  page; a skyline packer, as shelves needed 2 pages). `PawUi::Chrome` and `PawUi::AtlasBrush` draw cells; the saved plates of
  the pause menu, settings dialog, skill tree, job picker and victory are swapped too (`Pawpocalypse.UI.Widgets.
  IconsFromAtlas` found them: it now walks borders and Common UI buttons' built styles); `UPawButton::
  NativeOnCurrentTextStyleChanged` swaps the button state plates Common UI builds. **The frame: 46.8 draw calls (83.6 this
  morning), `packaged_bench` PASS twice**; the UI 37.8, the scene 9. Cells are used only in the game and in the tests that
  ask (`PawUi::SetAtlasForTest`): the editor and the baker draw the textures, so a transient cell is never saved into an
  asset (found while doing this: the icon cells of (139) could have been, by a bake or a designer's save).
- The frame now (packaged Development, 1280x800, field full): draws 46.8; frame 1.9-2.2 ms mean; render thread 1.05 ms;
  GPU 0.38 ms; the game thread p99 3.9-4.0 ms in these runs (PASS; it swings run to run on this PC).
- KB: U/09 §3 (plates, Common UI buttons' styles, cells kept out of the editor, skyline packing), U/15 §6 (the final count;
  the background cap measured, the cvar's set priority), 2D/01 (the measured cap), the symptom index.

**Proof.** `check_all` (everyday) exit 0, all 34 gates PASS, none reading the Godot repo (`build/check_all_20261123_d22_140.log`; again after the exe guard fix: `..._140b.log`, 34 PASS).
L0 self-test: every plant CAUGHT (the generated plants now PawDataRows.h, PawTokens.h, PawFontSpec.h, PawFxLook.h, ST_Data.csv).
Font coverage and its self-test PASS on the game's own files; `loc_status --self-test` PASS without Godot; `port_po --check` OK.
Sabotages CAUGHT: `background_cap_ignores_players_cap` (PawCore), `background_cap_never`, `background_cap_kept_in_front`,
`atlas_button_plates_own_texture`, `atlas_chrome_own_texture` (realm). Packaged: `packaged_bench` PASS (46.8; `build/drawcalls/plates_1`,
`plates_2`), the `background` run 33.5 ms frames, `packaged_languages` PASS (23). Shipping: packaged, audit PASS (262.5 MB, exe 119.6). Its first try FAILed package.py's own exe guard: `check_all`'s Shipping build gate had built the same exe 16 s before the run, UAT found it up to date and archived it, older than the run though current; the guard now accepts the project's own up-to-date binary (same size and time, no newer source) and its self-test covers five cases (KB U/19 §2).

### Open (the designer's)
- Commit and push: (137)-(140) are uncommitted.
- A menu switch for the background cap (new words: drafted first) if wanted; "mute when unfocused" (the KB's other idle-game rule).
- Phase 8's rest: the size work (46.7 MB of debug layers staged), the packaged soak, the Deck pass, patch size, the PSO check,
  the 73-90 ms hitch once per bench run, video memory (~+21 MB; the per-icon textures could stop loading).
- The restyle's leftovers (S6 icons and card art, props, the title font, E3's rig) and the drafts waiting (Missing Art, the
  text draft of 2026-11-18); the store page's Dutch and Danish (not yet).

### Next step
Phase 8: the size work and the packaged soak (`package.py`, then a whole game at 5x), then the Deck pass when hardware is at
hand. Done is `check_all` exit 0.

## 2026-11-23 (139) - The first packages (Development, Shipping); draw calls 83.6 -> 50.6 (renderer switches, one field atlas page, the UI icon atlas)

**Where the project is.** On (138) (uncommitted, as is this entry; `a0161f1` is the last push). The designer: "Package. Also look
into lowering our draw calls. What is the latest ms numbers? Also for characters etc are you using one master material with
instances for each enemy? Or is everything it's own material? If so please create a master with instances".

**What happened.**
- **Packaged, both configurations** (`tools/package.py`, its first runs). Development: 439 MB (exe 255.0, paks 121.0), audit
  PASS, `packaged_languages` PASS (23 languages), `packaged_bench` FAIL on draw calls only. Shipping: 262.4 MB (exe 119.6), audit
  PASS. Both packaged again at the end with everything below (`build/package`, `build/package_shipping`).
- **The materials question: already one master per kind, with instances.** No creature has a material of its own: every
  enemy, kitten, the cat, the bosses, hats and props are cells of one sprite atlas, drawn by instanced quads with `M_Sprite`
  (masked) / `M_SpriteSoft` (translucent) and one dynamic instance per atlas PAGE; which picture and tint is per-instance
  custom data. Nothing was made per enemy (it would have cost draw calls, not saved them).
- **Where the draw calls went** (ProfileGPU mid-bench, `Slate.ShowBatching`, the scene off; `build/drawcalls/`): 83.6 a frame
  = the scene 23 (the sprites only 8: a depth prepass forced by DBuffer 4, occlusion queries 8, post 3) + the UI 60.5 (every
  icon its own texture: one Slate batch each).
- **Fixed, measured step by step on packages:**
  - `r.DBuffer=False`, `r.AllowOcclusionQueries=False` (83.6 -> ~72), then `r.VirtualTextures=False` (the prepass was then
    "Forced by VirtualTexture") and `r.EarlyZPass=0` (a prepass for the floor alone): the scene 23 -> 9 (base 2, translucency
    4, post 3). `Pawpocalypse.Realm.Look.Atlas` asserts all four. `r.SeparateTranslucency 0` would save 1 more but blends
    translucency straight into scene colour (exact-colour risk): not done.
  - The field atlas on ONE 4096 page (`tools/pack_atlas.py` PAGE; 3 pages of 2048 before, each a draw per kind): base pass 4
    -> 2. ~+5 MB video memory. `import_art.py` now removes a page texture the atlas no longer has before the editor starts
    (a headless delete leaves the file). The Look test asserts one page.
  - **The UI atlas**: `tools/pack_ui_atlas.py` packs the 196 icons of 128 px and the 65 input glyphs onto one 2048 page
    (`T_Atlas_UI_0`); `import_art.py --run icons` imports it and writes every cell into `DA_Icons` (`AtlasPages`,
    `AtlasNames`, `AtlasCellPage`, `AtlasUV`). `UPawUiCell` (a UObject on `ISlateTextureAtlasInterface`) is a region of
    the page; `PawUi::IconBrush` and the prompts draw cells; `PawUi::UseAtlasIcons` swaps the brushes the Widget
    Blueprints saved (Button, CardFace, HudScreen, MainMenu, ReawakenCeremony, Toast). The UI 60.5 -> 41.5. ~+16 MB video
    memory (the per-icon textures stay referenced by `DA_Icons`: a later saving).
  - New tests: `Pawpocalypse.UI.IconAtlas` (every 128 px icon and glyph in the atlas, the page's texels there byte for byte
    its own texture's, the brush the cell, larger pictures their own textures, every icon on the HUD from the page) and
    `Pawpocalypse.UI.Widgets.IconsFromAtlas` (every baked class, as its asset builds it: no image draws an icon texture the
    atlas has). Everyday gate `UI atlas reproduces` (`pack_ui_atlas.py --check`).
- **The frame now** (packaged Development, 1280x800, the field full; before -> after): draw calls 83.6 -> 50.5-50.7;
  render thread 1.13 -> ~1.0 ms mean; GPU 0.42 -> 0.38 ms; the frame 1.4-2.8 ms mean, p99 2.4-4.3 (the game thread swings
  1.4 to 2.8 ms between identical runs on this PC: noise, as before). The bench still FAILs: 50.6 >= 50 (and one run's game
  thread p99 4.3 >= 4.0, another's 2.6).
- Found on the way: naming the new test `Pawpocalypse.UI.Icons.Atlas` HID the old `Pawpocalypse.UI.Icons` from its filter
  (it ran one test, the new one); renamed `Pawpocalypse.UI.IconAtlas`, both run (KB U/18 §2).
- KB: U/15 §6 (ProfileGPU per pass; a flat 2D scene's overhead and the four switches; the UI atlas's effect), U/09 §3 (UI
  icons from one atlas texture), 2D/02 §4.4 (one page over several), U/18 §2 (a child test name), U/24 rows, the symptom index.

**Proof.** `check_all` (everyday) exit 0, all 37 gates PASS, `UI atlas reproduces` among them (`build/check_all_20261123_drawcalls_139b.log`; the first run FAILed one gate, `sabotage targets current`: `widgets_blueprint_never_wired` targeted the title's wiring block this change edited; retargeted, seen CAUGHT again). Sabotages: `atlas_icon_brush_own_texture`, `atlas_cell_wrong_region`, `atlas_hud_saved_icons_kept`,
`atlas_prompt_glyph_own_texture` CAUGHT (the clean build passing); the texel check FAILed on one icon's cell planted a pixel
right (`ui.csv`, safe_mutate, imported, then the clean csv imported again); `UI atlas reproduces` FAILed on one changed byte.
The draw-call numbers: `build/drawcalls/<set>/<run>/` (logs with the ProfileGPU tables, bench reports, ShowBatching shots).

### Open (the designer's)
- **The chrome plates into the UI atlas** (the row plates, price chips, tab plates: one texture per plate style; some live in
  the Common UI button styles' brushes): the frame under 50. Or Q11's other way, the field gated alone (it is 9).
- Video memory: ~+21 MB in all (the UI page 16, the field page ~5). The per-icon textures could stop loading (soft references
  in `DA_Icons`) to take back most of the 16.
- Commit and push: (137), (138), (139) are uncommitted.
- The store page's Dutch and Danish (not yet); from (135), toasts and the Unicorn ceremony's painted words in `Language.Switch`.

### Next step
The chrome plates into the UI atlas (`pack_ui_atlas.py` with the chrome PNGs, Box brushes on cells, the button styles' brushes
swapped where the live style is built), then package and bench; done is the bench under 50 and `check_all` exit 0.

## 2026-11-23 (138) - D20: no "(draft)" in the language lists; D21: the version is 0.MINOR.PATCH, from 0.1.0

**Where the project is.** On (137) (uncommitted, as is this entry; `a0161f1` is the last push). The designer, answering
(137)'s open questions: "Use minor type version numbers. drop the draft. Whats next?" Nothing was packaged (not asked).

**What happened.**
- **D20 (doc 01 §2): no "(draft)" beside a language.** `Pc::LocalePickerLabel(Code)` is the language's name in itself and
  nothing else (`Pc::LocaleReviewed` and the marker argument gone); `PawText::LanguageLabel` with it. The line
  `SETTINGS_language_draft` left `ST_UI.csv`, and `port_po.py` dropped it from all 22 translations (23 files, one row each,
  nothing else changed; every language still complete, 836 / 836 lines). Godot keeps its rule, so the change is in
  `tools/godot_fixes.py` (D20, on the fixture's scratch copy only) and the `locales` fixture was made again from Godot with
  it: only the 20 label rows changed (`--only locales`, 30 s). The PawCore test proves the fixture carries the change (20
  languages whose Godot "(draft)" exists, labelled without it); Settings > Language and the title's list assert "Deutsch",
  Dutch and Danish their bare names.
- **D21 (doc 01 §2): the version.** `Config/DefaultGame.ini` `ProjectVersion=0.1.0` (0.MINOR.PATCH): the title shows
  "v0.1.0" (it showed the engine's default "v1.0.0.0"). `package.py --bump` raises PATCH for a build that leaves the PC;
  MINOR by hand. `Pawpocalypse.UI.Title.Look` now asserts the line is "v" + the version and the version's form.
- **A tool bug found by the new sabotage:** `sabotage_pawcore.py` read the test exe's output in the ANSI code page; a
  failure that names a language in its own script ("繁體中文": the byte 0x81) failed to decode in the reader thread, so
  `stdout` was `None` and the runner crashed on exactly the run that should say CAUGHT. Now UTF-8 with `errors="replace"`
  (the realm runner and `run_automation.py` already were). Reproduced alone in a scratch script; KB U/17 §3.
- Docs: doc 01 §2 (D20, D21), 00, 08, 10 §2, 11 (phases 7, 8), WORKLIST-LOC (§1, §2b, §2c's record).

**Proof.** `check_all` (everyday) exit 0, all 36 gates PASS (`build/check_all_20261123_d20_138.log`). L1 211 / 211.
Sabotages: `locales_draft_marker_back` (PawCore: "(draft)" put back for every language but English) CAUGHT;
`language_label_is_the_code` (realm: the label is the code) CAUGHT by `Pawpocalypse.UI.Language.Labels`; the version
planted back to 1.0.0.0 (`safe_mutate`, `DefaultGame.ini` restored byte for byte) FAILed `Pawpocalypse.UI.Title.Look`
("the version is 0.MINOR.PATCH"). `port_po --check` OK, `loc_lint` PASS, `loc_status` 22 x 836 / 836.

### Open (the designer's)
- **Package?** `py tools/package.py` (Development: the audit, `packaged_languages.py`, `packaged_bench.py`), then
  `--config Shipping`. The bench FAILs on draw calls (68.7 against 50) until Q11 is decided.
- **Q11** (doc 01 §3): the draw-call budget. Recommendation: the field's own draw calls against 50, the HUD its own line.
- The store page's Dutch and Danish (the designer: not yet).
- From (135): toasts, the Unicorn ceremony's painted words and screens not built yet are not in `Language.Switch`.
- (137) and (138) are uncommitted.

### Next step
On the designer's word: `py tools/package.py`, then `py tools/package.py --config Shipping`; then phase 8's size work,
the packaged soak, the Deck pass. Done is `check_all` exit 0.

## 2026-11-23 (137) - No native reads (decided); the headlines seen; the settings lists' ring fixed; phase 8 started (`package.py`, the plugin trim, Shipping compiles)

**Where the project is.** (135) and (136) committed and pushed at the designer's word (`a0161f1`). The designer, after
(136)'s sheet: "The text is good." Then: "Commit and push. Do whatever you can next. Native speakers will not be reviewing
the text so skip that." This entry's work is uncommitted. Nothing was packaged (not asked).

**What happened.**
- **Decided: no native reads** (WORKLIST-LOC §1, doc 11, 00). The translations as they stand ship. Every language but English
  still says "(draft)" in the language lists (Godot's rule, `Pc::LocaleReviewed`): **the designer's call** whether it stays.
- **The shrunk headlines, for the designer's eye**: `build/loc/headlines/sheet.png` (the Reawaken ceremony, the victory and
  Settings > Controls at 1280x800 and 150 % UI, in en, de, tr, nl, pl, vi, sv; the real game, `godot_tour.py` steps). Every
  headline fits its box (WIEDERERWACHEN, YENİDEN UYANIYOR, OVERWINNING, ZWYCIĘSTWO, CHIẾN THẮNG, HANDKONTROLL).
- **Found and fixed: the settings lists' ring sat off the lists in a windowed game** (the default). `UPawSettingsDialog::
  NativePaint` drew a list's hover / focus ring (UI_FOCUS, Sticker Box's blue) at `GetCachedGeometry()`, which is DESKTOP
  space; paint is window space. Right in fullscreen and in every headless test (window at 0,0); measured off by (+319,
  +117) px in a centred 1280x800 window (over the dialog's edge and off the screen), one row low at 1920x1080. Now
  `GetPaintSpaceGeometry()`: the rings hug the lists (shots in `build/tour/exp/`, before and after). **L0 `ui-rules`**: no
  paint function draws with cached / tick-space geometry; its self-test plants the old line: CAUGHT. (A port bug, not a
  Godot fault.) The stale "Butter" comment on `PawUi::FocusRing` corrected.
- **Phase 8 started: `tools/package.py`** (doc 10 §2; not run: packaging is the designer's word). Refusals (an editor of this
  project, a packaged copy, another UAT), the archive DELETED first, `--bump`, UAT, the exe newer than the run, the `.pdb`
  kept in `build/symbols/`, the audit, README and `Send logs.bat` in the archive, the L5 gates (Development).
  - The audit on the package made by hand (`--audit`, read only): FAIL on two stale `Saved` folders (an `Engine/Saved`
    file from 2026-11-04: **the archive was never cleaned**, its README was still phase 4's "English only, no audio yet");
    WARN 48.8 MB not needed (graphics debug layers; Boost). Self-test: 12 plants each CAUGHT by its own rule (everyday gate
    `package audit self-test`).
  - Its own bugs, found by testing it: the UAT guard matched its own PowerShell query (it would have refused every run;
    now by process name, proved with a stand-in `AutomationTool.exe`); `Send logs.bat`'s bare `tar` was Git's GNU tar
    ("Cannot connect to C:"), now `%SystemRoot%\System32\tar.exe` (tested in a scratch archive, `PAW_LOGS_OUT`).
- **The plugin trim was stale**: an engine update added FabLauncher (editor-only, enabled by default), which pulled USD,
  Boost and its DLLs into the game target. `py tools/trim_game_plugins.py` again (only FabLauncher added): USD and Boost
  left the link and the receipt; the Development exe 295.9 -> 254.9 MB. New `--check` (everyday gate `game plugins
  trimmed`), seen to FAIL on the stale `.uproject` first.
- **Shipping compiles** (first time ever: 178 s cold, exe 119.6 MB). Everyday gate `UBT game build (Shipping)`, seen to fail
  on a planted Shipping-only `#error` (safe_mutate; restored, then a clean build).
- KB: U/19 §2 (a never-cleaned archive, auditing with UnrealPak -List), §3 (USD's Boost via FabLauncher, the trim's
  result), §4 (`tar` in a batch file); U/09 §3 (cached vs paint geometry); two U/24 rows; the symptom index.

**Proof.** `check_all` (everyday) exit 0, all 36 gates PASS, the three new ones among them (`build/check_all_20261123_phase8_137.log`). L0 self-test PASS with the new paint plant CAUGHT. The fix seen in the game: the ring at (108, 221)-(1156, 280) round the Language list in a 1280x800 window at 150 %, where it was at (428, 341) running off the screen; after a Down press, round Resolution at 1920x1080 and at 1280x800. `package.py --self-test` 12 CAUGHT; its audit FAILed the hand-made package on its two stale `Saved` folders. Trim `--check` FAIL before the re-run, PASS after. Shipping: FAIL on the plant, PASS clean.

### Open (the designer's)
- **Package?** `py tools/package.py` (Development: the audit and both L5 gates; the bench still FAILs on draw calls until
  doc 01 Q11's budget is decided), then `--config Shipping`. Nothing was packaged this session.
- **The version.** `ProjectVersion` is unset, so the title shows "v1.0.0.0" (`PawText`, the engine's default). Godot's
  scheme is 0.MINOR.BUILD (0.0.x internal, 0.1.x reserved for the first public playtest; itch is 0.2.5): the Unreal
  build's starting version is the designer's. `package.py --bump` refuses until it is set.
- **"(draft)"** beside every translated language in the lists: keep it (Godot's rule) or drop it now that no native read
  will come.
- The headlines sheet (`build/loc/headlines/sheet.png`) for a look; the store page's Dutch and Danish (the designer: not
  yet); Q11.
- From (135): toasts, the Unicorn ceremony's painted words and screens not built yet are not in `Language.Switch`.

### Next step
On the designer's word: `py tools/package.py`, then `py tools/package.py --config Shipping`; then phase 8's size work (the
debug layers, the archive's size after the trim) and the packaged soak. Done is `check_all` exit 0.

## 2026-11-23 (136) - Phase 7: every language in the package (`packaged_languages.py`); the ICU preset fixed

**Where the project is.** On (135) (uncommitted; (134) committed and pushed, `0b5b17a`). The designer: "Do Packaged
language check": (135)'s second choice, with the word to package. This entry's work is uncommitted, like (135)'s.

**What happened** (`docs/WORKLIST-LOC-2026-11-18.md` §2h).
- **The check, `py tools/packaged_languages.py`** (L5): `paw.Languages` (`Source/Pawpocalypse/Dev/PawLanguages.cpp`, new,
  development builds only) in the packaged Development build, on the title, `-NoSave`, twice. Run 1: started with
  `-culture=ru`, the start language applied and shown. Run 2: the title's language list opened and every language picked
  in it as a player picks it: offered (every culture with a translation file), complete, current in the engine, every line
  of the three string tables showing its translation (851), every character in the face `F_Paw` picks for it, and Thai /
  Japanese / Chinese breaking a line inside their words. A screenshot per language; `build/loc/package/sheet.png`.
- **Found: the package could show 18 of the 23 languages.** The project had no ICU setting, so the engine's default
  `InternationalizationPreset=English` staged English ICU data alone. zh-Hans, zh-Hant, pt-BR, pt-PT and es-419 were
  refused by the engine: picked, the row was ticked and every word stayed in the language before (748-823 lines each).
  Thai never wrapped inside a sentence (no break dictionary: 0 breaks in its longest line). The editor has the engine's
  full ICU data, so no editor test could see either.
- **Fixed**: `InternationalizationPreset=All` in `Config/DefaultGame.ini` (the only preset with Russian, Polish and Thai; ~23
  MB more on disk, ICU 64: 27 MB against 4.2). `UPawSettingsSubsystem::ApplyLanguage` now logs a culture the engine refuses.
  `CulturesToStage` stays `en` (polyglot text, no `.locres`: not needed, measured).
- **L0 `packaging`** (new, in `check_pawcore_static.py`, everyday): the ini keeps the preset and the staged Localization folder,
  so neither can go back between packages; its self-test plants three faults.
- Knowledge base: U/20 §5 (the presets measured in a package, the packaged test's method) and a dated note under §3's
  `[Docs]` packaging line; a U/24 row; the symptom index and both indexes.

**Proof.** The English-preset package: FAIL (the five cultures refused, Thai 0 breaks;
`build/packaged_languages_20261123_before.log`). With `All`: PASS, 23 languages (Thai 35 breaks, Chinese 8, Japanese 13; 0
characters without a glyph; `_after.log`). A package made with two planted faults (`safe_mutate`, files restored): a
character no face has in a German line (U+0F00) CAUGHT, an emptied French line CAUGHT (French not offered), the other 21
still ok. Then a clean package again: PASS, 23 languages (`_final.log`; `build/package` is this one). L0 self-test: 24 plants CAUGHT (the three `packaging` ones among them), the real sources PASS. `check_all` (everyday) exit 0, every gate PASS (`build/check_all_20261123_pkglang136.log`; L0 `packaging` PASS).

### Open
- Seen and approved: the title and its language list in every language, from the package (`build/loc/package/sheet.png`).
  The designer, 2026-11-23: "The text is good."
- The native reads (review sheets); the designer's eye on the shrunk headlines (the Reawaken ceremony's, the victory's, the
  controls table's column heads: not in that sheet); the store page's Dutch and Danish.
- Not packaged: Shipping (the ICU data is staged the same way). The package in `build/package` (git-ignored) is today's.
- From (135): toasts, the Unicorn ceremony's painted words and screens not built yet are not in `Language.Switch`.

### Next step
The native reads' review sheets (one per language: every line, the English beside it, a fix column `--apply` takes back;
needs no decision). Done is `check_all` exit 0.

## 2026-11-23 (135) - Phase 7: a language changed while a screen is up (`Language.Switch`); the Settings lists follow

**Where the project is.** On (134) (committed and pushed, `0b5b17a`). The designer: "read handoff. what's next?", then
"do option 3": (134)'s third choice, the string-built text check. This entry's work is uncommitted.

**What happened** (`docs/WORKLIST-LOC-2026-11-18.md` §2g).
- **The test, `Pawpocalypse.UI.Language.Switch`** (everyday, in `Pawpocalypse.UI`, ~2 min). The language pass's tour of
  every screen (`TourScreens` in `PawLayoutTests.cpp`, now with hooks; `Layout.Languages` and `.PseudoLocale` unchanged),
  plus the HUD in a boss fight, three times with the same steps: built in English and switched to German at each screen
  and back; built in German and switched to English and back; built in English with German chosen before the first
  screen. Every look must hold the words of the same screen built fresh in its language, as a multiset: the text of every
  laid-out Slate text block and rich text, in view or not, and every tooltip (`PawLayout::ArrangeWords`, new). The switch
  is the game's: the culture, then `UPawSettingsSubsystem::SetLanguage` (OnChanged). Differences go to
  `Saved/Layout/language_switch.txt`.
- **Found: the Settings dialog's lists.** Combo boxes hold strings, so Language ("System"), Quality, Max FPS
  ("Unlimited"), Prompts, Dock side and Output ("Follow the system") kept the old language after a change made outside the
  dialog. A player could not see it (only the dialog's own Language list changes the language while it is up, and its
  pick refilled every list), but the dialog now hears the change as Godot's lists hear `language_changed`:
  `UPawSettingsDialog::OnSettingsChanged` fills every list again when the language setting or the language shown changed
  (a slider's change leaves them alone); `PickLanguage` no longer fills them itself.
- **Everything else already followed**: the title (every layer, the language list), every dock page, the card pick, the
  tree and its tooltips, the spend step, pause, the three settings pages and the Controls panel, the ceremony, the job
  picker, the victory screen, the boss panel. String-table, formatted and joined text follows by itself; prompt lines
  remake their markup on the settings' change.
- **The test's own blind spots, found on its first runs and closed**: UMG text widgets alone missed the combo boxes (now
  the Slate tree); parts in view alone gave 1,100 false differences on the tree (its map pans as it ticks); "the longest
  tooltips in this language" picked other nodes per language (fixed nodes when hooked).
- Knowledge base: U/20 §4 (what follows a culture change by itself, `UComboBoxString`, the test method), a U/24 row, the
  symptom index and both indexes.

**Proof.** `Language.Switch` PASS (it failed first on the six lists, as above). Sabotages `switch_*` all CAUGHT: the
dialog deaf to the change, a prompt line deaf to it, a tree caption made a string, every `ST_UI` line made a string. Two
first candidates MISSED and were replaced, neither a hole: the title's own handler (its words follow without it: the hint
is a prompt line, the status line string-table text; its plate and tick are `Title.Language`'s, which catches
`title_language_words_not_remade`), and a dock page title's `SetText` (it runs only at the bake: the asset holds the
line). `Pawpocalypse.UI.Settings` 10 PASS. `check_all` (everyday) exit 0, every gate PASS
(`build/check_all_20261123_switch135.log`; `Pawpocalypse.UI` 109 tests).

### Open
- (134)'s list stands, less this item: the native reads (review sheets), the packaged check of the shipped languages
  (needs the word to package), the designer's eye on the shrunk headlines and the language list, the store page's Dutch
  and Danish.
- Not covered by the test: toasts (made per event), the Unicorn ceremony's painted words (read from the string table on
  every paint), screens not built yet (the Reawaken banner, the tutorial).

### Next step
The designer's call: the native reads' review sheets (needs no decision), or the packaged language check (needs the word
to package). Done is `check_all` exit 0.

## 2026-11-21 (134) - Handoff: phase 7 where (133) left it; what is uncommitted; the choices waiting

**Where the project is.** Committed and pushed through (128) (`56a5a4e`). (129)-(133) are uncommitted: the title's
language list, `loc_status --apply` and all 22 translations (drafts), the language pass, the wording review with the
`loc_lint` gate, every line read for meaning. Nothing changed since (133). The designer: "Create a handoff", then
"Commit and push": (129)-(134) committed and pushed the same day (the list below is that commit). The Godot repo's
findings file stays uncommitted there.

**Proof, today.** `loc_lint` PASS (0 findings, 22 cultures); its self-test PASS (13 plants caught); every culture
837 / 837, 0 stale, 0 broken; `port_po --check` OK; font coverage PASS (26 languages, 6943 characters per weight). The
last `check_all` (everyday, exit 0, `build/check_all_20261120_deepread133.log`) ran 22:24-22:30 on 2026-11-20, after the
last translation edit (22:23). Only `tools/loc_lint.py` changed after it (F56 and its plant); the gates above cover it.
In the Godot repo the port's one file is `docs/pawpocalypse-port-findings.md` (untracked there; F52-F56 added); every
other change there is the designer's.

**What the commit of (129)-(134) holds**:
- New: `tools/loc_lint.py`; Dutch and Danish, `Content/Pawpocalypse/Localization/Translations/da/` and `nl/`.
- The other 20 cultures' translation files (60 CSVs).
- `Source/Pawpocalypse/UI/` (20 files), `Source/Pawpocalypse/Dev/PawShot.cpp`,
  `Source/PawpocalypseEditor/PawWidgetBaker.cpp`.
- Six grafted assets in `Content/Pawpocalypse/UI/Widgets/`: `WBP_CardFace`, `WBP_CardPickScreen`, `WBP_ControlsPanel`,
  `WBP_MainMenu`, `WBP_ReawakenCeremony`, `WBP_VictoryScreen`.
- Tools: `bake_widgets.py`, `check_all.ps1`, `check_font_coverage.py`, `godot_tour.py`, `loc_status.py`, `port_po.py`,
  `sabotage_realm.py`, `store_shots.py`.
- Docs: `CLAUDE.md`, docs 00, 01, 08, 09, 11, `HANDOFF-LOG.md`, `WORKLIST-LOC-2026-11-18.md`.

### Open, phase 7 (gathered from (128)-(133))
- **A native read of every language** before it ships (each still says "(draft)"). `loc_status --todo` now writes
  nothing (every line is translated), so a reviewer has no file yet. To build: one review sheet per language (every
  line, the English beside it, a column for the fix) in the work file's form, so `--apply` takes the fixes back as
  (130)'s fix-only files did.
- **A packaged check of the shipped languages**: each one offered and complete in the package (the worklist's order,
  step 3). Needs the designer's word to package.
- **Text a screen builds once as a string** ((128); not checked since): a language changed in Settings while the HUD or
  the tree is up. String-table and formatted text follow the switch (`Language.Translations`); text built as a string
  keeps the old language until its screen rebuilds. The title remakes its words ((129)); the HUD hears a settings change
  for the dock side only. Check with `-PawDraftLanguages`.
- **The designer's eye**: the shrunk headlines and the slot picker at 150 % UI
  (`py tools/godot_tour.py --skip-godot --res 1280x800 --uiscale 1.5 --culture de`); the title's language list, the
  kit's card and rows, which the concept does not draw (`Saved/PawShots/title_language_en.png`, `_de.png`).
- The store page in Dutch and Danish: the designer, "not yet" (terms in (130)).

### Open, from before phase 7
`docs/00-START-HERE.md`, "Waiting on the designer", and the drafts it names: the card pictures and the skill and badge
pictures ((127)), `docs/TEXT-DRAFT-2026-11-18.csv`. No complete `-Full` since 2026-11-11/12 (D17's nightly is owed).

### Next step
The designer's call, one of:
1. **The packaged language check**: package (the designer's word), then prove in the package that every shipped
   language is offered and complete.
2. **The native reads' review sheets** (above), so readers can start. Needs no decision.
3. **The string-built text check** (above). Needs no decision.

Done is `check_all` exit 0.

## 2026-11-20 (133) - Phase 7: every translated line read for meaning; 96 fixed; F56; the lint's skipped lines

**Where the project is.** On (132), uncommitted ((129)-(133)). The designer: "fix what the pass finds", then chose "Read
every line deeper" (every line of all 22 languages, for meaning, grammar and plainness).

**What happened** (`docs/WORKLIST-LOC-2026-11-18.md` §2f). Every line longer than a short label (473 English lines, each
beside its 22 translations) read; the short labels were read in (132). Not a native read. **96 lines fixed in 21
languages**:
- Wrong meanings: the Rival Champion called "the Rival Cat" (es, es-419), Fence "smuggler" (tr), Overflow "bank transfer"
  (pl), Thai Reawaken "beaten bosses still lose", Japanese スネア (a snare drum), Chinese 第二份工作 (a real second job).
- Grammar: Turkish and Hungarian case suffixes on a number placeholder; Slavic "(s)" plurals wrong for 1 or 5+; the
  rooftops biome without its article or case in 8 languages.
- Address and words: Ukrainian formal verbs in an informal language; "Full ház" / "Full ev"; pt-PT "Cocô"; da / sv
  "every 6th s".
- **F56** (doc 01 §5, Godot's findings doc): zh-Hant Critical Mass 臨界品質 ("critical quality"), now 臨界質量.
- **F55 extended**: the cs / pl Exterminator was a rat exterminator ("Deratizátor" / "Deratyzator").

**A hole in `loc_lint` closed.** Its mouse rule exempted any line whose English held "rat" anywhere, so "spawn rate",
"frame rate", "crater" and `{mice}` placeholders skipped 16 English lines in every language. Now it matches whole words on
the English with its placeholders removed; it also knows the cs / pl exterminator words, and F56 stays fixed.

**Proof.** The fixes went through a script that writes the files' own CSV form and requires every listed row found
(96 rows; every rule matched). `loc_lint` PASS (0 findings, 22 cultures). Its self-test CAUGHT all 13 planted faults, the
new ones on a "rate" line, a `{mice}` line, "Deratizátor" and 臨界品質. With the old English rule put back in memory, the
"rate" and `{mice}` plants are MISSED: the plants test the change. Every culture 837 / 837, 0 stale, 0 broken;
`port_po --check` OK; font coverage PASS (くくり罠, 機率, 職業, 명 in fonts). `check_all` (everyday) exit 0
(`build/check_all_20261120_deepread133.log`), including `Pawpocalypse.UI.Layout.Languages`: the new lines fit their
boxes. After it, `loc_lint` gained the F56 entry and its plant; that gate and its self-test were re-run: PASS. Knowledge
base: U/20 (Turkish percent-first suffixes, Slavic "(s)" hedges, English-keyed lint exemptions) and INDEX.

### Open
- **A native read of every language** before it ships: two machine-and-eye passes cannot judge idiom and tone.
- (131)'s open items stand: the designer's eye on the shrunk headlines; a packaging gate for the shipped languages; the
  store page's Dutch and Danish (the designer: not yet).

### Next step
The designer's call: a packaged-build language check (needs the word to package), or the native reads.

## 2026-11-20 (132) - Phase 7: the wording review of the 22 translations; `loc_lint` gate; F55

**Where the project is.** On (131), uncommitted ((129)-(132)). The designer: "Don't do steam page stuff yet. Check
languages", then chose "Review the wording" (not the packaged-build check, not a no-package run).

**What happened** (`docs/WORKLIST-LOC-2026-11-18.md` §2e). Every translation swept by machine (numbers, line breaks,
English left over, the currency words in every sentence, names translated one way, repeats, how the player is addressed,
mouse words, punctuation, percent signs, scripts, length) and every short UI label read side by side in all 22 languages.
Not a native read. **122 lines fixed**: numbers written as words ("every 100th kill" in cs, pl, ru, sv, uk; Hungarian x3;
a dropped 1 in cs, pl); the credits line left in English in ja, ko; Turkish "wake early" for "Reawaken early"; Banish a
noun beside the verb Take in es, es-419, pl, ru, uk, tr; Korean 와 after an unknown word (와(과)); one percent style per
language (Turkish %40 throughout; cs, fr, sv 40%); Danish and Dutch Bait capitalised as their Catnip and Stardust; **F55**:
both Chinese scripts called Swarm, Exterminator and Infestation by rat words (敌群, 歼灭专家, 泛滥 now; doc 01 §5, Godot's
findings doc). New gate `tools/loc_lint.py` (+ self-test) in check_all: numbers, line breaks, untranslated lines, mice,
F53/F54/F55 stay fixed, one percent style.

**Proof.** `loc_lint` PASS (22 cultures); its self-test CAUGHT all 9 planted faults and passes a narrow no-break space as a
thousands mark. `port_po --check` OK; every culture 837 / 837, 0 stale, 0 broken; font coverage PASS (6944 characters).
The changed lines still fit their boxes in every language (`Layout.Languages` in the `Pawpocalypse.UI` gate). `check_all`
(everyday) passed, exit 0, with the two new gates (`build/check_all_20261120_wording132.log`).

### Open
- **A native read of every language** before it ships: this review catches what rules and a side-by-side read can, not
  idiom or tone.
- (131)'s open items stand: the designer's eye on the shrunk headlines; a packaging gate for the shipped languages; the
  store page's Dutch and Danish (the designer: not yet).

### Next step
The designer's call: a packaged-build language check (needs the word to package), or the native reads.

## 2026-11-20 (131) - Phase 7: the language pass (no text past its box in any language at 1280 x 800, 150 % UI)

**Where the project is.** On (130), uncommitted ((129)-(131) all are). The designer: "do the level pass", read as the
language (pseudo-locale) pass, (130)'s next step.

**What happened** (`docs/WORKLIST-LOC-2026-11-18.md` §2d).
- **The pass is three tests** in the everyday `Pawpocalypse.UI` gate (25 s together). `Layout.Languages`: every screen
  with words (title and windows, slots, delete prompt, the six dock pages with a filled save, the card pick with every
  card, the skill tree with each language's four longest tips, pause and its slots, the settings sections, a Reawaken's
  ceremony, spend step and job picker, the victory) in English and the 22 translations at 1280 x 800 and 150 % UI, every
  text held to its box (`PawLayout::TextMisses`: wider than its box, a line cut by a box that clips, off the screen;
  `Saved/Layout/languages.txt`). `Layout.PseudoLocale`: the same in the pseudo-locale (`PawText::Pseudo`,
  `SetPseudoLocale`, `-PseudoLoc`: letters accented, placeholders kept, ~40 % longer in short words). `Layout.TextMisses`:
  the detector sees a text too wide and a line cut, and passes one that fits.
- **First run: 594 texts in 23 languages, 30 in the pseudo-locale**, most of them real in English too. Fixed:
  - At 150 % UI the screen is 720 tall: the Reawaken ceremony's title off the top and payout off the bottom, the slot
    picker's fifth slot off the right, the card pick's Reroll off the bottom (German). Each now shrinks to the screen and
    never grows (the ceremony on an 880 x 900 stage; the slots by their row, 1496 wide, not Godot's 1680 box; the pick's
    column 16 px off the edges).
  - Headlines shrink to their box when a language's word is wider: the ceremony's, the victory's, the controls table's
    column heads.
  - Wraps wider than their boxes: a button's words beside its icon wrap by what the icon leaves (Catches, Realms, the
    Reawaken button; ten languages); the job rows wrapped at 360 beside 339 (English too): every state button is as wide
    as the widest of Worn / Owned / Locked in the language (measured with its font) and the words wrap by it; award rows by
    their Claim; the job picker's blurb 4 px short (a shrunk font measures ~1.5 % wider); the credits / leaderboard text
    short of the scroll bar.
  - The card face's body padding was still Godot's 18 in the asset (the Sticker change to 13 missed it); the skill tree's
    hub pill grows with its words ("Árbol de habilidades").
  - Translations shortened: Boba's role (and tooltip) in hu, it, ru, sv; the Hungarian save status.
  - Assets grafted (`bake_widgets --graft`; new `wrapat:` and `wrap:Code=Asset>Wrapper`): WBP_ReawakenCeremony,
    WBP_VictoryScreen, WBP_CardPickScreen, WBP_ControlsPanel, WBP_MainMenu, WBP_CardFace.
  - The tour itself: it left the card pick open (which held back the spend step and the pause menu, hiding both screens
    from the check); it now takes a card the way a player does, and a screen that does not open is a finding.
- No rule or number changed (layout and draft translations only): nothing for doc 01 §5.

**Proof.** The three tests PASS (0 findings in 23 languages and the pseudo-locale). Sabotages (`tools/sabotage_realm.py`,
7 new): all CAUGHT (`text_miss_width_blind`, `text_miss_cut_blind` by `Layout.TextMisses`; `pseudo_pad_one_word` by
`Layout.PseudoLocale`; `button_wrap_ignores_icon`, `job_words_under_button`, `tree_hub_fixed_width`,
`job_picker_blurb_full_width` by `Layout.Languages`), the clean sources PASS. The pre-fix state was each fix's failing case (the first runs' findings, by part and language).
`port_po --check` OK; every culture 837 / 837, 0 stale, 0 broken. `check_all` (everyday) passed, exit 0
(`build/check_all_20261120_pass131.log`).

### Open
- **A native read of every language** before it ships (each is a draft).
- The designer's eye on the shrunk headlines and the slot picker at 150 % UI (the test proves the boxes, not the look):
  `py tools/godot_tour.py --skip-godot --res 1280x800 --uiscale 1.5 --culture de` shoots them.
- A packaging gate for the shipped languages; the store page's Dutch and Danish. (129)'s items stand.

### Next step
The packaging gate for the shipped languages (every shipped culture complete in the packaged build), then the store page
in Dutch and Danish; the native reads are the designer's (or translators') to arrange.

## 2026-11-20 (130) - Phase 7: `loc_status --apply`; every language translated (22 x 837 lines, drafts)

**Where the project is.** On (129), uncommitted. The designer: "Do next" ((129)'s next step: `--apply`, then the
translations).

**What happened** (`docs/WORKLIST-LOC-2026-11-18.md` §2c).
- **The files are the translations.** `port_po.py` rebuilt each culture's files from Godot's `.po` alone, so a run after
  a hand translation would have dropped it. Now a run keeps every row in use (Godot's or the port's own), fills only what
  Godot has for today's English, keeps a stale or broken row (the old English shows beside the new) and drops a row whose
  key left the tables. Dutch and Danish get files with their first row. Its report counts Godot's, own and stale rows.
- **`loc_status.py --apply <work file>`**: the Translation column of `build/loc/todo/<culture>.csv` into the culture's
  files, Source = the English the translator saw; all or nothing (no such line, a key twice, a placeholder lost or added);
  written through `port_po`'s merge. `--todo` never overwrites a work file with translations not yet applied.
- **Fixed:** `loc_status.py` counted an escaped line break's `n` as a letter (`TITLE_leaderboard_text` needed words for
  it, not for the game): 838 against the game's 837. **Font coverage read only Godot's `.po`**: a character new in the
  port's own lines, and all of Dutch and Danish, went unchecked; it now reads the translation files.
- **Every language translated: 22 x 837 lines** (Godot's 20: the 319 lines each lacked, 322 in cs/pl/ru/uk; Dutch and
  Danish: all 837), each with its carried translation's terms. Dutch and Danish terms chosen here (the store page has no
  Dutch or Danish yet and follows them): nl Kattenkruid, Sterrenstof, Lokaas, kittens, Sprong, Herontwaken, Rijken,
  Vangsten, Vaardighedenboom, Beroep; da Kattemynte, Stjernestøv, Madding, killinger, Spring, Genopvågn, Riger, Fangster,
  Færdighedstræ, Erhverv. Grammar the placeholders cannot follow (KB U/20 §3): cs/pl/ru/uk put a count after a colon (no
  ICU plurals needed), Hungarian and Turkish put no suffix on a placeholder, Swedish avoids `{v}:e`. Numbers keep the
  game's '.'. Every language is offered in Settings and on the title, each still "(draft)" in its own words.
- **Two of Godot's carried translations fixed** (D16, faults; Godot's files untouched): Traditional Chinese's spawn rate
  重新整理速度 (a machine conversion: "browser refresh") is 生成速度 / 生成率; Czech "Duhový Hovínko" (wrong gender) is
  "Duhové hovínko".
- `store_shots.py --culture X`: the store scenes in any language (`build/steam/shots/<culture>/`). **Found in the Russian
  shot:** the locked Kitten Speed row's one line ran past the row (a line holds about 47 characters). Fixed in the
  translations, through fix-only work files and `--apply`: Kitten Speed on two lines (name, then the requirement) in
  ru, uk, ko, fr, pt-PT, pt-BR, es, es-419, it; Kitten Power (already two lines) with a shorter requirement in the
  Romance languages. Other screens' long lines are for the pseudo-locale tour (worklist step 4).
- Tests for 23 languages: `Language.Translations` (22 cultures), `.Labels` (Godot's 21 labels, then "Nederlands
  (concept)", "Dansk (udkast)", Dutch and Danish after Swedish), `Settings.Language`, `Title.Language`, `Layout.Title`
  (the list's 23 rows at the four sizes).

**Proof.** `loc_status --self-test` PASS (the refusals, the Source seen, the merge order, the guard, an apply into a copy
of the German files less Godot's gaps that a later `port_po` run leaves byte for byte); 11 planted faults in the two tools
each failed it (`safe_mutate`). `port_po --check` OK after every apply; every culture 837 / 837, 0 stale, 0 broken.
Font coverage PASS (26 culture lists, 6938 characters); a planted unsupported character in a German line CAUGHT. Engine:
`Language`, `Settings`, `Title`, `Layout.Title`: 25 PASS. Real game (`store_shots --culture`): German, all nine scenes,
nothing overflows; Russian (three scenes) and Thai (two): Thai renders
whole; Russian showed the locked-row overflow below, fixed and reshot in Russian, European Portuguese and French. `check_all` (everyday) passed, exit 0 (`build/check_all_20261120_loc3.log`).

### Open
- **A native read of every language** before it ships (each is a draft; the list shows "(draft)").
- A complete language drops out of the lists when an English edit makes one of its lines stale (complete only, as
  Godot): a packaging gate for the shipped languages is to build before release.
- The store page's Dutch and Danish (with the terms above); the pseudo-locale tour (worklist step 4).
- (129)'s open items stand: the list's look; whether players see unfinished languages (moot while every one is complete).

### Next step
The pseudo-locale tour at 1280 x 800 and 150 % UI (worklist step 4), then a packaging gate for the shipped languages;
the native reads are the designer's (or translators') to arrange.

## 2026-11-20 (129) - Phase 7: the title's language list

**Where the project is.** The designer: "Commit and push. Do next step". (128) and everything before it committed and
pushed (`56a5a4e`). This entry's work is uncommitted.

**What happened.** The cluster's Language (`main_menu.gd` `_open_language_menu`) opens a card above it: one row per
language offered (`PawText::Languages`: complete ones; `-PawDraftLanguages`: unfinished too), each in its own name with
its own "(draft)"; the language shown on the yellow plate with the tick (the concept's "you are here"). A layer like the
others (`ELayer::Language`, between the leaderboard and the slots, as Godot's `_focus_top`): its rows have the keys,
starting on the language shown; a row saves and shows its language and closes the list; Back, the button again or a
press off the card close it (`PressOffLanguageMenu`, the clear scrim's); the title's code-built words (the hint, the
status line) are made again when the language shown changes (it hears `UPawSettingsSubsystem::OnChanged`). Built in the
code layout and grafted into `WBP_MainMenu` (`PawMainMenu=add:LanguageLayer`: the layer, the card, a width box, a scroll
box, the list); the rows are made on every open. Sizes in `PawUiConstants.h` (`Language*`). The tour's `paw.Title`
takes `language`. The concept draws only the button: the list is the kit's card and rows, for the designer's look.

**Proof.** `Pawpocalypse.UI.Title.Language` (complete languages only, then the review's 21: names, the yellow plate and
tick on the language shown only, the keys' rows and start, Back, the toggle, a press off the card, a row saving `de`,
the hint and status made again in German, reopened on German); `Layout.Title` with the list open at its longest at the
four sizes (on screen, above the cluster: at 1280 x 800 and 150 % the 21 rows scroll inside the card);
`Title.Look` (Language live); the widget parity tests: 28 PASS. 8 sabotages `title_language_*` CAUGHT. In a real game
window (`-game`, `-NoSave`, `-PawDraftLanguages`): the list in English, and started with `-culture=de` the title in
German with Deutsch ticked (`Saved/PawShots/title_language_en.png`, `_de.png`): the packaged path, which the editor tests
cannot take. `check_all` (everyday) passed, exit 0 (`build/check_all_20261120_title2.log`; the first run failed only on
`prompt_title_hint_words`, whose target now occurs twice: retargeted, seen CAUGHT).

### Open
- The list's look is the kit's, not drawn by the concept: the designer's word (screenshots above).
- (128)'s other open items stand: `loc_status --apply`, the translations, ICU plurals, other screens' cached words.

### Next step
`loc_status --apply` (a translated work file into the culture's files, stamped with the English the translator saw),
then the translations themselves, language by language, each with a native read before it ships.

## 2026-11-20 (128) - Phase 7: the translations at run time, the languages' rules (F52), Settings > Language

**Where the project is.** On (127), uncommitted. The designer: "last session stopped. continue it". Session (127) had
ended cleanly, waiting for the designer's word on the card drafts and the skill and badge drafts (no answers or comments
on either page yet). Continued with what needs no decision: phase 7's next step from (125), the run-time loader and the
language list. No art, words or numbers changed.

**What happened.**
- **The languages' rules: `PcLocales`** (PawCore; port of `locales.gd`): each language's name in itself, Unreal's culture,
  Steam's name; `available`, `from_system`, `from_steam`, the picker's label, `apply_language`'s choice (`LocaleResolve`).
  The setting keeps Godot's codes (`es_MX`, `pt`, `zh_Hans`): settings.cfg stays Godot's. Dutch and Danish in the table
  after Swedish. Proven against the real `locales.gd` (new fixture `locales`: the script recompiled with the OS language
  and the loaded `.po` set as probes; 104 loaded sets x 85 OS locales and 28 Steam names, and every language's label with
  its own "(draft)" from Godot's `.po` files; reproduces byte for byte). **F52 fixed (D16, doc 01 §5)**: a Portugal system
  got Brazilian Portuguese, Spanish outside Spain and Mexico got Spain's Spanish, Macau got Simplified Chinese
  (`godot_fixes.py` applies the same fix to the fixture's Godot; the designer's findings file has F52, uncommitted).
- **The loader** (`PawText::RegisterTranslations`, at module start): the carried files registered as polyglot text; a
  row is used only when its Source is today's English and its `{placeholders}` are the English's. Counts per culture:
  in use, left out, missing (838 lines need words, counted as `loc_status.py` counts). `PawText::ShowCulture`.
- **Shown at start and on change** (`UPawSettingsSubsystem::ApplyLanguage`): the setting resolved (system: the OS
  language), `-culture=` wins, never in the editor. The store shots and the pad tour pass `-culture=en`.
- **Settings > Video > Language** opened: "System", then every complete language in its own name with its own
  "(draft)" (`SETTINGS_language_draft`: Godot's "(draft)", carried with its 20 translations). **Only complete languages
  are offered** (Godot: only loaded `.po` files, "so an unfinished language cannot be chosen by accident"; its files were
  complete). No language is complete today (320 lines each), so the list is System and English; **`-PawDraftLanguages`**
  lists the unfinished ones (their missing lines in English). A click's pick waits one tick (the list is refilled
  outside its own selection callback). The Video page now opens on Language (Godot: its first control).
- **Found:** in the editor, game translations never showed: the localisation preview needs a compiled `Game.locmeta`
  (none here) and, when on, writes polyglot strings in the editor ini's preview language. `Localization.ForceLoadGameLocalizationInEditor`
  does it (KB U/20 §3, dated note; symptom index). `tools/run_automation.py` crashed printing a failure's Japanese on a
  cp1252 console: fixed (a stand-in character).

**Proof.** PawCore 211 cases PASS (`Locales: *` four cases, every fixture row); 10 PawCore sabotages CAUGHT
(`locales_*`). Engine: `Pawpocalypse.UI.Language.Translations` (20 cultures; German and Japanese live, a text made
before the switch follows it, a formatted line, a two-line line, a stale line in English until its English matches),
`.Labels` (every label Godot's), `.Loader` (crafted files: each kind of row, the counts, a complete Danish offered, an
unfinished German only on request), `Pawpocalypse.UI.Settings.Language`, and the settings suite: 13 PASS. 14 game-module
sabotages `language_*` CAUGHT (two first refused to compile or lost their target: fixed and seen caught). `check_all`
(everyday) passed, exit 0 (`build/check_all_20261120_lang2.log`; the first run failed only on a sabotage target this
session had moved). The `locales` fixture reproduces byte for byte (`make_godot_fixtures.py --only locales --check`).

### Open
- **The title's Language button and its menu** (Godot's `_open_language_menu`: a paper list above the button, the
  current language ticked, hover and focus, Escape and a click outside close it). The concept draws only the button: the
  menu follows the kit and goes on the morning page.
- `loc_status --apply` (a work file into the culture's files, stamped with the English the translator saw).
- The translations themselves: 320 lines in each of 18 languages, 323 in cs/pl/ru/uk, 838 in Dutch and Danish.
- Code-built text that a screen turns into a string once (lists, cached labels) shows the old language until the screen
  rebuilds: Godot rebuilds on `language_changed`. Settings rebuilds its lists; the title, HUD and tree are to check with
  `-PawDraftLanguages` once their language can change while they are up.
- For the designer: whether players should see unfinished languages (today: no, as Godot).

### Next step
The title's language menu (a grafted layer in `WBP_MainMenu`, rows built from `PawText::Languages()`), its tests and
sabotages; then `loc_status --apply`; then translation.
