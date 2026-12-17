#if defined(PAWCORE_STANDALONE_TESTS) || defined(PAWSIM_TOOL)

// pawsim's game runner, stage 1: the soak's bot (Dev/PawSoak.cpp FSoak::Tick) on the game's own rules. See PcSimRun.h.
//
// A frame: the soak's tick, then the world's (the realm's fixed steps, UPawRealmSubsystem::AdvanceFrame), then the HUD's
// Pump (a dealt hand opens the card pick; the ceremony advances unless the field is held; its end opens the spend step
// once no menu is up). In the engine the core ticker runs LAST in FEngineLoop::Tick (world, Slate's Pump, then the soak:
// the review of 2026-12-16); the same cycle, cut at another place, so every step, hold and press lines up. The screens that hold the field
// (the card pick, the tree, the job picker) stop the steps, as the realm's pause holds do; the ceremony does not.

#include "PcSimRun.h"

#include "PcCardDraw.h"
#include "PcCombat.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcFieldRules.h"
#include "PcHud.h"
#include "PcJobs.h"
#include "PcProgress.h"
#include "PcRealm.h"
#include "PcStats.h"
#include "PcTreeLayout.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <limits>

namespace PcSim
{
	namespace
	{
		std::string Format(const char* Fmt, ...)
		{
			char Buffer[2048];
			va_list Args;
			va_start(Args, Fmt);
			std::vsnprintf(Buffer, sizeof(Buffer), Fmt, Args);
			va_end(Args);
			return Buffer;
		}

		// "id:level id:level" of a level map (the levels above zero), as the soak's build lines.
		std::string Levels(const std::map<std::string, int64_t>& Map)
		{
			std::string Out;
			for (const auto& [Id, Level] : Map)
			{
				if (Level > 0)
				{
					Out += (Out.empty() ? "" : " ") + Id + ":" + std::to_string(Level);
				}
			}
			return Out.empty() ? std::string("-") : Out;
		}

		std::string TierId(const Pc::PcGameData& D, int64_t Index)
		{
			return Index >= 0 && Index < static_cast<int64_t>(D.Tiers.size()) ? D.Tiers[static_cast<size_t>(Index)].Id : std::string();
		}

		// The boss's HP left, 0..1 (1 when none is up): the soak's BossHpLeft.
		double BossHpLeft(const Pc::PcField& F, const Pc::PcGameData& D)
		{
			if (!F.bBossUp || F.TierIndex < 0 || F.TierIndex >= static_cast<int64_t>(D.Tiers.size()))
			{
				return 1.0;
			}
			const Pc::PcBoss* B = D.FindBoss(D.Tiers[static_cast<size_t>(F.TierIndex)].BossData);
			return B && B->TotalHp > 0.0 ? F.BossHp / B->TotalHp : 1.0;
		}

		struct SoakBot
		{
			const Pc::PcGameData& D;
			const PcSimOptions& O;
			PcSimResult& Out;
			Pc::PcProgress P;
			Pc::PcRealm R;
			std::vector<Pc::PcFieldEvent> Events;
			double Accumulator = 0.0;

			// The screens (the HUD's stacks) and the Reawaken's halves.
			bool bPickOpen = false, bTreeOpen = false, bJobPickerOpen = false, bJobSecond = false, bSpendPending = false;
			double CeremonyLeft = -1.0;   // > 0: the ceremony plays (real seconds)
			std::string TreeLast;         // the tree's remembered node (JumpToAffordable's start)

			// The soak's own state (FSoak).
			double RealSec = 0.0, NextBuy = 0.0, NextBait = 0.0, NextClaim = 0.0, NextReawakenLook = 0.0, NextTravel = 0.0;
			std::string LastBiome;
			bool bBossWasUp = false;
			double LastBossHpLeft = 1.0;
			std::string BossTierId;
			double BossTotalHp = 0.0, BossMeterHave = 0.0, BossMeterNeed = 0.0, LastFightSec = 0.0;
			int32_t LastLoggedMinute = -1;
			int64_t KillsAtMinute = 0, BombsAtMinute = 0, BombKillsAtMinute = 0;
			int32_t MinutesSeen = 0, OneHitMinutes = 0, SparseMinutes = 0;
			int64_t HeldFrames = 0;
			bool bDone = false;
			// Stage 2's milestones.
			int64_t LastOpen = -1;
			PcSimResult::Run ThisRun;
			double SuggestedSince = -1.0;
			std::map<std::string, int64_t> FightsSoFar;

			SoakBot(const Pc::PcGameData& InD, const PcSimOptions& InO, PcSimResult& InOut) : D(InD), O(InO), Out(InOut) {}

			void Note(const std::string& Line) { Out.Lines.push_back("PAW_SOAK " + Line); }

			double GameMin() const { return P.TotalPlaySeconds / 60.0; }
			bool Held() const { return bPickOpen || bTreeOpen || bJobPickerOpen; }

			void NoteBuild(const char* When)
			{
				const Pc::PcCombatStats& S = R.Field.Stats;
				Note(Format("build %s: paw hit %.4g x %.3g/s, paw dps %.4g, aura dps %.4g, kitten dps %.4g x %lld; tree [%s]; upgrades [%s]; cards [%s]; job %s",
					When, Pc::PawStrikeDamage(D.Combat, S), Pc::StrikesPerSec(D.Combat, S), Pc::PawDps(D.Combat, S),
					Pc::AuraDps(D.Combat, S), Pc::KittenDps(D.Combat, S), static_cast<long long>(R.Field.AwakeKittens()),
					Levels(P.BranchLevels).c_str(), Levels(P.UpgradeLevels).c_str(), Levels(P.CardLevels).c_str(),
					P.RunJob.empty() ? "-" : P.RunJob.c_str()));
			}

			void Start()
			{
				Pc::NewGame(D, P);
				R.BaseSeed = O.Seed;
				Pc::PcRect Dock{ O.bDockLeft ? 0.0 : O.ViewW - O.DockW, 0.0, O.DockW, O.ViewH };
				R.Bounds = Pc::PlayfieldRect(D, O.ViewW, O.ViewH, Dock, 0.0, O.bDockLeft);
				// StartRealm: auto-bait on (its default); the soak turns auto-travel on; auto-pick stays off (the slot's).
				R.Input.bAutoBaitSetting = true;
				R.Input.bAutoTravelSetting = true;
				R.Input.bAutoPickSetting = false;
				Pc::RealmStart(R, D, P);
				R.Input.CatX = R.Field.CatX;
				R.Input.CatY = R.Field.CatY;
				KillsAtMinute = P.LifetimeKills;
				Note(Format("started: %.0fx, at most %.0f game minutes (pawsim, seed %llu, field %.0f x %.0f)", O.Speed, O.LimitGameMin,
					static_cast<unsigned long long>(O.Seed), R.Bounds.W, R.Bounds.H));
			}

			// After the spend step's Leave (hud.gd _return_to_starting_biome): ask which job, THEN go.
			void ReturnToStartingBiome()
			{
				if (Pc::ShouldAskForJob(P))
				{
					bJobPickerOpen = true;
					bJobSecond = false;
					return;
				}
				Pc::RealmEndReawaken(R, D, P);
			}

			// The soak's tick. False once it has finished.
			void BotTurn()
			{
				RealSec += 1.0 / O.FrameFps;
				const double Min = GameMin();
				const Pc::PcField& F = R.Field;

				// The cat on the boss while one is up, else on the nearest enemy.
				double TX = F.CatX, TY = F.CatY, Best = F.bBossUp ? -1.0 : std::numeric_limits<double>::infinity();
				if (F.bBossUp)
				{
					TX = F.BossX;
					TY = F.BossY;
				}
				else
				{
					for (const int32_t S : F.Live)
					{
						const size_t I = static_cast<size_t>(S);
						const double D2 = (F.X[I] - F.CatX) * (F.X[I] - F.CatX) + (F.Y[I] - F.CatY) * (F.Y[I] - F.CatY);
						if (D2 < Best)
						{
							Best = D2;
							TX = F.X[I];
							TY = F.Y[I];
						}
					}
				}
				R.Input.CatX = TX;
				R.Input.CatY = TY;

				const std::string Biome = TierId(D, F.TierIndex);
				if (F.bBossUp != bBossWasUp)
				{
					BossChanged(Biome, Min);
				}
				if (F.bBossUp)
				{
					LastBossHpLeft = BossHpLeft(F, D);
					LastFightSec = F.BossFightElapsed;
				}
				if (Biome != LastBiome)
				{
					LastBiome = Biome;
					if (!Out.BiomeFirstMin.count(Biome))
					{
						Out.BiomeFirstMin[Biome] = Min;
					}
				}
				// Stage 2: the biomes as they open, the run's depth, how long a Reawaken has been suggested.
				for (; LastOpen < P.OpenBiomeIndex; ++LastOpen)
				{
					const std::string Opened = TierId(D, LastOpen + 1);
					if (!Opened.empty() && !Out.BiomeOpenMin.count(Opened))
					{
						Out.BiomeOpenMin[Opened] = Min;
					}
				}
				ThisRun.Deepest = std::max(ThisRun.Deepest, F.TierIndex);
				if (SuggestedSince < 0.0 && Pc::IsReawakenSuggested(D, P))
				{
					SuggestedSince = Min;
				}

				// The end: the first final-boss clear is the game won.
				if (P.FinalBossSeconds > 0.0)
				{
					Finish(true, "");
					return;
				}
				if (Min >= O.LimitGameMin)
				{
					Finish(false, Format("no victory in %.0f game minutes", O.LimitGameMin));
					return;
				}

				// The screens that hold the field, as a player answers them.
				bool bHandled = false;
				if (bPickOpen)
				{
					const Pc::PcCardPick Pick = Pc::CardPick(D, P);
					// The soak takes the first card; --prefer-card (a lever) takes a preferred one when it is dealt.
					std::string Choice = Pick.Cards.empty() ? std::string() : Pick.Cards.front().CardId;
					for (const std::string& Want : O.PreferCards)
					{
						const auto It = std::find_if(Pick.Cards.begin(), Pick.Cards.end(),
							[&Want](const auto& C) { return C.CardId == Want; });
						if (It != Pick.Cards.end())
						{
							Choice = It->CardId;
							break;
						}
					}
					Out.Cards += !Choice.empty() && Pc::RealmChooseCard(R, D, P, Choice) ? 1 : 0;
					bPickOpen = false; // Take closes the screen, taken or not
					bHandled = true;
				}
				else if (bJobPickerOpen)
				{
					const Pc::PcJobPicker Picker = Pc::JobPicker(D, P, bJobSecond);
					const std::string Id = Picker.Rows.empty() ? std::string() : Picker.Rows.front().JobId;
					++Out.Jobs;
					if (Pc::RealmPickJob(R, D, P, Id, bJobSecond))
					{
						bJobSecond = true; // Union Rules: asked again, in place
					}
					else
					{
						bJobPickerOpen = false;
						bJobSecond = false;
						Pc::RealmEndReawaken(R, D, P); // OnChosen: TravelToStartingBiome
					}
					bHandled = true;
				}
				else if (CeremonyLeft > 0.0)
				{
					bHandled = true; // the Reawaken ceremony plays; the field runs under it
				}
				else if (bTreeOpen)
				{
					// The spend step: the next affordable node from the remembered one, one a frame; none left: Leave.
					const std::string Id = Pc::NextAffordableBranch(D, P, TreeLast);
					bool bLeave = Id.empty();
					if (!bLeave)
					{
						TreeLast = Id;
						if (Pc::RealmBuyBranch(R, D, P, Id).bBought)
						{
							++Out.TreeBuys;
							// The Unicorn's ceremony plays over the tree; its end focuses the tree's desired target, the
							// cheapest affordable node, so the spend order goes on from there (PawSkillTreeScreen's
							// Unicorn->OnFinished; the review of 2026-12-16).
							if (Id == "unlock_unicorn")
							{
								const std::string Cheapest = Pc::CheapestAffordableBranch(D, P);
								TreeLast = Cheapest.empty() ? Id : Cheapest;
							}
						}
						else
						{
							Note(Format("the tree offered %s and refused to buy it (%.4g Stardust) at game minute %.1f", Id.c_str(), P.Stardust, Min));
							++Out.TreeRefused;
							bLeave = true;
						}
					}
					if (bLeave)
					{
						bTreeOpen = false;
						++Out.TreeLeaves;
						ReturnToStartingBiome();
					}
					bHandled = true;
				}
				else if (bSpendPending)
				{
					bHandled = true;
				}

				// The stall guard (the soak's, for every screen): the field held 30 real seconds is a fault, not a hang. A
				// spend step takes a frame a node; nothing the bot answers holds the field for long.
				HeldFrames = Held() ? HeldFrames + 1 : 0;
				if (static_cast<double>(HeldFrames) > 30.0 * O.FrameFps)
				{
					Finish(false, "the field held 30 s by a screen the bot does not leave");
					return;
				}
				if (!Held() && !bHandled)
				{
					Play(Biome, Min);
				}
				MinuteLine(Biome, Min);
			}

			void Play(const std::string& Biome, double Min)
			{
				// The Reawaken page: when the game suggests it, its two presses.
				if (RealSec >= NextReawakenLook)
				{
					NextReawakenLook = RealSec + 1.0;
					// Stage 2's levers (D49's T3): a player who stops Reawakening after N, or once a boss is beaten.
					const bool bStopped = (O.MaxReawakens >= 0 && P.ReawakenCount >= O.MaxReawakens)
						|| (!O.NoReawakenAfterBoss.empty() && Out.BossFirstMin.count(O.NoReawakenAfterBoss));
					if (!bStopped && Pc::CanReawaken(D, P) && Pc::IsReawakenSuggested(D, P))
					{
						Note(Format("Reawaken %lld at game minute %.1f in %s: +%.4g Stardust (requirement %.4g, ever granted %.4g)",
							static_cast<long long>(P.ReawakenCount + 1), Min, Biome.c_str(), Pc::PendingStardust(D, P),
							Pc::ReawakenRequirement(D, P), P.StardustGrantedEver));
						NoteBuild("before the Reawaken");
						if (Pc::RealmBeginReawaken(R, D, P))
						{
							++Out.Reawakens;
							Out.ReawakenMin.push_back(Min);
							EndRun(Min);
							// No ceremony (length 0): the spend step opens at once, as the HUD's no-ceremony branch does.
							CeremonyLeft = O.CeremonySec > 0.0 ? O.CeremonySec : -1.0;
							bSpendPending = O.CeremonySec <= 0.0;
						}
						return;
					}
				}
				// The Upgrades page: every affordable row, top to bottom, at the amount 1.
				if (RealSec >= NextBuy)
				{
					NextBuy = RealSec + 0.5;
					for (const std::string& Id : Pc::ShopRowOrder())
					{
						const Pc::PcShopRow Row = Pc::ShopRow(D, P, Id, 1);
						if (Row.Kind != Pc::PcShopRowKind::Hidden && Row.bEnabled)
						{
							Pc::RealmBuyShopRow(R, D, P, Id, 1);
							++Out.Bought;
						}
					}
				}
				// The Realms page: travel to the deepest biome open, when deeper.
				if (RealSec >= NextTravel)
				{
					NextTravel = RealSec + 2.0;
					int64_t Here = -1, Deepest = -1;
					for (int64_t I = 0; I < static_cast<int64_t>(D.Tiers.size()); ++I)
					{
						const Pc::PcRealmRow Row = Pc::RealmRow(D, P, I);
						Here = Row.Kind == Pc::PcRealmRowKind::Here ? I : Here;
						if (Row.bEnabled && (Row.Kind == Pc::PcRealmRowKind::Travel || Row.Kind == Pc::PcRealmRowKind::TravelBoss))
						{
							Deepest = I;
						}
					}
					if (Deepest > Here)
					{
						if (Pc::RealmRow(D, P, Deepest).bEnabled)
						{
							Pc::RealmTravel(R, D, P, Deepest);
						}
						++Out.Travels;
						return;
					}
				}
				// The Realms page's Summon: whenever the meter says the cat is strong enough.
				if (RealSec >= NextBait)
				{
					NextBait = RealSec + 2.0;
					if (Pc::BaitButton(R.Field, D, P).bEnabled
						&& (D.Code.BossSummonFree == 0 || Pc::BossStrength(R.Field, D, P).bStrongEnough))
					{
						Pc::RealmSummonBoss(R, D, P);
						++Out.Baits;
					}
				}
				if (RealSec >= NextClaim)
				{
					NextClaim = RealSec + 10.0;
					Pc::RealmClaimAll(R, D, P);
				}
			}

			void BossChanged(const std::string& Biome, double Min)
			{
				const Pc::PcField& F = R.Field;
				Note(Format("boss %s in %s at game minute %.1f%s", F.bBossUp ? "up" : "gone", Biome.c_str(), Min,
					F.bBossUp ? "" : Format(" (%.1f%% of its HP left when last seen)", 100.0 * LastBossHpLeft).c_str()));
				bBossWasUp = F.bBossUp;
				if (F.bBossUp)
				{
					const Pc::PcBoss* B = F.TierIndex >= 0 && F.TierIndex < static_cast<int64_t>(D.Tiers.size())
						? D.FindBoss(D.Tiers[static_cast<size_t>(F.TierIndex)].BossData) : nullptr;
					const Pc::PcBossStrength Meter = Pc::BossStrength(F, D, P);
					BossTierId = Biome;
					BossTotalHp = B ? B->TotalHp : 0.0;
					BossMeterHave = Meter.Have;
					BossMeterNeed = Meter.Need;
					LastFightSec = 0.0;
					LastBossHpLeft = BossHpLeft(F, D);
					++Out.BossFights;
					++FightsSoFar[Biome];
					NoteBuild("at the boss");
					return;
				}
				const bool bBeaten = !BossTierId.empty() && Pc::IsBossClearedThisCycle(P, BossTierId);
				const double Landed = BossTotalHp * (bBeaten ? 1.0 : 1.0 - LastBossHpLeft);
				const double Rate = LastFightSec > 0.0 ? Landed / LastFightSec : 0.0;
				if (bBeaten)
				{
					++Out.BossesBeaten;
					if (!Out.BossFirstMin.count(BossTierId))
					{
						Out.BossFirstMin[BossTierId] = Min;
						Out.BossFirstFightSec[BossTierId] = LastFightSec;
						Out.BossFightsToWin[BossTierId] = FightsSoFar[BossTierId];
					}
				}
				Note(Format("boss fight in %s: %s after %.1f s of the fight clock; landed %.4g of %.4g HP, %s a second; the meter said %.4g (needs %.4g), so %s of it landed",
					BossTierId.c_str(), bBeaten ? "beaten" : "left", LastFightSec, Landed, BossTotalHp,
					Rate > 0.0 ? Format("%.4g", Rate).c_str() : "- (no fight clock: it fell at once)", BossMeterHave, BossMeterNeed,
					Rate > 0.0 && BossMeterHave > 0.0 ? Format("%.1f%%", 100.0 * Rate / BossMeterHave).c_str() : "-"));
			}

			// A line a game minute, in the soak's form (no frame or memory fields: there is no frame), plus the bombs.
			void MinuteLine(const std::string& Biome, double Min)
			{
				const int32_t Minute = static_cast<int32_t>(Min);
				if (Minute == LastLoggedMinute || bDone)
				{
					return;
				}
				LastLoggedMinute = Minute;
				const Pc::PcField& F = R.Field;
				double HpSum = 0.0;
				for (const int32_t S : F.Live)
				{
					HpSum += F.MaxHp[static_cast<size_t>(S)];
				}
				const double MeanHp = F.Live.empty() ? 0.0 : HpSum / static_cast<double>(F.Live.size());
				const double Hit = Pc::PawStrikeDamage(D.Combat, F.Stats);
				const double Dps = Pc::PlayerDps(D.Combat, F.Stats)
					+ static_cast<double>(Pc::KittenCount(D, P)) * Pc::KittenDps(D.Combat, F.Stats);
				++MinutesSeen;
				// Stage 2: the first full minute in a biome (its first visit): how many paw hits its enemies take, and the
				// cat's damage a second then (D49: on arrival after the first boss, never a field that dies on sight).
				if (Minute > 0 && !Out.ArrivalHits.count(Biome) && Out.BiomeFirstMin.count(Biome)
					&& Min - Out.BiomeFirstMin[Biome] >= 1.0 && Hit > 0.0)
				{
					Out.ArrivalHits[Biome] = MeanHp / Hit;
					Out.ArrivalDps[Biome] = Dps;
					Out.ArrivalTtk[Biome] = Dps > 0.0 ? MeanHp / Dps : 0.0;
				}
				OneHitMinutes += !F.Live.empty() && Hit > 0.0 && MeanHp < Hit ? 1 : 0;
				SparseMinutes += F.LiveCount() < 60 ? 1 : 0;
				Note(Format("min %d biome=%s catnip=%.3g stardust=%.3g reawakens=%lld live=%lld kills=%lld wave=%lld hp=%.3g hits=%.3g aura=%.3g dps=%.4g boss=%s bombs=%lld bombkills=%lld",
					Minute, Biome.c_str(), P.Catnip, P.Stardust, static_cast<long long>(P.ReawakenCount), static_cast<long long>(F.LiveCount()),
					static_cast<long long>(P.LifetimeKills - KillsAtMinute), static_cast<long long>(P.CurrentWaveIndex), MeanHp,
					Hit > 0.0 ? MeanHp / Hit : 0.0, Pc::AuraDps(D.Combat, F.Stats), Dps,
					F.bBossUp ? Format("%.1f%%", 100.0 * BossHpLeft(F, D)).c_str() : "-",
					static_cast<long long>(Out.Bombs - BombsAtMinute), static_cast<long long>(Out.BombKills - BombKillsAtMinute)));
				KillsAtMinute = P.LifetimeKills;
				BombsAtMinute = Out.Bombs;
				BombKillsAtMinute = Out.BombKills;
			}

			// The world's tick: the realm's fixed steps at the game speed (UPawRealmSubsystem::AdvanceFrame).
			void WorldTurn()
			{
				if (Held() || bDone || !R.HasField()) // the game's Advance steps only a realm with a field
				{
					return;
				}
				Accumulator += (1.0 / O.FrameFps) * O.Speed;
				int32_t Steps = 0;
				while (Accumulator >= Pc::PcRealm::Step && Steps < 8)
				{
					Events.clear();
					Pc::RealmStep(R, D, P, Events);
					Accumulator -= Pc::PcRealm::Step;
					++Steps;
					++Out.Steps;
					for (const Pc::PcFieldEvent& E : Events)
					{
						if (E.Kind == Pc::PcFieldEventKind::Killed)
						{
							++Out.Kills;
							Out.BombKills += (E.Flags & Pc::FieldFlag::Bomb) ? 1 : 0;
						}
						else if (E.Kind == Pc::PcFieldEventKind::CatnipBomb)
						{
							++Out.Bombs;
						}
					}
				}
				if (Steps == 8 && Accumulator >= Pc::PcRealm::Step)
				{
					Accumulator = 0.0; // the spiral-of-death guard drops the rest (never at 5x and 60 frames a second)
				}
				R.EarnedAchievements.clear(); // nothing reads them here (the game keeps them: one entry an achievement at most)
			}

			// The HUD's Pump: a dealt hand opens the card pick; the ceremony advances unless the field is held; its end
			// opens the spend step once no menu is up.
			void HudTurn()
			{
				if (bDone)
				{
					return;
				}
				if (!P.Hand.empty() && !bPickOpen)
				{
					bPickOpen = true;
				}
				if (CeremonyLeft > 0.0 && !Held())
				{
					CeremonyLeft -= 1.0 / O.FrameFps;
					if (CeremonyLeft <= 0.0)
					{
						CeremonyLeft = -1.0;
						bSpendPending = true;
					}
				}
				if (bSpendPending && !bPickOpen && !bTreeOpen)
				{
					bSpendPending = false;
					bTreeOpen = true;
					TreeLast = Pc::CheapestAffordableBranch(D, P); // the spend step's focus: the cheapest node for sale
				}
			}

			// A run ends (a Reawaken, or the game's end): its record, and the next one starts here.
			void EndRun(double Min)
			{
				ThisRun.EndMin = Min;
				ThisRun.SuggestedMin = SuggestedSince >= 0.0 ? Min - SuggestedSince : 0.0;
				Out.Runs.push_back(ThisRun);
				ThisRun = PcSimResult::Run();
				ThisRun.StartMin = Min;
				SuggestedSince = -1.0;
			}

			void Finish(bool bWon, const std::string& Why)
			{
				if (bDone)
				{
					return;
				}
				bDone = true;
				Out.bWon = bWon;
				Out.GameMin = GameMin();
				EndRun(GameMin());
				NoteBuild("at the end");
				Note(Format("%s after %.1f game minutes, victory at %.1f game minutes; %lld Reawakens, %lld travels",
					bWon ? "won" : "stopped", GameMin(), P.FinalBossSeconds / 60.0, static_cast<long long>(P.ReawakenCount),
					static_cast<long long>(R.Travels)));
				Note(Format("presses: %lld upgrade rows, %lld cards, %lld jobs, %lld travels, %lld baits, %lld Reawakens, %lld tree nodes, %lld tree leaves, %lld refused; %.4g Stardust unspent",
					static_cast<long long>(Out.Bought), static_cast<long long>(Out.Cards), static_cast<long long>(Out.Jobs),
					static_cast<long long>(Out.Travels), static_cast<long long>(Out.Baits), static_cast<long long>(Out.Reawakens),
					static_cast<long long>(Out.TreeBuys), static_cast<long long>(Out.TreeLeaves), static_cast<long long>(Out.TreeRefused),
					P.Stardust));
				Note(Format("one-hit minutes %d of %d; minutes with fewer than 60 alive %d", OneHitMinutes, MinutesSeen, SparseMinutes));
				Note(Format("kills %lld, Catnip bombs %lld, kills by a bomb's blast %lld (%.1f%%)", static_cast<long long>(Out.Kills),
					static_cast<long long>(Out.Bombs), static_cast<long long>(Out.BombKills),
					Out.Kills > 0 ? 100.0 * static_cast<double>(Out.BombKills) / static_cast<double>(Out.Kills) : 0.0));
				Note(bWon ? std::string("PASS") : "FAIL " + Why);
			}
		};
	}

	PcSimResult RunSoakBot(const Pc::PcGameData& D, const PcSimOptions& O)
	{
		PcSimResult Out;
		const auto T0 = std::chrono::steady_clock::now();
		SoakBot Bot(D, O, Out);
		Bot.Start();
		while (!Bot.bDone)
		{
			Bot.BotTurn();
			Bot.WorldTurn();
			Bot.HudTurn();
		}
		Out.Reawakens = Bot.P.ReawakenCount;
		Out.WallSec = std::chrono::duration<double>(std::chrono::steady_clock::now() - T0).count();
		return Out;
	}

	std::string ResultJson(const PcSimResult& R, uint64_t Seed)
	{
		// Ids are the data's (lower case, no quotes or backslashes), so no escaping is needed.
		auto Num = [](double V) { return Format("%.6g", V); };
		auto MapOf = [&Num](const auto& M)
		{
			std::string S = "{";
			for (const auto& [K, V] : M)
			{
				S += (S.size() > 1 ? ", \"" : "\"") + K + "\": " + Num(static_cast<double>(V));
			}
			return S + "}";
		};
		std::string S = "{";
		S += "\"seed\": " + std::to_string(Seed);
		S += ", \"won\": " + std::string(R.bWon ? "true" : "false");
		S += ", \"game_min\": " + Num(R.GameMin);
		S += ", \"reawakens\": " + std::to_string(R.Reawakens);
		S += ", \"steps\": " + std::to_string(R.Steps);
		S += ", \"wall_sec\": " + Num(R.WallSec);
		S += ", \"kills\": " + std::to_string(R.Kills) + ", \"bombs\": " + std::to_string(R.Bombs);
		S += ", \"bomb_kills\": " + std::to_string(R.BombKills);
		S += ", \"cards\": " + std::to_string(R.Cards) + ", \"tree_buys\": " + std::to_string(R.TreeBuys);
		S += ", \"boss_fights\": " + std::to_string(R.BossFights);
		S += ", \"reawaken_min\": [";
		for (size_t I = 0; I < R.ReawakenMin.size(); ++I)
		{
			S += (I ? ", " : "") + Num(R.ReawakenMin[I]);
		}
		S += "]";
		S += ", \"biome_first_min\": " + MapOf(R.BiomeFirstMin);
		S += ", \"biome_open_min\": " + MapOf(R.BiomeOpenMin);
		S += ", \"boss_first_min\": " + MapOf(R.BossFirstMin);
		S += ", \"boss_first_fight_sec\": " + MapOf(R.BossFirstFightSec);
		S += ", \"boss_fights_to_win\": " + MapOf(R.BossFightsToWin);
		S += ", \"arrival_hits\": " + MapOf(R.ArrivalHits);
		S += ", \"arrival_dps\": " + MapOf(R.ArrivalDps);
		S += ", \"arrival_ttk\": " + MapOf(R.ArrivalTtk);
		S += ", \"runs\": [";
		for (size_t I = 0; I < R.Runs.size(); ++I)
		{
			const PcSimResult::Run& Run = R.Runs[I];
			S += (I ? ", " : "") + Format("{\"start\": %.6g, \"end\": %.6g, \"deepest\": %lld, \"suggested_min\": %.6g}",
				Run.StartMin, Run.EndMin, static_cast<long long>(Run.Deepest), Run.SuggestedMin);
		}
		return S + "]}";
	}
}

#endif
