// The play journal's rules (PcJournal.h, 2026-12-13): what a look between two progress states writes, what it costs,
// what a Reawaken is, the field's boss lines and the status line. Negative tests: tools/sabotage_pawcore.py (`journal_*`).

#if defined(PAWCORE_STANDALONE_TESTS)

#include "ThirdParty/doctest/doctest.h"
#include "PcEconomy.h"
#include "PcHud.h"
#include "PcJournal.h"
#include "PcProgress.h"
#include "PcTree.h"

#include <cstdlib>
#include <string>
#include <vector>

namespace
{
	std::string DataDir()
	{
		const char* Env = std::getenv("PAWCORE_DATA_DIR");
		return Env ? std::string(Env) : std::string("Data");
	}

	const Pc::PcGameData& Game()
	{
		static Pc::PcGameData Data;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			std::vector<std::string> Errors;
			REQUIRE(Pc::LoadGameData(DataDir(), Data, Errors));
			bLoaded = true;
		}
		return Data;
	}

	Pc::PcProgress Fresh(const Pc::PcGameData& D)
	{
		Pc::PcProgress P;
		Pc::NewGame(D, P);
		return P;
	}

	// The shop lines on sale in this progress, in the data's order.
	std::vector<std::string> OnSale(const Pc::PcGameData& D, const Pc::PcProgress& P)
	{
		std::vector<std::string> Out;
		for (const Pc::PcUpgrade& U : D.Upgrades)
		{
			const Pc::PcShopRow Row = Pc::ShopRow(D, P, U.Id, 1);
			if (Row.Kind == Pc::PcShopRowKind::Price || Row.Kind == Pc::PcShopRowKind::Bulk)
			{
				Out.push_back(U.Id);
			}
		}
		return Out;
	}

	// A line on sale that takes Levels levels in one bulk buy (some are capped low), tried on a copy.
	std::string TakesLevels(const Pc::PcGameData& D, const Pc::PcProgress& P, int64_t Levels)
	{
		for (const std::string& Id : OnSale(D, P))
		{
			Pc::PcProgress Copy = P;
			if (Pc::PurchaseUpgradeBulk(D, Copy, Id, Levels) == Levels)
			{
				return Id;
			}
		}
		return std::string();
	}

	int Count(const std::vector<Pc::PcJournalLine>& Lines, const std::string& Event)
	{
		int N = 0;
		for (const Pc::PcJournalLine& L : Lines)
		{
			N += L.Event == Event ? 1 : 0;
		}
		return N;
	}
}

TEST_CASE("Journal: the first look only remembers, and a look with nothing new writes nothing")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	P.Catnip = 1e6;
	P.UpgradeLevels[OnSale(D, P).front()] = 3;
	Pc::PcJournalWatch W;
	CHECK(Pc::JournalLook(D, P, W, true).empty());
	CHECK(W.bSeen);
	CHECK(Pc::JournalLook(D, P, W, true).empty());
	CHECK(Pc::JournalLook(D, P, W, false).empty());
}

TEST_CASE("Journal: a shop purchase between steps is one line priced by the wallet")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	P.Catnip = 1e12;
	const std::string Id = TakesLevels(D, P, 3);
	REQUIRE(!Id.empty());
	Pc::PcJournalWatch W;
	Pc::JournalRemember(D, P, W);
	const double Before = P.Catnip;
	REQUIRE(Pc::PurchaseUpgradeBulk(D, P, Id, 3) == 3);
	const std::vector<Pc::PcJournalLine> Lines = Pc::JournalLook(D, P, W, true);
	REQUIRE(Lines.size() == 1);
	CHECK(Lines[0].Event == "upgrade");
	CHECK(Lines[0].What == Id);
	CHECK(Lines[0].Detail == "0 -> 3");
	CHECK(Lines[0].Cost == doctest::Approx(Before - P.Catnip));
	CHECK(Lines[0].Cost > 0.0);
	CHECK(Lines[0].Currency == "catnip");
	CHECK(Pc::JournalLook(D, P, W, true).empty());
}

TEST_CASE("Journal: two purchases in one look are two lines and one spent line; after a step nothing is priced")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	P.Catnip = 1e12;
	std::vector<std::string> Sale = { TakesLevels(D, P, 2) }; // bought twice below
	for (const std::string& Id : OnSale(D, P))
	{
		if (Sale.size() < 2 && Id != Sale[0])
		{
			Sale.push_back(Id);
		}
	}
	REQUIRE(!Sale[0].empty());
	REQUIRE(Sale.size() == 2);
	Pc::PcJournalWatch W;
	Pc::JournalRemember(D, P, W);
	const double Before = P.Catnip;
	REQUIRE(Pc::PurchaseUpgrade(D, P, Sale[0]));
	REQUIRE(Pc::PurchaseUpgrade(D, P, Sale[1]));
	std::vector<Pc::PcJournalLine> Lines = Pc::JournalLook(D, P, W, true);
	REQUIRE(Count(Lines, "upgrade") == 2);
	REQUIRE(Count(Lines, "spent") == 1);
	for (const Pc::PcJournalLine& L : Lines)
	{
		if (L.Event == "upgrade")
		{
			CHECK(L.Cost < 0.0); // which part each cost is not knowable from the wallet
		}
		else
		{
			CHECK(L.Cost == doctest::Approx(Before - P.Catnip));
			CHECK(L.Detail == "2 purchases at once");
		}
	}
	// A purchase seen after a field step: the step's income moved the wallet too, so no cost is guessed (the income is
	// half the price here: the wallet still dropped, and a guess would be wrong).
	const double Wallet = P.Catnip;
	REQUIRE(Pc::PurchaseUpgrade(D, P, Sale[0]));
	P.Catnip += 0.5 * (Wallet - P.Catnip);
	REQUIRE(P.Catnip < Wallet);
	Lines = Pc::JournalLook(D, P, W, false);
	REQUIRE(Lines.size() == 1);
	CHECK(Lines[0].Detail == "1 -> 2");
	CHECK(Lines[0].Cost < 0.0);
	CHECK(Lines[0].Currency.empty());
}

TEST_CASE("Journal: a skill bought with Stardust is priced in Stardust, unless a claim moved the wallet too")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	P.Stardust = 1e9;
	std::string Id;
	for (const Pc::PcSkillBranch& B : D.Branches)
	{
		// One the wallet can buy twice (the second purchase is the claim case below), tried on a copy.
		Pc::PcProgress Copy = P;
		if (Id.empty() && Pc::PurchaseNextBranchLevel(D, Copy, B.Id).bBought && Pc::PurchaseNextBranchLevel(D, Copy, B.Id).bBought)
		{
			Id = B.Id;
		}
	}
	REQUIRE(!Id.empty());
	Pc::PcJournalWatch W;
	Pc::JournalRemember(D, P, W);
	const Pc::PcBranchPurchase Bought = Pc::PurchaseNextBranchLevel(D, P, Id);
	REQUIRE(Bought.bBought);
	std::vector<Pc::PcJournalLine> Lines = Pc::JournalLook(D, P, W, true);
	REQUIRE(Count(Lines, "skill") == 1);
	const Pc::PcJournalLine& L = Lines[0];
	CHECK(L.What == Id);
	CHECK(L.Detail == "0 -> 1");
	CHECK(L.Cost == doctest::Approx(Bought.Cost));
	CHECK(L.Currency == "stardust");

	// The same purchase in a look where an achievement's reward was claimed: the claim's Stardust is in the drop.
	REQUIRE(Pc::PurchaseNextBranchLevel(D, P, Id).bBought);
	P.AchievementsEarned.insert(D.Achievements.front().Id);
	P.AchievementsClaimed.insert(D.Achievements.front().Id);
	P.Stardust += 3.0;
	Lines = Pc::JournalLook(D, P, W, true);
	REQUIRE(Count(Lines, "skill") == 1);
	CHECK(Count(Lines, "achievement") == 2); // earned and claimed
	for (const Pc::PcJournalLine& X : Lines)
	{
		CHECK(X.Cost < 0.0);
	}
}

TEST_CASE("Journal: a Reawaken is one line, never its reset levels or its starting levels as purchases")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	P.Catnip = 1e12;
	const std::string Id = TakesLevels(D, P, 5);
	REQUIRE(!Id.empty());
	REQUIRE(Pc::PurchaseUpgradeBulk(D, P, Id, 5) == 5);
	P.CardLevels[D.Cards.front().Id] = 1;
	P.CatchesLevel = 4;
	Pc::PcJournalWatch W;
	Pc::JournalRemember(D, P, W);
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	// A starting level the Reawaken grants (Muscle Memory and the like) must not read as a purchase either.
	P.UpgradeLevels[OnSale(D, P).back()] += 2;
	const std::vector<Pc::PcJournalLine> Lines = Pc::JournalLook(D, P, W, true);
	REQUIRE(!Lines.empty());
	CHECK(Lines[0].Event == "reawaken");
	CHECK(Lines[0].Detail.rfind("#1, Stardust +", 0) == 0);
	CHECK(Count(Lines, "upgrade") == 0);
	CHECK(Count(Lines, "card") == 0);
	CHECK(Count(Lines, "level up") == 0);
	CHECK(Count(Lines, "spent") == 0);
	// The next run's purchases are purchases again.
	P.Catnip = 1e12;
	REQUIRE(Pc::PurchaseUpgrade(D, P, Id));
	CHECK(Count(Pc::JournalLook(D, P, W, true), "upgrade") == 1);
}

TEST_CASE("Journal: cards offered and taken, jobs, the biome, the stage, achievements and the ending")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	Pc::PcJournalWatch W;
	Pc::JournalRemember(D, P, W);
	REQUIRE(D.Cards.size() >= 2);
	const std::string A = D.Cards[0].Id, B = D.Cards[1].Id;

	P.Hand = { A, B };
	P.CatchesLevel += 1;
	std::vector<Pc::PcJournalLine> Lines = Pc::JournalLook(D, P, W, false);
	REQUIRE(Lines.size() == 2);
	CHECK(Lines[0].Event == "level up"); // the level first, then the hand it dealt
	CHECK(Lines[1].Event == "offer");
	CHECK(Lines[1].Detail == A + ", " + B);

	P.Hand.clear();
	P.CardLevels[A] = 1;
	Lines = Pc::JournalLook(D, P, W, true);
	REQUIRE(Lines.size() == 1);
	CHECK(Lines[0].Event == "card");
	CHECK(Lines[0].What == A);
	CHECK(Lines[0].Detail == "new");
	P.CardLevels[A] = 2;
	CHECK(Pc::JournalLook(D, P, W, true).at(0).Detail == "level 1 -> 2");

	P.Rerolls = W.Rerolls + 2;
	CHECK(Pc::JournalLook(D, P, W, true).empty()); // more rerolls (a card granted them) is not a reroll
	P.Rerolls -= 1;
	CHECK(Pc::JournalLook(D, P, W, true).at(0).Event == "reroll");

	P.RunJob = D.Jobs.front().Id;
	P.JobsHeld.insert(D.Jobs.front().Id);
	Lines = Pc::JournalLook(D, P, W, true);
	CHECK(Count(Lines, "job") == 1);
	CHECK(Count(Lines, "job unlocked") == 1);

	const std::string From = P.CurrentBiomeId;
	P.CurrentBiomeId = D.Tiers.back().Id;
	Lines = Pc::JournalLook(D, P, W, false);
	REQUIRE(Lines.size() == 1);
	CHECK(Lines[0].Event == "biome");
	CHECK(Lines[0].What == D.Tiers.back().Id);
	CHECK(Lines[0].Detail == (From.empty() ? std::string() : "from " + From));

	const int64_t Stage = Pc::EvolutionStage(D, P);
	P.BossesDefeated.insert(D.Code.BossRealms.front());
	REQUIRE(Pc::EvolutionStage(D, P) == Stage + 1);
	Lines = Pc::JournalLook(D, P, W, false);
	REQUIRE(Lines.size() == 1);
	CHECK(Lines[0].Event == "stage");
	CHECK(Lines[0].Detail == std::to_string(Stage) + " -> " + std::to_string(Stage + 1));

	P.AchievementsEarned.insert(D.Achievements.back().Id);
	P.bFinalBossDefeated = true;
	Lines = Pc::JournalLook(D, P, W, false);
	CHECK(Count(Lines, "achievement") == 1);
	CHECK(Count(Lines, "victory") == 1);
	CHECK(Count(Lines, "stage") == 1); // the final boss is a stage too
}

TEST_CASE("Journal: the field's boss events, and nothing for the rest")
{
	const Pc::PcGameData& D = Game();
	Pc::PcField F;
	F.TierIndex = -1;
	for (size_t I = 0; I < D.Tiers.size() && F.TierIndex < 0; ++I)
	{
		F.TierIndex = D.Tiers[I].BossData.empty() ? -1 : static_cast<int64_t>(I);
	}
	REQUIRE(F.TierIndex >= 0);
	const std::string Boss = D.Tiers[static_cast<size_t>(F.TierIndex)].BossData;
	std::vector<Pc::PcFieldEvent> Events(5);
	Events[0].Kind = Pc::PcFieldEventKind::Killed;
	Events[1].Kind = Pc::PcFieldEventKind::BossSummoned;
	Events[2].Kind = Pc::PcFieldEventKind::BossDefeated;
	Events[2].Value = 1234.0;
	Events[2].Flags = Pc::FieldFlag::New | Pc::FieldFlag::Final;
	Events[3].Kind = Pc::PcFieldEventKind::BossTimeout;
	Events[4].Kind = Pc::PcFieldEventKind::Levelled;
	std::vector<Pc::PcJournalLine> Lines;
	Pc::JournalFieldEvents(D, F, Events, Lines);
	REQUIRE(Lines.size() == 3);
	CHECK(Lines[0].Event == "boss summoned");
	CHECK(Lines[0].What == Boss);
	CHECK(Lines[1].Event == "boss beaten");
	CHECK(Lines[1].Detail == "reward 1234 Catnip, first clear, the final boss");
	CHECK(Lines[2].Event == "boss escaped");
}

TEST_CASE("Journal: the status line names the cheapest thing on sale and what the wallet covers")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P = Fresh(D);
	P.Catnip = 0.0;
	P.Stardust = 0.0;
	const std::string Broke = Pc::JournalStatus(D, P).Detail;
	CHECK(Pc::JournalStatus(D, P).Event == "status");
	CHECK(Broke.rfind("dps=", 0) == 0);
	CHECK(Broke.find("; cheapest_upgrade=none") == std::string::npos);
	CHECK(Broke.find("; upgrades_affordable=0;") != std::string::npos);
	CHECK(Broke.find("; skills_affordable=0;") != std::string::npos);
	CHECK(Broke.find("; reawaken=not yet") != std::string::npos);
	P.Catnip = 1e12;
	P.Stardust = 1e9;
	const std::string Rich = Pc::JournalStatus(D, P).Detail;
	CHECK(Rich.find("; upgrades_affordable=0;") == std::string::npos);
	CHECK(Rich.find("; skills_affordable=0;") == std::string::npos);
	// The cheapest line is the cheapest: no line on sale is below it.
	double Cheapest = -1.0;
	for (const std::string& Id : OnSale(D, P))
	{
		const double Price = Pc::ShopRow(D, P, Id, 1).Price;
		Cheapest = Cheapest < 0.0 || Price < Cheapest ? Price : Cheapest;
	}
	CHECK(Rich.find(" " + Pc::JournalNumber(Cheapest) + "; upgrades_affordable=") != std::string::npos);
}

TEST_CASE("Journal: numbers")
{
	CHECK(Pc::JournalNumber(1234.0) == "1234");
	CHECK(Pc::JournalNumber(0.25) == "0.25");
	CHECK(Pc::JournalNumber(-0.0) == "0");
	CHECK(Pc::JournalNumber(1e20) == "1e+20");
	CHECK(Pc::JournalNumber(12.345) == "12.35");
}

#endif
