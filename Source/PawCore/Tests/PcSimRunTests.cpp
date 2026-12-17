#if defined(PAWCORE_STANDALONE_TESTS)

// pawsim's runner (PcSimRun.h, D48 stage 1): the soak's bot on the game's own rules. These pin what the forecaster's
// answers stand on: a seed replays the same game, and the bot plays as the soak does (buys, takes cards, reawakens when
// the game suggests it). Its calibration against the soak logs is a measurement, not a test (HANDOFF-LOG).

#include "ThirdParty/doctest/doctest.h"
#include "PcData.h"
#include "PcSimRun.h"

#include <algorithm>
#include <cstdio>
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

	PcSim::PcSimResult Play(uint64_t Seed, double Minutes, PcSim::PcSimOptions O = PcSim::PcSimOptions())
	{
		O.Seed = Seed;
		O.LimitGameMin = Minutes;
		return PcSim::RunSoakBot(Game(), O);
	}
}

TEST_CASE("pawsim stage 2: the runs add up, the milestones are read, and the levers do what they say")
{
	// The runs: one a Reawaken, plus the last; each ends where the next begins, at its Reawaken's minute.
	const PcSim::PcSimResult R = Play(2, 95.0);
	REQUIRE(R.Reawakens >= 2);
	REQUIRE(R.Runs.size() == static_cast<size_t>(R.Reawakens) + 1);
	for (size_t I = 0; I < R.ReawakenMin.size(); ++I)
	{
		CHECK(R.Runs[I].EndMin == doctest::Approx(R.ReawakenMin[I]));
		CHECK(R.Runs[I + 1].StartMin == doctest::Approx(R.ReawakenMin[I]));
		CHECK(R.Runs[I].SuggestedMin >= 0.0);
	}
	CHECK(R.Runs.back().EndMin == doctest::Approx(R.GameMin));
	// A biome opens before it is entered; its first minute's hits are read.
	REQUIRE(R.BiomeOpenMin.count("tier_2"));
	CHECK(R.BiomeOpenMin.at("tier_2") <= R.BiomeFirstMin.at("tier_2"));
	REQUIRE(R.ArrivalHits.count("tier_2"));
	CHECK(R.ArrivalHits.at("tier_2") > 0.0);
	CHECK(R.ArrivalDps.at("tier_2") > 0.0);
	CHECK(R.ArrivalTtk.at("tier_2") > 0.0);
	CHECK(R.ArrivalTtk.at("tier_2") < R.ArrivalHits.at("tier_2")); // the whole damage a second outdoes one paw hit
	// The Park Tyrant falls at 75.0 on this seed and the bot Reawakens after it, at 86.1 (D49's data; before it, 70.9 and
	// within the next ten minutes): a player who stops there does not.
	REQUIRE(R.BossFirstMin.count("tier_3"));
	const double Park = R.BossFirstMin.at("tier_3");
	REQUIRE(std::count_if(R.ReawakenMin.begin(), R.ReawakenMin.end(), [Park](double M) { return M > Park; }) >= 1);
	CHECK(R.BossFirstFightSec.at("tier_3") > 0.0);
	CHECK(R.BossFightsToWin.at("tier_3") >= 1);
	PcSim::PcSimOptions Stop;
	Stop.NoReawakenAfterBoss = "tier_3";
	const PcSim::PcSimResult S = Play(2, 95.0, Stop);
	REQUIRE(S.BossFirstMin.count("tier_3"));
	CHECK(S.BossFirstMin.at("tier_3") == doctest::Approx(Park)); // the same game up to the boss
	CHECK(std::count_if(S.ReawakenMin.begin(), S.ReawakenMin.end(), [Park](double M) { return M > Park; }) == 0);
	// At most one Reawaken.
	PcSim::PcSimOptions One;
	One.MaxReawakens = 1;
	CHECK(Play(2, 45.0, One).Reawakens == 1);
	// A preferred card is taken when dealt: preferring the Catnip Bomb sets off more bombs than the soak's first card.
	PcSim::PcSimOptions Bomb;
	Bomb.PreferCards = { "catnip_bomb" };
	const PcSim::PcSimResult First = Play(1, 20.0);
	const PcSim::PcSimResult Preferred = Play(1, 20.0, Bomb);
	CHECK(Preferred.Bombs > First.Bombs);
}

TEST_CASE("pawsim: a seed replays the same game, line for line; another seed plays another")
{
	const PcSim::PcSimResult A = Play(3, 4.0);
	const PcSim::PcSimResult B = Play(3, 4.0);
	const PcSim::PcSimResult C = Play(4, 4.0);
	REQUIRE(A.Lines.size() > 4);
	CHECK(A.Lines == B.Lines);
	CHECK(A.Steps == B.Steps);
	CHECK(A.Kills == B.Kills);
	// Another seed: another game, past the first line (which names the seed).
	CHECK(std::vector<std::string>(A.Lines.begin() + 1, A.Lines.end()) != std::vector<std::string>(C.Lines.begin() + 1, C.Lines.end()));
	CHECK(A.Kills != C.Kills);
	// Four game minutes at 60 steps a game second (none held: the card picks and the tree stop the clock too).
	CHECK(A.GameMin == doctest::Approx(4.0).epsilon(0.01));
	CHECK(static_cast<double>(A.Steps) == doctest::Approx(4.0 * 60.0 * 60.0).epsilon(0.01));
}

TEST_CASE("pawsim: the soak's bot buys, takes its cards, kills, and reawakens when the game suggests it")
{
	const PcSim::PcSimResult R = Play(1, 25.0);
	CHECK(R.Bought > 20);
	CHECK(R.Cards > 0);
	CHECK(R.Kills > 1000);
	// The first Reawaken comes within the first half hour (the soaks: 10.9 to 14.7 game minutes, pawsim's seeds 10 to 20),
	// and the spend step after it buys in the tree and leaves.
	REQUIRE(R.Reawakens >= 1);
	CHECK(R.ReawakenMin.front() > 5.0);
	// Only when the game suggests it: every Reawaken pays at least its requirement (after the first, the game allows one
	// for a single Stardust; the soak never takes it).
	int64_t Noted = 0;
	for (const std::string& L : R.Lines)
	{
		double Payout = 0.0, Need = 0.0;
		const size_t At = L.find(": +");
		if (L.rfind("PAW_SOAK Reawaken ", 0) == 0 && At != std::string::npos
			&& std::sscanf(L.c_str() + At, ": +%lf Stardust (requirement %lf", &Payout, &Need) == 2)
		{
			++Noted;
			CHECK_MESSAGE(Payout >= Need, L);
		}
	}
	CHECK(Noted == R.Reawakens);
	CHECK(R.TreeBuys > 0);
	CHECK(R.TreeLeaves >= 1);
	CHECK(R.TreeRefused == 0);
	// The log has the soak's form: a line a game minute that build/soak_table.py reads.
	int64_t Minutes = 0;
	for (const std::string& L : R.Lines)
	{
		Minutes += L.rfind("PAW_SOAK min ", 0) == 0 ? 1 : 0;
	}
	CHECK(Minutes >= 25);
	CHECK_FALSE(R.bWon);
	CHECK(R.Lines.back().rfind("PAW_SOAK FAIL no victory in 25 game minutes", 0) == 0);
}

#endif
