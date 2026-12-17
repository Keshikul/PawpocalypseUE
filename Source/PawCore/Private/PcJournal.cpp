#include "PcJournal.h"

#include "PcCombat.h"
#include "PcEconomy.h"
#include "PcHud.h"
#include "PcTree.h"

#include <cmath>
#include <cstdio>

namespace Pc
{
	namespace
	{
		std::string Levels(int64_t From, int64_t To)
		{
			return std::to_string(From) + " -> " + std::to_string(To);
		}

		int64_t LevelIn(const std::map<std::string, int64_t>& M, const std::string& Id)
		{
			const auto It = M.find(Id);
			return It == M.end() ? 0 : It->second;
		}

		std::string Joined(const std::vector<std::string>& Ids)
		{
			std::string Out;
			for (const std::string& Id : Ids)
			{
				Out += (Out.empty() ? "" : ", ") + Id;
			}
			return Out;
		}

		PcJournalLine Line(const char* Event, const std::string& What, const std::string& Detail)
		{
			PcJournalLine L;
			L.Event = Event;
			L.What = What;
			L.Detail = Detail;
			return L;
		}

		// The one purchase of a currency in a look gets the wallet's drop as its cost; several get a "spent" line.
		void Price(std::vector<PcJournalLine>& Out, const std::vector<size_t>& Bought, double Spent, const char* Currency)
		{
			if (Bought.empty() || !(Spent > 0.0))
			{
				return;
			}
			if (Bought.size() == 1)
			{
				Out[Bought.front()].Cost = Spent;
				Out[Bought.front()].Currency = Currency;
				return;
			}
			PcJournalLine L = Line("spent", std::string(), std::to_string(Bought.size()) + " purchases at once");
			L.Cost = Spent;
			L.Currency = Currency;
			Out.push_back(L);
		}
	}

	std::string JournalNumber(double Value)
	{
		char Buf[64];
		if (std::isfinite(Value) && std::fabs(Value) < 1e15 && Value == std::floor(Value))
		{
			std::snprintf(Buf, sizeof(Buf), "%.0f", Value + 0.0); // + 0.0: never "-0"
		}
		else
		{
			std::snprintf(Buf, sizeof(Buf), "%.4g", Value);
		}
		return Buf;
	}

	void JournalRemember(const PcGameData& D, const PcProgress& P, PcJournalWatch& W)
	{
		W.bSeen = true;
		W.Upgrades = P.UpgradeLevels;
		W.Branches = P.BranchLevels;
		W.Cards = P.CardLevels;
		W.BaitSpent = P.BaitSpentByBiome;
		W.JobsHeld = P.JobsHeld;
		W.Earned = P.AchievementsEarned;
		W.Claimed = P.AchievementsClaimed;
		W.Hand = P.Hand;
		W.Biome = P.CurrentBiomeId;
		W.RunJob = P.RunJob;
		W.RunJobSecond = P.RunJobSecond;
		W.Reawakens = P.ReawakenCount;
		W.Stage = EvolutionStage(D, P);
		W.CatchesLevel = P.CatchesLevel;
		W.Rerolls = P.Rerolls;
		W.Banishes = P.Banishes;
		W.Catnip = P.Catnip;
		W.Stardust = P.Stardust;
		W.StardustEver = P.StardustGrantedEver;
		W.bFinal = P.bFinalBossDefeated;
	}

	std::vector<PcJournalLine> JournalLook(const PcGameData& D, const PcProgress& P, PcJournalWatch& W, bool bBetweenSteps)
	{
		std::vector<PcJournalLine> Out;
		if (!W.bSeen)
		{
			JournalRemember(D, P, W);
			return Out;
		}
		// A Reawaken resets the run's levels, cards and Catches: its starting levels are the Reawaken's, not purchases.
		const bool bReawakened = P.ReawakenCount > W.Reawakens;
		if (bReawakened)
		{
			Out.push_back(Line("reawaken", std::string(), "#" + std::to_string(P.ReawakenCount) + ", Stardust +"
				+ JournalNumber(P.StardustGrantedEver - W.StardustEver)));
		}
		std::vector<size_t> CatnipBuys, StardustBuys;
		// Only what changed is compared and copied: a look runs twice a frame.
		if (W.Upgrades != P.UpgradeLevels)
		{
			for (const auto& [Id, Level] : P.UpgradeLevels)
			{
				const int64_t Was = LevelIn(W.Upgrades, Id);
				if (!bReawakened && Level > Was)
				{
					CatnipBuys.push_back(Out.size());
					Out.push_back(Line("upgrade", Id, Levels(Was, Level)));
				}
			}
			W.Upgrades = P.UpgradeLevels;
		}
		if (W.BaitSpent != P.BaitSpentByBiome)
		{
			for (const auto& [Biome, Spent] : P.BaitSpentByBiome)
			{
				if (Spent > LevelIn(W.BaitSpent, Biome))
				{
					CatnipBuys.push_back(Out.size());
					Out.push_back(Line("bait", Biome, "the boss's bait"));
				}
			}
			W.BaitSpent = P.BaitSpentByBiome;
		}
		if (W.Branches != P.BranchLevels)
		{
			for (const auto& [Id, Level] : P.BranchLevels)
			{
				const int64_t Was = LevelIn(W.Branches, Id);
				if (Level > Was)
				{
					StardustBuys.push_back(Out.size());
					Out.push_back(Line("skill", Id, Levels(Was, Level)));
				}
			}
			W.Branches = P.BranchLevels;
		}
		if (W.JobsHeld != P.JobsHeld)
		{
			for (const std::string& Job : P.JobsHeld)
			{
				if (!W.JobsHeld.count(Job))
				{
					Out.push_back(Line("job unlocked", Job, std::string()));
				}
			}
			W.JobsHeld = P.JobsHeld;
		}
		// A Catches level deals a hand: the level first, then what it offers, then what was taken.
		if (!bReawakened && P.CatchesLevel > W.CatchesLevel)
		{
			Out.push_back(Line("level up", std::string(), "Catches " + Levels(W.CatchesLevel, P.CatchesLevel)));
		}
		W.CatchesLevel = P.CatchesLevel;
		if (W.Hand != P.Hand)
		{
			if (!P.Hand.empty())
			{
				Out.push_back(Line("offer", std::string(), Joined(P.Hand)));
			}
			W.Hand = P.Hand;
		}
		if (W.Cards != P.CardLevels)
		{
			for (const auto& [Id, Level] : P.CardLevels)
			{
				const int64_t Was = LevelIn(W.Cards, Id);
				if (!bReawakened && Level > Was)
				{
					Out.push_back(Line("card", Id, Was == 0 ? std::string("new") : "level " + Levels(Was, Level)));
				}
			}
			W.Cards = P.CardLevels;
		}
		if (!bReawakened && P.Rerolls < W.Rerolls)
		{
			Out.push_back(Line("reroll", std::string(), std::to_string(P.Rerolls) + " left"));
		}
		if (!bReawakened && P.Banishes < W.Banishes)
		{
			Out.push_back(Line("banish", std::string(), std::to_string(P.Banishes) + " left"));
		}
		W.Rerolls = P.Rerolls;
		W.Banishes = P.Banishes;
		if (P.RunJob != W.RunJob)
		{
			if (!P.RunJob.empty())
			{
				Out.push_back(Line("job", P.RunJob, "this run's"));
			}
			W.RunJob = P.RunJob;
		}
		if (P.RunJobSecond != W.RunJobSecond)
		{
			if (!P.RunJobSecond.empty())
			{
				Out.push_back(Line("job", P.RunJobSecond, "the second (Union Rules)"));
			}
			W.RunJobSecond = P.RunJobSecond;
		}
		if (P.CurrentBiomeId != W.Biome)
		{
			if (!P.CurrentBiomeId.empty())
			{
				Out.push_back(Line("biome", P.CurrentBiomeId, W.Biome.empty() ? std::string() : "from " + W.Biome));
			}
			W.Biome = P.CurrentBiomeId;
		}
		const int64_t Stage = EvolutionStage(D, P);
		if (Stage != W.Stage)
		{
			Out.push_back(Line("stage", std::string(), Levels(W.Stage, Stage)));
			W.Stage = Stage;
		}
		bool bClaimed = false;
		if (W.Earned != P.AchievementsEarned)
		{
			for (const std::string& Id : P.AchievementsEarned)
			{
				if (!W.Earned.count(Id))
				{
					Out.push_back(Line("achievement", Id, "earned"));
				}
			}
			W.Earned = P.AchievementsEarned;
		}
		if (W.Claimed != P.AchievementsClaimed)
		{
			for (const std::string& Id : P.AchievementsClaimed)
			{
				if (!W.Claimed.count(Id))
				{
					Out.push_back(Line("achievement", Id, "claimed"));
					bClaimed = true;
				}
			}
			W.Claimed = P.AchievementsClaimed;
		}
		if (P.bFinalBossDefeated && !W.bFinal)
		{
			Out.push_back(Line("victory", std::string(), "the final boss beaten"));
		}
		W.bFinal = P.bFinalBossDefeated;
		// The wallet prices the look's purchases only when nothing else moved it: no step (all income is a step's), no
		// Reawaken (its carry-over), no claim (its Stardust).
		if (bBetweenSteps && !bReawakened)
		{
			Price(Out, CatnipBuys, W.Catnip - P.Catnip, "catnip");
			if (!bClaimed)
			{
				Price(Out, StardustBuys, W.Stardust - P.Stardust, "stardust");
			}
		}
		W.Reawakens = P.ReawakenCount;
		W.Catnip = P.Catnip;
		W.Stardust = P.Stardust;
		W.StardustEver = P.StardustGrantedEver;
		return Out;
	}

	void JournalFieldEvents(const PcGameData& D, const PcField& F, const std::vector<PcFieldEvent>& Events,
		std::vector<PcJournalLine>& Out)
	{
		const PcTier* Tier = F.TierIndex >= 0 && F.TierIndex < static_cast<int64_t>(D.Tiers.size())
			? &D.Tiers[static_cast<size_t>(F.TierIndex)] : nullptr;
		const std::string Boss = Tier ? Tier->BossData : std::string();
		for (const PcFieldEvent& E : Events)
		{
			if (E.Kind == PcFieldEventKind::BossSummoned)
			{
				Out.push_back(Line("boss summoned", Boss, std::string()));
			}
			else if (E.Kind == PcFieldEventKind::BossDefeated)
			{
				std::string Detail = "reward " + JournalNumber(E.Value) + " Catnip";
				Detail += (E.Flags & FieldFlag::New) ? ", first clear" : "";
				Detail += (E.Flags & FieldFlag::Final) ? ", the final boss" : "";
				Detail += (E.Flags & FieldFlag::Victory) ? ", the ending" : "";
				Out.push_back(Line("boss beaten", Boss, Detail));
			}
			else if (E.Kind == PcFieldEventKind::BossTimeout)
			{
				Out.push_back(Line("boss escaped", Boss, "the fight clock ran out"));
			}
		}
	}

	PcJournalLine JournalStatus(const PcGameData& D, const PcProgress& P)
	{
		std::string NextUpgrade, NextSkill;
		double UpgradePrice = -1.0, SkillPrice = -1.0;
		int64_t UpgradesAffordable = 0, SkillsAffordable = 0;
		for (const PcUpgrade& U : D.Upgrades)
		{
			const PcShopRow Row = ShopRow(D, P, U.Id, 1);
			if (Row.Kind != PcShopRowKind::Price && Row.Kind != PcShopRowKind::Bulk)
			{
				continue; // hidden, locked or maxed: not on sale
			}
			UpgradesAffordable += Row.bEnabled ? 1 : 0;
			if (UpgradePrice < 0.0 || Row.Price < UpgradePrice)
			{
				UpgradePrice = Row.Price;
				NextUpgrade = U.Id;
			}
		}
		for (const PcSkillBranch& B : D.Branches)
		{
			if (!IsBranchAvailable(D, P, B.Id) || IsBranchMaxLevel(D, P, B.Id))
			{
				continue;
			}
			const double Cost = NextBranchCost(D, P, B.Id);
			SkillsAffordable += CanAffordNextBranch(D, P, B.Id) ? 1 : 0;
			if (Cost >= 0.0 && (SkillPrice < 0.0 || Cost < SkillPrice))
			{
				SkillPrice = Cost;
				NextSkill = B.Id;
			}
		}
		std::string Detail = "dps=" + JournalNumber(PlayerDps(D.Combat, RebuildStats(D, P)));
		Detail += "; kittens=" + std::to_string(KittenCount(D, P));
		Detail += "; cheapest_upgrade=" + (NextUpgrade.empty() ? std::string("none") : NextUpgrade + " " + JournalNumber(UpgradePrice));
		Detail += "; upgrades_affordable=" + std::to_string(UpgradesAffordable);
		Detail += "; cheapest_skill=" + (NextSkill.empty() ? std::string("none") : NextSkill + " " + JournalNumber(SkillPrice));
		Detail += "; skills_affordable=" + std::to_string(SkillsAffordable);
		Detail += "; reawaken=" + (CanReawaken(D, P) ? "+" + JournalNumber(PendingStardust(D, P)) : std::string("not yet"));
		return Line("status", std::string(), Detail);
	}
}
