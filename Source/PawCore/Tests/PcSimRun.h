#pragma once

// pawsim, the economy forecaster (D48, docs/ECONOMY-TOOL-PLAN-2026-12-16.md): one whole game played headless on the
// game's own rules (Pc::PcRealm, PcField, the shop, the tree, the cards, the Reawaken), by a simulated player. Compiled
// into pawsim.exe (PAWSIM_TOOL, tools/build_pawsim.ps1) and into the PawCore tests; UBT compiles PcSimRun.cpp empty.
//
// Stage 1: the soak's bot (Dev/PawSoak.cpp), decision for decision, on the soak's clock (its timers count real seconds
// at its game speed; a frame is 1/60 s; the screens it answers hold the field as the game's do), so the result can be
// laid beside a soak log. The lines it writes have the soak's form (prefixed "PAW_SOAK "), so build/soak_table.py reads
// both.

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Pc
{
	struct PcGameData;
}

namespace PcSim
{
	struct PcSimOptions
	{
		uint64_t Seed = 1;            // the realm's base seed: the same seed and data play the same game
		double LimitGameMin = 480.0;  // stop (unwon) at this game minute
		// The soak's clock and window (build/editor_soak.py: -ResX=1280 -ResY=800, t.MaxFPS 60, paw.Soak <min> 5).
		double Speed = 5.0;
		double FrameFps = 60.0;
		double ViewW = 1728.0;        // the field is 1080 units tall: 1080 x 1280 / 800
		double ViewH = 1080.0;
		double DockW = 479.6;         // PawUi::DockWidth 480 at the 800-pixel window's UI scale (0.740: the DPI curve)
		bool bDockLeft = false;
		// UPawReawakenCeremony::Duration() (PawUiConstants.h: 0.35 + 0.25 + 1.1 + 0.45 real seconds). The field runs
		// under it, in the old biome.
		double CeremonySec = 2.15;
		// Stage 2's levers (D49's T3): stop Reawakening after this many (-1: never stop), or once this boss's biome
		// (a tier id) is first beaten (empty: never).
		int64_t MaxReawakens = -1;
		std::string NoReawakenAfterBoss;
		// The bomb's measure (D49): take these cards, in this order of preference, whenever a hand holds one (else the
		// soak's first card).
		std::vector<std::string> PreferCards;
	};

	struct PcSimResult
	{
		bool bWon = false;
		double GameMin = 0.0;         // the play clock at the end (the victory's minute when won)
		int64_t Reawakens = 0;
		int64_t Steps = 0;
		double WallSec = 0.0;         // the real time the game took to simulate
		// What the bot pressed (the soak's "presses" line).
		int64_t Bought = 0, Cards = 0, Jobs = 0, Baits = 0, TreeBuys = 0, TreeLeaves = 0, TreeRefused = 0, Travels = 0;
		// The field's: every kill, the Catnip bombs and the kills their blasts made (FieldFlag::Bomb), boss fights.
		int64_t Kills = 0, Bombs = 0, BombKills = 0, BossFights = 0, BossesBeaten = 0;
		// Milestones (game minutes): each Reawaken, each biome first entered (by tier id), each boss first beaten.
		std::vector<double> ReawakenMin;
		std::map<std::string, double> BiomeFirstMin;
		std::map<std::string, double> BossFirstMin;
		// Stage 2 (D49's targets, 2026-12-16): when each biome first OPENED (PcProgress::OpenBiomeIndex reached it), the
		// boss's fight clock at its first win and the fights it took, and every run (from a New Game or a Reawaken to
		// the next Reawaken or the end).
		std::map<std::string, double> BiomeOpenMin;
		std::map<std::string, double> BossFirstFightSec;
		std::map<std::string, int64_t> BossFightsToWin;
		// The first full minute of each biome's first visit: the paw hits its live enemies take (mean HP / a paw strike),
		// and the cat's damage a second.
		std::map<std::string, double> ArrivalHits;
		std::map<std::string, double> ArrivalDps;
		// ... and the seconds of the cat's whole single-target damage a live enemy takes (mean HP / damage a second):
		// D49's reading of how hard a biome is (the first three: 0.5 to 0.9 s; after the first boss 0.02 s, 2026-12-16).
		std::map<std::string, double> ArrivalTtk;
		struct Run
		{
			double StartMin = 0.0, EndMin = 0.0;
			int64_t Deepest = 0;          // the deepest biome (tier index) the run stood in
			double SuggestedMin = 0.0;    // how long the game suggested a Reawaken before the run ended in one
		};
		std::vector<Run> Runs;
		std::vector<std::string> Lines; // the log, in the soak's form
	};

	// The result as JSON (pawsim --json; tools/pawsim_batch.py reads it): milestones, runs and counts, no log lines.
	std::string ResultJson(const PcSimResult& R, uint64_t Seed);

	// One game from a New Game, played by the soak's bot until the victory or the limit.
	PcSimResult RunSoakBot(const Pc::PcGameData& D, const PcSimOptions& O);
}
