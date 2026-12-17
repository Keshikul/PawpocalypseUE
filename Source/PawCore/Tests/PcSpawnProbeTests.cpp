// A probe, not a test (2026-12-14; docs/ECONOMY-REVIEW-2026-12-13.md section 10): the real field's kills a second against
// the Spawn Rate asked for, for a cat that kills with one blow. It is skipped in every suite; run it by hand:
//   build\pawcore_tests\pawcore_tests.exe --no-skip -tc="Probe*"     (PAWCORE_DATA_DIR = the project's Data)
// What it measured is the ceiling tools/econ_b2.py's kill_ceiling() puts on the model's kills a second.
#if defined(PAWCORE_STANDALONE_TESTS)
#include "ThirdParty/doctest/doctest.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcFieldRules.h"
#include "PcProgress.h"
#include "PcStats.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

TEST_CASE("Probe: kills a second against the spawn rate" * doctest::skip())
{
	Pc::PcGameData D;
	std::vector<std::string> Errors;
	const char* Env = std::getenv("PAWCORE_DATA_DIR");
	REQUIRE(Pc::LoadGameData(Env ? std::string(Env) : std::string("Data"), D, Errors));
	const Pc::PcRect Arena{ 0.0, 0.0, 1600.0, 900.0 };
	const double Step = 1.0 / 60.0;
	struct Build { const char* Name; int Kittens; int KSpeed; int Attack; int Radius; bool bAura; bool bMove; };
	const Build Builds[] = {
		{ "fresh run: paw only, still", 0, 0, 0, 0, false, false },
		{ "fresh run: paw only, moving", 0, 0, 0, 0, false, true },
		{ "fresh run: aura, moving", 0, 0, 0, 0, true, true },
		{ "mid: aura, 10 kittens, moving", 10, 8, 15, 6, true, true },
		{ "late: aura, 30 kittens, moving", 30, 28, 44, 15, true, true },
	};
	for (const char* Tier : { "tier_1", "tier_6", "tier_12" })
	{
		for (const Build& B : Builds)
		{
			std::printf("PROBE %s | %s\n", Tier, B.Name);
			for (const int Level : { 0, 12, 24, 36, 48, 60, 72 })
			{
				Pc::PcProgress P;
				Pc::NewGame(D, P);
				P.CurrentBiomeId = Tier;
				P.UpgradeLevels["paw_damage"] = 400; // one blow kills anything
				P.UpgradeLevels["kitten_power"] = 400;
				P.UpgradeLevels["spawn_rate"] = Level;
				P.UpgradeLevels["kitten_count"] = B.Kittens;
				P.UpgradeLevels["kitten_speed"] = B.KSpeed;
				P.UpgradeLevels["attack_speed"] = B.Attack;
				P.UpgradeLevels["aura_radius"] = B.Radius;
				if (B.bAura) { P.BranchLevels["unlock_aura"] = 1; P.BranchLevels["aura_damage"] = 5; }
				Pc::PcField F;
				Pc::BeginField(F, D, P, Tier, Arena, 7);
				Pc::RefreshFieldStats(F, D, P);
				Pc::SyncFieldKittens(F, D, P);
				Pc::PcFieldInput In;
				int64_t Kills0 = 0; double LiveSum = 0.0; int64_t LiveMax = 0;
				const int Warm = 20 * 60, Total = 60 * 60;
				for (int S = 0; S < Total; ++S)
				{
					const double T = S * Step;
					In.CatX = 800.0 + (B.bMove ? 450.0 * std::cos(T * 0.9) : 0.0);
					In.CatY = 450.0 + (B.bMove ? 250.0 * std::sin(T * 1.3) : 0.0);
					Pc::StepField(F, D, P, In, Step);
					if (S == Warm) { Kills0 = P.LifetimeKills; }
					if (S >= Warm) { LiveSum += static_cast<double>(F.LiveCount()); LiveMax = std::max(LiveMax, F.LiveCount()); }
				}
				const double Mult = std::pow(D.FindUpgrade("spawn_rate")->EffectPerLevel, Level);
				std::printf("PROBE   spawn x%-8.4g asked %8.1f/s  killed %7.1f/s  live mean %5.0f max %4lld\n", Mult,
					D.Tiers[static_cast<size_t>(F.TierIndex)].SpawnRatePerMin * Mult / 60.0, static_cast<double>(P.LifetimeKills - Kills0) / 40.0,
					LiveSum / (Total - Warm), static_cast<long long>(LiveMax));
			}
		}
	}
}
#endif
