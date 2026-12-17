#pragma once

// The data the recorded fixtures were recorded on (D33, 2026-11-27).
//
// The Godot fixtures (Tests/Data/*_godot.tsv) hold the game's answers for given states AND the game's numbers of the day
// they were recorded (or of the last change a test made to them). The economy pass r7 (D33: the Backyard at 60/min, +1
// kitten a buy from 1,000, Spawn Rate x1.4 from 40, biome 2 at 1,500, the Park Tyrant's HP x0.35, 120 s fights, kittens
// at 180 px/s) and D34 (no waves) changed those numbers, not the rules the fixtures prove. So a fixture runner that
// replays numbers reads Tests/Data/recorded/*.csv: Data/ as it was just before r7 (UpgradeData, TierData, BossData and
// CodeConstants from the commit before; the rest as today). Today's numbers are asserted by their own tests (PcDataTests,
// the D33/D34 cases). A RULE change still edits the fixture rows it changes (CLAUDE.md).

#if defined(PAWCORE_STANDALONE_TESTS)

#include "ThirdParty/doctest/doctest.h"
#include "PcData.h"

#include <cstdlib>
#include <string>
#include <vector>

namespace PcTest
{
	inline std::string RecordedDataDir()
	{
		const char* Env = std::getenv("PAWCORE_DATA_DIR");
		const std::string Data = Env ? std::string(Env) : std::string("Data");
		return Data + "/../Source/PawCore/Tests/Data/recorded";
	}

	// Loaded once per test run; never edited in place (copy it to break it on purpose).
	inline const Pc::PcGameData& RecordedData()
	{
		static Pc::PcGameData Data;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			std::vector<std::string> Errors;
			REQUIRE(Pc::LoadGameData(RecordedDataDir(), Data, Errors));
			bLoaded = true;
		}
		return Data;
	}

	// The same, under the first try's rules too: auto-pick behind the Auto-Card node, no skill retired, Kitten Speed
	// uncapped (D29's, E2's and D33 E3's are proven by their own tests). For the replays recorded before them.
	inline const Pc::PcGameData& RecordedFirstTryData()
	{
		static Pc::PcGameData Data;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			Data = RecordedData();
			Data.Code.AutoPickFree = 0;
			Data.Code.KittenSpeedCapped = 0;
			Data.Code.CappedLinesHeld = 0;
			Data.Code.D43Rules = 0;
			Data.Code.BossSummonFree = 0;
			Data.Code.RetiredBranches.clear();
			bLoaded = true;
		}
		return Data;
	}

	// Today's data under the first try's Bait (D33 E2 off): for the tests of the Bait code itself, which the recorded
	// replays and the old saves still run.
	inline Pc::PcGameData WithBait(const Pc::PcGameData& Today)
	{
		Pc::PcGameData Out = Today;
		Out.Code.BossSummonFree = 0;
		return Out;
	}

	// Today's data under the rules before D46 (2026-12-14): a biome opens on THIS RUN's Catnip and re-locks behind a boss
	// on a Reawaken, a kill pays whole Catnip, Execute is the paw's alone. For the tests of those rules, which the switch
	// (d46_rules 0), the recorded replays and the old saves still run. D46's own rules: PcD46Tests.cpp.
	inline Pc::PcGameData BeforeD46(const Pc::PcGameData& Today)
	{
		Pc::PcGameData Out = Today;
		Out.Code.D46Rules = 0;
		return Out;
	}

	// Today's data with Legacy as it was recorded (starting shop levels and a starting biome; D46 left it the Catnip
	// alone): for the tests of what those two channels do when a row has them.
	inline Pc::PcGameData WithRecordedLegacy(const Pc::PcGameData& Today)
	{
		Pc::PcGameData Out = Today;
		const Pc::PcSkillBranch* Old = RecordedData().FindBranch("legacy");
		REQUIRE(Old);
		for (Pc::PcSkillBranch& B : Out.Branches)
		{
			if (B.Id == "legacy")
			{
				B = *Old;
			}
		}
		Out.RebuildIndex();
		return Out;
	}
}

#endif
