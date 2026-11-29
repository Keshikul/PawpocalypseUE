#pragma once

// P4.4, the tutorial (playtest 2026-11-26, note 7: "we had a tutorial type tooltips in godot they are missing here"; the
// first try's tutorial.gd, surveyed in docs/WORKLIST-SLICE6-2026-11-07.md 6d; the lines TUTORIAL_* approved 2026-11-27).
//
// A paw points at ONE thing to do next, with at most one short line beside it. It never takes input. The rules:
//   * the steps in priority order (the first eligible one wins): card, tree, boss, reawaken, summon, travel, kitten, buy,
//     claim, pounce, hover;
//   * a step shows once its condition has held GraceSec (1.5 s), so a flicker never shows it;
//   * after a step ends, QuietSec (4 s) of nothing, except before the modal steps (the card hand, the tree's spend step);
//   * a step gives up after GiveUpSec (45 s; the boss 7 s: it is information), and counts as done;
//   * a step is DONE by a fact about the game (an upgrade bought, a kitten, a card taken ...), shown or not: a veteran (a
//     Reawaken) has done most of them, so most never show;
//   * off with the setting (Controls > Tutorial tips), mid-cue too: the cue hides, nothing is marked done.
// PawCore holds the rules and the state; the game module reads the facts at ThinkHz and draws the cue.

#include "PcCore.h"

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace Pc
{
	enum class PcTutorialStep : uint8_t
	{
		None,
		Card,
		Tree,
		Boss,
		Reawaken,
		Summon,
		Travel,
		Kitten,
		Buy,
		Claim,
		Pounce,
		Hover,
	};

	// What the game says each think (the game module fills it from PawCore state and its screens).
	struct PcTutorialFacts
	{
		// Done facts: true once the player has done the step's thing (persisted by the step being marked done).
		int64_t LifetimeKills = 0;
		bool bAnyUpgradeBought = false;
		bool bAnyKitten = false;
		bool bAnyCardTaken = false;
		bool bAnyClaimed = false;
		bool bDeeperThanFirst = false;   // a biome past the first was ever reached
		bool bAnyBossBeaten = false;
		int64_t ReawakenCount = 0;
		bool bAnySkillBought = false;
		bool bPounceUsed = false;
		// Eligibility: what is on screen and possible now.
		bool bCardOpen = false;          // the card hand is up
		bool bTreeSpend = false;         // the skill tree's spend step is up
		bool bBossUp = false;
		bool bReawakenReady = false;
		bool bSummonReady = false;       // in a boss biome, the Summon button enabled
		bool bNewBiomeOpen = false;      // a biome the player can travel to and has not reached
		bool bKittenAffordable = false;
		bool bUpgradeAffordable = false;
		bool bClaimable = false;
		bool bPounceReady = false;
		bool bEnemiesOnField = false;
		bool bFieldFree = false;         // no menu over the field (pause, settings, a ceremony): the field steps wait
	};

	struct PcTutorialState
	{
		std::set<std::string> Done;      // the save's tutorial_done
		PcTutorialStep Shown = PcTutorialStep::None;
		PcTutorialStep Pending = PcTutorialStep::None;
		double HeldFor = 0.0;            // how long Pending's condition has held
		double ShownFor = 0.0;
		double Quiet = 0.0;              // the breather left
	};

	namespace Tutorial
	{
		inline constexpr double ThinkHz = 10.0;
		inline constexpr double GraceSec = 1.5;
		inline constexpr double QuietSec = 4.0;
		inline constexpr double GiveUpSec = 45.0;
		inline constexpr double BossGiveUpSec = 7.0;
	}

	// The step's save id ("card", "tree", ...) and its ST_UI line key ("TUTORIAL_card", ...); "" for None.
	PAWCORE_API const char* TutorialStepId(PcTutorialStep Step);
	PAWCORE_API const char* TutorialLineKey(PcTutorialStep Step);
	// The steps in priority order.
	PAWCORE_API const std::vector<PcTutorialStep>& TutorialOrder();
	// Is the step's thing done (a fact), and does it apply now (its eligibility)?
	PAWCORE_API bool TutorialStepDone(PcTutorialStep Step, const PcTutorialFacts& F);
	PAWCORE_API bool TutorialStepEligible(PcTutorialStep Step, const PcTutorialFacts& F);
	// One think: retire what is done, then show, keep, give up or wait. bEnabled = the Tutorial tips setting. Returns the
	// step to show now (None: nothing).
	PAWCORE_API PcTutorialStep ThinkTutorial(PcTutorialState& S, const PcTutorialFacts& F, double Dt, bool bEnabled);
}
