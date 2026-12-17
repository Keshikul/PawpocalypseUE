#pragma once

// The play journal's rules (2026-12-13; the designer: "write something that will take note of what i bought and when and
// maybe some other stuff"): what changed in the progress between two looks, as plain lines, and a status line of where the
// player stands. A development tool, never a shipped feature: the game module (Dev/PawJournal) decides when to look and
// where the lines go, and a Shipping build never looks. Pure, like the rest of PawCore: a look reads the progress and
// updates only the journal's own memory of it.

#include "PcCore.h"
#include "PcData.h"
#include "PcField.h"
#include "PcStats.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace Pc
{
	// What the journal saw at its last look (only what a line is made from).
	struct PcJournalWatch
	{
		bool bSeen = false;
		std::map<std::string, int64_t> Upgrades, Branches, Cards;
		std::map<std::string, int64_t> BaitSpent;
		std::set<std::string> JobsHeld, Earned, Claimed;
		std::vector<std::string> Hand;
		std::string Biome, RunJob, RunJobSecond;
		int64_t Reawakens = 0, Stage = 0, CatchesLevel = 0, Rerolls = 0, Banishes = 0;
		double Catnip = 0.0, Stardust = 0.0, StardustEver = 0.0;
		bool bFinal = false;
	};

	struct PcJournalLine
	{
		std::string Event;     // one lower-case word or two: upgrade, skill, card, offer, job, biome, boss beaten, ...
		std::string What;      // the id it is about ("" when none)
		std::string Detail;    // the rest, in plain words: "3 -> 5", "from backyard", "paw_damage, sharp_claws, ..."
		double Cost = -1.0;    // what it cost, < 0 when unknown or free
		std::string Currency;  // "catnip" or "stardust" when Cost is set
	};

	// Takes the progress as the journal's starting point and writes nothing (a session's start, a load, a new game).
	PAWCORE_API void JournalRemember(const PcGameData& D, const PcProgress& P, PcJournalWatch& W);

	// What changed since the last look, in a fixed order, then remembers the progress. bBetweenSteps: no field step ran
	// since the last look, so every drop in the wallet is the player's own spending (all Catnip and Stardust income is
	// credited inside the field's step): a look with ONE purchase of a currency gets that drop as its cost; a look with
	// several adds a "spent" line with the total instead. A Reawaken resets the run: its new starting levels and cards are
	// not purchases. The first look of a watch only remembers.
	PAWCORE_API std::vector<PcJournalLine> JournalLook(const PcGameData& D, const PcProgress& P, PcJournalWatch& W,
		bool bBetweenSteps);

	// The field's events worth a line, appended to Out in their order: a boss summoned, beaten (its reward; a first clear,
	// the final boss, the ending) or escaped (its fight clock ran out). The boss is the field's biome's.
	PAWCORE_API void JournalFieldEvents(const PcGameData& D, const PcField& F, const std::vector<PcFieldEvent>& Events,
		std::vector<PcJournalLine>& Out);

	// Where the player stands, for a periodic "status" line: the cat's DPS, the cheapest shop line on sale and how many
	// the wallet covers, the same for the skill tree, and what a Reawaken would grant now ("key=value; ..." in Detail).
	PAWCORE_API PcJournalLine JournalStatus(const PcGameData& D, const PcProgress& P);

	// A number for the journal: whole numbers as integers, the rest with 4 significant digits ("1234", "0.25", "1.235e+12").
	PAWCORE_API std::string JournalNumber(double Value);
}
