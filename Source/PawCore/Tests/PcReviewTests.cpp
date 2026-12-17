#if defined(PAWCORE_STANDALONE_TESTS)

// The code review of 2026-12-02 (docs/CODE-REVIEW-2026-12-02.md) as tests: rules of docs/02 §14 that no test stated, each
// seen to fail on the code the review read. They state THIS game's rule (D22), not the first try's behaviour.

#include "ThirdParty/doctest/doctest.h"
#include "PcAchievements.h"
#include "PcCards.h"
#include "PcData.h"
#include "PcRecordedData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcFieldRules.h"
#include "PcHud.h"
#include "PcJobs.h"
#include "PcProgress.h"
#include "PcSave.h"
#include "PcStats.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
	const Pc::PcGameData& Game()
	{
		static Pc::PcGameData Data;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			const char* Env = std::getenv("PAWCORE_DATA_DIR");
			std::vector<std::string> Errors;
			REQUIRE(Pc::LoadGameData(Env ? std::string(Env) : std::string("Data"), Data, Errors));
			bLoaded = true;
		}
		return Data;
	}

	// The number the GAME uses for a capped shop line (not the shop's tooltip), with every other lever at rest.
	double GameReads(const Pc::PcGameData& D, const Pc::PcProgress& P, const std::string& Id)
	{
		const Pc::PcCombatStats S = Pc::RebuildStats(D, P);
		if (Id == "attack_speed") { return S.AttackSpeedMultiplier; }
		if (Id == "crit_chance") { return S.CritChance; }
		if (Id == "shred") { return S.ShredPerStack; }
		if (Id == "execute") { return S.ExecuteThreshold; }
		if (Id == "kitten_speed") { return S.KittenSpeedMultiplier; }
		if (Id == "shield_pierce") { return S.ShieldPierceFraction; }
		if (Id == "pounce_cooldown") { return S.PounceCooldownReduction; }
		if (Id == "overkill") { return S.OverkillFraction; }
		if (Id == "kitten_count") { return static_cast<double>(Pc::KittenCount(D, P)); }
		if (Id == "aura_radius") { return Pc::AuraRadiusMultiplier(D, P); }
		if (Id == "spawn_rate") { return Pc::SpawnRateMultiplier(D, P); }
		if (Id == "currency_find") { return Pc::CurrencyFindMultiplier(D, P); }
		return std::nan("");
	}
}

TEST_CASE("Review CR-2 / CR-8: every capped shop line is held to its cap by the game's own reader, whatever wrote the level")
{
	// docs/02 §6: "Caps rise with depth ... never applied to cost growth"; a purchase is refused at the cap, but Legacy
	// writes starting levels with no clamp ("the cap is on the EFFECT"), so the effect must carry it. P1.15 (Kitten Speed)
	// was this fault on one line; Kitten Count and Aura Radius had it too (Legacy 4 started a run with a 640 px aura).
	const Pc::PcGameData& D = Game();
	// Pounce Power's cap is not applied on purpose for now: Pounce is bounded on the PRODUCT (pounce_max_aura_multiple) and
	// pawsim reads the line uncapped too. A data question for the designer (the review's note under CR-8), not this test's.
	const std::string Exempt = "pounce_power";
	int Checked = 0;
	for (const Pc::PcUpgrade& U : D.Upgrades)
	{
		if (U.Cap < 0.0 || U.Id == Exempt)
		{
			continue;
		}
		for (const int64_t Level : { int64_t(1), int64_t(5), int64_t(26), int64_t(200) })
		{
			for (const int64_t Reawakens : { int64_t(0), int64_t(3), int64_t(14) })
			{
				Pc::PcProgress P;
				Pc::NewGame(D, P);
				// What the line needs to exist at all: its unlock, and a kitten for the kitten lines.
				P.BranchLevels["unlock_aura"] = 1;
				P.BranchLevels["unlock_pounce"] = 1;
				P.BranchLevels["unlock_overkill"] = 1;
				P.ReawakenCount = Reawakens;
				P.UpgradeLevels[U.Id] = Level;
				const double Reads = GameReads(D, P, U.Id);
				CAPTURE(U.Id);
				CAPTURE(Level);
				CAPTURE(Reawakens);
				REQUIRE_FALSE(std::isnan(Reads)); // a capped line this test does not know how to read: teach GameReads
				double Cap = Pc::EffectiveCap(U, P);
				if (U.Id == "overkill")
				{
					// The unlock's own splash is added and the sum held to the same cap (RebuildStats).
					CHECK(Reads <= Cap + 1e-12);
					++Checked;
					continue;
				}
				if (U.Id == "kitten_count")
				{
					Cap = std::floor(Cap); // whole kittens
				}
				CHECK(Reads <= Cap + 1e-12);
				++Checked;
			}
		}
	}
	CHECK(Checked >= 2 * 12); // D46: two capped lines (Kitten Count, Aura Radius); ten before it
}

TEST_CASE("Review CR-2 / CR-8: a Reawaken with Legacy at its top starts the run inside every cap")
{
	const Pc::PcGameData D = PcTest::WithRecordedLegacy(Game()); // D46: Legacy gives no levels now; the rule on a row that does
	const Pc::PcSkillBranch* Legacy = D.FindBranch("legacy");
	REQUIRE(Legacy);
	Pc::PcProgress P;
	Pc::NewGame(D, P);
	P.BranchLevels["unlock_aura"] = 1;
	P.BranchLevels["legacy"] = static_cast<int64_t>(Legacy->LevelCosts.size());
	REQUIRE(Pc::StartingUpgradeLevel(D, P) >= 20);
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	const Pc::PcUpgrade* Count = D.FindUpgrade("kitten_count");
	const Pc::PcUpgrade* Radius = D.FindUpgrade("aura_radius");
	REQUIRE(Count);
	REQUIRE(Radius);
	CHECK(P.UpgradeLevels["kitten_count"] >= 20); // the levels are Legacy's to give...
	CHECK(static_cast<double>(Pc::KittenCount(D, P)) <= std::floor(Pc::EffectiveCap(*Count, P))); // ...the kittens are the cap's
	CHECK(Pc::KittenCount(D, P) >= 1);
	CHECK(Pc::AuraRadiusMultiplier(D, P) <= Pc::EffectiveCap(*Radius, P) + 1e-12);
	CHECK(Pc::AuraRadiusMultiplier(D, P) > 1.0);
	CHECK(D.Code.CappedLinesHeld == 1);
	// The first try's rule (the replays): the uncapped totals.
	Pc::PcGameData Old = D;
	Old.Code.CappedLinesHeld = 0;
	CHECK(Pc::KittenCount(Old, P) == P.UpgradeLevels["kitten_count"]);
	CHECK(Pc::AuraRadiusMultiplier(Old, P) == doctest::Approx(std::pow(Radius->EffectPerLevel, static_cast<double>(P.UpgradeLevels["aura_radius"]))));
}

TEST_CASE("Review CR-14: a save taken between a Reawaken and its job pick still asks for the job on load")
{
	// The Reawaken clears the run's job and keeps the preference as the picker's default. A save written then (the one
	// reawaken_in_progress exists for) must not come back with the preference locked in and the question answered.
	const Pc::PcGameData& D = Game();
	REQUIRE(!D.Jobs.empty());
	const std::string Job = D.Jobs.front().Id;
	Pc::PcProgress P;
	Pc::NewGame(D, P);
	P.JobsHeld.insert(Job);
	REQUIRE(Pc::LockRunJob(P, Job));
	P.bRunJobChosen = true;
	P.LifetimeCatnipEver = 1e9;
	P.bReawakenInProgress = true;
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	REQUIRE(Pc::ShouldAskForJob(P));
	REQUIRE(P.CurrentJob == Job);

	const Pc::PcSlotExtras Extras;
	const std::string File = Pc::WriteSaveFile(Pc::CaptureSave(D, P, Extras, 0.0), "test");
	Pc::PcSaveState Read;
	REQUIRE(Pc::ReadSaveFile(File, Read) == Pc::PcSaveReadError::None);
	Pc::PcProgress Loaded;
	Pc::NewGame(D, Loaded);
	Pc::ApplySave(D, Loaded, Read, Extras);
	CHECK(Loaded.RunJob.empty());
	CHECK_FALSE(Loaded.bRunJobChosen);
	CHECK(Pc::ShouldAskForJob(Loaded));
	CHECK(Loaded.CurrentJob == Job); // still the picker's default
	CHECK(Loaded.bReawakenInProgress);

	// A file from before the run lock (no run_job_chosen key at all) keeps its job on, as it always did.
	Pc::PcSaveState Old;
	Old.JobsHeld.insert(Job);
	Old.CurrentJob = Job;
	Pc::PcProgress FromOld;
	Pc::NewGame(D, FromOld);
	Pc::ApplySave(D, FromOld, Old, Extras);
	CHECK(FromOld.RunJob == Job);
	CHECK(FromOld.bRunJobChosen);
}

TEST_CASE("Review: the spawn rate never reads the cat's damage (docs/02 §14 rule 8)")
{
	const Pc::PcGameData& D = Game();
	Pc::PcProgress P;
	Pc::NewGame(D, P);
	P.CurrentBiomeId = D.Tiers.front().Id;
	const double Before = Pc::SpawnRatePerSec(D, P, D.Tiers.front());
	// Every lever that moves the cat's or the kittens' damage and is not a spawn lever.
	for (const char* Id : { "paw_damage", "attack_speed", "crit_chance", "shred", "execute", "kitten_power", "kitten_count",
			"pounce_power", "overkill", "aura_radius" })
	{
		P.UpgradeLevels[Id] = 9;
	}
	for (const char* Id : { "claws", "instinct", "unlock_aura", "aura_damage", "unlock_unicorn", "unlock_pounce", "unlock_overkill" })
	{
		P.BranchLevels[Id] = 1;
	}
	P.StardustGrantedEver = 5000.0;
	for (const std::string& Realm : D.Code.BossRealms)
	{
		P.BossesDefeated.insert(Realm);
	}
	P.bFinalBossDefeated = true;
	REQUIRE(Pc::PlayerDps(D.Combat, Pc::RebuildStats(D, P)) > 1000.0 * Pc::PlayerDps(D.Combat, Pc::PcCombatStats()));
	CHECK(Pc::SpawnRatePerSec(D, P, D.Tiers.front()) == Before);
}

// --- D43 (designer, 2026-12-02): five rules of the first try changed to what the game says ------------------------------

namespace
{
	Pc::PcGameData FirstTryRules(const Pc::PcGameData& D)
	{
		Pc::PcGameData Old = D;
		Old.Code.D43Rules = 0;
		return Old;
	}
}

TEST_CASE("D43 CR-1: a claimed achievement is not taken back out of the next Reawaken's grant")
{
	const Pc::PcGameData& D = Game();
	REQUIRE(D.Code.D43Rules == 1);
	const Pc::PcAchievement* Paid = nullptr;
	for (const Pc::PcAchievement& A : D.Achievements)
	{
		Paid = !Paid && A.StardustReward >= 2.0 ? &A : Paid;
	}
	REQUIRE(Paid);
	Pc::PcProgress P;
	Pc::NewGame(D, P);
	P.LifetimeCatnipEver = 1.0e6;
	P.LifetimeCatnipThisCycle = 1.0e6;
	const double Pending = Pc::PendingStardust(D, P);
	const double Gate = Pc::ReawakenRequirementCatnip(D, P);
	const double Mult = Pc::ReawakenMultiplier(D.Reawaken, P.StardustGrantedEver);
	REQUIRE(Pending == std::floor(D.Reawaken.ReawakenStardustCoefficient * 1000.0));
	P.AchievementsEarned.insert(Paid->Id);
	REQUIRE(Pc::ClaimAchievement(D, P, Paid->Id) == Paid->StardustReward);
	CHECK(P.Stardust == Paid->StardustReward);                        // the balance moves
	CHECK(Pc::ReawakenMultiplier(D.Reawaken, P.StardustGrantedEver) > Mult); // and the multiplier (docs/02 §11)
	CHECK(Pc::PendingStardust(D, P) == Pending);                      // the grant does not shrink
	CHECK(Pc::ReawakenRequirementCatnip(D, P) == Gate);               // and the first Reawaken is no further away
	CHECK(Pc::ReawakenStardustGranted(D, P) == 0.0);
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	CHECK(P.Stardust == Paid->StardustReward + Pending);              // both paid in full
	CHECK(Pc::PendingStardust(D, P) == 0.0);                          // and nothing is granted twice
	CHECK(Pc::ReawakenStardustGranted(D, P) == Pending);

	// The first try's rule (the replays): the claim comes back out of the grant, and the gate moves away.
	const Pc::PcGameData Old = FirstTryRules(D);
	Pc::PcProgress Q;
	Pc::NewGame(Old, Q);
	Q.LifetimeCatnipEver = 1.0e6;
	Q.AchievementsEarned.insert(Paid->Id);
	Pc::ClaimAchievement(Old, Q, Paid->Id);
	CHECK(Pc::PendingStardust(Old, Q) == Pending - Paid->StardustReward);
	CHECK(Pc::ReawakenRequirementCatnip(Old, Q) > Gate);
}

TEST_CASE("D43 CR-7: a job's aura radius reaches the aura")
{
	const Pc::PcGameData& D = Game();
	const Pc::PcGameData Old = FirstTryRules(D);
	int Jobs = 0;
	for (const Pc::PcJob& J : D.Jobs)
	{
		if (J.AuraRadiusMultiplier == 1.0)
		{
			continue;
		}
		CAPTURE(J.Id);
		Pc::PcProgress P;
		Pc::NewGame(D, P);
		P.BranchLevels["unlock_aura"] = 1;
		const double Bare = Pc::AuraRadius(D, P);
		P.JobsHeld.insert(J.Id);
		REQUIRE(Pc::LockRunJob(P, J.Id));
		CHECK(Pc::AuraRadius(D, P) == doctest::Approx(Bare * J.AuraRadiusMultiplier));
		CHECK(Pc::AuraRadius(Old, P) == doctest::Approx(Bare)); // the first try: the column did nothing
		++Jobs;
	}
	CHECK(Jobs >= 2); // the Blacksmith's cost and the Town Crier's gain
}

TEST_CASE("D43 CR-10: what is priced on the aura's damage is worth something before the Aura is bought")
{
	const Pc::PcGameData& D = Game();
	const Pc::PcGameData Old = FirstTryRules(D);
	Pc::PcProgress P;
	Pc::NewGame(D, P);
	P.CurrentBiomeId = "tier_2";
	P.BranchLevels["unlock_unicorn"] = 1;
	P.BranchLevels["unlock_prism"] = 1;
	P.CardLevels["catnip_bomb"] = 1;
	const Pc::PcCombatStats S = Pc::RebuildStats(D, P);
	REQUIRE(Pc::AuraDps(D.Combat, S) == 0.0); // the aura itself is still exactly nothing (docs/02 §3)
	CHECK(Pc::AuraPricedDps(D, S) > 0.0);
	CHECK(Pc::PrismBeamDps(D, P, S) > 0.0);
	CHECK(Pc::AuraPricedDps(Old, S) == 0.0);
	CHECK(Pc::PrismBeamDps(Old, P, S) == 0.0);
	// With the Aura bought nothing moves: the same number as before D43.
	Pc::PcProgress Owner = P;
	Owner.BranchLevels["unlock_aura"] = 1;
	const Pc::PcCombatStats So = Pc::RebuildStats(D, Owner);
	CHECK(Pc::AuraPricedDps(D, So) == Pc::AuraDps(D.Combat, So));
	CHECK(Pc::AuraPricedDps(D, So) == Pc::AuraPricedDps(Old, So));

	// In the field: the bomb the paw's kill sets off hurts a bystander, with no Aura.
	for (const bool bNew : { true, false })
	{
		const Pc::PcGameData& Rules = bNew ? D : Old;
		Pc::PcProgress Q = P;
		Pc::PcField F;
		Pc::BeginField(F, Rules, Q, "tier_2", Pc::PcRect{ 0.0, 0.0, 1600.0, 900.0 }, 9);
		F.SpawnTimeLeft = 1e18;
		Pc::PcFieldInput In;
		In.CatX = 800.0;
		In.CatY = 450.0;
		F.CatX = 800.0;
		F.CatY = 450.0;
		const int32_t Victim = Pc::SpawnEnemyAt(F, Rules, Q, "alley_mouse", 800.0, 450.0, 1.0, 0.0);
		const int32_t Bystander = Pc::SpawnEnemyAt(F, Rules, Q, "alley_dog", 800.0 + Rules.Combat.BasePawReach + 20.0, 450.0, 1.0, 0.0);
		REQUIRE(Victim >= 0);
		REQUIRE(Bystander >= 0);
		REQUIRE(Rules.Combat.BasePawReach + 20.0 < Rules.Code.CatnipBombRadius);
		F.Hp[static_cast<size_t>(Victim)] = 1e-9;
		F.Hp[static_cast<size_t>(Bystander)] = 1e9;
		F.MaxHp[static_cast<size_t>(Bystander)] = 1e9;
		F.KillsSinceBomb = static_cast<int64_t>(Pc::CardEffectBestLow(Rules, Q, Pc::CardEffect::CATNIP_BOMB_EVERY)) - 1;
		F.StrikeTimer = 10.0; // a swipe is due
		Pc::StepField(F, Rules, Q, In, 1.0 / 60.0);
		REQUIRE_FALSE(F.Active[static_cast<size_t>(Victim)]);
		CAPTURE(bNew);
		if (bNew)
		{
			CHECK(F.Hp[static_cast<size_t>(Bystander)] < 1e9);
		}
		else
		{
			CHECK(F.Hp[static_cast<size_t>(Bystander)] == 1e9);
		}
	}
}

TEST_CASE("D43 CR-18: travelling backwards is never gated; a Territory start stands in an open biome")
{
	const Pc::PcGameData D = PcTest::BeforeD46(PcTest::WithRecordedLegacy(Game())); // a Territory start and this run's gates (before D46)
	const Pc::PcGameData Old = FirstTryRules(D);
	Pc::PcProgress P;
	Pc::NewGame(D, P);
	P.BranchLevels["fortune"] = 1;
	P.BranchLevels["legacy"] = 5; // Territory: biome 4
	P.BossesDefeated.insert(D.Code.BossRealms.front());
	P.BossesClearedThisCycle.insert(D.Code.BossRealms.front());
	P.LifetimeCatnipEver = 1e9;
	REQUIRE(Pc::Reawaken(D, P, true).bDone);
	const int64_t Start = Pc::ReawakenTravelIndex(D, P);
	REQUIRE(Start == 3);
	Pc::BeginBiome(D, P, D.Tiers[static_cast<size_t>(Start)].Id);
	REQUIRE(P.LifetimeCatnipThisCycle == 0.0);
	REQUIRE(D.Tiers[static_cast<size_t>(Start)].CatnipToUnlock > 0.0);
	CHECK(Pc::RealmRow(D, P, Start).Kind == Pc::PcRealmRowKind::Here);
	for (int64_t I = 0; I < Start; ++I)
	{
		CAPTURE(I);
		CHECK(Pc::RealmRow(D, P, I).bEnabled);
		CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[static_cast<size_t>(I)]));
	}
	// Forward is gated as ever.
	CHECK(Pc::RealmRow(D, P, Start + 1).Kind == Pc::PcRealmRowKind::NeedsCatnip);
	CHECK_FALSE(Pc::IsBiomeUnlocked(D, P, D.Tiers[static_cast<size_t>(Start) + 1]));
	// Back to the Backyard, and the way back to the start is still open.
	Pc::BeginBiome(D, P, D.Tiers.front().Id);
	CHECK(Pc::RealmRow(D, P, Start).bEnabled);
	CHECK(Pc::IsBiomeUnlocked(D, P, D.Tiers[static_cast<size_t>(Start)]));
	// The status plate counts toward the next biome ahead, not one behind.
	Pc::PcField F;
	Pc::BeginField(F, D, P, D.Tiers.front().Id, Pc::PcRect{ 0.0, 0.0, 1600.0, 900.0 }, 9);
	const Pc::PcZonePlate Plate = Pc::ZonePlate(F, D, P);
	CHECK(Plate.Kind == Pc::PcZonePlateKind::Progress);
	CHECK(Plate.Need == D.Tiers[static_cast<size_t>(Start) + 1].CatnipToUnlock);

	// The first try's rule (the replays): the biome the run started in asks for its Catnip, and so do those behind it.
	CHECK(Pc::RealmRow(Old, P, Start).Kind == Pc::PcRealmRowKind::NeedsCatnip);
	CHECK_FALSE(Pc::IsBiomeUnlocked(Old, P, D.Tiers[1]));
}

TEST_CASE("Review: the Alley's common wears the mouse drawing, the Park's the vole (playtest 2026-12-13, note 8)")
{
	// "the alley has many voles and the park has many mice. it should be the other way around": the drawings swapped, the
	// ids (save keys), HP and pay kept.
	const Pc::PcGameData& D = Game();
	const Pc::PcEnemy* Alley = D.FindEnemy("alley_mouse");
	const Pc::PcEnemy* Park = D.FindEnemy("park_rat");
	REQUIRE(Alley != nullptr);
	REQUIRE(Park != nullptr);
	CHECK(Alley->TexturePath.find("enemy_park_rat.svg") != std::string::npos);
	CHECK(Park->TexturePath.find("enemy_alley_vole.svg") != std::string::npos);
	CHECK(Alley->Tier == 2);
	CHECK(Park->Tier == 3);
}

TEST_CASE("D49: after the first boss the curve steps up, then rises by one steady factor to the Rival Cat Turf and a larger one after; the Catnip Bomb card waits twice as long")
{
	// The designer, 2026-12-16: "After the first boss it just ends in a second. The difficulty curve should increase so
	// people want to reawaken." pawsim (100 games): the first three biomes' enemies took 1.0 to 1.4 s of the cat's whole
	// damage on arrival, every biome after the first boss 0.0 to 0.2 s: the cat arrives in the Rooftops ~200x stronger
	// than it arrived in the Park (its stay there, its Reawakens, the first boss's evolution) while the HP rose x7 a biome.
	// So the main enemy's HP steps up at the first boss (set from the strength on arrival), and from there rises by a
	// steady factor in each stretch (the HP rule: a curve, never one biome alone; today's data had the same two stretches,
	// x7 to the Turf and x40 after). The biomes before the first boss never change (the demo, D49 T1). The stretch to the
	// Turf is x5: at x7.91 a slow player met a full field it could not clear (300+ alive, 10 kills a minute or fewer) for
	// 10 minutes or more in a row in 11 of 40 games, 51 minutes in the soak r10; at x5 in 2 of 100 (the longest 26).
	const Pc::PcGameData& D = Game();
	auto MainHp = [&D](int K) -> double
	{
		const std::string Id = "tier_" + std::to_string(K);
		const auto It = std::find_if(D.Tiers.begin(), D.Tiers.end(), [&Id](const Pc::PcTier& T) { return T.Id == Id; });
		REQUIRE(It != D.Tiers.end());
		REQUIRE(!It->SpawnPool.empty());
		const Pc::PcEnemy* E = D.FindEnemy(It->SpawnPool.front());
		REQUIRE(E != nullptr);
		return E->Hp * It->HpMultiplier;
	};
	const double ToThePark = MainHp(3) / MainHp(2);
	CHECK(MainHp(4) / MainHp(3) >= 10.0 * ToThePark); // the step up at the first boss
	const double A = MainHp(5) / MainHp(4);
	CHECK(MainHp(6) / MainHp(5) == doctest::Approx(A).epsilon(0.03));
	const double B = MainHp(7) / MainHp(6);
	for (int K = 8; K <= 12; ++K)
	{
		CAPTURE(K);
		CHECK(MainHp(K) / MainHp(K - 1) == doctest::Approx(B).epsilon(0.03));
	}
	CHECK(B > A);
	// The bomb card (the playtest: "way too strong"): a player who always took it beat the first boss 5.2 game minutes
	// sooner than the soak's own picks (p50, 40 games); at twice the kills between bombs, no sooner (64.1 against 63.8).
	const auto Bomb = std::find_if(D.Cards.begin(), D.Cards.end(), [](const Pc::PcCard& C) { return C.Id == "catnip_bomb"; });
	REQUIRE(Bomb != D.Cards.end());
	CHECK(Bomb->LevelValues == std::vector<double>{ 100.0, 70.0, 50.0, 30.0 });
	CHECK(Bomb->LevelStep == doctest::Approx(-10.0));
	CHECK(Bomb->LevelLimit == doctest::Approx(10.0));
}

#endif
