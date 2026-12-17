#include "PcEconomy.h"

#include "PcJobs.h"

#include <algorithm>
#include <cmath>

namespace Pc
{
	namespace
	{
		// realm_data(): the biome by id, or null.
		const PcTier* FindTier(const PcGameData& D, const std::string& Id)
		{
			if (Id.empty())
			{
				return nullptr;
			}
			for (const PcTier& T : D.Tiers)
			{
				if (T.Id == Id)
				{
					return &T;
				}
			}
			return nullptr;
		}

		// Godot's is_equal_approx(a, b): exact, or within CMP_EPSILON (1e-5) relative, at least 1e-5 absolute.
		bool IsEqualApprox(double A, double B)
		{
			if (A == B)
			{
				return true;
			}
			double Tolerance = 0.00001 * std::fabs(A);
			if (Tolerance < 0.00001)
			{
				Tolerance = 0.00001;
			}
			return std::fabs(A - B) < Tolerance;
		}

		int64_t ClampWave(const PcGameData& D, double Wave)
		{
			// int() truncates toward zero, then clampi(.., 0, MAX_WAVE).
			const int64_t W = static_cast<int64_t>(Wave);
			return std::clamp<int64_t>(W, 0, D.Code.MaxWave);
		}
	}

	// --- what a kill pays --------------------------------------------------------------------------------------------

	double WholeCatnip(double Amount)
	{
		// A Tier 1 common pays 0.33 and the HUD shows whole numbers: the first kills read 0, 0, 0, 1 while the kittens
		// made the number climb on their own. Rounding to the nearest whole number would make a kill pay nothing; the
		// floor of 1 guarantees every kill is felt (designer, 2026-08-17). roundf rounds halves away from zero.
		if (Amount <= 0.0)
		{
			return 0.0;
		}
		return std::max(1.0, std::round(Amount));
	}

	double UntouchedCatnip(double Amount)
	{
		// Interest is NOT a kill: a floor of 1 would pay a free +1 to a player with an empty bank.
		const double Whole = std::floor(Amount);
		return Whole > 0.0 ? Whole : 0.0;
	}

	double BiomeHpMultiplier(const PcGameData& D, const PcProgress& P)
	{
		const PcTier* T = FindTier(D, P.CurrentBiomeId);
		return T && T->HpMultiplier > 0.0 ? T->HpMultiplier : 1.0;
	}

	// (1 + (Stardust ever / the scale) ^ knee) ^ (Exponent / knee): x1 while the Stardust is far under the scale, then
	// (Stardust / scale) ^ Exponent, a steady factor a Reawaken. The knee is how sharply the one turns into the other
	// (the cat's damage outgrows the biomes from about Reawaken 7, when the area skills arrive, hardly before).
	static double EnemyGrowth(const PcReawakenConstants& R, double StardustGrantedEver, double Exponent)
	{
		if (R.EnemyGrowthScale <= 0.0 || Exponent <= 0.0)
		{
			return 1.0;
		}
		const double Knee = std::max(R.EnemyGrowthKnee, 1.0);
		return std::pow(1.0 + std::pow(std::max(StardustGrantedEver, 0.0) / R.EnemyGrowthScale, Knee), Exponent / Knee);
	}

	double ReawakenEnemyHpMultiplierFor(const PcReawakenConstants& R, double StardustGrantedEver)
	{
		return EnemyGrowth(R, StardustGrantedEver, R.EnemyHpExponent);
	}

	double ReawakenEnemyRewardMultiplierFor(const PcReawakenConstants& R, double StardustGrantedEver)
	{
		return EnemyGrowth(R, StardustGrantedEver, R.EnemyRewardExponent);
	}

	double ReawakenEnemyHpMultiplier(const PcGameData& D, const PcProgress& P)
	{
		return ReawakenEnemyHpMultiplierFor(D.Reawaken, P.StardustGrantedEver);
	}

	double ReawakenEnemyRewardMultiplier(const PcGameData& D, const PcProgress& P)
	{
		return ReawakenEnemyRewardMultiplierFor(D.Reawaken, P.StardustGrantedEver);
	}

	double BiomeRewardMultiplier(const PcGameData& D, const PcProgress& P)
	{
		// Reward and HP both climb per tier, so before this every biome paid the same Catnip per second. Read from the
		// biome the player stands in: deep biomes must not hand out a permanent global multiplier.
		const PcTier* T = FindTier(D, P.CurrentBiomeId);
		if (!T || T->RewardMultiplier <= 0.0)
		{
			return 1.0;
		}
		return T->RewardMultiplier;
	}

	double FortuneYieldMultiplier(const PcGameData& D, const PcProgress& P)
	{
		// Guarded on level > 0 like every branch: an unowned branch must not apply a bonus nobody bought.
		if (BranchLevel(P, "fortune") <= 0)
		{
			return 1.0;
		}
		const double Effect = BranchEffect(D, P, "fortune");
		return Effect > 0.0 ? Effect : 1.0;
	}

	double GoldenChanceBonus(const PcGameData& D, const PcProgress& P)
	{
		if (BranchLevel(P, "fortune") <= 0)
		{
			return 0.0;
		}
		return std::max(BranchEffect(D, P, "fortune", "golden"), 0.0);
	}

	double GoldenChanceFor(const PcGameData& D, const PcProgress& P, const PcTier& Tier)
	{
		// ADDED to the biome's chance, not multiplied: a biome with no goldens stays that way, and the addition says so.
		if (Tier.GoldenEnemy.empty() || Tier.GoldenChance <= 0.0)
		{
			return 0.0;
		}
		return std::min(Tier.GoldenChance + GoldenChanceBonus(D, P), D.Code.MaxGoldenChance);
	}

	double JobCatnipMultiplier(const PcGameData& D, const PcProgress& P)
	{
		return JobTerm(D, P, &PcJob::CatnipMultiplier);
	}

	double FenceMultiplier(const PcGameData& D, const PcProgress& P)
	{
		const double Per = BranchEffect(D, P, "fence");
		if (Per <= 0.0)
		{
			return 1.0;
		}
		return 1.0 + Per * static_cast<double>(std::min(P.KillsThisWave, D.Code.FenceMaxKills));
	}

	double KillCatnip(const PcGameData& D, const PcProgress& P, double BaseReward)
	{
		// The order of the product is Godot's, so even the rounding matches.
		const double Amount = BaseReward
			* ReawakenCatnipMultiplier(D, P)
			* CurrencyFindMultiplier(D, P)
			* BiomeRewardMultiplier(D, P)
			* ReawakenEnemyRewardMultiplier(D, P)
			* FortuneYieldMultiplier(D, P)
			* JobCatnipMultiplier(D, P)
			* FenceMultiplier(D, P);
		// D46: banked in fractions. Rounding each kill up to 1 paid a 0.33 kill three times over, so every multiplier
		// under about x4.5 showed nothing (the playtest of 2026-12-13, notes 2, 3 and 21).
		if (D.Code.D46Rules != 0)
		{
			return Amount > 0.0 ? Amount : 0.0;
		}
		return WholeCatnip(Amount);
	}

	// --- waves -------------------------------------------------------------------------------------------------------

	int64_t CurrentWave(const PcGameData& D, const PcTier& Tier, int64_t TierKillCount)
	{
		// Wave N costs kills_per_wave x g^N kills, so reaching wave W takes kills_per_wave x (g^W - 1) / (g - 1). This
		// inverts the series rather than counting up: it runs once per kill, on the hottest path in the game.
		if (Tier.KillsPerWave <= 0.0)
		{
			return 0;
		}
		const double G = std::max(Tier.WaveKillGrowth, 1.0);
		const double K = static_cast<double>(TierKillCount) / Tier.KillsPerWave;
		if (IsEqualApprox(G, 1.0))
		{
			return ClampWave(D, K);
		}
		return ClampWave(D, std::log(1.0 + K * (G - 1.0)) / std::log(G));
	}

	double WaveHpMultiplier(const PcGameData& D, const PcProgress& P)
	{
		const double JobTermValue = JobTerm(D, P, &PcJob::EnemyHealthMultiplier);
		const PcTier* T = FindTier(D, P.CurrentBiomeId);
		if (!T || T->KillsPerWave <= 0.0)
		{
			return JobTermValue;
		}
		return std::pow(T->WaveHpGrowth, static_cast<double>(P.CurrentWaveIndex)) * JobTermValue;
	}

	double WaveRewardMultiplier(const PcGameData& D, const PcProgress& P)
	{
		const PcTier* T = FindTier(D, P.CurrentBiomeId);
		if (!T || T->KillsPerWave <= 0.0)
		{
			return 1.0;
		}
		return std::pow(T->WaveRewardGrowth, static_cast<double>(P.CurrentWaveIndex));
	}

	PcWaveProgress WaveProgress(const PcGameData& D, const PcProgress& P)
	{
		// The same series as CurrentWave, read forward, so a progress bar and the wave banner cannot disagree.
		const PcTier* T = FindTier(D, P.CurrentBiomeId);
		if (!T || T->KillsPerWave <= 0.0)
		{
			return {};
		}
		const double G = std::max(T->WaveKillGrowth, 1.0);
		const double W = static_cast<double>(P.CurrentWaveIndex);
		const double Costs = T->KillsPerWave * std::pow(G, W);
		const double StartedAt = IsEqualApprox(G, 1.0) ? T->KillsPerWave * W : T->KillsPerWave * (std::pow(G, W) - 1.0) / (G - 1.0);
		// Clamped: the wave index stops at max_wave while the kill counter does not; past it the honest answer is a full bar.
		PcWaveProgress Out;
		Out.Done = std::clamp(static_cast<double>(P.TierKillCount) - StartedAt, 0.0, Costs);
		Out.Costs = Costs;
		return Out;
	}

	// --- biomes ------------------------------------------------------------------------------------------------------

	bool IsTierUnlocked(const PcGameData& D, const PcProgress& P, int64_t RequiredStage)
	{
		return EvolutionStage(D, P) >= RequiredStage;
	}

	bool BossesClearedForStage(const PcGameData& D, const PcProgress& P, int64_t RequiredStage)
	{
		// Without this the bait economy is optional: bosses_defeated persists, so from the second cycle a player could
		// walk past every boss biome without baiting anything.
		const int64_t Needed = std::min<int64_t>(RequiredStage - 1, static_cast<int64_t>(D.Code.BossRealms.size()));
		for (int64_t I = 0; I < Needed; ++I)
		{
			if (!P.BossesClearedThisCycle.count(D.Code.BossRealms[static_cast<size_t>(I)]))
			{
				return false;
			}
		}
		return true;
	}

	bool IsPassageOpen(const PcGameData& D, const PcProgress& P, int64_t RequiredStage)
	{
		return IsTierUnlocked(D, P, RequiredStage) && BossesClearedForStage(D, P, RequiredStage);
	}

	namespace
	{
		// The biome's place on the ladder (a tier the data does not hold: past the end, so never open).
		int64_t TierIndexOf(const PcGameData& D, const PcTier& Tier)
		{
			for (size_t I = 0; I < D.Tiers.size(); ++I)
			{
				if (D.Tiers[I].Id == Tier.Id)
				{
					return static_cast<int64_t>(I);
				}
			}
			return static_cast<int64_t>(D.Tiers.size());
		}
	}

	bool IsBiomeReached(const PcGameData& D, const PcProgress& P, const PcTier& Tier)
	{
		if (D.Code.D43Rules == 0)
		{
			return false;
		}
		for (size_t I = 0; I < D.Tiers.size(); ++I)
		{
			if (D.Tiers[I].Id == Tier.Id)
			{
				return static_cast<int64_t>(I) <= P.DeepestBiomeIndex;
			}
		}
		return false;
	}

	bool IsBiomeUnlocked(const PcGameData& D, const PcProgress& P, const PcTier& Tier)
	{
		// D43 (CR-18): travelling backwards is never gated (docs/02 §4). A Territory start arrives with no Catnip earned this
		// run, and every biome behind it, and the one it stands in, used to read "earn more Catnip".
		if (IsBiomeReached(D, P, Tier))
		{
			return true;
		}
		if (D.Code.D46Rules != 0)
		{
			// D46: opened is opened (AdvanceOpenBiomes) for the run; a Reawaken locks them again (PcProgress Reawaken).
			return TierIndexOf(D, Tier) <= P.OpenBiomeIndex;
		}
		if (!IsPassageOpen(D, P, Tier.RequiredEvolutionStage))
		{
			return false;
		}
		return P.LifetimeCatnipThisCycle >= Tier.CatnipToUnlock;
	}

	double CatnipUntilUnlocked(const PcGameData& D, const PcProgress& P, const PcTier& Tier)
	{
		if (D.Code.D46Rules != 0)
		{
			const int64_t Index = TierIndexOf(D, Tier);
			if (Index <= P.OpenBiomeIndex)
			{
				return 0.0;
			}
			// Only the next biome's goal is being counted: a biome behind it owes all of its own.
			const double Counted = Index == P.BiomeGoalFor ? std::max(P.LifetimeCatnipEver - P.BiomeGoalMark, 0.0) : 0.0;
			return std::max(Tier.CatnipToUnlock - Counted, 0.0);
		}
		return std::max(Tier.CatnipToUnlock - P.LifetimeCatnipThisCycle, 0.0);
	}

	bool AdvanceOpenBiomes(const PcGameData& D, PcProgress& P)
	{
		if (D.Code.D46Rules == 0)
		{
			return false;
		}
		bool bOpened = false;
		const int64_t Last = static_cast<int64_t>(D.Tiers.size()) - 1;
		P.OpenBiomeIndex = std::clamp<int64_t>(P.OpenBiomeIndex, 0, std::max<int64_t>(Last, 0));
		while (P.OpenBiomeIndex < Last)
		{
			const int64_t Next = P.OpenBiomeIndex + 1;
			const PcTier& Tier = D.Tiers[static_cast<size_t>(Next)];
			// Behind a boss the count starts when the boss falls: nothing is counted while the passage is shut.
			if (!IsPassageOpen(D, P, Tier.RequiredEvolutionStage))
			{
				break;
			}
			if (P.BiomeGoalFor != Next)
			{
				P.BiomeGoalFor = Next;
				P.BiomeGoalMark = P.LifetimeCatnipEver;
			}
			if (P.LifetimeCatnipEver - P.BiomeGoalMark < Tier.CatnipToUnlock)
			{
				break;
			}
			P.OpenBiomeIndex = Next;
			bOpened = true;
		}
		return bOpened;
	}

	// --- Reawaken ----------------------------------------------------------------------------------------------------

	double ReawakenRequirement(const PcGameData& D, const PcProgress& P)
	{
		// Priced in Stardust, not Catnip: the old Catnip threshold unlocked Reawaken #2 paying 5 Stardust against a balance
		// of 1,059. The first needs the absolute floor (a fraction of 0 is satisfied by the first kill).
		return std::max(D.Reawaken.ReawakenMinStardust, P.StardustGrantedEver * D.Reawaken.ReawakenMinGainFraction);
	}

	double ReawakenStardustGranted(const PcGameData& D, const PcProgress& P)
	{
		if (D.Code.D43Rules == 0)
		{
			return P.StardustGrantedEver;
		}
		double Claimed = 0.0;
		for (const PcAchievement& A : D.Achievements)
		{
			if (P.AchievementsClaimed.count(A.Id) && A.StardustReward > 0.0)
			{
				Claimed += A.StardustReward;
			}
		}
		// Never below 0: a save whose rewards were re-priced since its claims must not turn into free Stardust.
		return std::max(P.StardustGrantedEver - Claimed, 0.0);
	}

	double PendingStardust(const PcGameData& D, const PcProgress& P)
	{
		// Against LIFETIME Catnip less what was already paid: sqrt is concave, so a grant on a resettable bank paid
		// ~7,000 Stardust across 200 small cycles for what one cycle paid 500.
		const double Total = std::floor(D.Reawaken.ReawakenStardustCoefficient * std::sqrt(P.LifetimeCatnipEver));
		return std::max(0.0, Total - ReawakenStardustGranted(D, P));
	}

	bool CanReawaken(const PcGameData& D, const PcProgress& P)
	{
		// The first Reawaken is the one irreversible action a new player could take for two Stardust; after it the choice
		// is the player's (designer, 2026-08-20).
		if (P.ReawakenCount >= 1)
		{
			return PendingStardust(D, P) >= 1.0;
		}
		return PendingStardust(D, P) >= ReawakenRequirement(D, P);
	}

	bool IsReawakenSuggested(const PcGameData& D, const PcProgress& P)
	{
		return PendingStardust(D, P) >= ReawakenRequirement(D, P);
	}

	double ReawakenRequirementCatnip(const PcGameData& D, const PcProgress& P)
	{
		// A relabelling, not a rebalance: floor(coef x sqrt(L)) - granted >= requirement, solved for L. ceil because the
		// grant FLOORS (without it the gate read open one Catnip band early; Godot's check_hud caught it at 25 granted).
		const double Coef = D.Reawaken.ReawakenStardustCoefficient;
		if (Coef <= 0.0)
		{
			return 0.0;
		}
		const double Needed = std::ceil(ReawakenStardustGranted(D, P) + ReawakenRequirement(D, P));
		return std::pow(Needed / Coef, 2.0);
	}

	double CatnipUntilReawaken(const PcGameData& D, const PcProgress& P)
	{
		return std::max(ReawakenRequirementCatnip(D, P) - P.LifetimeCatnipEver, 0.0);
	}

	PcBarProgress ReawakenBarProgress(const PcGameData& D, const PcProgress& P)
	{
		// Rebased on where this cycle began, so the bar is empty after a Reawaken (designer, 2026-08-23).
		const double CycleStart = P.LifetimeCatnipEver - P.LifetimeCatnipThisCycle;
		PcBarProgress Out;
		Out.Earned = std::max(P.LifetimeCatnipThisCycle, 0.0);
		Out.Required = std::max(ReawakenRequirementCatnip(D, P) - CycleStart, 0.0);
		return Out;
	}

	double ProjectedReawakenMultiplier(const PcGameData& D, const PcProgress& P)
	{
		return ReawakenMultiplier(D.Reawaken, P.StardustGrantedEver + PendingStardust(D, P));
	}

	double ReawakenCatnipMultiplierFor(const PcReawakenConstants& R, double StardustGrantedEver)
	{
		// D17 E3: the damage multiplier to reawaken_catnip_exponent (0.5: x1.37 a Reawaken; 0 switches it off).
		return std::pow(ReawakenMultiplier(R, StardustGrantedEver), R.ReawakenCatnipExponent);
	}

	double ReawakenCatnipMultiplier(const PcGameData& D, const PcProgress& P)
	{
		return ReawakenCatnipMultiplierFor(D.Reawaken, P.StardustGrantedEver);
	}

	double ProjectedReawakenCatnipMultiplier(const PcGameData& D, const PcProgress& P)
	{
		return ReawakenCatnipMultiplierFor(D.Reawaken, P.StardustGrantedEver + PendingStardust(D, P));
	}

	// --- bait --------------------------------------------------------------------------------------------------------

	int64_t BaitEarned(const PcGameData& D, const PcProgress& P, const std::string& BiomeId)
	{
		// A divisor on the banked kill count: no state of its own, so it cannot drift from it.
		const PcTier* T = FindTier(D, BiomeId);
		if (!T || T->BossData.empty())
		{
			return 0;
		}
		const PcBoss* Boss = D.FindBoss(T->BossData);
		if (!Boss)
		{
			return 0;
		}
		const int64_t Per = std::max<int64_t>(Boss->KillsPerBait, 1);
		// D17 E2: the Bait bank, which a Reawaken keeps (the wave bank, which it clears, used to carry the Bait with it).
		const auto It = P.BaitKillsByBiome.find(BiomeId);
		const int64_t Kills = It == P.BaitKillsByBiome.end() ? 0 : It->second;
		return Kills / Per;
	}

	bool BaitCarriesOver(const PcGameData& D, const PcProgress& P)
	{
		return BranchEffect(D, P, "deep_pockets") > 0.0;
	}

	int64_t BaitHeld(const PcGameData& D, const PcProgress& P, const std::string& BiomeId)
	{
		auto Spent = [&P](const std::string& Id)
		{
			const auto It = P.BaitSpentByBiome.find(Id);
			return It == P.BaitSpentByBiome.end() ? int64_t(0) : It->second;
		};
		if (BaitCarriesOver(D, P))
		{
			// DEEP POCKETS: every biome's bait less every biome's spending (bait used to be stranded where it dropped).
			int64_t Earned = 0;
			int64_t TotalSpent = 0;
			for (const PcTier& T : D.Tiers)
			{
				Earned += BaitEarned(D, P, T.Id);
				TotalSpent += Spent(T.Id);
			}
			return std::max<int64_t>(Earned - TotalSpent, 0);
		}
		return std::max<int64_t>(BaitEarned(D, P, BiomeId) - Spent(BiomeId), 0);
	}

	double AuditCatnipMultiple(const PcGameData& D, const PcProgress& P)
	{
		return std::max(BranchEffect(D, P, "audit"), 0.0);
	}

	int64_t BaitShortfall(const PcGameData& D, const PcProgress& P, const PcBoss& Boss)
	{
		// Read against the CURRENT biome: working biome 6 does not earn biome 8's fight. D33 E2: no Bait at all.
		if (Boss.BaitRequired <= 0 || D.Code.BossSummonFree != 0)
		{
			return 0;
		}
		if (AuditCatnipMultiple(D, P) > 0.0)
		{
			return 0;
		}
		return std::max<int64_t>(0, Boss.BaitRequired - BaitHeld(D, P, P.CurrentBiomeId));
	}

	double SummonCatnipCost(const PcGameData& D, const PcProgress& P, const PcBoss& Boss)
	{
		// AUDIT charges a multiple of the price the boss already carries: bait_required counts KILLS, and there is no
		// authored exchange rate between a kill and a Catnip. D33 E2: a summon is free.
		if (D.Code.BossSummonFree != 0)
		{
			return 0.0;
		}
		double Cost = std::max(Boss.BaitCostCatnip, 0.0);
		const double Audit = AuditCatnipMultiple(D, P);
		if (Audit > 0.0 && Boss.BaitRequired > 0)
		{
			Cost += std::max(Boss.BaitCostCatnip, 0.0) * Audit;
		}
		return Cost;
	}

	// --- Legacy ------------------------------------------------------------------------------------------------------

	double CatnipCarryover(const PcGameData& D, const PcProgress& P)
	{
		return std::clamp(BranchEffect(D, P, "legacy"), 0.0, 1.0);
	}

	int64_t StartingUpgradeLevel(const PcGameData& D, const PcProgress& P)
	{
		return std::max<int64_t>(0, static_cast<int64_t>(BranchEffect(D, P, "legacy", "levels")));
	}

	int64_t StartingBiomeIndex(const PcGameData& D, const PcProgress& P)
	{
		// Clamped to what the ladder has opened: Territory is a shortcut through ground already taken, never a way in.
		const int64_t Wanted = std::max<int64_t>(1, static_cast<int64_t>(BranchEffect(D, P, "legacy", "biome")));
		int64_t Deepest = 1;
		for (size_t I = 0; I < D.Tiers.size(); ++I)
		{
			if (IsTierUnlocked(D, P, D.Tiers[I].RequiredEvolutionStage))
			{
				Deepest = static_cast<int64_t>(I) + 1;
			}
		}
		return std::min(Wanted, Deepest);
	}

	int64_t ReawakenTravelIndex(const PcGameData& D, const PcProgress& P)
	{
		if (D.Tiers.empty())
		{
			return -1;
		}
		const int64_t Index = std::clamp<int64_t>(StartingBiomeIndex(D, P) - 1, 0, static_cast<int64_t>(D.Tiers.size()) - 1);
		return P.CurrentBiomeId == D.Tiers[static_cast<size_t>(Index)].Id ? -1 : Index;
	}
}
