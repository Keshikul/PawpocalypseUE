#if defined(PAWSIM_TOOL)

// pawsim.exe, the economy forecaster (D48, docs/ECONOMY-TOOL-PLAN-2026-12-16.md; docs/06 §7a): one game played headless
// on the game's own PawCore rules by the soak's bot (PcSimRun.h). Built by tools/build_pawsim.ps1; UBT compiles this file
// empty. Many games at once: tools/pawsim_batch.py (stage 2).
//
//   pawsim --data <Data dir> [--seed N] [--limit MINUTES] [--speed X] [--out FILE] [--json FILE] [--ban-card ID ...]
//          [--max-reawakens N] [--no-reawaken-after-boss TIER] [--prefer-card ID ...]
//
// --ban-card: the card is never dealt (its weight 0, in memory: Data/ is never written; B1's "with and without the card",
// 2026-12-16). --prefer-card: the bot takes it whenever it is dealt. --max-reawakens: the bot stops Reawakening after N.
// --no-reawaken-after-boss: the bot never Reawakens once that tier's boss has fallen. --json: the game's milestones for
// pawsim_batch. Stage 4b brings the rest of the levers.
//
// The log (--out) has the soak's line form ("PAW_SOAK min ..."), so `py build/soak_table.py <log>` reads it as a soak's.
// stdout: one summary line. Exit 0 when the game was won, 1 when it stopped at the limit, 2 on a usage or data error.

#include "PcData.h"
#include "PcSimRun.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

int main(int Argc, char** Argv)
{
	std::string DataDir = "Data", OutPath, JsonPath;
	std::vector<std::string> Banned, Levers;
	PcSim::PcSimOptions O;
	for (int I = 1; I < Argc; ++I)
	{
		const std::string A = Argv[I];
		const bool bHasValue = I + 1 < Argc;
		if (A == "--data" && bHasValue)
		{
			DataDir = Argv[++I];
		}
		else if (A == "--seed" && bHasValue)
		{
			O.Seed = std::strtoull(Argv[++I], nullptr, 10);
		}
		else if (A == "--limit" && bHasValue)
		{
			O.LimitGameMin = std::atof(Argv[++I]);
		}
		else if (A == "--speed" && bHasValue)
		{
			O.Speed = std::atof(Argv[++I]);
		}
		else if (A == "--out" && bHasValue)
		{
			OutPath = Argv[++I];
		}
		else if (A == "--json" && bHasValue)
		{
			JsonPath = Argv[++I];
		}
		else if (A == "--max-reawakens" && bHasValue)
		{
			O.MaxReawakens = std::strtoll(Argv[++I], nullptr, 10);
			Levers.push_back("max-reawakens " + std::to_string(O.MaxReawakens));
		}
		else if (A == "--no-reawaken-after-boss" && bHasValue)
		{
			O.NoReawakenAfterBoss = Argv[++I];
			Levers.push_back("no-reawaken-after-boss " + O.NoReawakenAfterBoss);
		}
		else if (A == "--prefer-card" && bHasValue)
		{
			O.PreferCards.push_back(Argv[++I]);
			Levers.push_back("prefer " + O.PreferCards.back());
		}
		else if (A == "--ban-card" && bHasValue)
		{
			Banned.push_back(Argv[++I]);
		}
		else
		{
			std::fprintf(stderr, "usage: pawsim --data <Data dir> [--seed N] [--limit MINUTES] [--speed X] [--out FILE] [--json FILE] [--ban-card ID ...] [--max-reawakens N] [--no-reawaken-after-boss TIER] [--prefer-card ID ...]\n");
			return 2;
		}
	}

	Pc::PcGameData D;
	std::vector<std::string> Errors;
	if (!Pc::LoadGameData(DataDir, D, Errors))
	{
		for (const std::string& E : Errors)
		{
			std::fprintf(stderr, "LOAD %s\n", E.c_str());
		}
		return 2;
	}
	for (const std::string& Id : Banned)
	{
		auto It = std::find_if(D.Cards.begin(), D.Cards.end(), [&Id](const Pc::PcCard& C) { return C.Id == Id; });
		if (It == D.Cards.end())
		{
			std::fprintf(stderr, "--ban-card: no card %s\n", Id.c_str());
			return 2;
		}
		It->Weight = 0.0;
		Levers.push_back("never dealt " + Id);
	}

	PcSim::PcSimResult R = PcSim::RunSoakBot(D, O);
	if (!Levers.empty())
	{
		std::string Line = "PAW_SOAK levers:";
		for (size_t I = 0; I < Levers.size(); ++I)
		{
			Line += (I ? ", " : " ") + Levers[I];
		}
		R.Lines.insert(R.Lines.begin() + 1, Line); // the report's header names its levers (plan §4 E1)
	}
	if (!OutPath.empty())
	{
		std::FILE* File = std::fopen(OutPath.c_str(), "wb");
		if (!File)
		{
			std::fprintf(stderr, "cannot write %s\n", OutPath.c_str());
			return 2;
		}
		for (const std::string& L : R.Lines)
		{
			std::fprintf(File, "%s\n", L.c_str());
		}
		std::fclose(File);
	}
	if (!JsonPath.empty())
	{
		std::string Json = PcSim::ResultJson(R, O.Seed);
		std::string LeverJson = "\"levers\": [";
		for (size_t I = 0; I < Levers.size(); ++I)
		{
			LeverJson += (I ? ", \"" : "\"") + Levers[I] + "\"";
		}
		Json.insert(1, LeverJson + "], ");
		std::FILE* File = std::fopen(JsonPath.c_str(), "wb");
		if (!File)
		{
			std::fprintf(stderr, "cannot write %s\n", JsonPath.c_str());
			return 2;
		}
		std::fprintf(File, "%s\n", Json.c_str());
		std::fclose(File);
	}
	std::printf("pawsim seed %llu: %s at game minute %.1f, %lld Reawakens, %lld steps in %.1f s (%.0f steps/s); kills %lld, bombs %lld, bomb kills %.1f%%\n",
		static_cast<unsigned long long>(O.Seed), R.bWon ? "won" : "stopped", R.GameMin, static_cast<long long>(R.Reawakens),
		static_cast<long long>(R.Steps), R.WallSec, R.WallSec > 0.0 ? static_cast<double>(R.Steps) / R.WallSec : 0.0,
		static_cast<long long>(R.Kills), static_cast<long long>(R.Bombs),
		R.Kills > 0 ? 100.0 * static_cast<double>(R.BombKills) / static_cast<double>(R.Kills) : 0.0);
	return R.bWon ? 0 : 1;
}

#endif
