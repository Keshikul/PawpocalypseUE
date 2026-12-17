// The packaged-build frame gate (docs/09 L5, docs/11 phase 2 exit): `paw.Bench [seconds]`, development builds only.
//
// Fills the running realm to the live cap (the flood: Infestation held at 1000, 20 kittens), lets the cat hunt the nearest
// mouse, and measures for N seconds (20 by default): the real frame, the game thread, the render thread, the GPU, the draw
// calls, and the view's own steps + draw. It checks the cooked L_Realm draws what is live (every body, its shadow, the floor,
// the four materials loaded), takes a screenshot halfway, writes Saved/PawBench/report.txt, logs PAW_BENCH lines, and quits.
// Exit verdict in the log: "PAW_BENCH PASS" or "PAW_BENCH FAIL <reasons>".
//
// `paw.Bench <seconds> background` measures the game as it runs behind another window (Q10's background cap, the settings
// subsystem's, as the focus event sets it); without it the cap is off, so a bench whose window opened behind another one
// still measures the real frame.
// Waits for a running realm, so it can be given on the command line before the map has loaded:
//   Pawpocalypse.exe /Game/Pawpocalypse/Maps/L_Realm -windowed -ResX=1280 -ResY=800 -ExecCmds="r.VSync 0,t.MaxFPS 0,paw.Bench 20"
//
// Budgets (docs/04 §9): the game thread under 4 ms at peak on the dev PC (judged at p99), under 50 draw calls for the field.
// The GPU is reported, not judged (the Deck-class budget is phase 8's, on a limited GPU).

#include "Containers/Ticker.h"
#include "Dev/PawPerf.h"
#include "Core/PawGameSubsystem.h"
#include "Core/PawLog.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PcCheats.h"
#include "PcData.h"
#include "PcField.h"
#include "PcProgress.h"
#include "RHIStats.h"
#include "Realm/PawRealmSubsystem.h"
#include "Realm/PawRealmView.h"
#include "Render/PawSpriteAtlas.h"
#include "Render/PawSpriteRenderer.h"
#include "Save/PawSettingsSubsystem.h"
#include "RenderCore.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING

namespace
{
	constexpr double GameThreadBudgetMs = 4.0; // docs/04 §9, at peak on the dev PC
	constexpr double DrawCallBudget = 50.0;    // docs/04 §9, the field at peak
	constexpr double WarmupLimitSec = 30.0;    // the field must fill by then

	double Mean(const TArray<double>& V)
	{
		double S = 0.0;
		for (const double X : V)
		{
			S += X;
		}
		return V.Num() ? S / V.Num() : 0.0;
	}

	double Percentile(TArray<double> V, double Q)
	{
		if (V.Num() == 0)
		{
			return 0.0;
		}
		V.Sort();
		return V[FMath::Clamp(static_cast<int32>(FMath::CeilToDouble(Q * V.Num())) - 1, 0, V.Num() - 1)];
	}

	struct FBench
	{
		double Seconds = 20.0;
		bool bBackground = false; // measure behind another window (the background cap on)
		bool bLate = false;       // the end of a game: the field dies and is spawned again every step
		int64 KillsAtStart = -1, KillsNow = 0;
		TArray<double> EventsPerFrame;
		TMap<FString, TArray<double>> PerfMs; // Dev/PawPerf.h: the game thread's named parts, a frame each
		double Warmup = 0.0, Measured = 0.0;
		bool bMeasuring = false, bShot = false, bDone = false;
		// The worst measured frame, and when: seconds into the measure, and the frames since the screenshot was asked for
		// (-1 before it). Its cause: the bench's own screenshot (a frame or two after the ask), or the game.
		double WorstMs = 0.0, WorstAt = 0.0;
		int32 FramesSinceShot = -1, WorstSinceShot = -1;
		int32 QuitIn = -1;
		int64 MinLive = MAX_int64, DrawMismatches = 0, ShadowMismatches = 0, FloorMismatches = 0;
		int64 HeldFrames = 0; // measured frames the field was held (a screen up): a held field measures nothing
		TArray<double> FrameMs, GameMs, RenderMs, GpuMs, DrawCalls, StepsMs, DrawMs;
		FTSTicker::FDelegateHandle Handle;

		static UWorld* GameWorld()
		{
			return GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		}

		bool Tick(float DeltaSeconds)
		{
			if (QuitIn >= 0)
			{
				if (QuitIn-- == 0)
				{
					FPlatformMisc::RequestExit(false, TEXT("paw.Bench"));
				}
				return true;
			}
			UWorld* World = GameWorld();
			UPawRealmSubsystem* Realm = World ? World->GetSubsystem<UPawRealmSubsystem>() : nullptr;
			UPawGameSubsystem* Game = Realm ? Realm->GetGame() : nullptr;
			APawRealmView* View = nullptr;
			if (World)
			{
				for (TActorIterator<APawRealmView> It(World); It; ++It)
				{
					View = *It;
					break;
				}
			}
			if (!Realm || !Game || !View || !Realm->IsRunning())
			{
				return true; // the map is still loading
			}
			const Pc::PcGameData& D = Game->Data();
			Pc::PcProgress& P = Game->Progress();
			const Pc::PcField& F = Realm->GetSim().Field;
			if (Warmup == 0.0)
			{
				// The debug overlay is not the game: off while the bench measures (review CR7: on in every Development build, it
				// was inside the numbers and the draw calls this gate judges; 2026-11-10: one draw call of them).
				if (IConsoleVariable* Overlay = IConsoleManager::Get().FindConsoleVariable(TEXT("paw.DebugHud")))
				{
					Overlay->Set(0, ECVF_SetByCode);
				}
				// Q10's background cap: off (the frame as played), or on as the focus event would set it (`background`).
				if (UPawSettingsSubsystem* Settings = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UPawSettingsSubsystem>() : nullptr)
				{
					if (bBackground)
					{
						Settings->NoteActivationForTest(false);
					}
					else if (IConsoleVariable* Background = IConsoleManager::Get().FindConsoleVariable(TEXT("paw.BackgroundFps")))
					{
						Background->Set(0, ECVF_SetByCode);
						Settings->RefreshBackgroundCap();
					}
				}
				View->bSampleInput = false; // the bench drives the cat
				P.UpgradeLevels["kitten_count"] = 20;
				P.UpgradeLevels["paw_damage"] = 30;
				if (bLate)
				{
					// `paw.Bench <s> late` (2026-12-14, the soak of that day): the end of a game, where the whole field dies and
					// is spawned again every step: every shop line at 40, Spawn Rate 54, the tree full, the eleventh biome.
					Pc::CheatUnlockAllStages(D, P);
					Pc::CheatUnlockAllTiers(D, P);
					for (const Pc::PcUpgrade& U : D.Upgrades)
					{
						P.UpgradeLevels[U.Id] = 40;
					}
					P.UpgradeLevels["spawn_rate"] = 54; // its MAX since 2026-12-14 (x100)
					P.UpgradeLevels["paw_damage"] = 60;
					P.UpgradeLevels["kitten_power"] = 60;
					for (const Pc::PcSkillBranch& B : D.Branches)
					{
						if (B.Id.rfind("job_", 0) != 0)
						{
							P.BranchLevels[B.Id] = static_cast<int64>(B.LevelCosts.size());
						}
					}
					Realm->Travel(FMath::Min(10, static_cast<int32>(D.Tiers.size()) - 1));
				}
				// Level-ups deal card hands, and a hand on screen holds the field (the card pick, phase 3): Auto-Card takes
				// each at once, as a player with the node and the switch on has it, so the field never stops.
				P.BranchLevels["auto_card"] = FMath::Max<int64>(P.BranchLevels["auto_card"], 1);
				Realm->SetAutoPick(true);
				Realm->OnProgressChanged(true);
				UE_LOG(LogPaw, Display, TEXT("PAW_BENCH started: %s, %.0f s after the field fills"), *GRHIAdapterName, Seconds);
			}
			if (!bLate)
			{
				P.InfestationBonus = 1000.0; // held: it decays between kills
			}

			// The cat on the nearest mouse (the soak's hunter): the paw strikes, kills come, effects follow.
			double TX = F.CatX, TY = F.CatY, Best = 1e30;
			for (const int32 S : F.Live)
			{
				const size_t I = static_cast<size_t>(S);
				const double Dist = (F.X[I] - F.CatX) * (F.X[I] - F.CatX) + (F.Y[I] - F.CatY) * (F.Y[I] - F.CatY);
				if (Dist < Best)
				{
					Best = Dist;
					TX = F.X[I];
					TY = F.Y[I];
				}
			}
			Realm->SetCat(TX, TY);

			if (!bMeasuring)
			{
				Warmup += DeltaSeconds;
				if ((bLate && Warmup > 8.0) || (!bLate && F.LiveCount() >= D.Code.MaxLiveEnemies - 5) || Warmup > WarmupLimitSec)
				{
					bMeasuring = true;
					UE_LOG(LogPaw, Display, TEXT("PAW_BENCH measuring from %lld mice after %.1f s"), F.LiveCount(), Warmup);
				}
				return true;
			}

			// The previous frame's numbers (the engine's thread and GPU times trail by a frame).
			FrameMs.Add(DeltaSeconds * 1000.0);
			GameMs.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
			RenderMs.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
			GpuMs.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
			DrawCalls.Add(GNumDrawCallsRHI[0]);
			StepsMs.Add(Realm->GetSim().LastStepsMs);
			DrawMs.Add(View->LastDrawMs());
			EventsPerFrame.Add(static_cast<double>(Realm->GetSim().FrameEvents.size()));
			for (PawPerf::FSlot& S : PawPerf::Slots())
			{
				PerfMs.FindOrAdd(S.Name).Add(S.Ms);
				S.Ms = 0.0;
				S.Calls = 0;
			}
			KillsNow = P.LifetimeKills;
			if (KillsAtStart < 0)
			{
				KillsAtStart = KillsNow;
			}
			MinLive = FMath::Min<int64>(MinLive, F.LiveCount());
			HeldFrames += Realm->IsPaused() ? 1 : 0;

			// What is drawn is what is live (the view drew this frame's field before this ticker ran).
			const UPawSpriteRenderer* R = View->GetRenderer();
			const int32 Bodies = static_cast<int32>(F.LiveCount() + F.AwakeKittens() + static_cast<int64>(F.Adds.size())) + (F.bBossUp ? 1 : 0) + 1
				+ View->LiveCorpses(); // the dead still turning over (D42, 2026-12-01)
			// A rigged mouse (R5) is drawn as its layers: its body layer is its one body, its wings and legs are beside it.
			int32 Limbs = 0;
			const UPawSpriteAtlas* At = R ? R->GetAtlas() : nullptr;
			for (const FPawSprite& S : R ? R->LastSprites(EPawLayer::Bodies) : TArray<FPawSprite>())
			{
				Limbs += At && At->Cells.IsValidIndex(S.Cell) && !At->Cell(S.Cell).RigOf.IsEmpty() && At->Cell(S.Cell).RigOrder != 0 ? 1 : 0;
			}
			DrawMismatches += R && R->DrawnCount(EPawLayer::Bodies) - Limbs == Bodies ? 0 : 1;
			// A shadow under each that stands: not the boss, not its adds (boss.tscn, boss_add.gd).
			ShadowMismatches += R && R->DrawnCount(EPawLayer::Shadows) == static_cast<int32>(F.LiveCount() + F.AwakeKittens()) + 1 ? 0 : 1;
			FloorMismatches += R && R->DrawnCount(EPawLayer::Floor) == 1 ? 0 : 1;

			if (DeltaSeconds * 1000.0 > WorstMs)
			{
				WorstMs = DeltaSeconds * 1000.0;
				WorstAt = Measured;
				WorstSinceShot = FramesSinceShot;
			}
			FramesSinceShot += FramesSinceShot >= 0 ? 1 : 0;
			Measured += DeltaSeconds;
			if (!bShot && Measured > Seconds * 0.5)
			{
				bShot = true;
				FramesSinceShot = 0;
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("PawBench/bench.png"), true, false);
			}
			if (Measured >= Seconds)
			{
				Report(*View, F, D);
				QuitIn = 30; // let the screenshot land
			}
			return true;
		}

		void Report(const APawRealmView& View, const Pc::PcField& F, const Pc::PcGameData& D)
		{
			TArray<FString> Fail;
			if (GameMs.Num() == 0)
			{
				Fail.Add(TEXT("nothing measured"));
			}
			if (!bLate && MinLive < D.Code.MaxLiveEnemies - 40)
			{
				Fail.Add(FString::Printf(TEXT("the field was not full (min %lld mice)"), MinLive));
			}
			if (!bLate && (DrawMismatches || ShadowMismatches || FloorMismatches))
			{
				Fail.Add(FString::Printf(TEXT("drawn != live on %lld body / %lld shadow / %lld floor frames"), DrawMismatches, ShadowMismatches, FloorMismatches));
			}
			if (!View.FlatMaterial || !View.SoftMaterial || !View.DiscMaterial || !View.RingMaterial || !View.QuadMesh)
			{
				Fail.Add(TEXT("a field material or the quad did not cook"));
			}
			if (!View.GetRenderer() || !View.GetRenderer()->HasSprites())
			{
				Fail.Add(TEXT("the field atlas or a sprite material did not cook: the creatures were not drawn"));
			}
			const double GameP99 = Percentile(GameMs, 0.99);
			if (GameP99 >= GameThreadBudgetMs)
			{
				Fail.Add(FString::Printf(TEXT("game thread p99 %.3f ms >= %.1f ms"), GameP99, GameThreadBudgetMs));
			}
			if (HeldFrames * 100 > static_cast<int64>(GameMs.Num()))
			{
				Fail.Add(FString::Printf(TEXT("the field was held on %lld of %d frames (a screen up): nothing was measured"), HeldFrames, GameMs.Num()));
			}
			if (Mean(DrawCalls) >= DrawCallBudget)
			{
				Fail.Add(FString::Printf(TEXT("%.1f draw calls >= %.0f"), Mean(DrawCalls), DrawCallBudget));
			}
			const FIntPoint Size = GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport ? GEngine->GameViewport->Viewport->GetSizeXY() : FIntPoint::ZeroValue;
			auto Line = [](const TCHAR* Name, const TArray<double>& V)
			{
				return FString::Printf(TEXT("%-20s avg %8.3f  p99 %8.3f  max %8.3f"), Name, Mean(V), Percentile(V, 0.99), Percentile(V, 1.0));
			};
			TArray<FString> Out;
			Out.Add(FString::Printf(TEXT("viewport=%dx%d frames=%d adapter=%s mice(min)=%lld kittens=%lld held=%lld"), Size.X, Size.Y, FrameMs.Num(), *GRHIAdapterName, MinLive, F.AwakeKittens(), HeldFrames));
			// The overlay's state (CR7), and the body pool against what the last frame drew (review CR18: the pool grows to the
			// largest frame ever drawn and every frame uploads all of it, parked instances too).
			const IConsoleVariable* Overlay = IConsoleManager::Get().FindConsoleVariable(TEXT("paw.DebugHud"));
			const UPawSpriteRenderer* Sprites = View.GetRenderer();
			Out.Add(FString::Printf(TEXT("debughud=%d pool(bodies)=%d drawn(bodies)=%d"), Overlay ? Overlay->GetInt() : -1,
				Sprites ? Sprites->PoolSize(EPawLayer::Bodies) : -1, Sprites ? Sprites->DrawnCount(EPawLayer::Bodies) : -1));
			Out.Add(FString::Printf(TEXT("worst frame %.1f ms at %.2f s of the measure, %s"), WorstMs, WorstAt,
				WorstSinceShot < 0 ? TEXT("before the screenshot") : *FString::Printf(TEXT("%d frame(s) after the screenshot was asked for"), WorstSinceShot)));
			// Q10's background cap as the run had it (the `background` run: on, and what t.MaxFPS was set to).
			{
				UWorld* W = GameWorld();
				const UPawSettingsSubsystem* Settings = W && W->GetGameInstance() ? W->GetGameInstance()->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
				const IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
				Out.Add(FString::Printf(TEXT("background=%d cap=%lld to_engine=%d t.MaxFPS=%.0f"),
					Settings && Settings->GetVideoApplied().bBackground ? 1 : 0, Settings ? Settings->GetVideoApplied().BackgroundCap : -1,
					Settings && Settings->GetVideoApplied().bBackgroundToEngine ? 1 : 0, MaxFps ? MaxFps->GetFloat() : -1.0f));
			}
			// The effects bands' last frame: triangles drawn, and the sections made so far (review CR5: a busy band is made
			// again every frame; the size of what that costs).
			Out.Add(FString::Printf(TEXT("fx(tris) ground=%d under=%d over=%d rebuilds=%d"),
				Sprites ? Sprites->FxTriangles(EPawFxBand::Ground) : -1, Sprites ? Sprites->FxTriangles(EPawFxBand::Under) : -1,
				Sprites ? Sprites->FxTriangles(EPawFxBand::Over) : -1, Sprites ? Sprites->FxSectionRebuilds() : -1));
			Out.Add(Line(TEXT("frame_ms"), FrameMs));
			Out.Add(Line(TEXT("game_ms"), GameMs));
			Out.Add(Line(TEXT("render_ms"), RenderMs));
			Out.Add(Line(TEXT("gpu_ms"), GpuMs));
			Out.Add(Line(TEXT("steps_ms"), StepsMs));
			Out.Add(Line(TEXT("draw_ms"), DrawMs));
			Out.Add(Line(TEXT("draws"), DrawCalls));
			Out.Add(Line(TEXT("events"), EventsPerFrame));
			for (const TPair<FString, TArray<double>>& S : PerfMs)
			{
				Out.Add(Line(*(TEXT("  ") + S.Key), S.Value));
			}
			Out.Add(FString::Printf(TEXT("mode=%s kills_per_s=%.0f"), bLate ? TEXT("late") : TEXT("flood"),
				Measured > 0.0 ? static_cast<double>(KillsNow - KillsAtStart) / Measured : 0.0));
			Out.Add(Fail.Num() ? TEXT("FAIL ") + FString::Join(Fail, TEXT("; ")) : FString(TEXT("PASS")));
			FFileHelper::SaveStringArrayToFile(Out, *(FPaths::ProjectSavedDir() / TEXT("PawBench/report.txt")));
			for (const FString& L : Out)
			{
				UE_LOG(LogPaw, Display, TEXT("PAW_BENCH %s"), *L);
			}
			bDone = true;
		}
	};

	TUniquePtr<FBench> GBench;

	FAutoConsoleCommand BenchCommand(TEXT("paw.Bench"),
		TEXT("Fill the realm to the live cap, measure N seconds (default 20), check the drawing, report to Saved/PawBench, quit."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (GBench)
			{
				UE_LOG(LogPaw, Warning, TEXT("paw.Bench: already running"));
				return;
			}
			GBench = MakeUnique<FBench>();
			GBench->Seconds = Args.Num() > 0 ? FMath::Max(1.0, FCString::Atod(*Args[0])) : 20.0;
			GBench->bBackground = Args.Num() > 1 && Args[1] == TEXT("background");
			GBench->bLate = Args.Num() > 1 && Args[1] == TEXT("late");
			GBench->Handle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float Dt) { return GBench->Tick(Dt); }));
		}));
}

#endif
