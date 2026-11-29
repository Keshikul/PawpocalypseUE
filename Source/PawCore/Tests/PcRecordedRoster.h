#pragma once

// Test-only (PAWCORE_STANDALONE_TESTS). The achievement roster the Godot fixtures were recorded on (achievements_godot.tsv,
// save_godot.tsv: 39 achievements, 2026-10-28 after F2). D32 (designer, 2026-11-27: "Just keep first reawaken and 9th
// reawaken") cut the Reawaken achievements to reawaken_1 and a new reawaken_9. The RULES those fixtures check (earning,
// claiming, progress, a save's earned and claimed lists, the load of a retired id) did not change, so they run on the
// roster they were recorded with: today's data less reawaken_9, plus the five Reawaken achievements D32 removed, as they
// were (their threshold and Stardust), right after reawaken_1 in the old display order. Only the roster differs.

#include "PcData.h"

#include <string>
#include <utility>
#include <vector>

namespace PcTest
{
#if defined(PAWCORE_STANDALONE_TESTS)
	inline Pc::PcGameData RecordedRoster(const Pc::PcGameData& Today)
	{
		Pc::PcGameData Data = Today;
		std::vector<Pc::PcAchievement> Roster;
		for (const Pc::PcAchievement& A : Today.Achievements)
		{
			if (A.Id == "reawaken_9")
			{
				continue;
			}
			Roster.push_back(A);
			if (A.Id == "reawaken_1")
			{
				const std::pair<int, double> Old[] = { { 2, 1.0 }, { 3, 2.0 }, { 5, 2.0 }, { 8, 4.0 }, { 12, 7.0 } };
				for (const std::pair<int, double>& O : Old)
				{
					Pc::PcAchievement R = A;
					R.Id = "reawaken_" + std::to_string(O.first);
					R.DisplayName = "Eternal Return " + std::to_string(O.first);
					R.Threshold = static_cast<double>(O.first);
					R.StardustReward = O.second;
					Roster.push_back(R);
				}
			}
		}
		Data.Achievements = Roster;
		Data.RebuildIndex();
		return Data;
	}
#endif
}
