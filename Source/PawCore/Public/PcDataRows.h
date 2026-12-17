#pragma once

// One struct per data class + its row reader (PcData.cpp calls them). Generated from the first try's data scripts
// (tools/gen_pc_data.py) until D22; since then THIS GAME'S OWN, edited by hand (the generator was deleted 2026-11-24).
// A new CSV column needs its field here, in the row reader and in Data/PawDataRows.h (tools/gen_paw_rows.py).

#include "PcCore.h"
#include "PcEnums.h"
#include "PcCsv.h"

#include <array>
#include <cmath>
#include <limits>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Pc
{
	// TierData (tier_data.gd)
	struct PcTier
	{
		std::string Id = "";
		std::string DisplayName = "";
		double SpawnRatePerMin = 16.0;
		int64_t RequiredEvolutionStage = 1;
		std::vector<std::string> SpawnPool = {};
		std::vector<double> SpawnWeights = {};
		// D33 E1 (the roster ladder): an entry's weight is spawn_weights x s^spawn_growth once the player's Spawn Rate
		// multiplier s reaches spawn_from (PickEnemy). A missing or short list counts 0: the weight as written, always.
		std::vector<double> SpawnGrowth = {};
		std::vector<double> SpawnFrom = {};
		double GoldenChance = 0.0;
		std::string GoldenEnemy = "";
		double CatnipToUnlock = 0.0;
		double RewardMultiplier = 1.0;
		// Designer 2026-12-14 ("keep the enemies harder but paying more"): every enemy spawned in this biome has its HP
		// times this, so the cat does not kill the field in one hit; the pay rises through reward_multiplier.
		double HpMultiplier = 1.0;
		double KillsPerWave = 0.0;
		double WaveKillGrowth = 1.10;
		double WaveHpGrowth = 1.35;
		double WaveRewardGrowth = 1.28;
		std::string BossData = "";
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcTier& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "TierData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadDouble("spawn_rate_per_min", Out.SpawnRatePerMin);
		R.ReadInt("required_evolution_stage", Out.RequiredEvolutionStage);
		R.ReadStringList("spawn_pool", Out.SpawnPool);
		R.ReadDoubleList("spawn_weights", Out.SpawnWeights);
		R.ReadDoubleList("spawn_growth", Out.SpawnGrowth);
		R.ReadDoubleList("spawn_from", Out.SpawnFrom);
		R.ReadDouble("golden_chance", Out.GoldenChance);
		R.ReadString("golden_enemy", Out.GoldenEnemy);
		R.ReadDouble("catnip_to_unlock", Out.CatnipToUnlock);
		R.ReadDouble("reward_multiplier", Out.RewardMultiplier);
		R.ReadDouble("hp_multiplier", Out.HpMultiplier);
		R.ReadDouble("kills_per_wave", Out.KillsPerWave);
		R.ReadDouble("wave_kill_growth", Out.WaveKillGrowth);
		R.ReadDouble("wave_hp_growth", Out.WaveHpGrowth);
		R.ReadDouble("wave_reward_growth", Out.WaveRewardGrowth);
		R.ReadString("boss_data", Out.BossData);
	}

	// EnemyData (enemy_data.gd)
	struct PcEnemy
	{
		std::string Id = "";
		int64_t Tier = 1;
		double Hp = 10.0;
		bool bIsSignature = false;
		EnemyMovementKind Movement = EnemyMovementKind::GROUND;
		double RewardCatnip = 0.0;
		double InvulnVulnerableSec = 0.0;
		double InvulnShieldSec = 0.0;
		bool bFleesPlayer = false;
		bool bIsGristle = false;
		bool bSeeksPlayer = false;
		double SpeedMultiplier = 1.0;
		double LifetimeSec = 0.0;
		bool bSparkle = false;
		bool bRewardExempt = false;
		std::string TexturePath = "";
		std::array<double, 4> Tint = { 1.0, 1.0, 1.0, 1.0 };
		double SpriteTargetPx = 46.0;
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcEnemy& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "EnemyData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadInt("tier", Out.Tier);
		R.ReadDouble("hp", Out.Hp);
		R.ReadBool("is_signature", Out.bIsSignature);
		R.ReadEnum("movement", Out.Movement);
		R.ReadDouble("reward_catnip", Out.RewardCatnip);
		R.ReadDouble("invuln_vulnerable_sec", Out.InvulnVulnerableSec);
		R.ReadDouble("invuln_shield_sec", Out.InvulnShieldSec);
		R.ReadBool("flees_player", Out.bFleesPlayer);
		R.ReadBool("is_gristle", Out.bIsGristle);
		R.ReadBool("seeks_player", Out.bSeeksPlayer);
		R.ReadDouble("speed_multiplier", Out.SpeedMultiplier);
		R.ReadDouble("lifetime_sec", Out.LifetimeSec);
		R.ReadBool("sparkle", Out.bSparkle);
		R.ReadBool("reward_exempt", Out.bRewardExempt);
		R.ReadString("texture_path", Out.TexturePath);
		R.ReadColor("tint", Out.Tint);
		R.ReadDouble("sprite_target_px", Out.SpriteTargetPx);
	}

	// BossData (boss_data.gd)
	struct PcBoss
	{
		std::string Id = "";
		std::string DisplayName = "";
		std::string TexturePath = "";
		double TotalHp = 34900000.0;
		double RewardCatnip = 0.0;
		double TimeLimitSec = 0.0;
		double BaitCostCatnip = 0.0;
		int64_t BaitRequiresWave = 0;
		int64_t BaitRequired = 40;
		int64_t KillsPerBait = 240;
		double AddIntervalSec = 14.0;
		double AddHpFraction = 0.0012;
		double AddHealFraction = 0.025;
		double AddSpeedPxPerSec = 62.0;
		std::vector<double> PhaseHpThresholds = { 0.67, 0.33 };
		std::vector<double> PhaseVulnerableSec = { 3.0, 2.0, 1.2 };
		std::vector<double> PhaseShieldSec = { 1.0, 2.0, 2.8 };
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcBoss& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "BossData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadString("texture_path", Out.TexturePath);
		R.ReadDouble("total_hp", Out.TotalHp);
		R.ReadDouble("reward_catnip", Out.RewardCatnip);
		R.ReadDouble("time_limit_sec", Out.TimeLimitSec);
		R.ReadDouble("bait_cost_catnip", Out.BaitCostCatnip);
		R.ReadInt("bait_requires_wave", Out.BaitRequiresWave);
		R.ReadInt("bait_required", Out.BaitRequired);
		R.ReadInt("kills_per_bait", Out.KillsPerBait);
		R.ReadDouble("add_interval_sec", Out.AddIntervalSec);
		R.ReadDouble("add_hp_fraction", Out.AddHpFraction);
		R.ReadDouble("add_heal_fraction", Out.AddHealFraction);
		R.ReadDouble("add_speed_px_per_sec", Out.AddSpeedPxPerSec);
		R.ReadDoubleList("phase_hp_thresholds", Out.PhaseHpThresholds);
		R.ReadDoubleList("phase_vulnerable_sec", Out.PhaseVulnerableSec);
		R.ReadDoubleList("phase_shield_sec", Out.PhaseShieldSec);
	}

	// UpgradeData (upgrade_data.gd)
	struct PcUpgrade
	{
		std::string Id = "";
		std::string DisplayName = "";
		double BaseCost = 0.0;
		double CostGrowth = 1.1;
		double EffectPerLevel = 0.0;
		UpgradeEffectType EffectType = UpgradeEffectType::MULTIPLICATIVE;
		double Cap = -1.0;
		double CapPerFloor = 0.0;
		double CapPerReawaken = 0.0;
		UpgradeTargetStat TargetStat = UpgradeTargetStat::PAW_DAMAGE;
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcUpgrade& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "UpgradeData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadDouble("base_cost", Out.BaseCost);
		R.ReadDouble("cost_growth", Out.CostGrowth);
		R.ReadDouble("effect_per_level", Out.EffectPerLevel);
		R.ReadEnum("effect_type", Out.EffectType);
		R.ReadDouble("cap", Out.Cap);
		R.ReadDouble("cap_per_floor", Out.CapPerFloor);
		R.ReadDouble("cap_per_reawaken", Out.CapPerReawaken);
		R.ReadEnum("target_stat", Out.TargetStat);
	}

	// SkillBranchData (skill_branch_data.gd)
	struct PcSkillBranch
	{
		std::string Id = "";
		std::string DisplayName = "";
		BranchEffectType EffectType = BranchEffectType::DAMAGE_ADDITIVE;
		std::vector<double> LevelCosts = {};
		std::vector<double> LevelEffects = {};
		int64_t RequiredReawakens = 0;
		bool bIsUnlock = false;
		std::string Parent = "";
		bool bParentIsRequired = false;
		std::vector<std::string> ExclusiveWith = {};
		std::string JobId = "";
		std::string GatedByBoss = "";
		std::string IconPath = "";
		std::map<std::string, std::vector<double>> ExtraEffects = {};
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcSkillBranch& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "SkillBranchData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadEnum("effect_type", Out.EffectType);
		R.ReadDoubleList("level_costs", Out.LevelCosts);
		R.ReadDoubleList("level_effects", Out.LevelEffects);
		R.ReadInt("required_reawakens", Out.RequiredReawakens);
		R.ReadBool("is_unlock", Out.bIsUnlock);
		R.ReadString("parent", Out.Parent);
		R.ReadBool("parent_is_required", Out.bParentIsRequired);
		R.ReadStringList("exclusive_with", Out.ExclusiveWith);
		R.ReadString("job_id", Out.JobId);
		R.ReadString("gated_by_boss", Out.GatedByBoss);
		R.ReadString("icon_path", Out.IconPath);
		R.ReadLadderMap("extra_effects", Out.ExtraEffects);
	}

	// EvolutionData (evolution_data.gd)
	struct PcEvolution
	{
		std::string Id = "";
		int64_t Stage = 1;
		std::string DisplayName = "";
		EvolutionWeaponType WeaponType = EvolutionWeaponType::PAW;
		double WeaponMultiplier = 1.0;
		std::string TexturePath = "";
		std::array<double, 4> Tint = { 1.0, 1.0, 1.0, 1.0 };
		std::vector<std::string> AbilityIds = {};
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcEvolution& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "EvolutionData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadInt("stage", Out.Stage);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadEnum("weapon_type", Out.WeaponType);
		R.ReadDouble("weapon_multiplier", Out.WeaponMultiplier);
		R.ReadString("texture_path", Out.TexturePath);
		R.ReadColor("tint", Out.Tint);
		R.ReadStringList("ability_ids", Out.AbilityIds);
	}

	// CardData (card_data.gd)
	struct PcCard
	{
		std::string Id = "";
		std::string DisplayName = "";
		std::string Description = "";
		CardEffect Effect = CardEffect::AURA_TRAIL;
		std::vector<double> LevelValues = {};
		CardCost Cost = CardCost::NONE;
		std::vector<double> CostValues = {};
		CardFlavour Flavour = CardFlavour::AURA;
		double Weight = 1.0;
		std::string IconPath = "";
		// D33 E4 (playtest note 19, D-d: "a player should be able to take as many cards of the same type as they want"):
		// a take past level_values adds level_step again (cost_step for cost_values), stopping at level_limit / cost_limit
		// (a floor for a value that falls, a ceiling for one that rises). A card with no level_step keeps the first try's
		// last level (the recorded replays' data has none).
		double LevelStep = std::numeric_limits<double>::quiet_NaN();
		double LevelLimit = std::numeric_limits<double>::quiet_NaN();
		double CostStep = std::numeric_limits<double>::quiet_NaN();
		double CostLimit = std::numeric_limits<double>::quiet_NaN();
		bool HasNoLastLevel() const { return !std::isnan(LevelStep); }
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcCard& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "CardData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadString("description", Out.Description);
		R.ReadEnum("effect", Out.Effect);
		R.ReadDoubleList("level_values", Out.LevelValues);
		R.ReadEnum("cost", Out.Cost);
		R.ReadDoubleList("cost_values", Out.CostValues);
		R.ReadEnum("flavour", Out.Flavour);
		R.ReadDouble("weight", Out.Weight);
		R.ReadString("icon_path", Out.IconPath);
		R.ReadDouble("level_step", Out.LevelStep);
		R.ReadDouble("level_limit", Out.LevelLimit);
		R.ReadDouble("cost_step", Out.CostStep);
		R.ReadDouble("cost_limit", Out.CostLimit);
	}

	// JobData (job_data.gd)
	struct PcJob
	{
		std::string Id = "";
		std::string DisplayName = "";
		std::string Description = "";
		std::string IconPath = "";
		std::string HatPath = "";
		double PawDamageMultiplier = 1.0;
		double AuraDamageMultiplier = 1.0;
		double AuraRadiusMultiplier = 1.0;
		double KittenDamageMultiplier = 1.0;
		double PounceDamageMultiplier = 1.0;
		double AllDamageMultiplier = 1.0;
		double CatnipMultiplier = 1.0;
		double CritChanceMultiplier = 1.0;
		double AttackSpeedMultiplier = 1.0;
		double CritChanceBonus = 0.0;
		double CritDamageMultiplier = 1.0;
		double EnemyHealthMultiplier = 1.0;
		double SpawnRateMultiplier = 1.0;
		int64_t ExtraCardsInHand = 0;
		double PounceLockSec = 0.0;
		std::string DroppedByBiome = "";
		int64_t RequiredReawakens = 0;
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcJob& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "JobData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadString("description", Out.Description);
		R.ReadString("icon_path", Out.IconPath);
		R.ReadString("hat_path", Out.HatPath);
		R.ReadDouble("paw_damage_multiplier", Out.PawDamageMultiplier);
		R.ReadDouble("aura_damage_multiplier", Out.AuraDamageMultiplier);
		R.ReadDouble("aura_radius_multiplier", Out.AuraRadiusMultiplier);
		R.ReadDouble("kitten_damage_multiplier", Out.KittenDamageMultiplier);
		R.ReadDouble("pounce_damage_multiplier", Out.PounceDamageMultiplier);
		R.ReadDouble("all_damage_multiplier", Out.AllDamageMultiplier);
		R.ReadDouble("catnip_multiplier", Out.CatnipMultiplier);
		R.ReadDouble("crit_chance_multiplier", Out.CritChanceMultiplier);
		R.ReadDouble("attack_speed_multiplier", Out.AttackSpeedMultiplier);
		R.ReadDouble("crit_chance_bonus", Out.CritChanceBonus);
		R.ReadDouble("crit_damage_multiplier", Out.CritDamageMultiplier);
		R.ReadDouble("enemy_health_multiplier", Out.EnemyHealthMultiplier);
		R.ReadDouble("spawn_rate_multiplier", Out.SpawnRateMultiplier);
		R.ReadInt("extra_cards_in_hand", Out.ExtraCardsInHand);
		R.ReadDouble("pounce_lock_sec", Out.PounceLockSec);
		R.ReadString("dropped_by_biome", Out.DroppedByBiome);
		R.ReadInt("required_reawakens", Out.RequiredReawakens);
	}

	// AchievementData (achievement_data.gd)
	struct PcAchievement
	{
		std::string Id = "";
		std::string DisplayName = "";
		std::string Description = "";
		AchievementMetric Metric = AchievementMetric::LIFETIME_KILLS;
		double Threshold = 1.0;
		std::string UpgradeId = "";
		std::string BranchId = "";
		double StardustReward = 0.0;
		std::string RequirementText = "";
		bool bSecret = false;
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcAchievement& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "AchievementData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadString("display_name", Out.DisplayName);
		R.ReadString("description", Out.Description);
		R.ReadEnum("metric", Out.Metric);
		R.ReadDouble("threshold", Out.Threshold);
		R.ReadString("upgrade_id", Out.UpgradeId);
		R.ReadString("branch_id", Out.BranchId);
		R.ReadDouble("stardust_reward", Out.StardustReward);
		R.ReadString("requirement_text", Out.RequirementText);
		R.ReadBool("secret", Out.bSecret);
	}

	// CombatConstantsData (combat_constants_data.gd)
	struct PcCombatConstants
	{
		std::string Id = "";
		double BasePawDamage = 5.5;
		double BaseAttackSpeed = 2.0;
		double BasePawReach = 62.0;
		int64_t ShredMaxStacks = 10;
		double ShredStackSeconds = 2.5;
		double BaseDamagePerSec = 11.0;
		double CritMultiplier = 2.0;
		double BaseAuraRadius = 77.0;
		double BaseKittenDamagePerSec = 3.0;
		double BaseKittenContactRadius = 30.0;
		double BaseKittenDetectionRadius = 500.0;
		double PoopAuraFraction = 0.35;
		double BasePoopDamagePerSec = 2.0;
		double PoopCooldownSec = 8.0;
		double PoopDurationSec = 3.0;
		double PoopRadiusPx = 250.0;
		double PounceCooldownSec = 5.0;
		double PounceDamageSeconds = 2.0;
		double PounceRadiusPx = 160.0;
		double PounceVulnerableMultiplier = 5.0;
		double EvolutionDamagePerStage = 5.04;
		double PounceMaxAuraMultiple = 2.0;
		double OverkillBountyMaxMultiple = 4.0;
		double OverkillBountyExponent = 0.0;
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcCombatConstants& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "CombatConstantsData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadDouble("base_paw_damage", Out.BasePawDamage);
		R.ReadDouble("base_attack_speed", Out.BaseAttackSpeed);
		R.ReadDouble("base_paw_reach", Out.BasePawReach);
		R.ReadInt("shred_max_stacks", Out.ShredMaxStacks);
		R.ReadDouble("shred_stack_seconds", Out.ShredStackSeconds);
		R.ReadDouble("base_damage_per_sec", Out.BaseDamagePerSec);
		R.ReadDouble("crit_multiplier", Out.CritMultiplier);
		R.ReadDouble("base_aura_radius", Out.BaseAuraRadius);
		R.ReadDouble("base_kitten_damage_per_sec", Out.BaseKittenDamagePerSec);
		R.ReadDouble("base_kitten_contact_radius", Out.BaseKittenContactRadius);
		R.ReadDouble("base_kitten_detection_radius", Out.BaseKittenDetectionRadius);
		R.ReadDouble("poop_aura_fraction", Out.PoopAuraFraction);
		R.ReadDouble("base_poop_damage_per_sec", Out.BasePoopDamagePerSec);
		R.ReadDouble("poop_cooldown_sec", Out.PoopCooldownSec);
		R.ReadDouble("poop_duration_sec", Out.PoopDurationSec);
		R.ReadDouble("poop_radius_px", Out.PoopRadiusPx);
		R.ReadDouble("pounce_cooldown_sec", Out.PounceCooldownSec);
		R.ReadDouble("pounce_damage_seconds", Out.PounceDamageSeconds);
		R.ReadDouble("pounce_radius_px", Out.PounceRadiusPx);
		R.ReadDouble("pounce_vulnerable_multiplier", Out.PounceVulnerableMultiplier);
		R.ReadDouble("evolution_damage_per_stage", Out.EvolutionDamagePerStage);
		R.ReadDouble("pounce_max_aura_multiple", Out.PounceMaxAuraMultiple);
		R.ReadDouble("overkill_bounty_max_multiple", Out.OverkillBountyMaxMultiple);
		R.ReadDouble("overkill_bounty_exponent", Out.OverkillBountyExponent);
	}

	// ReawakenConstantsData (reawaken_constants_data.gd)
	// No CSV column (the default everywhere): reawaken_mult_per_point
	struct PcReawakenConstants
	{
		std::string Id = "";
		double ReawakenMinStardust = 25.0;
		double ReawakenMinGainFraction = 6.0;
		double ReawakenStardustCoefficient = 0.5;
		double ReawakenMultPerPoint = 1.01;
		double ReawakenMultScale = 10.0;
		double ReawakenMultExponent = 0.5;
		double ReawakenCatnipExponent = 0.0;
		// Enemies grow with each Reawaken (2026-12-15): HP and pay of every enemy x (1 + Stardust ever granted /
		// enemy_growth_scale) to these powers (a scale of 0: off). Next to nothing while the Stardust is far under the
		// scale, then a steady factor a Reawaken.
		double EnemyGrowthScale = 0.0;
		double EnemyGrowthKnee = 1.0; // how sharply it starts at the scale (1: the Reawaken multiplier's own form)
		double EnemyHpExponent = 0.0;
		double EnemyRewardExponent = 0.0;
		int64_t PounceUnlockReawakenCount = 1;
		int64_t OverkillUnlockReawakenCount = 2;
		int64_t UnicornUnlockReawakenCount = 3;
	};

	// Reads one row; an empty cell keeps the Godot default. Problems are appended to Errors, never thrown.
	inline void ReadRow(const CsvTable& T, size_t Row, PcReawakenConstants& Out, std::vector<std::string>& Errors)
	{
		const CsvRowReader R(T, Row, "ReawakenConstantsData", Errors);
		R.ReadString("id", Out.Id);
		R.ReadDouble("reawaken_min_stardust", Out.ReawakenMinStardust);
		R.ReadDouble("reawaken_min_gain_fraction", Out.ReawakenMinGainFraction);
		R.ReadDouble("reawaken_stardust_coefficient", Out.ReawakenStardustCoefficient);
		R.ReadDouble("reawaken_mult_per_point", Out.ReawakenMultPerPoint);
		R.ReadDouble("reawaken_mult_scale", Out.ReawakenMultScale);
		R.ReadDouble("reawaken_mult_exponent", Out.ReawakenMultExponent);
		R.ReadDouble("reawaken_catnip_exponent", Out.ReawakenCatnipExponent);
		R.ReadDouble("enemy_growth_scale", Out.EnemyGrowthScale);
		R.ReadDouble("enemy_growth_knee", Out.EnemyGrowthKnee);
		R.ReadDouble("enemy_hp_exponent", Out.EnemyHpExponent);
		R.ReadDouble("enemy_reward_exponent", Out.EnemyRewardExponent);
		R.ReadInt("pounce_unlock_reawaken_count", Out.PounceUnlockReawakenCount);
		R.ReadInt("overkill_unlock_reawaken_count", Out.OverkillUnlockReawakenCount);
		R.ReadInt("unicorn_unlock_reawaken_count", Out.UnicornUnlockReawakenCount);
	}

}
