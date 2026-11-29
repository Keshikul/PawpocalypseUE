// P4.4, the tutorial's rules (playtest 2026-11-26, note 7). PcTutorial.h has the rules these hold it to.
#if defined(PAWCORE_STANDALONE_TESTS)

#include "ThirdParty/doctest/doctest.h"
#include "PcTutorial.h"

#include <string>

namespace
{
	constexpr double Dt = 1.0 / Pc::Tutorial::ThinkHz;

	// Thinks for Seconds; returns the step shown at the end.
	Pc::PcTutorialStep Run(Pc::PcTutorialState& S, const Pc::PcTutorialFacts& F, double Seconds, bool bOn = true)
	{
		Pc::PcTutorialStep Shown = Pc::PcTutorialStep::None;
		for (int I = 0; I < static_cast<int>(Seconds * Pc::Tutorial::ThinkHz + 0.5); ++I)
		{
			Shown = Pc::ThinkTutorial(S, F, Dt, bOn);
		}
		return Shown;
	}

	Pc::PcTutorialFacts NewGame()
	{
		Pc::PcTutorialFacts F;
		F.bFieldFree = true;
		F.bEnemiesOnField = true;
		return F;
	}
}

TEST_CASE("Tutorial: a new game is shown how to attack, after the grace and not before")
{
	Pc::PcTutorialState S;
	const Pc::PcTutorialFacts F = NewGame();
	CHECK(Run(S, F, 1.2) == Pc::PcTutorialStep::None); // within the grace
	CHECK(Run(S, F, 0.5) == Pc::PcTutorialStep::Hover);
	CHECK(std::string(Pc::TutorialLineKey(Pc::PcTutorialStep::Hover)) == "TUTORIAL_hover");
}

TEST_CASE("Tutorial: a step is done by its fact, shown or not, and never comes back")
{
	Pc::PcTutorialState S;
	Pc::PcTutorialFacts F = NewGame();
	REQUIRE(Run(S, F, 2.0) == Pc::PcTutorialStep::Hover);
	F.LifetimeKills = 3;
	CHECK(Run(S, F, 0.1) == Pc::PcTutorialStep::None);
	CHECK(S.Done.count("hover") == 1);
	// A kitten bought before its cue ever showed: done all the same.
	F.bAnyKitten = true;
	Run(S, F, 0.1);
	CHECK(S.Done.count("kitten") == 1);
	F.bKittenAffordable = true;
	CHECK(Run(S, F, 10.0) == Pc::PcTutorialStep::None);
}

TEST_CASE("Tutorial: the first eligible step in order wins; the card hand takes over at once")
{
	Pc::PcTutorialState S;
	Pc::PcTutorialFacts F = NewGame();
	F.bUpgradeAffordable = true;
	CHECK(Run(S, F, 2.0) == Pc::PcTutorialStep::Buy); // buy comes before hover
	F.bCardOpen = true;
	CHECK(Run(S, F, 2.0) == Pc::PcTutorialStep::Card); // a modal step: no breather before it
}

TEST_CASE("Tutorial: a breather after a step, a give-up after its time (the boss after 7 s)")
{
	Pc::PcTutorialState S;
	Pc::PcTutorialFacts F = NewGame();
	F.bUpgradeAffordable = true;
	REQUIRE(Run(S, F, 2.0) == Pc::PcTutorialStep::Buy);
	F.bAnyUpgradeBought = true;
	CHECK(Run(S, F, 0.1) == Pc::PcTutorialStep::None);
	CHECK(Run(S, F, 3.0) == Pc::PcTutorialStep::None); // the quiet
	CHECK(Run(S, F, 3.0) == Pc::PcTutorialStep::Hover); // after the quiet and the grace
	// Ignored for its whole time: given up, and counted done.
	CHECK(Run(S, F, Pc::Tutorial::GiveUpSec) == Pc::PcTutorialStep::None);
	CHECK(S.Done.count("hover") == 1);
	Pc::PcTutorialState B;
	Pc::PcTutorialFacts Boss = NewGame();
	Boss.LifetimeKills = 10;
	Boss.bBossUp = true;
	REQUIRE(Run(B, Boss, 2.0) == Pc::PcTutorialStep::Boss);
	CHECK(Run(B, Boss, Pc::Tutorial::BossGiveUpSec) == Pc::PcTutorialStep::None);
	CHECK(B.Done.count("boss") == 1);
}

TEST_CASE("Tutorial: off hides the cue mid-way and marks nothing; a veteran skips what it has done")
{
	Pc::PcTutorialState S;
	Pc::PcTutorialFacts F = NewGame();
	REQUIRE(Run(S, F, 2.0) == Pc::PcTutorialStep::Hover);
	CHECK(Run(S, F, 0.1, false) == Pc::PcTutorialStep::None);
	CHECK(S.Done.count("hover") == 0);
	CHECK(Run(S, F, 2.0) == Pc::PcTutorialStep::Hover); // back on: it shows again
	// A veteran: kills, upgrades, kittens, cards, a deeper biome, a Reawaken.
	Pc::PcTutorialState V;
	Pc::PcTutorialFacts Vet = NewGame();
	Vet.LifetimeKills = 1000000;
	Vet.bAnyUpgradeBought = Vet.bAnyKitten = Vet.bAnyCardTaken = Vet.bDeeperThanFirst = true;
	Vet.ReawakenCount = 2;
	Vet.bUpgradeAffordable = Vet.bKittenAffordable = Vet.bNewBiomeOpen = Vet.bReawakenReady = true;
	CHECK(Run(V, Vet, 5.0) == Pc::PcTutorialStep::None);
	for (const char* Id : { "hover", "buy", "kitten", "card", "travel", "reawaken", "tree" })
	{
		CAPTURE(Id);
		CHECK(V.Done.count(Id) == 1);
	}
}

TEST_CASE("Tutorial: the field's steps wait while a menu is over the field")
{
	Pc::PcTutorialState S;
	Pc::PcTutorialFacts F = NewGame();
	F.bFieldFree = false;
	CHECK(Run(S, F, 3.0) == Pc::PcTutorialStep::None);
	F.bTreeSpend = true; // the tree's spend step is its own screen
	CHECK(Run(S, F, 2.0) == Pc::PcTutorialStep::Tree);
	for (const Pc::PcTutorialStep Step : Pc::TutorialOrder())
	{
		CAPTURE(Pc::TutorialStepId(Step));
		CHECK(std::string(Pc::TutorialLineKey(Step)).rfind("TUTORIAL_", 0) == 0);
	}
}

#endif
