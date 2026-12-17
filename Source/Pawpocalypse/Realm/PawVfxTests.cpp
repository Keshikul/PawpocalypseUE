// Pawpocalypse.Realm.Vfx.*: the effects (phase 6 slice 3). Which effects each moment of the field makes, as tier_controller.gd
// and player.gd make them; the effects setting; the rate limits; the boss's delayed rings; the draw calls' tessellation; the
// depth bands staying where the camera sees them.

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/PawGameSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "PcData.h"
#include "PcField.h"
#include "Realm/PawFieldLook.h"
#include "Realm/PawFxLook.h"
#include "Realm/PawRealmSim.h"
#include "Realm/PawVfx.h"
#include "Render/PawFxCanvas.h"
#include "Render/PawSpriteRenderer.h"

namespace
{
	// The paw's base reach as the data has it (62 px until the playtest of 2026-12-13, 93 since: note 1, D44). The strike's
	// arc is drawn in proportion to it, so a test swipe at the base reach uses the data's, never a number of its own.
	double BasePawReachOf(const FPawVfx::FContext& C)
	{
		return C.D ? C.D->Combat.BasePawReach : 0.0;
	}

	using EKind = FPawVfx::EKind;

	struct FVfxWorld
	{
		UGameInstance* GI = nullptr;
		UWorld* World = nullptr;
		UPawGameSubsystem* Game = nullptr;
		FPawRealmSim Sim;

		bool Open(FAutomationTestBase& T)
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->InitializeStandalone();
			World = GI->GetWorld();
			Game = GI->GetSubsystem<UPawGameSubsystem>();
			if (!T.TestTrue(TEXT("the game data"), Game && Game->IsDataReady()))
			{
				return false;
			}
			Game->NewGame();
			Sim.Start(Game->Data(), Game->Progress());
			return true;
		}
		void Close()
		{
			if (GI)
			{
				GI->Shutdown();
			}
			if (World)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
			}
		}
		FPawVfx::FContext Context(double Budget = 1.0, double Dt = 0.0)
		{
			FPawVfx::FContext C;
			C.D = &Game->Data();
			C.P = &Game->Progress();
			C.Sim = &Sim;
			C.Cat = FVector2D(900.0, 500.0);
			C.Budget = Budget;
			C.Dt = Dt;
			return C;
		}
		// One frame of these events.
		void Events(FPawVfx& V, std::initializer_list<Pc::PcFieldEvent> List, double Budget = 1.0)
		{
			Sim.FrameEvents.assign(List.begin(), List.end());
			V.OnFrameEvents(Context(Budget));
			Sim.FrameEvents.clear();
		}
	};

	Pc::PcFieldEvent Event(Pc::PcFieldEventKind Kind, uint32 Flags = 0, double Value = 0.0)
	{
		Pc::PcFieldEvent E;
		E.Kind = Kind;
		E.X = 900.0;
		E.Y = 500.0;
		E.ToX = 1000.0;
		E.ToY = 480.0;
		E.Value = Value;
		E.Flags = Flags;
		return E;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawVfxMappingTest, "Pawpocalypse.Realm.Vfx.Mapping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawVfxMappingTest::RunTest(const FString& Parameters)
{
	FVfxWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	using K = Pc::PcFieldEventKind;
	namespace Flag = Pc::FieldFlag;
	{
		// A Pounce: a burst and the slam, the slam's dust; a Reflex pounce is quiet: no dust.
		FPawVfx V;
		W.Events(V, { Event(K::Pounce, 0, 160.0) });
		TestEqual(TEXT("pounce: one burst"), V.LiveOf(EKind::Burst), 1);
		TestEqual(TEXT("pounce: the slam"), V.LiveOf(EKind::Slam), 1);
		TestEqual(TEXT("pounce: the slam's dust"), V.LiveOf(EKind::Shards), 1);
		FPawVfx Q;
		W.Events(Q, { Event(K::Pounce, Flag::Auto, 160.0) });
		TestEqual(TEXT("a Reflex pounce raises no dust"), Q.LiveOf(EKind::Shards), 0);
		TestEqual(TEXT("a Reflex pounce still slams"), Q.LiveOf(EKind::Slam), 1);
	}
	{
		// A strike: the swipe; Riddle arming: its red burst; Execute's threshold: red shards and a burst.
		FPawVfx V;
		W.Events(V, { Event(K::Strike) });
		TestEqual(TEXT("a strike swipes"), V.LiveOf(EKind::Swipe), 1);
		TestEqual(TEXT("a plain strike makes nothing else"), V.Live(), 1);
		W.Events(V, { Event(K::Strike, Flag::Crit | Flag::Riddle) });
		TestEqual(TEXT("Riddle armed: a burst"), V.LiveOf(EKind::Burst), 1);
		W.Events(V, { Event(K::Strike, Flag::Threshold | Flag::Execute) });
		TestEqual(TEXT("the threshold: shards"), V.LiveOf(EKind::Shards), 1);
		TestEqual(TEXT("the threshold: a second burst"), V.LiveOf(EKind::Burst), 2);
		W.Events(V, { Event(K::Strike, Flag::Execute) });
		TestEqual(TEXT("Riddle's spend (Execute without the threshold) adds no shards"), V.LiveOf(EKind::Shards), 1);
	}
	{
		// A golden kill: two bursts and the gold shards, then the kill's pop; a plain kill: the pop alone.
		FPawVfx V;
		W.Events(V, { Event(K::Killed, Flag::Golden) });
		TestEqual(TEXT("golden kill: three rings"), V.LiveOf(EKind::Burst), 3);
		TestEqual(TEXT("golden kill: the gold spray"), V.LiveOf(EKind::Shards), 1);
		FPawVfx P;
		W.Events(P, { Event(K::Killed) });
		TestEqual(TEXT("a kill pops"), P.Live(), 1);
		// The bonus pops are rate-limited per kind (70 ms): two bounties in one frame, one spray.
		FPawVfx B;
		W.Events(B, { Event(K::Killed, Flag::Bounty), Event(K::Killed, Flag::Bounty), Event(K::Killed, Flag::Toyed) });
		TestEqual(TEXT("bounty and toyed: one spray each, the second bounty held back"), B.LiveOf(EKind::Shards), 2);
	}
	{
		// Overkill's splash beams: three a frame at most.
		FPawVfx V;
		W.Events(V, { Event(K::Splash), Event(K::Splash), Event(K::Splash), Event(K::Splash), Event(K::Splash) });
		TestEqual(TEXT("three splash beams a frame"), V.LiveOf(EKind::Beam), 3);
		W.Events(V, { Event(K::Splash) });
		TestEqual(TEXT("the next frame has its own three"), V.LiveOf(EKind::Beam), 4);
	}
	{
		// The boss: its death rings come 0.12 s apart.
		FPawVfx V;
		W.Events(V, { Event(K::BossDefeated) });
		TestEqual(TEXT("no ring on the kill's frame"), V.Live(), 0);
		V.Tick(W.Context(1.0, 0.01));
		TestEqual(TEXT("the first ring at once"), V.LiveOf(EKind::Burst), 1);
		V.Tick(W.Context(1.0, 0.25));
		TestEqual(TEXT("all three by a quarter second"), V.LiveOf(EKind::Burst), 3);
		W.Events(V, { Event(K::BossWindow), Event(K::BossPhase), Event(K::AddSpawned), Event(K::AddIntercepted) });
		TestEqual(TEXT("window, phase, add, intercept: a ring each"), V.LiveOf(EKind::Burst), 7);
	}
	{
		// The giblets, the catnip bomb, the Prism, the aura's pulse, Hammerfall.
		FPawVfx V;
		W.Events(V, { Event(K::KittenBlast, 0, 150.0), Event(K::KittenBlast, 0, 150.0) });
		TestEqual(TEXT("giblets: a burst each"), V.LiveOf(EKind::Burst), 2);
		TestEqual(TEXT("giblets: the gore once (60 ms apart)"), V.LiveOf(EKind::Shards), 2);
		FPawVfx M;
		W.Events(M, { Event(K::CatnipBomb, 0, 240.0), Event(K::PrismBurst, 0, 300.0), Event(K::AuraPulse, 0, 250.0), Event(K::Cleave) });
		TestEqual(TEXT("the prism: a burst"), M.LiveOf(EKind::Burst), 1);
		TestEqual(TEXT("the aura's pulse: its shock ring (playtest 2026-11-26, note 32)"), M.LiveOf(EKind::Shock), 1);
		TestEqual(TEXT("the bomb: its leaf burst (B2, 2026-12-17)"), M.LiveOf(EKind::CatnipBomb), 1);
		TestEqual(TEXT("the bomb: no spray of shards (its leaves are its own)"), M.LiveOf(EKind::Shards), 0);
		TestEqual(TEXT("Hammerfall's beam"), M.LiveOf(EKind::Beam), 1);
	}
	{
		// Effects off: nothing at all (every spawn checks the budget); low: the shards thinned.
		FPawVfx V;
		W.Events(V, { Event(K::Pounce, 0, 160.0), Event(K::Strike, Flag::Threshold), Event(K::Killed, Flag::Golden) }, 0.0);
		TestEqual(TEXT("effects off: none"), V.Live(), 0);
		TestEqual(TEXT("effects off: none counted"), static_cast<int64>(V.Spawned()), static_cast<int64>(0));
	}
	{
		// Lifetimes: a burst is gone after its duration, a swipe after PawFxLook::StrikeSec (0.30 s since 2026-12-01; 0.24 before).
		FPawVfx V;
		const FPawVfx::FContext C = W.Context();
		V.Burst(C, FVector2D(100.0, 100.0), FLinearColor::White, 50.0, 0.35);
		V.Swipe(C, FVector2D(0.0, 0.0), FVector2D(10.0, 0.0), BasePawReachOf(C), false, false);
		V.Tick(W.Context(1.0, 0.27));
		TestEqual(TEXT("both alive at 0.27 s"), V.Live(), 2);
		V.Tick(W.Context(1.0, 0.04));
		TestEqual(TEXT("the swipe gone at 0.31 s"), V.LiveOf(EKind::Swipe), 0);
		TestEqual(TEXT("the burst still there"), V.LiveOf(EKind::Burst), 1);
		V.Tick(W.Context(1.0, 0.05));
		TestEqual(TEXT("the burst gone at 0.36 s"), V.Live(), 0);
		// A held field freezes them (a paused tree runs no tween).
		V.Burst(C, FVector2D(100.0, 100.0), FLinearColor::White, 50.0, 0.35);
		V.Tick(W.Context(1.0, 0.0));
		V.Tick(W.Context(1.0, 0.0));
		TestEqual(TEXT("paused: still there"), V.Live(), 1);
	}
	{
		// The poop zone shows for its duration (PoopDropped carries it in ToX).
		FPawVfx V;
		Pc::PcFieldEvent Poop = Event(K::PoopDropped, 0, 120.0);
		Poop.ToX = 3.0;
		W.Events(V, { Poop });
		TestTrue(TEXT("the poop shows"), V.IsPoopShowing());
		V.Tick(W.Context(1.0, 0.1)); // its ring grows out from nothing (2026-12-05)
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		TestTrue(TEXT("the poop draws under the creatures"), !U.IsEmpty());
		V.Tick(W.Context(1.0, 3.0));
		TestFalse(TEXT("gone after its duration"), V.IsPoopShowing());
	}
	{
		// Rainbow Poop (designer, 2026-12-05): the swirl drops behind the unicorn (its drawing faces left, so behind is +X
		// unless the cat is turned), over the creatures; the ring on the ground is the six rainbow colours.
		for (const bool bFlip : { false, true })
		{
			FPawVfx V;
			Pc::PcFieldEvent Poop = Event(K::PoopDropped, 0, 250.0);
			Poop.ToX = 3.0;
			W.Sim.FrameEvents.assign({ Poop });
			FPawVfx::FContext C = W.Context();
			C.bCatFlip = bFlip;
			V.OnFrameEvents(C);
			W.Sim.FrameEvents.clear();
			V.Tick(W.Context(1.0, 1.0)); // landed and settled
			FPawFxCanvas G, U, O;
			V.Draw(W.Context(), G, U, O);
			if (!TestTrue(TEXT("the swirl draws over the creatures"), O.Verts.Num() > 0))
			{
				continue;
			}
			double SumX = 0.0, SumY = 0.0;
			for (const FVector& P : O.Verts)
			{
				SumX += P.X;
				SumY += P.Y;
			}
			const double Back = (SumX / O.Verts.Num() - Poop.X) * (bFlip ? -1.0 : 1.0);
			TestTrue(*FString::Printf(TEXT("the swirl lies behind the unicorn, clear of its tail (flip %d: %.0f px back)"), bFlip, Back),
				Back > 0.48 * PawLook::CatPx && Back < 0.9 * PawLook::CatPx);
			TestTrue(TEXT("the swirl sits on the ground below the cat's centre"), SumY / O.Verts.Num() > Poop.Y + 0.25 * PawLook::CatPx);
			for (int32 I = 0; I < 6; ++I)
			{
				const FColor Want = PawFxLook::Rainbow[I].ToFColor(false);
				const bool bFound = U.Colors.ContainsByPredicate([&](const FColor& Have)
				{
					return FMath::Abs(Have.R - Want.R) <= 1 && FMath::Abs(Have.G - Want.G) <= 1 && FMath::Abs(Have.B - Want.B) <= 1
						&& Have.A > 200;
				});
				TestTrue(*FString::Printf(TEXT("the ring has rainbow band %d, solid"), I), bFound);
			}
		}
	}
	W.Close();
	return true;
}

namespace
{
	FColor Rgb(uint8 R, uint8 G, uint8 B) { return FColor(R, G, B, 255); }
	// The vertices of a canvas whose colour (alpha ignored) is Colour.
	TArray<FVector2D> VertsOf(const FPawFxCanvas& C, const FColor& Colour)
	{
		TArray<FVector2D> Out;
		for (int32 I = 0; I < C.Colors.Num(); ++I)
		{
			if (C.Colors[I].R == Colour.R && C.Colors[I].G == Colour.G && C.Colors[I].B == Colour.B)
			{
				Out.Add(FVector2D(C.Verts[I].X, C.Verts[I].Y));
			}
		}
		return Out;
	}
	FVector2D Centroid(const TArray<FVector2D>& Points)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		for (const FVector2D& P : Points)
		{
			Sum += P;
		}
		return Points.Num() > 0 ? Sum / Points.Num() : Sum;
	}
}

// The look of the aura and the strike (tools/art/fx_look.py -> Realm/PawFxLook.h): the aura the concept's yellow ring over a
// faint fill of it, with no ink edge (Sticker Box, D18, 2026-11-18; not Godot's gold), the clutching paw at the arc's tip with
// its toes along the motion (D3, designer 2026-11-09), crits in Sticker's yellow (not Godot's pink). The palette's bytes are written out here, not read from PawFxLook.h, so a
// wrong token in the generated header fails too.
// The frame's budget for ordinary effects (2026-12-14: at the end of a game 18,000 kills a second kept 2,048 effects
// alive, 137,000 triangles a frame, 25 ms of a 45 ms frame).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawVfxBudgetTest, "Pawpocalypse.Realm.Vfx.Budget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawVfxBudgetTest::RunTest(const FString& Parameters)
{
	FVfxWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	using K = Pc::PcFieldEventKind;
	namespace Flag = Pc::FieldFlag;
	auto Frame = [&](FPawVfx& V, int32 Kills, std::initializer_list<Pc::PcFieldEvent> After)
	{
		W.Sim.FrameEvents.clear();
		for (int32 I = 0; I < Kills; ++I)
		{
			W.Sim.FrameEvents.push_back(Event(K::Killed));
		}
		W.Sim.FrameEvents.insert(W.Sim.FrameEvents.end(), After.begin(), After.end());
		V.OnFrameEvents(W.Context());
		W.Sim.FrameEvents.clear();
	};
	{
		// A whole field killed in one frame: its bursts stop at the budget.
		FPawVfx V;
		Frame(V, 320, {});
		TestEqual(TEXT("320 kills in a frame make the budget's effects, no more"), V.Live(), FPawVfx::MaxOrdinaryPerFrame);
		// The next frame has its own budget.
		Frame(V, 320, {});
		TestEqual(TEXT("the next frame makes its own"), V.Live(), 2 * FPawVfx::MaxOrdinaryPerFrame);
		// Under the budget nothing is refused.
		FPawVfx Few;
		Frame(Few, FPawVfx::MaxOrdinaryPerFrame - 1, {});
		TestEqual(TEXT("a frame under the budget keeps every burst"), Few.Live(), FPawVfx::MaxOrdinaryPerFrame - 1);
	}
	{
		// What matters is never refused by it: a golden kill and a pounce after a field of kills in the same frame.
		FPawVfx V;
		Frame(V, 320, { Event(K::Killed, Flag::Golden), Event(K::Pounce, 0, 160.0) });
		TestEqual(TEXT("the golden kill's shards, the pounce's dust"), V.LiveOf(EKind::Shards), 2);
		TestEqual(TEXT("the pounce's slam"), V.LiveOf(EKind::Slam), 1);
		TestTrue(TEXT("the golden kill's and the pounce's bursts over the budget's"), V.LiveOf(EKind::Burst) >= FPawVfx::MaxOrdinaryPerFrame + 3);
		// A Catnip bomb after a field of kills (worklist A2, 2026-12-16: on a full field the strikes and kills filled the
		// budget first and the bomb did not show). One bomb per chain since B1, so it cannot flood a frame.
		FPawVfx Bomb;
		Frame(Bomb, 320, { Event(K::CatnipBomb, 0, 240.0) });
		TestEqual(TEXT("the Catnip bomb's leaf burst over a full frame"), Bomb.LiveOf(EKind::CatnipBomb), 1);
		TestEqual(TEXT("the kills' bursts stopped at the budget"), Bomb.LiveOf(EKind::Burst), FPawVfx::MaxOrdinaryPerFrame);
		// And an effect made outside the events' frame (a tick's) is not counted as ordinary.
		FPawVfx T;
		Frame(T, 320, {});
		W.Events(T, { Event(K::Pounce, 0, 160.0) });
		TestEqual(TEXT("a later frame's pounce slams"), T.LiveOf(EKind::Slam), 1);
	}
	{
		// A small ring is drawn with fewer segments than a large one (the same look: a third of a unit off round).
		const FPawVfx::FContext C = W.Context(1.0, 0.11);
		FPawVfx Small, Large;
		W.Events(Small, { Event(K::Killed) });               // a 20-unit burst
		W.Events(Large, { Event(K::BossPhase) });            // a 260-unit burst
		Small.Tick(C);
		Large.Tick(C);
		FPawFxCanvas G, U, OS, OL;
		Small.Draw(C, G, U, OS);
		Large.Draw(C, G, U, OL);
		TestTrue(TEXT("both rings are drawn"), OS.Indices.Num() > 0 && OL.Indices.Num() > 0);
		TestTrue(FString::Printf(TEXT("the small ring has under half the large one's triangles (%d against %d)"), OS.Indices.Num() / 3, OL.Indices.Num() / 3),
			OS.Indices.Num() * 2 < OL.Indices.Num());
	}
	W.Close();
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawVfxLookTest, "Pawpocalypse.Realm.Vfx.Look",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawVfxLookTest::RunTest(const FString& Parameters)
{
	FVfxWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const FColor Halo = Rgb(0xFF, 0xD4, 0x47), Ink = Rgb(0x2A, 0x21, 0x31), Butter = Rgb(0xFF, 0xC8, 0x3D); // Butter: Sticker's yellow
	const FColor GodotGold = Rgb(246, 194, 92), GodotPink = Rgb(255, 107, 184), GodotEarned = Rgb(255, 158, 219);
	const FColor Pad = Rgb(0xF8, 0xF1, 0xDE), Claw = Rgb(0xF6, 0xF6, 0xF6), SwipeBone = Rgb(254, 246, 234), White = Rgb(255, 255, 255);
	{
		// The aura: owned, polled, drawn round the cat.
		FPawVfx V;
		W.Game->Progress().BranchLevels["unlock_aura"] = 1;
		V.Tick(W.Context(1.0, 0.2));
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		W.Game->Progress().BranchLevels["unlock_aura"] = 0;
		bool bRing = false, bFeather = false;
		uint8 Strongest = 0;
		for (const FColor& C : U.Colors)
		{
			const bool bHalo = C.R == Halo.R && C.G == Halo.G && C.B == Halo.B;
			bRing |= bHalo && C.A >= 200;
			bFeather |= bHalo && C.A == 0;
			Strongest = bHalo ? FMath::Max(Strongest, C.A) : Strongest;
		}
		const TArray<FVector2D> Ring = VertsOf(U, Halo);
		// 2026-12-01 ("make the aura effect much more visible"): on the ground, under the creatures, nothing of it over them.
		TestEqual(TEXT("the aura on the ground: none of it over the creatures"), VertsOf(O, Halo).Num(), 0);
		TestTrue(TEXT("the aura on the ground"), Ring.Num() > 0);
		// Playtest 2026-11-26 (note 31): "the aura shouldn't have a huge round outline. just feather is good".
		TestFalse(TEXT("no hard ring round the aura"), bRing);
		TestEqual(TEXT("no ink edge (the Sticker ring has none)"), VertsOf(U, Ink).Num(), 0);
		// Its fill (0.34) under a rim glow toward the edge: well past the first try's 18 % (alpha 46).
		TestTrue(FString::Printf(TEXT("the yellow at least 30 %% somewhere (strongest %d)"), Strongest), Strongest >= 77);
		{
			// Effects off (no wave, no breathing): the fill and its rim glow alone still reach 30 %.
			FPawFxCanvas G0, U0, O0;
			V.Draw(W.Context(0.0), G0, U0, O0);
			uint8 Still = 0, Inside = 0, Outside = 0;
			double Near = 1e9, Farthest = 0.0;
			const FVector2D Cat = W.Context().Cat;
			for (int32 I = 0; I < U0.Colors.Num(); ++I)
			{
				const FColor& C = U0.Colors[I];
				if (C.R != Halo.R || C.G != Halo.G || C.B != Halo.B)
				{
					continue;
				}
				Still = FMath::Max(Still, C.A);
				const double D = (FVector2D(U0.Verts[I].X, U0.Verts[I].Y) - Cat).Size();
				if (D < Near - 1e-6) { Near = D; Inside = C.A; }
				if (D > Farthest + 1e-6) { Farthest = D; Outside = C.A; }
				else if (D > Farthest - 0.5) { Outside = FMath::Max(Outside, C.A); }
			}
			TestTrue(FString::Printf(TEXT("effects off: the fill and rim alone at least 30 %% (strongest %d)"), Still), Still >= 77);
			TestTrue(FString::Printf(TEXT("the inside filled, at least 30 %% at the cat (%d)"), Inside), Inside >= 77);
			TestEqual(TEXT("its outermost edge clear (feathered, no hard edge)"), static_cast<int32>(Outside), 0);
		}
		TestTrue(TEXT("its edge fades to clear"), bFeather);
		TestEqual(TEXT("no gold (Godot's ring)"), VertsOf(U, GodotGold).Num(), 0);
		const FVector2D Cat = W.Context().Cat;
		double Far = 0.0;
		for (const FVector2D& P : Ring)
		{
			Far = FMath::Max(Far, (P - Cat).Size());
		}
		TestTrue(TEXT("the soft edge round the cat at the aura's radius"), Far > 60.0 && Far < 300.0);
	}
	{
		// Thunderclap's shock (playtest 2026-11-26, note 32): half way through its life it is still at full strength, a white
		// ring on its ink edge out past half the aura's radius (the first try's had faded inside the cat by then).
		FPawVfx V;
		W.Events(V, { Event(Pc::PcFieldEventKind::AuraPulse, 0, 250.0) });
		V.Tick(W.Context(1.0, PawFxLook::PulseSec * 0.5));
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		const FVector2D Cat = W.Context().Cat;
		double Far = 0.0;
		bool bFull = false;
		for (int32 I = 0; I < O.Colors.Num(); ++I)
		{
			const FColor& C = O.Colors[I];
			if (C == White)
			{
				bFull = true;
				Far = FMath::Max(Far, (FVector2D(O.Verts[I].X, O.Verts[I].Y) - Cat).Size());
			}
		}
		TestTrue(TEXT("the shock ring at full strength half way"), bFull);
		TestTrue(TEXT("out past half the aura"), Far > 125.0);
		TestTrue(TEXT("on its ink edge"), VertsOf(O, Ink).Num() > 0);
	}
	{
		// Ember Trail's zones burn red (playtest 2026-11-26, note 39: "ember trail is blue. it should be red").
		Pc::PcDamageZone Z;
		Z.X = 700.0;
		Z.Y = 400.0;
		Z.Radius = 40.0;
		Z.Remaining = Z.Duration = 2.5;
		Z.Kind = Pc::PcZoneKind::Trail;
		W.Sim.Field.Zones.push_back(Z);
		FPawVfx V;
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		W.Sim.Field.Zones.pop_back();
		const FColor Red = Rgb(0xF2, 0x54, 0x5B), OldBlue = Rgb(0x8C, 0xD1, 0xFF);
		TestTrue(TEXT("an Ember Trail zone is drawn in the badge red"), VertsOf(U, Red).Num() > 0);
		TestEqual(TEXT("and never the first try's blue"), VertsOf(U, OldBlue).Num(), 0);
	}
	{
		// A plain strike (Sticker Box, D18: the concept's swipe): a white arc on its ink edge and, from 35 % of the sweep, the
		// three claw slashes on the victim in ink with no colour inside; no paw (D3's, off: PawFxLook::StrikePaw).
		FPawVfx V;
		const FPawVfx::FContext C = W.Context();
		const FVector2D At(400.0, 400.0), To(460.0, 400.0); // the enemy straight right: the swipe's angle 0
		TestTrue(TEXT("the data's base reach"), BasePawReachOf(C) > 0.0);
		V.Swipe(C, At, To, BasePawReachOf(C), false, false);
		V.Tick(W.Context(1.0, 0.06));
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		TestEqual(TEXT("no paw (its pads)"), VertsOf(O, Pad).Num(), 0);
		TestEqual(TEXT("no paw (its claws)"), VertsOf(O, Claw).Num(), 0);
		TestTrue(TEXT("the arc white (the concept's)"), VertsOf(O, White).Num() > 0);
		TestEqual(TEXT("not Godot's Bone-white"), VertsOf(O, SwipeBone).Num(), 0);
		TestEqual(TEXT("no Butter on a plain strike"), VertsOf(O, Butter).Num(), 0);
		// 2026-12-01 ("make the basic attack arc much more visible"): the arc sweeps round the cat where it is, out past its
		// body (Godot's ran at 55 px, inside the 175 px cat), on its ink edge, thicker than Godot's 9 px.
		double Far = 0.0;
		for (const FVector2D& P : VertsOf(O, White))
		{
			Far = FMath::Max(Far, (P - C.Cat).Size());
		}
		TestTrue(FString::Printf(TEXT("the arc reaches past the cat's body (%.0f px from its centre)"), Far), Far > PawLook::CatPx * 0.5);
		TestTrue(TEXT("the arc thicker than the first try's 9 px"), PawFxLook::StrikeArcWidth >= 14.0);
		{
			FPawVfx Late;
			Late.Swipe(C, At, To, BasePawReachOf(C), false, false);
			Late.Tick(W.Context(1.0, PawFxLook::StrikeSec * 0.4));
			FPawFxCanvas G3, U3, O3;
			Late.Draw(W.Context(), G3, U3, O3);
			bool bSolid = false;
			for (const FColor& Col : O3.Colors)
			{
				bSolid |= Col == White;
			}
			TestTrue(TEXT("still solid white at 40 % of its life (the first try's had faded to 60 % by then)"), bSolid);
		}
		// Later in the sweep the slashes are in: every line drawn is the arc (white), its edge, or a slash, and the slashes
		// add ink and no white: count the white and the ink before and after.
		const int32 WhiteEarly = VertsOf(O, White).Num(), InkEarly = VertsOf(O, Ink).Num();
		V.Tick(W.Context(1.0, 0.08)); // 0.14 s of 0.24: past ClawAt (0.35)
		FPawFxCanvas G2, U2, O2;
		V.Draw(W.Context(), G2, U2, O2);
		TestTrue(TEXT("the slashes add ink"), VertsOf(O2, Ink).Num() > InkEarly);
		TestEqual(TEXT("and no white (ink with no colour inside)"), VertsOf(O2, White).Num(), WhiteEarly);
	}
	{
		// Crits, luck's and earned: Butter, never Godot's pinks.
		for (const bool bEarned : { false, true })
		{
			FPawVfx V;
			V.Swipe(W.Context(), FVector2D(400.0, 400.0), FVector2D(460.0, 400.0), BasePawReachOf(W.Context()), true, bEarned);
			V.Tick(W.Context(1.0, 0.12));
			FPawFxCanvas G, U, O;
			V.Draw(W.Context(), G, U, O);
			TestTrue(bEarned ? TEXT("an earned crit is Butter") : TEXT("a crit is Butter"), VertsOf(O, Butter).Num() > 0);
			TestEqual(TEXT("no pink"), VertsOf(O, GodotPink).Num() + VertsOf(O, GodotEarned).Num(), 0);
		}
	}
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawVfxRingOnCatTest, "Pawpocalypse.Realm.Vfx.RingOnCat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawVfxRingOnCatTest::RunTest(const FString& Parameters)
{
	// F39 (a Godot fault the port does not copy, D16): the job ring (and the Cone of Shame's) is a child of the cat, but Godot
	// placed it with global coordinates before it entered the tree, so it drew at the cat's position PLUS its spawn point:
	// twice the cat's position, usually off screen. Here it is round the cat, and it follows the cat.
	FVfxWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	FPawVfx V;
	FPawVfx::FContext C = W.Context();
	V.Tick(C); // the job worn is known: nothing yet
	Pc::PcProgress& P = W.Game->Progress();
	P.RunJob = W.Game->Data().Jobs.front().Id;
	V.Tick(C); // a job taken: its ring
	C.Dt = 0.1;
	C.Cat = FVector2D(950.0, 520.0); // the cat moves on
	V.Tick(C);
	FPawFxCanvas Ground, Under, Over;
	V.Draw(C, Ground, Under, Over);
	int32 Round = 0, Away = 0;
	for (const FPawFxCanvas* Band : { &Ground, &Under, &Over })
	{
		for (const FVector& Vert : Band->Verts)
		{
			const double Near = FVector2D::Distance(FVector2D(Vert.X, Vert.Y), C.Cat);
			Round += Near > 20.0 && Near < 110.0 ? 1 : 0;
			Away += FVector2D::Distance(FVector2D(Vert.X, Vert.Y), FVector2D(1850.0, 1020.0)) < 150.0 ? 1 : 0;
		}
	}
	TestTrue(FString::Printf(TEXT("the job ring is round the cat where it is now (%d points)"), Round), Round >= 32);
	TestEqual(TEXT("and nothing at twice the cat's position"), Away, 0);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawVfxCanvasTest, "Pawpocalypse.Realm.Vfx.Canvas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawVfxCanvasTest::RunTest(const FString& Parameters)
{
	FPawFxCanvas C;
	C.SetZ(42.0);
	C.Circle(FVector2D(0.0, 0.0), 10.0, FLinearColor(1.0f, 0.0f, 0.0f, 0.5f));
	TestEqual(TEXT("a circle: a fan of 64"), C.Indices.Num(), 64 * 3);
	TestEqual(TEXT("its depth"), C.Verts[0].Z, 42.0);
	TestEqual(TEXT("sRGB bytes kept as given"), C.Colors[0], FColor(255, 0, 0, 128));
	C.Reset();
	const FVector2D Line[4] = { FVector2D(0.0, 0.0), FVector2D(10.0, 0.0), FVector2D(10.0, 10.0), FVector2D(0.0, 10.0) };
	C.Polyline(Line, FLinearColor::White, 4.0);
	TestEqual(TEXT("a polyline: two triangles a segment"), C.Indices.Num(), 3 * 2 * 3);
	const double Width = (C.Verts[1] - C.Verts[0]).Size();
	TestEqual(TEXT("its width at an end"), Width, 4.0, 1e-6);
	C.Reset();
	C.Arc(FVector2D(0.0, 0.0), 50.0, 0.0, UE_DOUBLE_TWO_PI, 48, FLinearColor::White, 3.0);
	TestEqual(TEXT("an arc of 48 points: 47 segments"), C.Indices.Num(), 47 * 6);
	C.Reset();
	C.Circle(FVector2D(0.0, 0.0), 10.0, FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
	TestTrue(TEXT("a transparent circle draws nothing"), C.IsEmpty());
	TestEqual(TEXT("from_hsv red"), FPawFxCanvas::FromHsv(0.0, 1.0, 1.0), FLinearColor(1.0f, 0.0f, 0.0f, 1.0f));
	TestEqual(TEXT("from_hsv a third"), FPawFxCanvas::FromHsv(1.0 / 3.0, 1.0, 1.0).G, 1.0f);

	// The bands: every effect and sprite depth inside what the camera's automatic ortho planes show (Z 400 is clipped).
	TestTrue(TEXT("the top effects at most Z 300"), UPawSpriteRenderer::TopFxZ <= 300.0);
	TestTrue(TEXT("over every body"), UPawSpriteRenderer::TopFxZ > UPawSpriteRenderer::BodyZ(PawLook::Order(5, PawLook::TreeSpan)));
	// The mice's band gives a rigged mouse's layers room (0.12 of a place = 0.048 world units; 0.0096 still drew black), and
	// every band keeps Godot's order: the boss over every mouse, z 1 above every place of z 0, the order rising throughout.
	TestTrue(TEXT("a rigged mouse's layers stay apart in depth"),
		UPawSpriteRenderer::BodyZ(PawLook::Order(0, 320.12)) - UPawSpriteRenderer::BodyZ(PawLook::Order(0, 320.0)) >= 0.04);
	TestTrue(TEXT("the boss over every mouse"), UPawSpriteRenderer::BodyZ(PawLook::Order(0, PawLook::TreeSpan - 1.0))
		> UPawSpriteRenderer::BodyZ(PawLook::Order(0, UPawSpriteRenderer::MicePlaces - 0.01)));
	bool bRising = true;
	for (double O = 0.0; O < 12000.0; O += 0.5)
	{
		bRising &= UPawSpriteRenderer::BodyZ(O + 0.5) > UPawSpriteRenderer::BodyZ(O);
	}
	TestTrue(TEXT("depth rises with the draw order everywhere"), bRising);
	TestTrue(TEXT("the kittens over the boss"), UPawSpriteRenderer::BodyZ(PawLook::Order(1, 0.0))
		> UPawSpriteRenderer::BodyZ(PawLook::Order(0, PawLook::TreeSpan - 1.0)));
	TestTrue(TEXT("the ground effects under the shadows"), UPawSpriteRenderer::GroundFxZ < 20.0);
	TestTrue(TEXT("the under effects over the shadows, under the bodies"), UPawSpriteRenderer::UnderFxZ > 20.0
		&& UPawSpriteRenderer::UnderFxZ < UPawSpriteRenderer::BodyZ(0.0));
	return true;
}

// The Catnip Bomb (B2, playtest 2026-12-16 note 3: "it also needs vfx"). The designer chose draft A of the review sheet
// (tools/art/review_catnip_bomb.py), 2026-12-17: "Leaf burst is best but make the outer outline a more natural color". The
// ring that shows the bomb's reach is a dark olive on its ink edges (not the UI's yellow of the draft), and it runs out to
// the reach and no further; the leaves land inside it; a wash lies on the ground under what it hits; all of it gone at
// PawFxLook::BombSec; nothing with the effects off, fewer leaves at a lower setting. The colours' bytes are written out here,
// not read from PawFxLook.h, so a wrong token in the generated header fails too.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawVfxCatnipBombTest, "Pawpocalypse.Realm.Vfx.CatnipBomb",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawVfxCatnipBombTest::RunTest(const FString& Parameters)
{
	FVfxWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	using K = Pc::PcFieldEventKind;
	const FColor Olive = Rgb(0x6E, 0x7B, 0x35), Ink = Rgb(0x2A, 0x21, 0x31), Leaf = Rgb(0x6B, 0xD4, 0x8C), Flash = Rgb(0xFF, 0xFD, 0xF6);
	const FColor DraftYellow = Rgb(0xFF, 0xC8, 0x3D), FirstTryGreen = Rgb(140, 255, 115); // the draft's ring; the bomb before B2
	constexpr double Reach = 240.0;                                                       // catnip_bomb_radius
	const FVector2D At(900.0, 500.0);                                                     // where Event() puts it
	auto Farthest = [&At](const TArray<FVector2D>& Points)
	{
		double Far = 0.0;
		for (const FVector2D& P : Points)
		{
			Far = FMath::Max(Far, (P - At).Size());
		}
		return Far;
	};
	auto All = [](const FPawFxCanvas& C)
	{
		TArray<FVector2D> Out;
		for (const FVector& V : C.Verts)
		{
			Out.Add(FVector2D(V.X, V.Y));
		}
		return Out;
	};
	{
		// At the kill: the cream flash.
		FPawVfx V;
		W.Events(V, { Event(K::CatnipBomb, 0, Reach) });
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		TestTrue(TEXT("the flash at the kill"), VertsOf(O, Flash).Num() > 0);
	}
	{
		// At 0.2 s the ring has reached the reach and stopped there; the leaves are out; the wash is on the ground.
		FPawVfx V;
		W.Events(V, { Event(K::CatnipBomb, 0, Reach) });
		V.Tick(W.Context(1.0, 0.20));
		FPawFxCanvas G, U, O;
		V.Draw(W.Context(), G, U, O);
		const TArray<FVector2D> Ring = VertsOf(O, Olive);
		TestTrue(TEXT("the ring is the natural colour (a dark olive)"), Ring.Num() > 0);
		TestEqual(TEXT("none of the draft's yellow"), VertsOf(O, DraftYellow).Num(), 0);
		TestEqual(TEXT("none of the first try's green burst"), VertsOf(O, FirstTryGreen).Num() + VertsOf(U, FirstTryGreen).Num(), 0);
		const double InkFar = Farthest(VertsOf(O, Ink));
		TestTrue(*FString::Printf(TEXT("its outer ink edge on the reach (%.2f of %.0f)"), InkFar, Reach), FMath::Abs(InkFar - Reach) < 1.0);
		TestTrue(*FString::Printf(TEXT("the olive inside its outer ink edge (%.2f)"), Farthest(Ring)), Farthest(Ring) < Reach - 2.0);
		const double Far = Farthest(All(O));
		TestTrue(*FString::Printf(TEXT("nothing drawn past the reach (the farthest %.2f)"), Far), Far <= Reach + 0.5);
		const TArray<FVector2D> Leaves = VertsOf(O, Leaf);
		TestTrue(*FString::Printf(TEXT("leaves thrown out past half the reach (%.0f)"), Farthest(Leaves)), Farthest(Leaves) > Reach * 0.5);
		TestTrue(TEXT("the wash on the ground, under the creatures"), VertsOf(U, Leaf).Num() > 0);
		// At 0.4 s the leaves have landed (the ring fading): still nothing past the reach.
		V.Tick(W.Context(1.0, 0.20));
		V.Draw(W.Context(), G, U, O);
		const double Landed = Farthest(All(O));
		TestTrue(*FString::Printf(TEXT("landed, still nothing past the reach (the farthest %.2f)"), Landed),
			VertsOf(O, Leaf).Num() > 0 && Landed <= Reach + 0.5);
		V.Tick(W.Context(1.0, PawFxLook::BombSec - 0.40 + 0.01));
		TestEqual(TEXT("gone at its end"), V.LiveOf(EKind::CatnipBomb), 0);
	}
	{
		// The effects setting: off, nothing; at half, fewer leaves.
		FPawVfx Off;
		W.Events(Off, { Event(K::CatnipBomb, 0, Reach) }, 0.0);
		TestEqual(TEXT("effects off: no bomb drawn"), Off.Live(), 0);
		FPawVfx Full, Half;
		W.Events(Full, { Event(K::CatnipBomb, 0, Reach) }, 1.0);
		W.Events(Half, { Event(K::CatnipBomb, 0, Reach) }, 0.5);
		Full.Tick(W.Context(1.0, 0.2));
		Half.Tick(W.Context(0.5, 0.2));
		FPawFxCanvas G, U, OF, OH;
		Full.Draw(W.Context(1.0), G, U, OF);
		Half.Draw(W.Context(0.5), G, U, OH);
		TestTrue(*FString::Printf(TEXT("half the effects, fewer leaves (%d against %d vertices)"), VertsOf(OH, Leaf).Num(), VertsOf(OF, Leaf).Num()),
			VertsOf(OH, Leaf).Num() > 0 && VertsOf(OH, Leaf).Num() < VertsOf(OF, Leaf).Num());
	}
	W.Close();
	return !HasAnyErrors();
}

#endif
