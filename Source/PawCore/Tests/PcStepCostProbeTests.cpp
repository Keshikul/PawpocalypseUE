// A probe, not a test (2026-12-14): what one 60 Hz step of the field costs when the whole field dies and respawns every
// step (the soak of 2026-12-14: Spawn Rate level 54, the tree full). Skipped in every suite; run by hand:
//   build\pawcore_tests\pawcore_tests.exe --no-skip -tc="Probe: step cost*"
#if defined(PAWCORE_STANDALONE_TESTS)
#include "ThirdParty/doctest/doctest.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcFieldRules.h"
#include "PcProgress.h"
#include "PcStats.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

TEST_CASE("Probe: step cost with the field dying every step" * doctest::skip())
{
	Pc::PcGameData D;
	std::vector<std::string> Errors;
	const char* Env = std::getenv("PAWCORE_DATA_DIR");
	REQUIRE(Pc::LoadGameData(Env ? std::string(Env) : std::string("Data"), D, Errors));
	const Pc::PcRect Arena{ 0.0, 0.0, 1600.0, 900.0 };
	const double Step = 1.0 / 60.0;
	for (const bool bTree : { false, true })
	{
		for (const int Level : { 0, 20, 31, 40, 54 })
		{
			Pc::PcProgress P;
			Pc::NewGame(D, P);
			P.CurrentBiomeId = "tier_11";
			for (const Pc::PcUpgrade& U : D.Upgrades) { P.UpgradeLevels[U.Id] = 40; }
			P.UpgradeLevels["paw_damage"] = 400;
			P.UpgradeLevels["kitten_power"] = 400;
			P.UpgradeLevels["spawn_rate"] = Level;
			P.BranchLevels["unlock_aura"] = 1;
			if (bTree)
			{
				for (const Pc::PcSkillBranch& B : D.Branches)
				{
					if (B.Id.rfind("job_", 0) != 0) { P.BranchLevels[B.Id] = static_cast<int64_t>(B.LevelCosts.size()); }
				}
			}
			Pc::PcField F;
			Pc::BeginField(F, D, P, "tier_11", Arena, 7);
			Pc::RefreshFieldStats(F, D, P);
			Pc::SyncFieldKittens(F, D, P);
			Pc::PcFieldInput In;
			const int Warm = 5 * 60, Total = 25 * 60;
			int64_t Kills0 = 0; size_t Events = 0, EventsMax = 0; double Worst = 0.0, Sum = 0.0;
			for (int S = 0; S < Total; ++S)
			{
				const double T = S * Step;
				In.CatX = 800.0 + 450.0 * std::cos(T * 0.9);
				In.CatY = 450.0 + 250.0 * std::sin(T * 1.3);
				const auto A = std::chrono::steady_clock::now();
				Pc::StepField(F, D, P, In, Step);
				const double Ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - A).count();
				if (S == Warm) { Kills0 = P.LifetimeKills; }
				if (S >= Warm) { Sum += Ms; Worst = std::max(Worst, Ms); Events += F.Events.size(); EventsMax = std::max(EventsMax, F.Events.size()); }
			}
			const int N = Total - Warm;
			std::printf("PROBE tree %d spawn lv %2d: step mean %.3f ms worst %.3f ms | kills %.0f/s | events mean %.0f max %zu a step | live %lld\n",
				bTree ? 1 : 0, Level, Sum / N, Worst, static_cast<double>(P.LifetimeKills - Kills0) / (N * Step),
				static_cast<double>(Events) / N, EventsMax, static_cast<long long>(F.LiveCount()));
		}
	}
}

// The other end (2026-12-15): the field FULL of enemies that survive (tough biomes: several hits each), at the game's
// own limit and well past it. What grows faster than the number alive shows here.
//   build\pawcore_tests\pawcore_tests.exe --no-skip -tc="Probe: step cost with a full*"
TEST_CASE("Probe: step cost with a full field that survives" * doctest::skip())
{
	Pc::PcGameData D;
	std::vector<std::string> Errors;
	const char* Env = std::getenv("PAWCORE_DATA_DIR");
	REQUIRE(Pc::LoadGameData(Env ? std::string(Env) : std::string("Data"), D, Errors));
	const Pc::PcRect Arena{ 0.0, 0.0, 1600.0, 900.0 };
	const double Step = 1.0 / 60.0;
	for (const int64_t MaxLive : { 320, 1000, 3000 })
	{
		for (const int Kittens : { 0, 30 })
		{
			D.Code.MaxLiveEnemies = MaxLive;
			Pc::PcProgress P;
			Pc::NewGame(D, P);
			P.CurrentBiomeId = "tier_11";
			for (const Pc::PcUpgrade& U : D.Upgrades) { P.UpgradeLevels[U.Id] = 40; }
			P.UpgradeLevels["paw_damage"] = 150;
			P.UpgradeLevels["kitten_power"] = 150;
			P.UpgradeLevels["kitten_count"] = Kittens;
			P.UpgradeLevels["spawn_rate"] = 16; P.StardustGrantedEver = 1.0e6;
			// The HP knob (enemies x the Reawaken multiplier to this power): tuned by hand until the field stays full and kills still happen.
			D.Reawaken.EnemyHpExponent = std::getenv("PROBE_HP_EXPONENT") ? std::atof(std::getenv("PROBE_HP_EXPONENT")) : 6.7; 
			P.BranchLevels["unlock_aura"] = 1;
			for (const Pc::PcSkillBranch& B : D.Branches)
			{
				if (B.Id.rfind("job_", 0) != 0) { P.BranchLevels[B.Id] = static_cast<int64_t>(B.LevelCosts.size()); }
			}
			Pc::PcField F;
			Pc::BeginField(F, D, P, "tier_11", Arena, 7);
			Pc::RefreshFieldStats(F, D, P);
			Pc::SyncFieldKittens(F, D, P);
			Pc::PcFieldInput In;
			std::vector<Pc::PcFieldEvent> Drained;
			const int Warm = 60 * 60, Total = 80 * 60;
			int64_t Kills0 = 0; double Worst = 0.0, Sum = 0.0, Live = 0.0;
			for (int S = 0; S < Total; ++S)
			{
				const double T = S * Step;
				In.CatX = 800.0 + 450.0 * std::cos(T * 0.9);
				In.CatY = 450.0 + 250.0 * std::sin(T * 1.3);
				const auto A = std::chrono::steady_clock::now();
				Pc::StepField(F, D, P, In, Step);
				const double Ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - A).count();
				Drained.clear();
				Pc::DrainFieldEvents(F, Drained);
				if (S == Warm) { Kills0 = P.LifetimeKills; }
				if (S >= Warm) { Sum += Ms; Worst = std::max(Worst, Ms); Live += static_cast<double>(F.LiveCount()); }
			}
			const int N = Total - Warm;
			std::printf("PROBE-FULL max %lld kittens %2d: step mean %.4f ms worst %.3f ms | kills %.0f/s | live mean %.0f\n",
				static_cast<long long>(MaxLive), Kittens, Sum / N, Worst, static_cast<double>(P.LifetimeKills - Kills0) / (N * Step), Live / N);
		}
	}
}
#endif
