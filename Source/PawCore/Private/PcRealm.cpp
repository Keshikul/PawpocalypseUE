#include "PcRealm.h"

#include "PcAchievements.h"
#include "PcCardDraw.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcHud.h"
#include "PcProgress.h"

#include <utility>

namespace Pc
{
	void RealmBegin(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& TierId)
	{
		BeginBiome(D, P, TierId);
		BeginField(R.Field, D, P, TierId, R.Bounds, R.BaseSeed + static_cast<uint64_t>(R.Travels));
		++R.Travels;
	}

	void RealmStart(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		const int64_t Index = P.CurrentBiomeId.empty() ? -1 : RealmIndex(D, P.CurrentBiomeId);
		RealmBegin(R, D, P, Index >= 0 ? P.CurrentBiomeId : D.Tiers.front().Id);
	}

	bool RealmTravel(PcRealm& R, const PcGameData& D, PcProgress& P, int64_t Index)
	{
		if (Index < 0 || Index >= static_cast<int64_t>(D.Tiers.size()))
		{
			return false;
		}
		RealmBegin(R, D, P, D.Tiers[static_cast<size_t>(Index)].Id);
		return true;
	}

	void RealmSetBounds(PcRealm& R, const PcRect& Bounds)
	{
		R.Bounds = Bounds;
		if (R.HasField())
		{
			SetFieldBounds(R.Field, R.Bounds);
		}
	}

	void RealmEvaluateAchievements(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		for (std::string& Id : EvaluateAchievements(D, P))
		{
			R.EarnedAchievements.push_back(std::move(Id));
		}
	}

	bool RealmStep(PcRealm& R, const PcGameData& D, PcProgress& P, std::vector<PcFieldEvent>& Out)
	{
		StepField(R.Field, D, P, R.Input, PcRealm::Step);
		TickPlayClock(P, PcRealm::Step);
		// Godot re-scans on every kill, currency change, purchase, Reawaken, boss and branch level; after every step sees
		// all of those within the step.
		RealmEvaluateAchievements(R, D, P);
		int64_t Travel = -1;
		// Onto the caller's list, which keeps its storage across frames, as the field's queue does (review CR17).
		const size_t First = Out.size();
		DrainFieldEvents(R.Field, Out);
		for (size_t I = First; I < Out.size(); ++I)
		{
			if (Out[I].Kind == PcFieldEventKind::TravelRequested)
			{
				Travel = Out[I].Slot;
			}
		}
		return Travel >= 0 && RealmTravel(R, D, P, Travel);
	}

	void RealmProgressChanged(PcRealm& R, const PcGameData& D, PcProgress& P, bool bKittensMayHaveChanged)
	{
		if (R.HasField())
		{
			if (bKittensMayHaveChanged)
			{
				SyncFieldKittens(R.Field, D, P);
			}
			RefreshFieldStats(R.Field, D, P);
		}
		RealmEvaluateAchievements(R, D, P); // upgrade_purchased / currency_changed / branch_leveled_up
	}

	int64_t RealmBuyShopRow(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& UpgradeId, int64_t BuyMultiplier)
	{
		const int64_t Bought = PressShopRow(D, P, UpgradeId, BuyMultiplier);
		if (Bought > 0)
		{
			// A Kitten Count purchase re-counts the kittens (Godot's upgrade_purchased); every purchase rebuilds the stats.
			RealmProgressChanged(R, D, P, UpgradeId == "kitten_count");
		}
		return Bought;
	}

	PcBranchPurchase RealmBuyBranch(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& Id)
	{
		const PcBranchPurchase Bought = PurchaseNextBranchLevel(D, P, Id);
		if (Bought.bBought)
		{
			RealmProgressChanged(R, D, P, true); // Vitality and the like change the kittens; every level the stats
		}
		return Bought;
	}

	double RealmClaimAll(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		const double Claimed = ClaimAllAchievements(D, P);
		if (Claimed > 0.0)
		{
			RealmProgressChanged(R, D, P, false);
		}
		return Claimed;
	}

	bool RealmSummonBoss(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		if (!R.HasField() || !SummonFieldBoss(R.Field, D, P))
		{
			return false;
		}
		RealmEvaluateAchievements(R, D, P); // the bait's Catnip: currency_changed
		return true;
	}

	bool RealmChooseCard(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& CardId)
	{
		if (!ChooseCard(D, P, CardId).bTaken)
		{
			return false;
		}
		if (R.HasField())
		{
			RefreshFieldStats(R.Field, D, P);
			// A card that costs kittens (Lone Hunter) takes them at once (TierController on card_taken; F14, 2026-11-03).
			SyncFieldKittens(R.Field, D, P);
		}
		return true;
	}

	bool RealmPickJob(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& JobId, bool bSecond)
	{
		const bool bAgain = PickJob(D, P, bSecond, JobId);
		if (R.HasField())
		{
			RefreshFieldStats(R.Field, D, P);
		}
		return bAgain;
	}

	bool RealmRerollHand(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		// Every deal is its own roll stream off the field's seed (PcRngCardRolls): a session replays from its seed.
		PcRngCardRolls Rolls(R.Field.Seed, ++R.Field.Deals);
		return RerollHand(D, P, Rolls);
	}

	std::string RealmAutoPickNow(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		if (P.Hand.empty())
		{
			return std::string();
		}
		PcRngCardRolls Rolls(R.Field.Seed, ++R.Field.Deals);
		const std::string Id = P.Hand[static_cast<size_t>(Rolls.Below(static_cast<int64_t>(P.Hand.size())))];
		return RealmChooseCard(R, D, P, Id) ? Id : std::string();
	}

	bool RealmBanishFromHand(PcRealm& R, const PcGameData& D, PcProgress& P, const std::string& CardId)
	{
		PcRngCardRolls Rolls(R.Field.Seed, ++R.Field.Deals);
		return BanishFromHand(D, P, CardId, Rolls);
	}

	void RealmOnReawakened(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		if (R.HasField())
		{
			SyncFieldKittens(R.Field, D, P);
			RefreshFieldStats(R.Field, D, P);
			DismissFieldBoss(R.Field);
		}
		RealmEvaluateAchievements(R, D, P); // the reawakened signal
		// Territory no longer travels from here (designer 2026-11-01, "Territory wins"): Godot's timer ran during the ceremony
		// and swapped the scene out from under it, so the spend step never opened. RealmEndReawaken travels, at the end of
		// the spend step (hud.gd _return_to_starting_biome).
	}

	bool RealmBeginReawaken(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		// From here until the run lands in its starting biome (RealmEndReawaken): a save in between resumes at the spend
		// step (F29, designer 2026-11-04). Set before the reset, as hud.gd sets it before reawaken() (whose signal saves).
		P.bReawakenInProgress = true;
		if (!Reawaken(D, P).bDone)
		{
			P.bReawakenInProgress = false;
			return false;
		}
		RealmOnReawakened(R, D, P);
		return true;
	}

	void RealmEndReawaken(PcRealm& R, const PcGameData& D, PcProgress& P)
	{
		// The Reawaken is over once the run is on its way (or already there): hud.gd clears the flag here too (F29).
		P.bReawakenInProgress = false;
		// The reset cleared the current biome, so this runs from inside it too, as Godot's _travel_to_starting_biome reloads it.
		const int64_t Where = ReawakenTravelIndex(D, P);
		if (Where >= 0)
		{
			RealmTravel(R, D, P, Where);
		}
	}
}
