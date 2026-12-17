#if defined(PAWCORE_STANDALONE_TESTS)

// Pc::PcRealm (2026-12-16, D48): the realm's rules between the field's steps, which the game (FPawRealmSim,
// UPawRealmSubsystem, UPawHudScreen, the tree) and the economy forecaster pawsim both call. Each test states one rule of a
// step or of a player's act; the game's own tests (Pawpocalypse.Realm.*, .UI.*) cover the same calls through the screens.

#include "ThirdParty/doctest/doctest.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcHud.h"
#include "PcProgress.h"
#include "PcRealm.h"
#include "PcStats.h"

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
			REQUIRE(Pc::LoadGameData(Env ? Env : "Data", Data, Errors));
			bLoaded = true;
		}
		return Data;
	}

	struct World
	{
		const Pc::PcGameData& D;
		Pc::PcProgress P;
		Pc::PcRealm R;
		std::vector<Pc::PcFieldEvent> Events;

		explicit World(const Pc::PcGameData& Data) : D(Data)
		{
			Pc::NewGame(D, P);
			R.Bounds = Pc::PcRect{ 0.0, 0.0, 1248.0, 1080.0 };
			R.BaseSeed = 7;
			Pc::RealmStart(R, D, P);
		}
		bool Step() { return Pc::RealmStep(R, D, P, Events); }
	};
}

TEST_CASE("Realm: a step runs the field, the play clock and the achievements, and travels at once when the field asks")
{
	const Pc::PcGameData& D = Game();
	World W(D);
	REQUIRE(W.R.HasField());
	CHECK(W.R.Field.TierIndex == 0);
	CHECK(W.R.Travels == 1);
	CHECK(W.R.Field.Seed == 7); // BaseSeed + the biomes begun before it

	const double Clock = W.P.TotalPlaySeconds;
	const int64_t Steps = W.R.Field.StepCount;
	CHECK_FALSE(W.Step());
	CHECK(W.P.TotalPlaySeconds == doctest::Approx(Clock + Pc::PcRealm::Step));
	CHECK(W.R.Field.StepCount == Steps + 1);

	// The achievements are looked at after the step.
	REQUIRE(W.R.EarnedAchievements.empty());
	W.P.LifetimeCatnipEver = 1e30;
	W.Step();
	CHECK_FALSE(W.R.EarnedAchievements.empty());

	// A travel the field asks for (here: the wait after a first clear) is made in the same step.
	W.R.Field.TravelDelay = 0.0;
	CHECK(W.Step());
	CHECK(W.R.Travels == 2);
	CHECK(W.R.Field.TierIndex == 1);
	CHECK(W.P.CurrentBiomeId == D.Tiers[1].Id);
	CHECK(W.R.Field.Seed == 8);
	CHECK_FALSE(W.Events.empty());
	CHECK(W.Events.back().Kind == Pc::PcFieldEventKind::TravelRequested);
}

TEST_CASE("Realm: an Upgrades row rebuilds the stats, and Kitten Count re-counts the kittens, at once")
{
	const Pc::PcGameData& D = Game();
	World W(D);
	W.P.Catnip = 1e30;
	const double Before = W.R.Field.Stats.PawDamageMultiplier;
	CHECK(Pc::RealmBuyShopRow(W.R, D, W.P, "paw_damage", 1) == 1);
	CHECK(W.R.Field.Stats.PawDamageMultiplier > Before);

	const int64_t Kittens = W.R.Field.AwakeKittens();
	CHECK(Pc::RealmBuyShopRow(W.R, D, W.P, "kitten_count", 1) == 1);
	CHECK(W.R.Field.AwakeKittens() == Kittens + 1);
	CHECK(W.R.Field.AwakeKittens() == Pc::KittenCount(D, W.P));

	// Nothing bought: nothing changes.
	W.P.Catnip = 0.0;
	CHECK(Pc::RealmBuyShopRow(W.R, D, W.P, "paw_damage", 1) == 0);
}

TEST_CASE("Realm: Claim all rebuilds the stats when it claims")
{
	const Pc::PcGameData& D = Game();
	World W(D);
	W.P.LifetimeCatnipEver = 1e30;
	Pc::RealmEvaluateAchievements(W.R, D, W.P);
	REQUIRE_FALSE(W.R.EarnedAchievements.empty());
	W.R.Field.Stats.PawDamageMultiplier = -1.0; // stale: only a rebuild puts it back
	CHECK(Pc::RealmClaimAll(W.R, D, W.P) > 0.0);
	CHECK(W.R.Field.Stats.PawDamageMultiplier > 0.0);
}

TEST_CASE("Realm: the Reawaken's halves: the reset and the field's answer, then the travel to the starting biome")
{
	const Pc::PcGameData& D = Game();
	World W(D);
	W.R.Field.TravelDelay = 0.0;
	REQUIRE(W.Step()); // into the second biome
	W.P.LifetimeCatnipEver = 1e12;
	W.P.LifetimeCatnipThisCycle = 1e12;
	W.P.Catnip = 1e30;
	REQUIRE(Pc::RealmBuyShopRow(W.R, D, W.P, "kitten_count", 1) == 1);
	REQUIRE(W.R.Field.AwakeKittens() > 0);
	REQUIRE(Pc::CanReawaken(D, W.P));
	const int64_t Travels = W.R.Travels;

	REQUIRE(Pc::RealmBeginReawaken(W.R, D, W.P));
	CHECK(W.P.ReawakenCount == 1);
	CHECK(W.P.bReawakenInProgress);                                    // a save now resumes at the spend step
	CHECK(W.R.Field.AwakeKittens() == Pc::KittenCount(D, W.P));          // the kittens re-counted after the reset
	CHECK(W.R.Travels == Travels);                                     // no travel yet: the ceremony plays over the old field
	CHECK_FALSE(W.R.Field.bBossUp);

	const int64_t Where = Pc::ReawakenTravelIndex(D, W.P); // read before the travel, which changes what it reads
	REQUIRE(Where >= 0);
	Pc::RealmEndReawaken(W.R, D, W.P);
	CHECK_FALSE(W.P.bReawakenInProgress);
	CHECK(W.R.Travels == Travels + 1);
	CHECK(W.R.Field.TierIndex == Where);
	CHECK(W.P.CurrentBiomeId == D.Tiers[static_cast<size_t>(Where)].Id);

	// A refused Reawaken leaves the flag down.
	World Early(D);
	REQUIRE_FALSE(Pc::CanReawaken(D, Early.P));
	CHECK_FALSE(Pc::RealmBeginReawaken(Early.R, D, Early.P));
	CHECK_FALSE(Early.P.bReawakenInProgress);
}

TEST_CASE("Realm: a card taken rebuilds the stats and re-counts the kittens at once")
{
	const Pc::PcGameData& D = Game();
	World W(D);
	W.P.Hand = { "lone_hunter" };
	W.P.Catnip = 1e30;
	for (int K = 0; K < 4; ++K)
	{
		REQUIRE(Pc::RealmBuyShopRow(W.R, D, W.P, "kitten_count", 1) == 1);
	}
	const int64_t Before = W.R.Field.AwakeKittens();
	REQUIRE(Before == 4);
	REQUIRE(Pc::RealmChooseCard(W.R, D, W.P, "lone_hunter"));
	CHECK(Pc::KittenCount(D, W.P) < Before);
	CHECK(W.R.Field.AwakeKittens() == Pc::KittenCount(D, W.P)); // Lone Hunter takes the kittens now
	CHECK_FALSE(Pc::RealmChooseCard(W.R, D, W.P, "lone_hunter")); // only a card in the hand
}

#endif
