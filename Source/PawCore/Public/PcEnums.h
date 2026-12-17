#pragma once

// Generated from the first try's data scripts (tools/gen_pc_enums.py) until D22; since then edited by hand (the generator
// was deleted 2026-11-24). Append only: a value is never renamed or reordered.
// Values are the Godot enum values (gaps kept). Data and saves store the NAME (docs/06 §3): never rename a value.

#include "PcCore.h"

#include <cstdint>
#include <string>

namespace Pc
{
	// upgrade_data.gd: EffectType
	enum class UpgradeEffectType : int32_t
	{
		MULTIPLICATIVE = 0,
		ADDITIVE = 1,
		// D46: a chance or a share that cannot pass 100 %. Each level adds effect_per_level of WHAT IS LEFT:
		// 1 - (1 - effect_per_level) ^ level. Never 1, so the line needs no cap.
		DIMINISHING = 2,
	};

	inline const char* ToName(UpgradeEffectType V)
	{
		switch (V)
		{
		case UpgradeEffectType::MULTIPLICATIVE: return "MULTIPLICATIVE";
		case UpgradeEffectType::ADDITIVE: return "ADDITIVE";
		case UpgradeEffectType::DIMINISHING: return "DIMINISHING";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, UpgradeEffectType& Out)
	{
		if (Name == "MULTIPLICATIVE") { Out = UpgradeEffectType::MULTIPLICATIVE; return true; }
		if (Name == "ADDITIVE") { Out = UpgradeEffectType::ADDITIVE; return true; }
		if (Name == "DIMINISHING") { Out = UpgradeEffectType::DIMINISHING; return true; }
		return false;
	}

	// upgrade_data.gd: TargetStat
	enum class UpgradeTargetStat : int32_t
	{
		PAW_DAMAGE = 0,
		AURA_RADIUS = 1,
		CURRENCY_FIND = 2,
		KITTEN_POWER = 3,
		SPAWN_RATE = 4,
		OVERKILL = 6,
		KITTEN_COUNT = 7,
		KITTEN_SPEED = 8,
		SHIELD_PIERCE = 9,
		POUNCE_POWER = 10,
		POUNCE_COOLDOWN = 11,
	};

	inline const char* ToName(UpgradeTargetStat V)
	{
		switch (V)
		{
		case UpgradeTargetStat::PAW_DAMAGE: return "PAW_DAMAGE";
		case UpgradeTargetStat::AURA_RADIUS: return "AURA_RADIUS";
		case UpgradeTargetStat::CURRENCY_FIND: return "CURRENCY_FIND";
		case UpgradeTargetStat::KITTEN_POWER: return "KITTEN_POWER";
		case UpgradeTargetStat::SPAWN_RATE: return "SPAWN_RATE";
		case UpgradeTargetStat::OVERKILL: return "OVERKILL";
		case UpgradeTargetStat::KITTEN_COUNT: return "KITTEN_COUNT";
		case UpgradeTargetStat::KITTEN_SPEED: return "KITTEN_SPEED";
		case UpgradeTargetStat::SHIELD_PIERCE: return "SHIELD_PIERCE";
		case UpgradeTargetStat::POUNCE_POWER: return "POUNCE_POWER";
		case UpgradeTargetStat::POUNCE_COOLDOWN: return "POUNCE_COOLDOWN";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, UpgradeTargetStat& Out)
	{
		if (Name == "PAW_DAMAGE") { Out = UpgradeTargetStat::PAW_DAMAGE; return true; }
		if (Name == "AURA_RADIUS") { Out = UpgradeTargetStat::AURA_RADIUS; return true; }
		if (Name == "CURRENCY_FIND") { Out = UpgradeTargetStat::CURRENCY_FIND; return true; }
		if (Name == "KITTEN_POWER") { Out = UpgradeTargetStat::KITTEN_POWER; return true; }
		if (Name == "SPAWN_RATE") { Out = UpgradeTargetStat::SPAWN_RATE; return true; }
		if (Name == "OVERKILL") { Out = UpgradeTargetStat::OVERKILL; return true; }
		if (Name == "KITTEN_COUNT") { Out = UpgradeTargetStat::KITTEN_COUNT; return true; }
		if (Name == "KITTEN_SPEED") { Out = UpgradeTargetStat::KITTEN_SPEED; return true; }
		if (Name == "SHIELD_PIERCE") { Out = UpgradeTargetStat::SHIELD_PIERCE; return true; }
		if (Name == "POUNCE_POWER") { Out = UpgradeTargetStat::POUNCE_POWER; return true; }
		if (Name == "POUNCE_COOLDOWN") { Out = UpgradeTargetStat::POUNCE_COOLDOWN; return true; }
		return false;
	}

	// enemy_data.gd: MovementKind
	enum class EnemyMovementKind : int32_t
	{
		GROUND = 0,
		FLIER = 1,
	};

	inline const char* ToName(EnemyMovementKind V)
	{
		switch (V)
		{
		case EnemyMovementKind::GROUND: return "GROUND";
		case EnemyMovementKind::FLIER: return "FLIER";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, EnemyMovementKind& Out)
	{
		if (Name == "GROUND") { Out = EnemyMovementKind::GROUND; return true; }
		if (Name == "FLIER") { Out = EnemyMovementKind::FLIER; return true; }
		return false;
	}

	// evolution_data.gd: WeaponType
	enum class EvolutionWeaponType : int32_t
	{
		PAW = 0,
		CLAW = 1,
		SLINGSHOT = 2,
		RAINBOW_GUNS = 3,
		ENERGY_CLAWS = 4,
		RAINBOW_MINIGUN = 5,
		LASER_CANNON = 6,
		HORN_LASER = 7,
	};

	inline const char* ToName(EvolutionWeaponType V)
	{
		switch (V)
		{
		case EvolutionWeaponType::PAW: return "PAW";
		case EvolutionWeaponType::CLAW: return "CLAW";
		case EvolutionWeaponType::SLINGSHOT: return "SLINGSHOT";
		case EvolutionWeaponType::RAINBOW_GUNS: return "RAINBOW_GUNS";
		case EvolutionWeaponType::ENERGY_CLAWS: return "ENERGY_CLAWS";
		case EvolutionWeaponType::RAINBOW_MINIGUN: return "RAINBOW_MINIGUN";
		case EvolutionWeaponType::LASER_CANNON: return "LASER_CANNON";
		case EvolutionWeaponType::HORN_LASER: return "HORN_LASER";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, EvolutionWeaponType& Out)
	{
		if (Name == "PAW") { Out = EvolutionWeaponType::PAW; return true; }
		if (Name == "CLAW") { Out = EvolutionWeaponType::CLAW; return true; }
		if (Name == "SLINGSHOT") { Out = EvolutionWeaponType::SLINGSHOT; return true; }
		if (Name == "RAINBOW_GUNS") { Out = EvolutionWeaponType::RAINBOW_GUNS; return true; }
		if (Name == "ENERGY_CLAWS") { Out = EvolutionWeaponType::ENERGY_CLAWS; return true; }
		if (Name == "RAINBOW_MINIGUN") { Out = EvolutionWeaponType::RAINBOW_MINIGUN; return true; }
		if (Name == "LASER_CANNON") { Out = EvolutionWeaponType::LASER_CANNON; return true; }
		if (Name == "HORN_LASER") { Out = EvolutionWeaponType::HORN_LASER; return true; }
		return false;
	}

	// skill_branch_data.gd: EffectType
	enum class BranchEffectType : int32_t
	{
		DAMAGE_ADDITIVE = 0,
		KITTEN_DAMAGE_ADDITIVE = 1,
		KITTEN_COUNT = 2,
		DAMAGE_MULTIPLICATIVE = 3,
		POOP_DAMAGE_MULTIPLICATIVE = 4,
		AUTO_POUNCE = 5,
		POUNCE_DAMAGE_MULTIPLICATIVE = 6,
		OVERKILL_ADDITIVE = 7,
		LEGACY_CATNIP_CARRYOVER = 8,
		LEGACY_START_UPGRADE_LEVELS = 9,
		LEGACY_START_BIOME = 10,
		FORTUNE_CATNIP_YIELD = 11,
		FORTUNE_GOLDEN_CHANCE = 12,
		AURA_DAMAGE_MULTIPLICATIVE = 13,
		AURA_RADIUS_MULTIPLICATIVE = 14,
		AMBUSH_SNARE = 15,
		AMBUSH_FUNNEL = 16,
		AMBUSH_PLAY_WITH_FOOD = 17,
		PRISM_BEAM = 18,
		PRISM_CHAIN = 19,
		PRISM_STATUS = 20,
		PRISM_SWEEP = 21,
		PRISM_SHARDS = 22,
		GRANTS_JOB = 23,
		SHRED_ADDITIVE = 24,
		CARD_REROLLS = 25,
		REAWAKEN_SCALING = 26,
		SNARED_DAMAGE_MULTIPLICATIVE = 27,
		CATNIP_INTEREST = 28,
		POUNCE_LOCK_KILL_REFUND = 29,
		AURA_RADIUS_STILLNESS = 30,
		ENEMY_DRIFT = 31,
		CATNIP_KILL_STACK = 32,
		CRIT_DAMAGE_FROM_SLOWNESS = 33,
		SCAVENGE_ADDITIVE = 34,
		STILLNESS_BANK = 35,
		KILL_TITHE = 36,
		SPAWN_RATE_ON_KILL = 37,
		VANISH_INTERVAL = 38,
		DOUBLE_STRIKE_SHARE = 39,
		POUNCE_CRATER = 40,
		AURA_ECHO = 41,
		CRIT_EXECUTE_CHANCE = 42,
		CARD_FORESIGHT = 43,
		GUARANTEED_CRIT_SHARE = 44,
		AURA_BEAT = 45,
		SPAWN_FORESIGHT = 46,
		CATNIP_INTEREST_REALTIME = 47,
		SNARE_CONTAGION = 48,
		PAW_CLEAVE = 49,
		AURA_CROWD_SCALING = 50,
		OVERKILL_TO_CATNIP = 51,
		DETERMINISTIC_CRIT = 52,
		SPAWN_AROUND_PLAYER = 53,
		POUNCE_INSURANCE = 54,
		KITTEN_ILLUSION_PULL = 55,
		SECOND_JOB_SHARE = 56,
		BAIT_IN_CATNIP = 57,
		CARD_PROTOTYPE = 58,
		SPAWN_RATE_MULTIPLICATIVE = 59,
		AUTO_TRAVEL = 60,
		AUTO_BAIT = 61,
		AUTO_CARD = 62,
		CROWD_DAMAGE = 63,
		LAST_STAND_DAMAGE = 64,
		OVERKILL_BOMB = 65,
		REPUTATION_PER_WAVE = 66,
		GRUDGE_PER_CARD = 67,
		BODY_COUNT = 68,
		KITTEN_SEEKS_CLUSTER = 69,
		REROLL_PER_LEVEL = 70,
		KITTEN_CRIT_SHARE = 71,
		SHOW_BIOME_REWARDS = 72,
		BAIT_CARRIES_OVER = 73,
		CURIOSITY = 74,
		SECOND_HELPING = 75,
	};

	inline const char* ToName(BranchEffectType V)
	{
		switch (V)
		{
		case BranchEffectType::DAMAGE_ADDITIVE: return "DAMAGE_ADDITIVE";
		case BranchEffectType::KITTEN_DAMAGE_ADDITIVE: return "KITTEN_DAMAGE_ADDITIVE";
		case BranchEffectType::KITTEN_COUNT: return "KITTEN_COUNT";
		case BranchEffectType::DAMAGE_MULTIPLICATIVE: return "DAMAGE_MULTIPLICATIVE";
		case BranchEffectType::POOP_DAMAGE_MULTIPLICATIVE: return "POOP_DAMAGE_MULTIPLICATIVE";
		case BranchEffectType::AUTO_POUNCE: return "AUTO_POUNCE";
		case BranchEffectType::POUNCE_DAMAGE_MULTIPLICATIVE: return "POUNCE_DAMAGE_MULTIPLICATIVE";
		case BranchEffectType::OVERKILL_ADDITIVE: return "OVERKILL_ADDITIVE";
		case BranchEffectType::LEGACY_CATNIP_CARRYOVER: return "LEGACY_CATNIP_CARRYOVER";
		case BranchEffectType::LEGACY_START_UPGRADE_LEVELS: return "LEGACY_START_UPGRADE_LEVELS";
		case BranchEffectType::LEGACY_START_BIOME: return "LEGACY_START_BIOME";
		case BranchEffectType::FORTUNE_CATNIP_YIELD: return "FORTUNE_CATNIP_YIELD";
		case BranchEffectType::FORTUNE_GOLDEN_CHANCE: return "FORTUNE_GOLDEN_CHANCE";
		case BranchEffectType::AURA_DAMAGE_MULTIPLICATIVE: return "AURA_DAMAGE_MULTIPLICATIVE";
		case BranchEffectType::AURA_RADIUS_MULTIPLICATIVE: return "AURA_RADIUS_MULTIPLICATIVE";
		case BranchEffectType::AMBUSH_SNARE: return "AMBUSH_SNARE";
		case BranchEffectType::AMBUSH_FUNNEL: return "AMBUSH_FUNNEL";
		case BranchEffectType::AMBUSH_PLAY_WITH_FOOD: return "AMBUSH_PLAY_WITH_FOOD";
		case BranchEffectType::PRISM_BEAM: return "PRISM_BEAM";
		case BranchEffectType::PRISM_CHAIN: return "PRISM_CHAIN";
		case BranchEffectType::PRISM_STATUS: return "PRISM_STATUS";
		case BranchEffectType::PRISM_SWEEP: return "PRISM_SWEEP";
		case BranchEffectType::PRISM_SHARDS: return "PRISM_SHARDS";
		case BranchEffectType::GRANTS_JOB: return "GRANTS_JOB";
		case BranchEffectType::SHRED_ADDITIVE: return "SHRED_ADDITIVE";
		case BranchEffectType::CARD_REROLLS: return "CARD_REROLLS";
		case BranchEffectType::REAWAKEN_SCALING: return "REAWAKEN_SCALING";
		case BranchEffectType::SNARED_DAMAGE_MULTIPLICATIVE: return "SNARED_DAMAGE_MULTIPLICATIVE";
		case BranchEffectType::CATNIP_INTEREST: return "CATNIP_INTEREST";
		case BranchEffectType::POUNCE_LOCK_KILL_REFUND: return "POUNCE_LOCK_KILL_REFUND";
		case BranchEffectType::AURA_RADIUS_STILLNESS: return "AURA_RADIUS_STILLNESS";
		case BranchEffectType::ENEMY_DRIFT: return "ENEMY_DRIFT";
		case BranchEffectType::CATNIP_KILL_STACK: return "CATNIP_KILL_STACK";
		case BranchEffectType::CRIT_DAMAGE_FROM_SLOWNESS: return "CRIT_DAMAGE_FROM_SLOWNESS";
		case BranchEffectType::SCAVENGE_ADDITIVE: return "SCAVENGE_ADDITIVE";
		case BranchEffectType::STILLNESS_BANK: return "STILLNESS_BANK";
		case BranchEffectType::KILL_TITHE: return "KILL_TITHE";
		case BranchEffectType::SPAWN_RATE_ON_KILL: return "SPAWN_RATE_ON_KILL";
		case BranchEffectType::VANISH_INTERVAL: return "VANISH_INTERVAL";
		case BranchEffectType::DOUBLE_STRIKE_SHARE: return "DOUBLE_STRIKE_SHARE";
		case BranchEffectType::POUNCE_CRATER: return "POUNCE_CRATER";
		case BranchEffectType::AURA_ECHO: return "AURA_ECHO";
		case BranchEffectType::CRIT_EXECUTE_CHANCE: return "CRIT_EXECUTE_CHANCE";
		case BranchEffectType::CARD_FORESIGHT: return "CARD_FORESIGHT";
		case BranchEffectType::GUARANTEED_CRIT_SHARE: return "GUARANTEED_CRIT_SHARE";
		case BranchEffectType::AURA_BEAT: return "AURA_BEAT";
		case BranchEffectType::SPAWN_FORESIGHT: return "SPAWN_FORESIGHT";
		case BranchEffectType::CATNIP_INTEREST_REALTIME: return "CATNIP_INTEREST_REALTIME";
		case BranchEffectType::SNARE_CONTAGION: return "SNARE_CONTAGION";
		case BranchEffectType::PAW_CLEAVE: return "PAW_CLEAVE";
		case BranchEffectType::AURA_CROWD_SCALING: return "AURA_CROWD_SCALING";
		case BranchEffectType::OVERKILL_TO_CATNIP: return "OVERKILL_TO_CATNIP";
		case BranchEffectType::DETERMINISTIC_CRIT: return "DETERMINISTIC_CRIT";
		case BranchEffectType::SPAWN_AROUND_PLAYER: return "SPAWN_AROUND_PLAYER";
		case BranchEffectType::POUNCE_INSURANCE: return "POUNCE_INSURANCE";
		case BranchEffectType::KITTEN_ILLUSION_PULL: return "KITTEN_ILLUSION_PULL";
		case BranchEffectType::SECOND_JOB_SHARE: return "SECOND_JOB_SHARE";
		case BranchEffectType::BAIT_IN_CATNIP: return "BAIT_IN_CATNIP";
		case BranchEffectType::CARD_PROTOTYPE: return "CARD_PROTOTYPE";
		case BranchEffectType::SPAWN_RATE_MULTIPLICATIVE: return "SPAWN_RATE_MULTIPLICATIVE";
		case BranchEffectType::AUTO_TRAVEL: return "AUTO_TRAVEL";
		case BranchEffectType::AUTO_BAIT: return "AUTO_BAIT";
		case BranchEffectType::AUTO_CARD: return "AUTO_CARD";
		case BranchEffectType::CROWD_DAMAGE: return "CROWD_DAMAGE";
		case BranchEffectType::LAST_STAND_DAMAGE: return "LAST_STAND_DAMAGE";
		case BranchEffectType::OVERKILL_BOMB: return "OVERKILL_BOMB";
		case BranchEffectType::REPUTATION_PER_WAVE: return "REPUTATION_PER_WAVE";
		case BranchEffectType::GRUDGE_PER_CARD: return "GRUDGE_PER_CARD";
		case BranchEffectType::BODY_COUNT: return "BODY_COUNT";
		case BranchEffectType::KITTEN_SEEKS_CLUSTER: return "KITTEN_SEEKS_CLUSTER";
		case BranchEffectType::REROLL_PER_LEVEL: return "REROLL_PER_LEVEL";
		case BranchEffectType::KITTEN_CRIT_SHARE: return "KITTEN_CRIT_SHARE";
		case BranchEffectType::SHOW_BIOME_REWARDS: return "SHOW_BIOME_REWARDS";
		case BranchEffectType::BAIT_CARRIES_OVER: return "BAIT_CARRIES_OVER";
		case BranchEffectType::CURIOSITY: return "CURIOSITY";
		case BranchEffectType::SECOND_HELPING: return "SECOND_HELPING";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, BranchEffectType& Out)
	{
		if (Name == "DAMAGE_ADDITIVE") { Out = BranchEffectType::DAMAGE_ADDITIVE; return true; }
		if (Name == "KITTEN_DAMAGE_ADDITIVE") { Out = BranchEffectType::KITTEN_DAMAGE_ADDITIVE; return true; }
		if (Name == "KITTEN_COUNT") { Out = BranchEffectType::KITTEN_COUNT; return true; }
		if (Name == "DAMAGE_MULTIPLICATIVE") { Out = BranchEffectType::DAMAGE_MULTIPLICATIVE; return true; }
		if (Name == "POOP_DAMAGE_MULTIPLICATIVE") { Out = BranchEffectType::POOP_DAMAGE_MULTIPLICATIVE; return true; }
		if (Name == "AUTO_POUNCE") { Out = BranchEffectType::AUTO_POUNCE; return true; }
		if (Name == "POUNCE_DAMAGE_MULTIPLICATIVE") { Out = BranchEffectType::POUNCE_DAMAGE_MULTIPLICATIVE; return true; }
		if (Name == "OVERKILL_ADDITIVE") { Out = BranchEffectType::OVERKILL_ADDITIVE; return true; }
		if (Name == "LEGACY_CATNIP_CARRYOVER") { Out = BranchEffectType::LEGACY_CATNIP_CARRYOVER; return true; }
		if (Name == "LEGACY_START_UPGRADE_LEVELS") { Out = BranchEffectType::LEGACY_START_UPGRADE_LEVELS; return true; }
		if (Name == "LEGACY_START_BIOME") { Out = BranchEffectType::LEGACY_START_BIOME; return true; }
		if (Name == "FORTUNE_CATNIP_YIELD") { Out = BranchEffectType::FORTUNE_CATNIP_YIELD; return true; }
		if (Name == "FORTUNE_GOLDEN_CHANCE") { Out = BranchEffectType::FORTUNE_GOLDEN_CHANCE; return true; }
		if (Name == "AURA_DAMAGE_MULTIPLICATIVE") { Out = BranchEffectType::AURA_DAMAGE_MULTIPLICATIVE; return true; }
		if (Name == "AURA_RADIUS_MULTIPLICATIVE") { Out = BranchEffectType::AURA_RADIUS_MULTIPLICATIVE; return true; }
		if (Name == "AMBUSH_SNARE") { Out = BranchEffectType::AMBUSH_SNARE; return true; }
		if (Name == "AMBUSH_FUNNEL") { Out = BranchEffectType::AMBUSH_FUNNEL; return true; }
		if (Name == "AMBUSH_PLAY_WITH_FOOD") { Out = BranchEffectType::AMBUSH_PLAY_WITH_FOOD; return true; }
		if (Name == "PRISM_BEAM") { Out = BranchEffectType::PRISM_BEAM; return true; }
		if (Name == "PRISM_CHAIN") { Out = BranchEffectType::PRISM_CHAIN; return true; }
		if (Name == "PRISM_STATUS") { Out = BranchEffectType::PRISM_STATUS; return true; }
		if (Name == "PRISM_SWEEP") { Out = BranchEffectType::PRISM_SWEEP; return true; }
		if (Name == "PRISM_SHARDS") { Out = BranchEffectType::PRISM_SHARDS; return true; }
		if (Name == "GRANTS_JOB") { Out = BranchEffectType::GRANTS_JOB; return true; }
		if (Name == "SHRED_ADDITIVE") { Out = BranchEffectType::SHRED_ADDITIVE; return true; }
		if (Name == "CARD_REROLLS") { Out = BranchEffectType::CARD_REROLLS; return true; }
		if (Name == "REAWAKEN_SCALING") { Out = BranchEffectType::REAWAKEN_SCALING; return true; }
		if (Name == "SNARED_DAMAGE_MULTIPLICATIVE") { Out = BranchEffectType::SNARED_DAMAGE_MULTIPLICATIVE; return true; }
		if (Name == "CATNIP_INTEREST") { Out = BranchEffectType::CATNIP_INTEREST; return true; }
		if (Name == "POUNCE_LOCK_KILL_REFUND") { Out = BranchEffectType::POUNCE_LOCK_KILL_REFUND; return true; }
		if (Name == "AURA_RADIUS_STILLNESS") { Out = BranchEffectType::AURA_RADIUS_STILLNESS; return true; }
		if (Name == "ENEMY_DRIFT") { Out = BranchEffectType::ENEMY_DRIFT; return true; }
		if (Name == "CATNIP_KILL_STACK") { Out = BranchEffectType::CATNIP_KILL_STACK; return true; }
		if (Name == "CRIT_DAMAGE_FROM_SLOWNESS") { Out = BranchEffectType::CRIT_DAMAGE_FROM_SLOWNESS; return true; }
		if (Name == "SCAVENGE_ADDITIVE") { Out = BranchEffectType::SCAVENGE_ADDITIVE; return true; }
		if (Name == "STILLNESS_BANK") { Out = BranchEffectType::STILLNESS_BANK; return true; }
		if (Name == "KILL_TITHE") { Out = BranchEffectType::KILL_TITHE; return true; }
		if (Name == "SPAWN_RATE_ON_KILL") { Out = BranchEffectType::SPAWN_RATE_ON_KILL; return true; }
		if (Name == "VANISH_INTERVAL") { Out = BranchEffectType::VANISH_INTERVAL; return true; }
		if (Name == "DOUBLE_STRIKE_SHARE") { Out = BranchEffectType::DOUBLE_STRIKE_SHARE; return true; }
		if (Name == "POUNCE_CRATER") { Out = BranchEffectType::POUNCE_CRATER; return true; }
		if (Name == "AURA_ECHO") { Out = BranchEffectType::AURA_ECHO; return true; }
		if (Name == "CRIT_EXECUTE_CHANCE") { Out = BranchEffectType::CRIT_EXECUTE_CHANCE; return true; }
		if (Name == "CARD_FORESIGHT") { Out = BranchEffectType::CARD_FORESIGHT; return true; }
		if (Name == "GUARANTEED_CRIT_SHARE") { Out = BranchEffectType::GUARANTEED_CRIT_SHARE; return true; }
		if (Name == "AURA_BEAT") { Out = BranchEffectType::AURA_BEAT; return true; }
		if (Name == "SPAWN_FORESIGHT") { Out = BranchEffectType::SPAWN_FORESIGHT; return true; }
		if (Name == "CATNIP_INTEREST_REALTIME") { Out = BranchEffectType::CATNIP_INTEREST_REALTIME; return true; }
		if (Name == "SNARE_CONTAGION") { Out = BranchEffectType::SNARE_CONTAGION; return true; }
		if (Name == "PAW_CLEAVE") { Out = BranchEffectType::PAW_CLEAVE; return true; }
		if (Name == "AURA_CROWD_SCALING") { Out = BranchEffectType::AURA_CROWD_SCALING; return true; }
		if (Name == "OVERKILL_TO_CATNIP") { Out = BranchEffectType::OVERKILL_TO_CATNIP; return true; }
		if (Name == "DETERMINISTIC_CRIT") { Out = BranchEffectType::DETERMINISTIC_CRIT; return true; }
		if (Name == "SPAWN_AROUND_PLAYER") { Out = BranchEffectType::SPAWN_AROUND_PLAYER; return true; }
		if (Name == "POUNCE_INSURANCE") { Out = BranchEffectType::POUNCE_INSURANCE; return true; }
		if (Name == "KITTEN_ILLUSION_PULL") { Out = BranchEffectType::KITTEN_ILLUSION_PULL; return true; }
		if (Name == "SECOND_JOB_SHARE") { Out = BranchEffectType::SECOND_JOB_SHARE; return true; }
		if (Name == "BAIT_IN_CATNIP") { Out = BranchEffectType::BAIT_IN_CATNIP; return true; }
		if (Name == "CARD_PROTOTYPE") { Out = BranchEffectType::CARD_PROTOTYPE; return true; }
		if (Name == "SPAWN_RATE_MULTIPLICATIVE") { Out = BranchEffectType::SPAWN_RATE_MULTIPLICATIVE; return true; }
		if (Name == "AUTO_TRAVEL") { Out = BranchEffectType::AUTO_TRAVEL; return true; }
		if (Name == "AUTO_BAIT") { Out = BranchEffectType::AUTO_BAIT; return true; }
		if (Name == "AUTO_CARD") { Out = BranchEffectType::AUTO_CARD; return true; }
		if (Name == "CROWD_DAMAGE") { Out = BranchEffectType::CROWD_DAMAGE; return true; }
		if (Name == "LAST_STAND_DAMAGE") { Out = BranchEffectType::LAST_STAND_DAMAGE; return true; }
		if (Name == "OVERKILL_BOMB") { Out = BranchEffectType::OVERKILL_BOMB; return true; }
		if (Name == "REPUTATION_PER_WAVE") { Out = BranchEffectType::REPUTATION_PER_WAVE; return true; }
		if (Name == "GRUDGE_PER_CARD") { Out = BranchEffectType::GRUDGE_PER_CARD; return true; }
		if (Name == "BODY_COUNT") { Out = BranchEffectType::BODY_COUNT; return true; }
		if (Name == "KITTEN_SEEKS_CLUSTER") { Out = BranchEffectType::KITTEN_SEEKS_CLUSTER; return true; }
		if (Name == "REROLL_PER_LEVEL") { Out = BranchEffectType::REROLL_PER_LEVEL; return true; }
		if (Name == "KITTEN_CRIT_SHARE") { Out = BranchEffectType::KITTEN_CRIT_SHARE; return true; }
		if (Name == "SHOW_BIOME_REWARDS") { Out = BranchEffectType::SHOW_BIOME_REWARDS; return true; }
		if (Name == "BAIT_CARRIES_OVER") { Out = BranchEffectType::BAIT_CARRIES_OVER; return true; }
		if (Name == "CURIOSITY") { Out = BranchEffectType::CURIOSITY; return true; }
		if (Name == "SECOND_HELPING") { Out = BranchEffectType::SECOND_HELPING; return true; }
		return false;
	}

	// card_data.gd: Effect
	enum class CardEffect : int32_t
	{
		AURA_TRAIL = 0,
		AURA_PULSE = 1,
		AURA_SLOW = 2,
		KITTEN_KILL_EXPLODES = 10,
		KITTEN_DRAG = 11,
		GOLDEN_KITTEN = 12,
		KITTEN_FROM_SIGNATURE = 13,
		KITTEN_MIMIC_POUNCE = 14,
		LONE_HUNTER = 15,
		POUNCE_CHAIN = 20,
		POUNCE_CRATER = 21,
		POUNCE_KILL_REFUND = 22,
		GOLDEN_FREQUENCY = 30,
		SIGNATURE_FREQUENCY = 31,
		CATNIP_BOMB_EVERY = 32,
		EDGE_BURN = 33,
		OVERKILL_TARGETS = 40,
		POOP_DURATION = 41,
		POOP_TRAIL = 42,
		SIGNATURE_BOUNTY = 50,
		CATNIP_INTEREST = 51,
		SCAVENGE = 52,
		EXTRA_CHOICE = 60,
		REROLL = 61,
		BANISH = 62,
		FIXATION_HANDS = 63,
		// D33 E5 (playtest note 40: "slow burn should not be bound to borders"): enemies the aura touched keep burning
		// for afterburn_sec after they leave it, at the card's value x aura DPS. Slow Burn's effect.
		AFTERBURN = 64,
	};

	inline const char* ToName(CardEffect V)
	{
		switch (V)
		{
		case CardEffect::AURA_TRAIL: return "AURA_TRAIL";
		case CardEffect::AURA_PULSE: return "AURA_PULSE";
		case CardEffect::AURA_SLOW: return "AURA_SLOW";
		case CardEffect::KITTEN_KILL_EXPLODES: return "KITTEN_KILL_EXPLODES";
		case CardEffect::KITTEN_DRAG: return "KITTEN_DRAG";
		case CardEffect::GOLDEN_KITTEN: return "GOLDEN_KITTEN";
		case CardEffect::KITTEN_FROM_SIGNATURE: return "KITTEN_FROM_SIGNATURE";
		case CardEffect::KITTEN_MIMIC_POUNCE: return "KITTEN_MIMIC_POUNCE";
		case CardEffect::LONE_HUNTER: return "LONE_HUNTER";
		case CardEffect::POUNCE_CHAIN: return "POUNCE_CHAIN";
		case CardEffect::POUNCE_CRATER: return "POUNCE_CRATER";
		case CardEffect::POUNCE_KILL_REFUND: return "POUNCE_KILL_REFUND";
		case CardEffect::GOLDEN_FREQUENCY: return "GOLDEN_FREQUENCY";
		case CardEffect::SIGNATURE_FREQUENCY: return "SIGNATURE_FREQUENCY";
		case CardEffect::CATNIP_BOMB_EVERY: return "CATNIP_BOMB_EVERY";
		case CardEffect::EDGE_BURN: return "EDGE_BURN";
		case CardEffect::OVERKILL_TARGETS: return "OVERKILL_TARGETS";
		case CardEffect::POOP_DURATION: return "POOP_DURATION";
		case CardEffect::POOP_TRAIL: return "POOP_TRAIL";
		case CardEffect::SIGNATURE_BOUNTY: return "SIGNATURE_BOUNTY";
		case CardEffect::CATNIP_INTEREST: return "CATNIP_INTEREST";
		case CardEffect::SCAVENGE: return "SCAVENGE";
		case CardEffect::EXTRA_CHOICE: return "EXTRA_CHOICE";
		case CardEffect::REROLL: return "REROLL";
		case CardEffect::BANISH: return "BANISH";
		case CardEffect::FIXATION_HANDS: return "FIXATION_HANDS";
		case CardEffect::AFTERBURN: return "AFTERBURN";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, CardEffect& Out)
	{
		if (Name == "AURA_TRAIL") { Out = CardEffect::AURA_TRAIL; return true; }
		if (Name == "AURA_PULSE") { Out = CardEffect::AURA_PULSE; return true; }
		if (Name == "AURA_SLOW") { Out = CardEffect::AURA_SLOW; return true; }
		if (Name == "KITTEN_KILL_EXPLODES") { Out = CardEffect::KITTEN_KILL_EXPLODES; return true; }
		if (Name == "KITTEN_DRAG") { Out = CardEffect::KITTEN_DRAG; return true; }
		if (Name == "GOLDEN_KITTEN") { Out = CardEffect::GOLDEN_KITTEN; return true; }
		if (Name == "KITTEN_FROM_SIGNATURE") { Out = CardEffect::KITTEN_FROM_SIGNATURE; return true; }
		if (Name == "KITTEN_MIMIC_POUNCE") { Out = CardEffect::KITTEN_MIMIC_POUNCE; return true; }
		if (Name == "LONE_HUNTER") { Out = CardEffect::LONE_HUNTER; return true; }
		if (Name == "POUNCE_CHAIN") { Out = CardEffect::POUNCE_CHAIN; return true; }
		if (Name == "POUNCE_CRATER") { Out = CardEffect::POUNCE_CRATER; return true; }
		if (Name == "POUNCE_KILL_REFUND") { Out = CardEffect::POUNCE_KILL_REFUND; return true; }
		if (Name == "GOLDEN_FREQUENCY") { Out = CardEffect::GOLDEN_FREQUENCY; return true; }
		if (Name == "SIGNATURE_FREQUENCY") { Out = CardEffect::SIGNATURE_FREQUENCY; return true; }
		if (Name == "CATNIP_BOMB_EVERY") { Out = CardEffect::CATNIP_BOMB_EVERY; return true; }
		if (Name == "EDGE_BURN") { Out = CardEffect::EDGE_BURN; return true; }
		if (Name == "OVERKILL_TARGETS") { Out = CardEffect::OVERKILL_TARGETS; return true; }
		if (Name == "POOP_DURATION") { Out = CardEffect::POOP_DURATION; return true; }
		if (Name == "POOP_TRAIL") { Out = CardEffect::POOP_TRAIL; return true; }
		if (Name == "SIGNATURE_BOUNTY") { Out = CardEffect::SIGNATURE_BOUNTY; return true; }
		if (Name == "CATNIP_INTEREST") { Out = CardEffect::CATNIP_INTEREST; return true; }
		if (Name == "SCAVENGE") { Out = CardEffect::SCAVENGE; return true; }
		if (Name == "EXTRA_CHOICE") { Out = CardEffect::EXTRA_CHOICE; return true; }
		if (Name == "REROLL") { Out = CardEffect::REROLL; return true; }
		if (Name == "BANISH") { Out = CardEffect::BANISH; return true; }
		if (Name == "FIXATION_HANDS") { Out = CardEffect::FIXATION_HANDS; return true; }
		if (Name == "AFTERBURN") { Out = CardEffect::AFTERBURN; return true; }
		return false;
	}

	// card_data.gd: Cost
	enum class CardCost : int32_t
	{
		NONE = 0,
		MOUSE_HP = 1,
		MOUSE_SPEED = 2,
		AURA_RADIUS = 3,
		KITTEN_COUNT = 4,
		POUNCE_DAMAGE = 5,
		CATNIP_YIELD = 6,
		SPAWN_RATE = 7,
	};

	inline const char* ToName(CardCost V)
	{
		switch (V)
		{
		case CardCost::NONE: return "NONE";
		case CardCost::MOUSE_HP: return "MOUSE_HP";
		case CardCost::MOUSE_SPEED: return "MOUSE_SPEED";
		case CardCost::AURA_RADIUS: return "AURA_RADIUS";
		case CardCost::KITTEN_COUNT: return "KITTEN_COUNT";
		case CardCost::POUNCE_DAMAGE: return "POUNCE_DAMAGE";
		case CardCost::CATNIP_YIELD: return "CATNIP_YIELD";
		case CardCost::SPAWN_RATE: return "SPAWN_RATE";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, CardCost& Out)
	{
		if (Name == "NONE") { Out = CardCost::NONE; return true; }
		if (Name == "MOUSE_HP") { Out = CardCost::MOUSE_HP; return true; }
		if (Name == "MOUSE_SPEED") { Out = CardCost::MOUSE_SPEED; return true; }
		if (Name == "AURA_RADIUS") { Out = CardCost::AURA_RADIUS; return true; }
		if (Name == "KITTEN_COUNT") { Out = CardCost::KITTEN_COUNT; return true; }
		if (Name == "POUNCE_DAMAGE") { Out = CardCost::POUNCE_DAMAGE; return true; }
		if (Name == "CATNIP_YIELD") { Out = CardCost::CATNIP_YIELD; return true; }
		if (Name == "SPAWN_RATE") { Out = CardCost::SPAWN_RATE; return true; }
		return false;
	}

	// card_data.gd: Flavour
	enum class CardFlavour : int32_t
	{
		AURA = 0,
		KITTEN = 1,
		POUNCE = 2,
		SWARM = 3,
		ZONE = 4,
		FORTUNE = 5,
		DECK = 6,
	};

	inline const char* ToName(CardFlavour V)
	{
		switch (V)
		{
		case CardFlavour::AURA: return "AURA";
		case CardFlavour::KITTEN: return "KITTEN";
		case CardFlavour::POUNCE: return "POUNCE";
		case CardFlavour::SWARM: return "SWARM";
		case CardFlavour::ZONE: return "ZONE";
		case CardFlavour::FORTUNE: return "FORTUNE";
		case CardFlavour::DECK: return "DECK";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, CardFlavour& Out)
	{
		if (Name == "AURA") { Out = CardFlavour::AURA; return true; }
		if (Name == "KITTEN") { Out = CardFlavour::KITTEN; return true; }
		if (Name == "POUNCE") { Out = CardFlavour::POUNCE; return true; }
		if (Name == "SWARM") { Out = CardFlavour::SWARM; return true; }
		if (Name == "ZONE") { Out = CardFlavour::ZONE; return true; }
		if (Name == "FORTUNE") { Out = CardFlavour::FORTUNE; return true; }
		if (Name == "DECK") { Out = CardFlavour::DECK; return true; }
		return false;
	}

	// achievement_data.gd: Metric
	enum class AchievementMetric : int32_t
	{
		LIFETIME_KILLS = 0,
		LIFETIME_CATNIP = 1,
		REAWAKEN_COUNT = 2,
		BOSSES_DEFEATED = 3,
		EVOLUTION_STAGE = 4,
		UPGRADE_LEVEL = 5,
		SKILL_BRANCH_LEVEL = 6,
	};

	inline const char* ToName(AchievementMetric V)
	{
		switch (V)
		{
		case AchievementMetric::LIFETIME_KILLS: return "LIFETIME_KILLS";
		case AchievementMetric::LIFETIME_CATNIP: return "LIFETIME_CATNIP";
		case AchievementMetric::REAWAKEN_COUNT: return "REAWAKEN_COUNT";
		case AchievementMetric::BOSSES_DEFEATED: return "BOSSES_DEFEATED";
		case AchievementMetric::EVOLUTION_STAGE: return "EVOLUTION_STAGE";
		case AchievementMetric::UPGRADE_LEVEL: return "UPGRADE_LEVEL";
		case AchievementMetric::SKILL_BRANCH_LEVEL: return "SKILL_BRANCH_LEVEL";
		}
		return "";
	}

	// False (and Out untouched) for an unknown name: the loader reports it, never guesses.
	inline bool FromName(const std::string& Name, AchievementMetric& Out)
	{
		if (Name == "LIFETIME_KILLS") { Out = AchievementMetric::LIFETIME_KILLS; return true; }
		if (Name == "LIFETIME_CATNIP") { Out = AchievementMetric::LIFETIME_CATNIP; return true; }
		if (Name == "REAWAKEN_COUNT") { Out = AchievementMetric::REAWAKEN_COUNT; return true; }
		if (Name == "BOSSES_DEFEATED") { Out = AchievementMetric::BOSSES_DEFEATED; return true; }
		if (Name == "EVOLUTION_STAGE") { Out = AchievementMetric::EVOLUTION_STAGE; return true; }
		if (Name == "UPGRADE_LEVEL") { Out = AchievementMetric::UPGRADE_LEVEL; return true; }
		if (Name == "SKILL_BRANCH_LEVEL") { Out = AchievementMetric::SKILL_BRANCH_LEVEL; return true; }
		return false;
	}

}
