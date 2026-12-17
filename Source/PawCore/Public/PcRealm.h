#pragma once

// The realm's rules between the field's steps, in one place (2026-12-16, D48: docs/ECONOMY-TOOL-PLAN-2026-12-16.md §4 A2).
// The game's FPawRealmSim (the 60 Hz clock, the snapshots the presentation interpolates) and UPawRealmSubsystem /
// UPawHudScreen (the player's presses) call these; so does the economy forecaster pawsim, which plays whole games headless.
// What a step is and what each act does after it (the stats rebuilt, the kittens re-counted, the achievements looked at)
// lives here once: a rule changed in the game is changed in pawsim, because it is the same code.
//
// No clock, no screens, no engine: the caller decides when a step runs and when an act happens.

#include "PcField.h"
#include "PcFieldRules.h"
#include "PcTree.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Pc
{
	struct PcGameData;
	struct PcProgress;

	struct PcRealm
	{
		static constexpr double Step = 1.0 / 60.0;

		PcField Field;
		PcFieldInput Input;                  // the cat and the settings, written by the caller before the steps
		PcRect Bounds{ 0.0, 0.0, 1920.0, 1080.0 };
		uint64_t BaseSeed = 1;               // each biome begun takes BaseSeed + its ordinal: a session replays from its seed
		int64_t Travels = 0;                 // biomes begun, ever (the seeds' ordinal)
		// Achievements earned and not yet drained, in earn order (AchievementManager.achievement_earned): looked at after
		// every step and after every act that changes the progress.
		std::vector<std::string> EarnedAchievements;

		// A biome is begun: the realm runs (the subsystem's bRunning before its first Start is the same thing).
		bool HasField() const { return Field.TierIndex >= 0; }
	};

	// The progress's begin_biome, then a fresh field there with the next seed.
	PAWCORE_API void RealmBegin(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& TierId);
	// The current biome again (a fresh field there), or the first biome when the progress names none.
	PAWCORE_API void RealmStart(PcRealm& R, const PcGameData& D, PcProgress& P);
	// Travel to biome Index (into PcGameData::Tiers). False for an index outside the list.
	PAWCORE_API bool RealmTravel(PcRealm& R, const PcGameData& D, PcProgress& P, int64_t Index);
	// The playfield moved (a resize, the dock's side).
	PAWCORE_API void RealmSetBounds(PcRealm& R, const PcRect& Bounds);
	PAWCORE_API void RealmEvaluateAchievements(PcRealm& R, const PcGameData& D, PcProgress& P);

	// One fixed step: the field, the play clock, the achievements, then the step's events appended to Out. A
	// TravelRequested among them (the last) travels at once: the next step runs in the new biome. True when it travelled
	// (R.Travels changed: the game snapshots the new field and times the travel on that).
	PAWCORE_API bool RealmStep(PcRealm& R, const PcGameData& D, PcProgress& P, std::vector<PcFieldEvent>& Out);

	// --- the player's acts, each with what follows it -----------------------------------------------------------------
	// The progress changed outside the field (a purchase, a claim, a skill): the stats rebuilt, the kittens re-counted when
	// they may have changed, the achievements looked at. Without a field only the achievements.
	PAWCORE_API void RealmProgressChanged(PcRealm& R, const PcGameData& D, PcProgress& P, bool bKittensMayHaveChanged);
	// The Upgrades page's row: PressShopRow at the amount chosen, then the progress changed (Kitten Count re-counts the
	// kittens). Returns the levels bought (0: nothing).
	PAWCORE_API int64_t RealmBuyShopRow(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& UpgradeId,
		int64_t BuyMultiplier);
	// The spend step's node: its next level, then the progress changed (Vitality and the like change the kittens). The
	// caller switches Auto-Travel on when the result says so (the slot's setting is the caller's).
	PAWCORE_API PcBranchPurchase RealmBuyBranch(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& Id);
	// Claim all: the rewards raise the damage multiplier, so the stats are rebuilt when anything was claimed.
	PAWCORE_API double RealmClaimAll(PcRealm& R, const PcGameData& D, PcProgress& P);
	// The Summon button: all or nothing (a refused summon keeps the bait); the bait's Catnip is a currency change.
	PAWCORE_API bool RealmSummonBoss(PcRealm& R, const PcGameData& D, PcProgress& P);
	// A card taken from the hand: the stats rebuilt and the kittens re-counted at once (Lone Hunter; F14, 2026-11-03).
	PAWCORE_API bool RealmChooseCard(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& CardId);
	// The job picker's row. True: ask again for the second slot (Union Rules).
	PAWCORE_API bool RealmPickJob(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& JobId, bool bSecond);
	// The card screen's reroll, auto-pick and banish: every deal its own roll stream off the field's seed.
	PAWCORE_API bool RealmRerollHand(PcRealm& R, const PcGameData& D, PcProgress& P);
	PAWCORE_API std::string RealmAutoPickNow(PcRealm& R, const PcGameData& D, PcProgress& P);
	PAWCORE_API bool RealmBanishFromHand(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& CardId);

	// The Reawaken, in its two halves (hud.gd's order). Begin: the flag that a save in between resumes at the spend step,
	// the reset, then TierController._on_reawakened (kittens, stats, the boss dismissed, the achievements). False: refused
	// (the flag is put back). Between the halves the caller shows the ceremony, the spend step and the job picker; the
	// field keeps running in the old biome until End.
	PAWCORE_API bool RealmBeginReawaken(PcRealm& R, const PcGameData& D, PcProgress& P);
	// TierController._on_reawakened alone (a Reawaken made elsewhere, e.g. a cheat).
	PAWCORE_API void RealmOnReawakened(PcRealm& R, const PcGameData& D, PcProgress& P);
	// End: the flag cleared, then the travel to the starting biome (the first, or Territory's: designer 2026-11-01).
	PAWCORE_API void RealmEndReawaken(PcRealm& R, const PcGameData& D, PcProgress& P);
}
