// D46 (designer, 2026-12-14; the economy pass of the playtest of 2026-12-13, docs/ECONOMY-REVIEW-2026-12-13.md): the rules
// it changed, each stated as the rule itself on today's data. The rules before it stay behind d46_rules 0 (the recorded
// replays and PcTest::BeforeD46).

#if defined(PAWCORE_STANDALONE_TESTS)

#include "ThirdParty/doctest/doctest.h"
#include "PcData.h"
#include "PcRecordedData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcFieldRules.h"
#include "PcHud.h"
#include "PcTree.h"
#include "PcProgress.h"
#include "PcSave.h"
#include "PcStats.h"

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
	const Pc::PcGameData& Game()
	{
		static Pc::PcGameData Data;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			const char* Env = std::getenv("PAWCORE_DATA_DIR");
			std::vector<std::string> Errors;
			REQUIRE(Pc::LoadGameData(Env ? std::string(Env) : std::string("Data"), Data, Errors));
			bLoaded = true;
		}
		return Data;
	}

	Pc::PcProgress Fresh(const Pc::PcGameData& D)
	{
		Pc::PcProgress P;
		Pc::NewGame(D, P);
		Pc::BeginBiome(D, P, D.Tiers.front().Id);
		return P;
	}

	// Catnip into the bank as a kill's would arrive (the multipliers left out), then the game's own look at the biomes.
	void Earn(const Pc::PcGameData& D, Pc::PcProgress& P, double Amount)
	{
		Pc::AdvanceOpenBiomes(D, P);
		Pc::CreditCurrency(P, Amount);
		Pc::AdvanceOpenBiomes(D, P);
	}

	const Pc::PcRect Arena{ 0.0, 0.0, 1600.0, 900.0 };
	constexpr double Step = 1.0 / 60.0;
}

TEST_CASE("D46: the switch is on in the game's data and off in the recorded data")
{
	CHECK(Game().Code.D46Rules == 1);
	CHECK(Game().Code.ExecuteBossShare == 0.5);
	CHECK(PcTest::RecordedData().Code.D46Rules == 0);
}

TEST_CASE("D46: a kill's Catnip is banked in fractions")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	// A third of a Catnip is a third: it used to round up to 1, so a x3 multiplier showed nothing.
	CHECK(Pc::KillCatnip(D, P, 0.25) == 0.25);
	CHECK(Pc::KillCatnip(D, P, 2.5) == 2.5);
	CHECK(Pc::KillCatnip(D, P, 0.0) == 0.0);
	CHECK(Pc::KillCatnip(D, P, -3.0) == 0.0);
	Pc::AddCurrency(D, P, 0.25);
	Pc::AddCurrency(D, P, 0.25);
	CHECK(P.Catnip == 0.5);
	CHECK(P.LifetimeCatnipEver == 0.5);
	// The Backyard's common: 10 HP pays 1.
	const Pc::PcEnemy* Mouse = D.FindEnemy("backyard_mouse");
	REQUIRE(Mouse);
	CHECK(Mouse->Hp == 10.0);
	CHECK(Mouse->RewardCatnip == 1.0);
	// The rule before it: whole Catnip, never under 1.
	const Pc::PcGameData Old = PcTest::BeforeD46(D);
	CHECK(Pc::KillCatnip(Old, P, 0.25) == 1.0);
	CHECK(Pc::KillCatnip(Old, P, 2.5) == 3.0);
}

TEST_CASE("D46: biomes open one at a time, each on the Catnip earned since the one before it opened")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	REQUIRE(D.Tiers.size() >= 5);
	const double Goal2 = D.Tiers[1].CatnipToUnlock;
	const double Goal3 = D.Tiers[2].CatnipToUnlock;
	REQUIRE(Goal2 > 0.0);
	REQUIRE(Goal3 > 0.0);
	CHECK(P.OpenBiomeIndex == 0);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[0]));
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	CHECK(Pc::CatnipUntilUnlocked(D, P, D.Tiers[1]) == Goal2);

	// Part of the way: the count shows, nothing opens.
	Earn(D, P, Goal2 * 0.25);
	CHECK(Pc::CatnipUntilUnlocked(D, P, D.Tiers[1]) == doctest::Approx(Goal2 * 0.75));
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	// A biome further on owes all of its own goal: its count has not started.
	CHECK(Pc::CatnipUntilUnlocked(D, P, D.Tiers[2]) == Goal3);

	// One payment worth every goal in the game opens ONE biome: the next one's count starts when this one opens.
	Earn(D, P, (Goal2 + Goal3) * 4.0);
	CHECK(P.OpenBiomeIndex == 1);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[2]));
	CHECK(Pc::CatnipUntilUnlocked(D, P, D.Tiers[2]) == Goal3);
	Earn(D, P, Goal3 - 1.0);
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[2]));
	Earn(D, P, 1.0);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[2]));
	CHECK(P.OpenBiomeIndex == 2);

	// Spending the Catnip closes nothing: the goal is on Catnip EARNED.
	P.Catnip = 0.0;
	Pc::AdvanceOpenBiomes(D, P);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[2]));
}

TEST_CASE("D46: behind a boss the count starts when the boss falls, and a boss opens one biome, not three")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	const std::string FirstBoss = D.Code.BossRealms.front();
	const int64_t BossIndex = Pc::RealmIndex(D, FirstBoss);
	REQUIRE(BossIndex >= 1);
	REQUIRE(BossIndex + 2 < static_cast<int64_t>(D.Tiers.size()));
	const Pc::PcTier& Behind = D.Tiers[static_cast<size_t>(BossIndex) + 1];
	const Pc::PcTier& Further = D.Tiers[static_cast<size_t>(BossIndex) + 2];
	REQUIRE(Behind.RequiredEvolutionStage == 2);
	for (int64_t I = 1; I <= BossIndex; ++I)
	{
		Earn(D, P, D.Tiers[static_cast<size_t>(I)].CatnipToUnlock);
	}
	REQUIRE(P.OpenBiomeIndex == BossIndex);

	// The boss stands: nothing earned now counts toward the biome behind it.
	Earn(D, P, Behind.CatnipToUnlock * 10.0);
	CHECK(P.OpenBiomeIndex == BossIndex);
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, Behind));
	CHECK(Pc::CatnipUntilUnlocked(D, P, Behind) == Behind.CatnipToUnlock);

	// The boss falls: the count starts at zero, and the biome behind opens on its own goal.
	REQUIRE(Pc::MarkBossDefeated(D, P, FirstBoss).bNew);
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, Behind));
	CHECK(Pc::CatnipUntilUnlocked(D, P, Behind) == Behind.CatnipToUnlock);
	Earn(D, P, Behind.CatnipToUnlock);
	CHECK(Pc::IsBiomeUnlocked(D, P, Behind));
	// The one after it waits for its own (before D46 the boss opened the whole block at once).
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, Further));
	CHECK(Pc::CatnipUntilUnlocked(D, P, Further) == Further.CatnipToUnlock);

	// The rule before it, same progress: this run's Catnip covers all three goals, so the boss opens the block.
	const Pc::PcGameData Old = PcTest::BeforeD46(D);
	CHECK(Pc::IsBiomeUnlocked(Old, P, Further) == (P.LifetimeCatnipThisCycle >= Further.CatnipToUnlock));
}

TEST_CASE("D46: a Reawaken locks the biomes again; the count toward the next starts over")
{
	// Revised the day it was built (designer, 2026-12-14: "the biomes should still be locked every time until legacy is
	// bought. The problem was spawn rate not locked biomes").
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	Earn(D, P, D.Tiers[1].CatnipToUnlock);
	Earn(D, P, D.Tiers[2].CatnipToUnlock * 0.5); // half of the next goal: lost with the run
	REQUIRE(P.OpenBiomeIndex == 1);
	Pc::BeginBiome(D, P, D.Tiers[1].Id);
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	CHECK(P.LifetimeCatnipThisCycle == 0.0);
	CHECK(P.DeepestBiomeIndex == 0);
	CHECK(P.OpenBiomeIndex == 0);
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	CHECK(Pc::CatnipUntilUnlocked(D, P, D.Tiers[1]) == D.Tiers[1].CatnipToUnlock); // nothing counted yet: the whole goal
	CHECK(Pc::CatnipUntilUnlocked(D, P, D.Tiers[2]) == D.Tiers[2].CatnipToUnlock);
	CHECK(Pc::ReawakenTravelIndex(D, P) == 0);
	Pc::BeginBiome(D, P, D.Tiers.front().Id);
	CHECK_FALSE(Pc::RealmRow(D, P, 1).bEnabled);
	// The new run earns the Alley again, on what it earns from here (the Catnip of the run before counts for nothing).
	Earn(D, P, D.Tiers[1].CatnipToUnlock - 1.0);
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	Earn(D, P, 1.0);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[2]));
	// A goal half earned is lost with the run too, when it is the same biome the next run counts first.
	Pc::PcProgress Half = Fresh(D);
	Earn(D, Half, D.Tiers[1].CatnipToUnlock * 0.5);
	REQUIRE(Pc::CatnipUntilUnlocked(D, Half, D.Tiers[1]) == doctest::Approx(D.Tiers[1].CatnipToUnlock * 0.5));
	REQUIRE(Pc::Reawaken(D, Half, true).bDone);
	CHECK(Pc::CatnipUntilUnlocked(D, Half, D.Tiers[1]) == D.Tiers[1].CatnipToUnlock);
}

TEST_CASE("D46: Legacy keeps Catnip and names the starting biome, which opens with every biome before it; no free shop levels")
{
	const Pc::PcGameData& D = Game();
	const Pc::PcSkillBranch* Legacy = D.FindBranch("legacy");
	REQUIRE(Legacy);
	Pc::PcProgress P = Fresh(D);
	P.BranchLevels["legacy"] = static_cast<int64_t>(Legacy->LevelCosts.size());
	CHECK(Pc::CatnipCarryover(D, P) == doctest::Approx(0.5));
	CHECK(Pc::StartingUpgradeLevel(D, P) == 0);
	// Never a way in: with no boss beaten the sixth biome asked for is the third, the last the first stage holds.
	CHECK(Pc::StartingBiomeIndex(D, P) == 3);
	P.Catnip = 1000.0;
	P.UpgradeLevels["paw_damage"] = 7;
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	CHECK(P.Catnip == 500.0);
	for (const Pc::PcUpgrade& U : D.Upgrades)
	{
		CAPTURE(U.Id);
		CHECK(Pc::UpgradeLevel(P, U.Id) == 0);
	}
	CHECK(P.OpenBiomeIndex == 2);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[1]));
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[2]));
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[3])); // behind the first boss
	CHECK(Pc::ReawakenTravelIndex(D, P) == 2);
	// With the first boss beaten the sixth biome is the start, and the seventh is the one being counted.
	Pc::MarkBossDefeated(D, P, D.Code.BossRealms.front());
	CHECK(Pc::StartingBiomeIndex(D, P) == 6);
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	CHECK(P.OpenBiomeIndex == 5);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[5]));
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[6]));
	// No Legacy: the run opens in the first biome alone.
	P.BranchLevels["legacy"] = 0;
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	CHECK(P.OpenBiomeIndex == 0);
}

TEST_CASE("D46: no caps but Kitten Count's, Aura Radius's and Spawn Rate's, which are fixed; a share line never reaches 100 %")
{
	const Pc::PcGameData& D = Game();
	int Capped = 0;
	int Shares = 0;
	for (const Pc::PcUpgrade& U : D.Upgrades)
	{
		CAPTURE(U.Id);
		Pc::PcProgress Deep = Fresh(D);
		Deep.DeepestBiomeIndex = static_cast<int64_t>(D.Tiers.size()) - 1;
		Deep.ReawakenCount = 30;
		const Pc::PcProgress Shallow = Fresh(D);
		// Spawn Rate since 2026-12-14 (the soak of that day: uncapped, the whole field died and came back every step).
		if (U.Id == "kitten_count" || U.Id == "aura_radius" || U.Id == "spawn_rate")
		{
			++Capped;
			REQUIRE(U.Cap > 0.0);
			// Fixed: the same at the deepest biome after 30 Reawakens as in a new game.
			CHECK(Pc::EffectiveCap(U, Deep) == U.Cap);
			CHECK(Pc::EffectiveCap(U, Shallow) == U.Cap);
			CHECK(Pc::CappedEffect(U, 500, Deep) == U.Cap);
			Deep.UpgradeLevels[U.Id] = 500;
			CHECK(Pc::IsUpgradeAtCap(D, Deep, U.Id));
			continue;
		}
		CHECK(U.Cap < 0.0);
		Deep.UpgradeLevels[U.Id] = 500;
		CHECK_FALSE(Pc::IsUpgradeAtCap(D, Deep, U.Id));
		if (U.EffectType == Pc::UpgradeEffectType::DIMINISHING)
		{
			++Shares;
			const double S = U.EffectPerLevel;
			REQUIRE(S > 0.0);
			REQUIRE(S < 1.0);
			CHECK(Pc::EffectTotal(U, 0) == 0.0);
			CHECK(Pc::EffectTotal(U, 1) == doctest::Approx(S));
			CHECK(Pc::EffectTotal(U, 2) == doctest::Approx(S + (1.0 - S) * S));       // a share of what is left
			CHECK(Pc::EffectTotal(U, 3) == doctest::Approx(1.0 - std::pow(1.0 - S, 3.0)));
			for (int64_t Level = 1; Level <= 60; ++Level)
			{
				CAPTURE(Level);
				CHECK(Pc::EffectTotal(U, Level) > Pc::EffectTotal(U, Level - 1)); // every level adds something
				CHECK(Pc::EffectTotal(U, Level) < 1.0);                            // and it is never all of it
			}
		}
		else
		{
			// A price that rises faster than what the level adds.
			CHECK(U.CostGrowth > 1.0);
			if (U.EffectType == Pc::UpgradeEffectType::MULTIPLICATIVE)
			{
				CHECK(U.CostGrowth > U.EffectPerLevel);
			}
		}
	}
	CHECK(Capped == 3);
	CHECK(Shares == 5); // Crit Chance, Execute, Overkill, Pounce Recovery, Shield Pierce
	// Crit Chance, as the review says it: 10 %, 19 %, 27.1 %.
	const Pc::PcUpgrade* Crit = D.FindUpgrade("crit_chance");
	REQUIRE(Crit);
	CHECK(Pc::EffectTotal(*Crit, 1) == doctest::Approx(0.10));
	CHECK(Pc::EffectTotal(*Crit, 2) == doctest::Approx(0.19));
	CHECK(Pc::EffectTotal(*Crit, 3) == doctest::Approx(0.271));
	// The game reads an uncapped share line as its total (not "the smaller of it and a cap of -1").
	Pc::PcProgress P = Fresh(D);
	P.BranchLevels["unlock_pounce"] = 1;
	P.BranchLevels["unlock_overkill"] = 1;
	P.UpgradeLevels["pounce_cooldown"] = 2;
	P.UpgradeLevels["shield_pierce"] = 2;
	const Pc::PcCombatStats S = Pc::RebuildStats(D, P);
	CHECK(S.PounceCooldownReduction == doctest::Approx(Pc::EffectTotal(*D.FindUpgrade("pounce_cooldown"), 2)));
	CHECK(S.ShieldPierceFraction == doctest::Approx(Pc::EffectTotal(*D.FindUpgrade("shield_pierce"), 2)));
	CHECK(S.PounceCooldownReduction > 0.0);
}

TEST_CASE("D46: Execute works for the aura too (every damage source), never through a shield")
{
	const Pc::PcGameData& D = Game();
	const Pc::PcGameData Old = PcTest::BeforeD46(D);
	auto Run = [&](const Pc::PcGameData& Data, bool bShielded, double HpShare)
	{
		Pc::PcProgress P;
		P.CurrentBiomeId = "tier_2";
		P.BranchLevels["unlock_aura"] = 1;
		P.UpgradeLevels["execute"] = 5;
		P.UpgradeLevels["shield_pierce"] = 3; // some of a blow gets through a shield: Execute must not ride on it
		Pc::PcField F;
		Pc::BeginField(F, Data, P, "tier_2", Arena, 9);
		F.SpawnTimeLeft = 1e18;
		Pc::PcFieldInput In;
		In.CatX = F.CatX = 800.0;
		In.CatY = F.CatY = 450.0;
		Pc::RefreshFieldStats(F, Data, P);
		F.Stats.AttackSpeedMultiplier = 0.0; // the paw is silenced: only the aura touches the enemy
		REQUIRE(F.Stats.ExecuteThreshold == doctest::Approx(1.0 - std::pow(0.9, 5.0)));
		const int32_t S = Pc::SpawnEnemyAt(F, Data, P, "alley_dog", 800.0, 450.0, 1.0, 0.0);
		REQUIRE(S >= 0);
		const size_t I = static_cast<size_t>(S);
		F.SpeedMult[I] = 0.0;
		F.LifetimeLeft[I] = 1e9;
		F.MaxHp[I] = 1e12;
		F.Hp[I] = 1e12 * HpShare;
		F.Shielded[I] = bShielded ? 1 : 0;
		Pc::StepField(F, Data, P, In, Step);
		return F.Active[I] != 0 ? F.Hp[I] / 1e12 : 0.0; // the share of its HP left (0: dead)
	};
	const double Line = 1.0 - std::pow(0.9, 5.0);
	CHECK(Run(D, false, Line) == 0.0);                                         // at the line: one touch of the aura kills
	CHECK(Run(D, false, Line + 0.01) == doctest::Approx(Line + 0.01));          // over it: alive
	CHECK(Run(D, true, Line) == doctest::Approx(Line).epsilon(1e-6));           // shielded: alive, and only the aura's own tick got through
	CHECK(Run(Old, false, Line) == doctest::Approx(Line).epsilon(1e-6));        // before D46 the aura had no Execute
}

TEST_CASE("D46: Execute ends a boss fight at half the threshold")
{
	const Pc::PcGameData& D = Game();
	const Pc::PcGameData Old = PcTest::BeforeD46(D);
	const std::string Realm = D.Code.BossRealms.front();
	auto Left = [&](const Pc::PcGameData& Data, int64_t ExecuteLevel, double LeaveShare)
	{
		Pc::PcProgress P;
		P.CurrentBiomeId = Realm;
		P.UpgradeLevels["execute"] = ExecuteLevel;
		Pc::PcField F;
		Pc::BeginField(F, Data, P, Realm, Arena, 33);
		F.SpawnTimeLeft = 1e18;
		Pc::PcFieldInput In;
		In.CatX = -5000.0;
		In.CatY = -5000.0;
		REQUIRE(Pc::SummonFieldBoss(F, Data, P));
		const double Total = F.BossHp;
		Pc::DamageFieldBoss(F, Data, P, In, Total * (1.0 - LeaveShare), 0.0);
		return F.bBossUp ? F.BossHp / Total : 0.0;
	};
	const double Line = (1.0 - std::pow(0.9, 5.0)) * D.Code.ExecuteBossShare; // level 5: 41 %, so 20.5 % on a boss
	REQUIRE(Line == doctest::Approx(0.2047).epsilon(0.001));
	CHECK(Left(D, 5, Line * 0.99) == 0.0);                         // a blow that leaves it under the line: the fight is over
	CHECK(Left(D, 5, Line * 1.01) == doctest::Approx(Line * 1.01)); // over the line: still up
	CHECK(Left(D, 5, Line * 1.5) > 0.0);                           // the enemies' full threshold does not apply to a boss
	CHECK(Left(D, 0, 0.01) == doctest::Approx(0.01));              // no Execute bought: no line
	CHECK(Left(Old, 5, Line * 0.5) == doctest::Approx(Line * 0.5)); // before D46: never on a boss
}

TEST_CASE("D46: a save from before it opens what its run had reached; a save since keeps the open biomes and the count")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	Earn(D, P, D.Tiers[1].CatnipToUnlock);
	Earn(D, P, D.Tiers[2].CatnipToUnlock * 0.5);
	REQUIRE(P.OpenBiomeIndex == 1);
	const double Owed = Pc::CatnipUntilUnlocked(D, P, D.Tiers[2]);
	Pc::PcSlotExtras X;
	const Pc::PcSaveState S = Pc::CaptureSave(D, P, X, 1000.0);
	CHECK(S.OpenBiomeIndex == 1);
	Pc::PcSaveState Read;
	REQUIRE(Pc::ReadSaveFile(Pc::WriteSaveFile(S, "test"), Read) == Pc::PcSaveReadError::None);
	CHECK(Read.OpenBiomeIndex == 1);
	CHECK(Read.BiomeGoalFor == 2);
	CHECK(Read.BiomeGoalMark == S.BiomeGoalMark);
	Pc::PcProgress Q;
	Pc::NewGame(D, Q);
	Pc::ApplySave(D, Q, Read, X);
	CHECK(Q.OpenBiomeIndex == 1);
	CHECK(Pc::CatnipUntilUnlocked(D, Q, D.Tiers[2]) == Owed);

	// A save from before D46 has neither key: the deepest biome its run reached is open, and the next count starts now.
	Pc::PcSaveState Before = S;
	Before.OpenBiomeIndex = -1;
	Before.BiomeGoalFor = -1;
	Before.BiomeGoalMark = 0.0;
	Before.DeepestBiomeIndex = 2;
	Pc::PcProgress R;
	Pc::NewGame(D, R);
	Pc::ApplySave(D, R, Before, X);
	CHECK(R.OpenBiomeIndex == 2);
	CHECK(Pc::IsBiomeUnlocked(D, R, D.Tiers[2]));
	CHECK(Pc::CatnipUntilUnlocked(D, R, D.Tiers[3]) == D.Tiers[3].CatnipToUnlock);
	// A level above a cap that the old save holds stays in the save; the cap is on the effect.
	R.UpgradeLevels["kitten_count"] = 60;
	const Pc::PcUpgrade* Count = D.FindUpgrade("kitten_count");
	REQUIRE(Count);
	CHECK(static_cast<double>(Pc::KittenCount(D, R)) <= Count->Cap + static_cast<double>(Pc::MaxVitalityBonus(D)));
}

// Designer 2026-12-14: "If we keep the enemies harder but paying more for most of the game the player won't need a lot of
// spawn rate ... and they will actually see the enemies." A biome's hp_multiplier is on every enemy spawned there, the
// visitor from the next biome included (scaled by its home biome it was a wall: the Park, soak of 2026-12-14); the pay
// rises through reward_multiplier, by far less than the HP (the full multiple ran away through Stardust).
TEST_CASE("Tougher biomes: hp_multiplier is on every enemy spawned in the biome, and its pay rises by less")
{
	const Pc::PcGameData& D = Game();
	int Tougher = 0;
	double Last = 1.0, Pay = 0.0;
	for (const Pc::PcTier& T : D.Tiers)
	{
		Pc::PcProgress P = Fresh(D);
		P.CurrentBiomeId = T.Id;
		CHECK(Pc::BiomeHpMultiplier(D, P) == T.HpMultiplier);
		CHECK(T.HpMultiplier >= Last); // never softer than the biome before it
		Last = T.HpMultiplier;
		const double LastPay = Pay;
		Pay = T.RewardMultiplier;
		for (const std::string& Id : T.SpawnPool)
		{
			const Pc::PcEnemy* E = D.FindEnemy(Id);
			REQUIRE(E);
			CHECK(Pc::EnemySpawnStats(D, P, *E).MaxHp == doctest::Approx(E->Hp * T.HpMultiplier));
		}
		if (T.HpMultiplier > 1.0)
		{
			++Tougher;
			CHECK(T.RewardMultiplier < 4.0 * T.HpMultiplier); // paying more, within the validator's bound
			CHECK(T.RewardMultiplier > LastPay);        // and more than the biome before it
		}
	}
	CHECK(D.Tiers.front().HpMultiplier == 1.0); // the Backyard is the data's own HP
	CHECK(Tougher >= 6);                        // "for most of the game"
}

TEST_CASE("Enemy HP never changes with Reawakens: a biome's enemies are what its data says, whatever the Stardust")
{
	// The designer, 2026-12-15: "Enemy hp should not scale with reawaken. Further stages should have enemies hardness
	// based on assumed player strength and never change."
	const Pc::PcGameData& D = Game();
	CHECK(D.Reawaken.EnemyGrowthScale == 0.0); // the growth of round 7 is switched off in the data
	for (const Pc::PcTier& T : D.Tiers)
	{
		Pc::PcProgress P = Fresh(D);
		P.CurrentBiomeId = T.Id;
		const Pc::PcEnemy* E = D.FindEnemy(T.SpawnPool.front());
		REQUIRE(E);
		const double Hp0 = Pc::EnemySpawnStats(D, P, *E).MaxHp;
		const double Pay0 = Pc::KillCatnip(D, P, E->RewardCatnip);
		for (const double Stardust : { 14.0, 5000.0, 2.0e6, 2.0e8 })
		{
			P.StardustGrantedEver = Stardust;
			P.ReawakenCount += 3;
			CHECK(Pc::EnemySpawnStats(D, P, *E).MaxHp == Hp0);
			// The pay follows the kill's own Reawaken multiplier (reawaken_catnip_exponent) and nothing else.
			CHECK(Pc::KillCatnip(D, P, E->RewardCatnip) == doctest::Approx(Pay0 * Pc::ReawakenCatnipMultiplier(D, P)));
		}
	}
}

TEST_CASE("Enemies grow with each Reawaken: the switched-off rule of round 7, with its numbers put back")
{
	Pc::PcGameData Data = Game();
	Data.Reawaken.EnemyGrowthScale = 8000.0;
	Data.Reawaken.EnemyGrowthKnee = 2.0;
	Data.Reawaken.EnemyHpExponent = 1.0;
	Data.Reawaken.EnemyRewardExponent = 0.25;
	const Pc::PcGameData& D = Data;
	const double Scale = D.Reawaken.EnemyGrowthScale, HpExp = D.Reawaken.EnemyHpExponent, PayExp = D.Reawaken.EnemyRewardExponent;
	const double Knee = D.Reawaken.EnemyGrowthKnee;
	CHECK(Knee >= 1.0);
	const auto Growth = [&](double Stardust, double Exponent) { return std::pow(1.0 + std::pow(Stardust / Scale, Knee), Exponent / Knee); };
	CHECK(HpExp > 0.0);
	CHECK(PayExp > 0.0);    // tougher pays more
	CHECK(PayExp < HpExp);  // by less than the HP
	for (const Pc::PcTier& T : D.Tiers)
	{
		Pc::PcProgress P = Fresh(D);
		P.CurrentBiomeId = T.Id;
		const Pc::PcEnemy* E = D.FindEnemy(T.SpawnPool.front());
		REQUIRE(E);
		const double Hp0 = Pc::EnemySpawnStats(D, P, *E).MaxHp;
		const double Pay0 = Pc::KillCatnip(D, P, E->RewardCatnip);
		CHECK(Pc::ReawakenEnemyHpMultiplier(D, P) == 1.0); // nothing before the first Reawaken
		P.ReawakenCount = 5; // the count alone changes nothing: the growth follows the Stardust granted
		CHECK(Pc::EnemySpawnStats(D, P, *E).MaxHp == doctest::Approx(Hp0));
		double LastHp = Hp0;
		for (const double Stardust : { 14.0, 5000.0, 2.0e6, 2.0e8 })
		{
			P.StardustGrantedEver = Stardust;
			const double Hp = Pc::EnemySpawnStats(D, P, *E).MaxHp;
			CHECK(Hp == doctest::Approx(Hp0 * Growth(Stardust, HpExp)));
			CHECK(Hp > LastHp); // every Reawaken toughens
			LastHp = Hp;
			// The pay: the kill's own Reawaken multiplier (reawaken_catnip_exponent) times the enemies' share.
			CHECK(Pc::KillCatnip(D, P, E->RewardCatnip) == doctest::Approx(Pay0 * Pc::ReawakenCatnipMultiplier(D, P)
				* Growth(Stardust, PayExp)));
			CHECK(Pc::ReawakenEnemyRewardMultiplier(D, P) < Pc::ReawakenEnemyHpMultiplier(D, P));
		}
	}
	// The Reawaken page states it: now, and after Reawakening now.
	{
		Pc::PcProgress P = Fresh(D);
		P.StardustGrantedEver = 49.0;
		P.LifetimeCatnipEver = 1.0e12; // Stardust pending
		const Pc::PcReawakenPage Page = Pc::ReawakenPage(D, P, false);
		REQUIRE(Page.Pending > 0.0);
		CHECK(Page.EnemyHpNow == doctest::Approx(Pc::ReawakenEnemyHpMultiplier(D, P)));
		CHECK(Page.EnemyRewardNow == doctest::Approx(Pc::ReawakenEnemyRewardMultiplier(D, P)));
		const double After = P.StardustGrantedEver + Page.Pending;
		CHECK(Page.EnemyHpAfter == doctest::Approx(Growth(After, HpExp)));
		CHECK(Page.EnemyRewardAfter == doctest::Approx(Growth(After, PayExp)));
		CHECK(Page.EnemyHpAfter > Page.EnemyHpNow);
	}
	// A boss keeps its data HP whatever was granted.
	for (const Pc::PcBoss& B : D.Bosses)
	{
		CHECK(B.TotalHp > 0.0);
	}
}

#endif
