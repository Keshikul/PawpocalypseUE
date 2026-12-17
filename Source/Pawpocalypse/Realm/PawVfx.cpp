#include "Realm/PawVfx.h"

#include "PcBackdrop.h"
#include "PcBackdropTones.h"
#include "PcCards.h"
#include "PcData.h"
#include "PcFieldRules.h"
#include "PcJobs.h"
#include "PcProgress.h"
#include "PcStats.h"
#include "Realm/PawFieldLook.h"
#include "Realm/PawFxLook.h"
#include "Realm/PawRealmSim.h"
#include "Render/PawSpriteRenderer.h"

namespace
{
	using FColorG = FLinearColor; // a Godot Color: sRGB floats, straight alpha
	constexpr double Tau = UE_DOUBLE_TWO_PI;
	const FColorG InkColor(Pc::Ink.R / 255.0f, Pc::Ink.G / 255.0f, Pc::Ink.B / 255.0f, 1.0f); // the palette's INK (PcBackdropTones.h)

	// tier_controller.gd
	const FColorG ExecuteColor(0.78f, 0.09f, 0.12f, 0.95f);
	const FColorG PiedPiperColor(0.84f, 0.62f, 0.46f, 0.85f);
	const FColorG HammerfallColor(1.0f, 0.62f, 0.48f, 0.9f);
	constexpr double AnvilEchoReach = 1.35;
	constexpr double DragTetherSec = 0.35;
	const FColorG DragTetherColor(0.98f, 0.80f, 0.52f, 0.65f);
	constexpr double RushPulseSec = 0.55;
	constexpr double RushVisibleAt = 0.15;
	constexpr double EdgeBurnBandPx = 90.0;
	constexpr double PrismBeamDrawInterval = 0.12;
	const FColorG PrismColor(0.95f, 0.75f, 1.0f, 0.95f);
	constexpr int32 MaxSplashBeamsPerFrame = 3;
	const FColorG OverkillSplashColor(1.0f, 0.55f, 0.42f, 0.85f);
	constexpr double BonusPopGapSec = 0.070;
	const FColorG PopBounty(1.0f, 0.84f, 0.3f, 1.0f);
	const FColorG PopToyed(1.0f, 0.5f, 0.75f, 1.0f);
	const FColorG PopSpectrum(0.45f, 0.95f, 0.45f, 1.0f);
	const FColorG GibletsRed(0.62f, 0.04f, 0.06f, 0.92f);
	const FColorG GibletsChunk(0.42f, 0.02f, 0.05f, 1.0f);
	constexpr double GibletsGapSec = 0.060;
	// vfx_burst.gd
	constexpr int32 BurstSegments = 48;
	// vfx_slam.gd
	constexpr double SlamDuration = 0.42, SlamSquash = 0.45, SlamRingWidth = 7.0, SlamInkEdge = 4.0;
	constexpr int32 SlamCracks = 7, SlamCrackJoints = 3;
	const FColorG SlamRingColor(1.0f, 0.92f, 0.62f, 1.0f);
	const FColorG SlamDustColor(0.78f, 0.68f, 0.52f, 0.9f);
	// vfx_swipe.gd (its sizes, timing and sweep are PawFxLook's since 2026-12-01: tools/art/fx_look.py STRIKE_*)
	constexpr int32 SwipeSegments = 20;
	constexpr int32 ClawCount = 3;
	constexpr double ClawAt = 0.35;
	const FColorG SwipeColor(0.996f, 0.965f, 0.918f, 1.0f);
	// Restyle D3 (2026-11-09): crits and earned crits in Butter (PawFxLook::Crit), not Godot's pinks (1, 0.42, 0.72, 0.95)
	// and (1, 0.62, 0.86): pink is the reward colour. The widths are Godot's: an earned crit stays the widest.
	constexpr double CritWidthScale = 1.5;
	constexpr double EarnedWidthScale = 2.0;
	// vfx_beam.gd
	constexpr double TipFraction = 0.28, MinLengthPx = 1.0;
	// aura_ring.gd
	constexpr int32 AuraSegments = 64;
	// Restyle D3 (2026-11-09): the plain aura is PawFxLook's (a white lift, a Bone ring with a Plum edge), not Godot's gold
	// ring (0.965, 0.761, 0.361, 0.72) 2.5 px and its 14 % fill. The Unicorn's rainbow keeps Godot's look.
	constexpr double RainbowRingWidth = 2.5;
	constexpr double RainbowHueCycle = 0.12, RainbowSaturation = 0.52, RainbowRingAlpha = 0.68, RainbowFillAlpha = 0.14;
	constexpr double RainbowArcSpan = 0.55;
	constexpr int32 RainbowArcCount = 12;
	constexpr double AuraPollSec = 0.15;
	// Rainbow Poop's ring (2026-12-05): its look is PawFxLook's (tools/art/fx_look.py).
	constexpr int32 PoopSegments = 120;
	// damage_zone_field.gd
	constexpr int32 ZoneBands = 3, ZoneSegments = 28;
	constexpr double ZoneRingWidth = 3.0;
	// boss_telegraph.gd
	constexpr int32 TelegraphSegments = 72;
	// The ring's radius is 0.45 of the boss's drawn size (its 256 px art x BossScale), so it keeps hugging the body when the
	// boss is drawn bigger (D25; Godot's 104 px was for the x0.9 boss).
	constexpr double TelegraphRadius = 0.45 * 256.0 * PawLook::BossScale;
	constexpr double TelegraphWidth = 7.0, WarningSec = 0.8, PulseMinHz = 3.0, PulseMaxHz = 11.0;
	const FColorG OpenColor(1.0f, 0.82f, 0.32f, 1.0f);
	const FColorG ShieldedColor(0.45f, 0.85f, 1.0f, 1.0f);
	const FColorG TrackColor(1.0f, 1.0f, 1.0f, 0.10f);
	// golden_sparkle.gd
	constexpr int32 MoteCount = 5, HaloSegments = 24, TrailMax = 14;
	constexpr double SparkleHalo = 26.0, HaloBreathe = 4.0, OrbitMin = 16.0, OrbitMax = 30.0, MoteRadius = 2.6;
	constexpr double TrailInterval = 0.045, TrailLifetime = 0.55;
	const FColorG GoldCore(1.0f, 0.90f, 0.45f, 1.0f);
	const FColorG GoldEdge(1.0f, 0.72f, 0.18f, 1.0f);
	// vfx_edge_fire.gd
	constexpr double EdgeAlpha = 0.30, BreathPerSec = 0.55, BreathDepth = 0.22, EmberDriftPerSec = 18.0;
	constexpr int32 EmberCount = 26;
	const FColorG FireColor(1.0f, 0.584f, 0.482f, 1.0f);
	// player.gd JOB_VFX_COLORS
	FColorG JobColor(const std::string& Id)
	{
		if (Id == "town_crier") return FColorG(1.0f, 0.84f, 0.31f, 0.85f);
		if (Id == "blacksmith") return FColorG(1.0f, 0.45f, 0.20f, 0.85f);
		if (Id == "daredevil") return FColorG(1.0f, 0.30f, 0.30f, 0.85f);
		if (Id == "magician") return FColorG(0.78f, 0.45f, 1.0f, 0.85f);
		if (Id == "engineer") return FColorG(1.0f, 0.87f, 0.20f, 0.85f);
		if (Id == "unemployed") return FColorG(0.65f, 0.65f, 0.70f, 0.85f);
		return FColorG(1.0f, 0.9f, 0.5f, 0.8f);
	}

	FColorG WithAlpha(FColorG C, double A)
	{
		C.A = static_cast<float>(A);
		return C;
	}
	FColorG Scaled(FColorG C, double K)
	{
		C.A = static_cast<float>(C.A * K);
		return C;
	}
	// PawFxLook's strike paw at Tip, the drawing's up (its toes) turned to Motion, at opacity Alpha.
	void DrawStrikePaw(FPawFxCanvas& Out, const FVector2D& Tip, const FVector2D& Motion, double Alpha)
	{
		using namespace PawFxLook;
		const FVector2D Up = Motion.GetSafeNormal();
		if (Alpha <= 0.0 || Up.IsNearlyZero())
		{
			return;
		}
		// The rotation taking (0, -1) to Up (screen y down): x' = c x - s y, y' = s x + c y with s = Up.X, c = -Up.Y.
		const double Sn = Up.X, Cs = -Up.Y;
		const double K = StrikePawPx / StrikePawBox, Half = StrikePawBox * 0.5;
		TArray<FVector2D, TInlineAllocator<32>> Points;
		for (const FStrikePawPart& Part : StrikePawParts)
		{
			Points.Reset();
			for (int32 I = 0; I < Part.Count; ++I)
			{
				const double X = (StrikePawPoints[Part.First + I][0] - Half) * K, Y = (StrikePawPoints[Part.First + I][1] - Half) * K;
				Points.Add(Tip + FVector2D(Cs * X - Sn * Y, Sn * X + Cs * Y));
			}
			const FColorG Colour(Part.R / 255.0f, Part.G / 255.0f, Part.B / 255.0f, static_cast<float>(Alpha));
			if (Part.bOutline)
			{
				const FVector2D Close = Points[0]; // a copy: TArray refuses to add one of its own elements
				Points.Add(Close);
				Out.Polyline(Points, Colour, StrikePawStroke * K);
			}
			else
			{
				Out.Polygon(Points, Colour);
			}
		}
	}

	FVector2D Rotate(const FVector2D& V, double A)
	{
		const double C = FMath::Cos(A), S = FMath::Sin(A);
		return FVector2D(V.X * C - V.Y * S, V.X * S + V.Y * C);
	}
	double EaseOutCubic(double T)
	{
		const double U = 1.0 - T;
		return 1.0 - U * U * U;
	}
	double Fposmod(double X, double M)
	{
		const double R = FMath::Fmod(X, M);
		return R < 0.0 ? R + M : R;
	}
	// 1 before From, 0 after To, straight between (PawFxLook's fades are (from, to) pairs in seconds).
	double FadeBetween(double Sec, const double (&Pair)[2])
	{
		return Sec <= Pair[0] ? 1.0 : Sec >= Pair[1] ? 0.0 : 1.0 - (Sec - Pair[0]) / (Pair[1] - Pair[0]);
	}
	double EaseOutOver(double Sec, double Over)
	{
		return Over > 0.0 ? EaseOutCubic(FMath::Clamp(Sec / Over, 0.0, 1.0)) : 1.0;
	}
	constexpr int32 BombRingSegments = 72;
}

bool FPawVfx::Room(const FContext& C) const
{
	return C.Budget > 0.0 && Effects.Num() < MaxLive && !(bOrdinary && OrdinaryThisFrame >= MaxOrdinaryPerFrame);
}

FPawVfx::FFx& FPawVfx::Add(EKind Kind)
{
	FFx& E = Effects.AddDefaulted_GetRef();
	E.Kind = Kind;
	E.Serial = NextSerial++;
	++SpawnedCount;
	OrdinaryThisFrame += bOrdinary ? 1 : 0;
	return E;
}

int32 FPawVfx::LiveOf(EKind Kind) const
{
	int32 N = 0;
	for (const FFx& E : Effects)
	{
		N += E.Kind == Kind ? 1 : 0;
	}
	return N;
}

void FPawVfx::Clear()
{
	Effects.Reset();
	Delayed.Reset();
	SparkleState.Reset();
	PoopLeft = 0.0;
}

bool FPawVfx::Burst(const FContext& C, const FVector2D& At, const FLinearColor& Color, double EndRadius, double Duration, double Width,
	bool bOnCat)
{
	if (!Room(C))
	{
		return false;
	}
	FFx& E = Add(EKind::Burst);
	E.At = At;
	E.Color = Color;
	E.Radius = EndRadius;
	E.Life = FMath::Max(Duration, 1e-3);
	E.Width = Width;
	E.bA = bOnCat;
	return true;
}

bool FPawVfx::Shock(const FContext& C, double Radius)
{
	if (!Room(C))
	{
		return false;
	}
	FFx& E = Add(EKind::Shock);
	E.At = C.Cat;
	E.Radius = Radius;
	E.Life = PawFxLook::PulseSec;
	E.bA = true; // round the cat where it is now (the aura goes with it)
	return true;
}

bool FPawVfx::Slam(const FContext& C, const FVector2D& At, double Radius, bool bQuiet)
{
	if (!Room(C))
	{
		return false;
	}
	FFx& E = Add(EKind::Slam);
	E.At = At;
	E.Radius = Radius;
	E.Life = SlamDuration;
	E.bA = bQuiet;
	// _build_cracks: seven jagged lines, seeded by where the slam landed (Godot seeds by hash(global_position); the port by
	// the position's bits: the same place always cracks the same way, though not in Godot's exact shape).
	FRandomStream R(static_cast<int32>(GetTypeHash(At.X) * 31u + GetTypeHash(At.Y)));
	for (int32 I = 0; I < SlamCracks; ++I)
	{
		const double Angle = Tau * (I + R.FRandRange(-0.3f, 0.3f)) / SlamCracks;
		TArray<FVector2D>& Line = E.Cracks.AddDefaulted_GetRef();
		Line.Add(FVector2D::ZeroVector);
		FVector2D Pos = FVector2D::ZeroVector;
		const double Reach = R.FRandRange(0.45f, 0.8f);
		for (int32 J = 0; J < SlamCrackJoints; ++J)
		{
			const double Wobble = Angle + R.FRandRange(-0.45f, 0.45f);
			Pos += FVector2D(FMath::Cos(Wobble), FMath::Sin(Wobble) * SlamSquash) * (Reach / SlamCrackJoints);
			Line.Add(Pos);
		}
	}
	if (!bQuiet)
	{
		Shards(C, At, SlamDustColor, 14, Radius * 2.2, SlamDuration + 0.15, 900.0, 7.0);
	}
	return true;
}

bool FPawVfx::Swipe(const FContext& C, const FVector2D& Origin, const FVector2D& Target, double Reach, bool bCrit, bool bEarned)
{
	if (!Room(C))
	{
		return false;
	}
	FFx& E = Add(EKind::Swipe);
	const FVector2D To = Target - Origin;
	E.At = Origin;
	E.Angle = To.Size() > 0.001 ? FMath::Atan2(To.Y, To.X) : 0.0;
	// 2026-12-01: just outside the cat's body at the paw's base reach (Godot's ran at 0.88 of the reach, inside the cat), wider
	// in proportion for a longer reach (Anvil Echo).
	const double BaseReach = C.D && C.D->Combat.BasePawReach > 0.0 ? C.D->Combat.BasePawReach : 62.0;
	E.Radius = PawFxLook::StrikeArcRadius * FMath::Max(Reach, 8.0) / BaseReach;
	E.Dist = To.Size();
	E.bA = bCrit;
	E.bB = bCrit && bEarned;
	E.Life = PawFxLook::StrikeSec;
	return true;
}

bool FPawVfx::Beam(const FContext& C, const FVector2D& From, const FVector2D& To, const FLinearColor& Color, double Width, double Duration)
{
	if (!Room(C))
	{
		return false;
	}
	FFx& E = Add(EKind::Beam);
	E.At = From;
	E.To = To;
	E.Color = Color;
	E.Width = Width;
	E.Life = FMath::Max(Duration, 1e-3);
	return true;
}

bool FPawVfx::Shards(const FContext& C, const FVector2D& At, const FLinearColor& Color, int32 Count, double Speed, double Duration,
	double Gravity, double Size, bool bTwinkle)
{
	if (!Room(C))
	{
		return false;
	}
	Count = FMath::Max(1, FMath::RoundToInt(Count * C.Budget));
	FFx& E = Add(EKind::Shards);
	E.At = At;
	E.Color = Color;
	E.Life = FMath::Max(Duration, 0.01);
	E.Gravity = Gravity;
	E.Size = Size;
	E.bA = bTwinkle;
	// rng.randomize(): every spray its own.
	for (int32 I = 0; I < Count; ++I)
	{
		const double Base = Tau * I / Count;
		const double Angle = Base + Random.FRandRange(-0.25f, 0.25f);
		FShard S;
		S.Dir = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
		S.Speed = Speed * Random.FRandRange(0.55f, 1.0f);
		S.Spin = Random.FRandRange(-6.0f, 6.0f);
		S.Scale = Random.FRandRange(0.7f, 1.3f);
		S.Phase = Random.FRand() * Tau;
		E.Pieces.Add(S);
	}
	return true;
}

bool FPawVfx::CatnipBomb(const FContext& C, const FVector2D& At, double Reach)
{
	using namespace PawFxLook;
	if (!Room(C) || Reach <= 0.0)
	{
		return false;
	}
	FFx& E = Add(EKind::CatnipBomb);
	E.At = At;
	E.Radius = Reach;
	E.Life = BombSec;
	// Each leaf: its direction, where it lands (inside the ring: a leaf's half and its ink short of the reach; the ink's mitred
	// tip stands out past the blade by more than half its width), its turn at the kill, its spin (every other one the other
	// way). Fewer at a lower effects setting, at least one.
	const int32 Count = FMath::Max(1, FMath::RoundToInt(BombLeaves * C.Budget));
	const double Inner = FMath::Max(0.0, Reach - BombLeafPx * 0.5 - BombLeafInk);
	for (int32 I = 0; I < Count; ++I)
	{
		const double Angle = Tau * I / Count + Random.FRandRange(-0.2f, 0.2f);
		FShard S;
		S.Dir = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
		S.Speed = Inner * Random.FRandRange(static_cast<float>(BombLeafReach[0]), static_cast<float>(BombLeafReach[1]));
		S.Spin = (I % 2 ? 1.0 : -1.0) * BombLeafSpin;
		S.Phase = Angle;
		E.Pieces.Add(S);
	}
	return true;
}

void FPawVfx::SeedEmbers(double Budget)
{
	// _seed_embers: Godot's own generator from its fixed seed, so the embers stand where Godot's do.
	Pc::PcGodotRng Rng(57454);
	Embers.Reset();
	const int32 Wanted = FMath::Max(1, FMath::RoundToInt(EmberCount * FMath::Max(Budget, 0.0)));
	for (int32 I = 0; I < Wanted; ++I)
	{
		FEmber E;
		E.T = Rng.Randf();
		E.Depth = Rng.Randf();
		E.Size = Rng.RandfRange(1.6f, 3.4f);
		E.Phase = static_cast<double>(Rng.Randf()) * Tau;
		Embers.Add(E);
	}
}

void FPawVfx::OnFrameEvents(const FContext& C)
{
	using K = Pc::PcFieldEventKind;
	namespace Flag = Pc::FieldFlag;
	const Pc::PcGameData& D = *C.D;
	const Pc::PcProgress& P = *C.P;
	const Pc::PcField& F = C.Sim->Field;
	int32 SplashBudget = MaxSplashBeamsPerFrame;
	bool bPrismChainDrawn = false;
	FVector2D PrismChainStart;
	bool bPrismDrawing = false;
	OrdinaryThisFrame = 0;
	ON_SCOPE_EXIT { bOrdinary = false; };
	for (const Pc::PcFieldEvent& E : C.Sim->FrameEvents)
	{
		const FVector2D At(E.X, E.Y), To(E.ToX, E.ToY);
		bOrdinary = E.Kind == K::Strike || E.Kind == K::Cleave || E.Kind == K::Splash || E.Kind == K::Spawned || E.Kind == K::PrismBurst
			|| E.Kind == K::KittenBlast || (E.Kind == K::Killed && !(E.Flags & Flag::Golden));
		// Not ordinary: a Catnip bomb (worklist A2, 2026-12-16: a full frame refused it), a boss's, a pounce's, a golden kill's.
		switch (E.Kind)
		{
		case K::Spawned:
			if (Pc::PiedPiperRadius(D, P) > 0.0)
			{
				Burst(C, At, PiedPiperColor, 34.0, 0.30, 2.5);
			}
			break;
		case K::Strike:
			if (E.Flags & Flag::Boss)
			{
				Swipe(C, At, To, D.Combat.BasePawReach, (E.Flags & Flag::Crit) != 0, (E.Flags & Flag::Earned) != 0);
				break;
			}
			if (E.Flags & Flag::Riddle)
			{
				Burst(C, To, ExecuteColor, 52.0, 0.3, 4.0);
			}
			if (E.Flags & Flag::Threshold)
			{
				Shards(C, To, ExecuteColor, 10, 260.0, 0.45, 620.0, 9.0, false);
				Burst(C, To, ExecuteColor, 46.0, 0.28, 4.0);
			}
			Swipe(C, At, To, D.Combat.BasePawReach * ((E.Flags & Flag::Echo) ? AnvilEchoReach : 1.0), (E.Flags & Flag::Crit) != 0,
				(E.Flags & Flag::Earned) != 0);
			break;
		case K::Cleave:
			Beam(C, At, To, HammerfallColor, 9.0);
			break;
		case K::Splash:
			if (SplashBudget > 0 && C.Budget > 0.0)
			{
				--SplashBudget;
				Beam(C, At, To, OverkillSplashColor, 4.0);
			}
			break;
		case K::PrismBeam:
			// _tick_prism draws one step's chain every PRISM_BEAM_DRAW_INTERVAL: the first chain of a frame whose cooldown
			// has run out (a chain starts again where the cat is).
			if (!bPrismChainDrawn && !bPrismDrawing && PrismCooldown <= 0.0)
			{
				bPrismDrawing = true;
				PrismChainStart = At;
				PrismCooldown = PrismBeamDrawInterval;
			}
			else if (bPrismDrawing && At.Equals(PrismChainStart, 1e-9))
			{
				bPrismDrawing = false;
				bPrismChainDrawn = true;
			}
			if (bPrismDrawing)
			{
				Beam(C, At, To, PrismColor, 7.0);
			}
			break;
		case K::PrismBurst:
			Burst(C, At, PrismColor, E.Value, 0.45, 5.0);
			break;
		case K::AuraPulse:
			Shock(C, E.Value);
			break;
		case K::Pounce:
		{
			const bool bAuto = (E.Flags & Flag::Auto) != 0;
			// Player.lock_after_pounce: the Cone of Shame's ring, as long as the root, round the cat (F39 fixed: D16).
			const double Lock = Pc::JobPounceLockSec(D, P);
			if (Lock > 0.0)
			{
				Burst(C, C.Cat, FColorG(0.85f, 0.25f, 0.25f, 0.55f), 70.0, Lock, 2.0, true);
			}
			Burst(C, At, FColorG(1.0f, 0.85f, 0.4f, bAuto ? 0.45f : 0.9f), E.Value, 0.28, 4.0);
			Slam(C, At, E.Value, bAuto);
			break;
		}
		case K::Killed:
		{
			if (E.Flags & Flag::Golden)
			{
				Burst(C, At, FColorG(1.0f, 0.88f, 0.35f, 1.0f), 130.0, 0.55, 5.0);
				Burst(C, At, FColorG(1.0f, 0.72f, 0.18f, 0.8f), 78.0, 0.4, 3.0);
				Shards(C, At, FColorG(1.0f, 0.86f, 0.32f, 1.0f), 26, 340.0, 1.10, 0.0, 16.0, true);
			}
			const bool bSignature = (E.Flags & Flag::Signature) != 0;
			Burst(C, At, bSignature ? FColorG(1.0f, 0.82f, 0.35f, 0.95f) : FColorG(0.85f, 0.88f, 1.0f, 0.8f), bSignature ? 34.0 : 20.0,
				bSignature ? 0.3 : 0.22, 2.5);
			auto Pop = [&](const TCHAR* Kind, const FColorG& Colour)
			{
				double& Last = PopLast.FindOrAdd(Kind, -1000.0);
				if (Clock - Last < BonusPopGapSec)
				{
					return;
				}
				Last = Clock;
				Shards(C, At, Colour, 7, 190.0, 0.45, 0.0, 6.0, true);
			};
			if (E.Flags & Flag::Bounty)
			{
				Pop(TEXT("bounty"), PopBounty);
			}
			if (E.Flags & Flag::Toyed)
			{
				Pop(TEXT("toyed"), PopToyed);
			}
			if ((E.Flags & Flag::Beam) && Pc::PrismKillMultiplier(D, P) > 1.0)
			{
				Pop(TEXT("spectrum"), PopSpectrum);
			}
			break;
		}
		case K::CatnipBomb:
			// B2 (the designer, 2026-12-17): the leaf burst. Was a translucent green burst and 16 green shards, which nearly
			// vanished on the green floors of the Backyard and the Park.
			CatnipBomb(C, At, E.Value);
			break;
		case K::KittenBlast:
			Burst(C, At, GibletsRed, E.Value, 0.3, 4.0);
			if (Clock - GibletsLast >= GibletsGapSec)
			{
				GibletsLast = Clock;
				Shards(C, At, GibletsRed, 14, E.Value * 2.4, 0.55, 1100.0, 6.0);
				Shards(C, At, GibletsChunk, 4, E.Value * 1.6, 0.6, 1500.0, 11.0);
			}
			break;
		case K::PoopDropped:
			PoopAt = At;
			PoopRadius = E.Value;
			PoopDuration = FMath::Max(E.ToX, 0.01);
			PoopLeft = PoopDuration;
			PoopTime = 0.0;
			// The swirl drops from under the unicorn's tail: the drawing faces left, so its back is +X unless it is turned.
			PoopBack = C.bCatFlip ? -1.0 : 1.0;
			PoopFrom = At + FVector2D(PoopBack * PawFxLook::PoopFromX, PawFxLook::PoopFromY) * PawLook::CatPx;
			PoopLand = At + FVector2D(PoopBack * PawFxLook::PoopLandX, PawFxLook::PoopLandY) * PawLook::CatPx;
			break;
		case K::AddSpawned:
			Burst(C, At, FColorG(0.75f, 0.45f, 1.0f, 0.9f), 70.0, 0.35, 3.0);
			break;
		case K::AddIntercepted:
			Burst(C, At, FColorG(0.85f, 0.62f, 1.0f, 0.95f), 60.0, 0.3, 3.0);
			break;
		case K::BossHealed:
			if (F.bBossUp)
			{
				Burst(C, At, FColorG(0.55f, 1.0f, 0.6f, 0.95f), 200.0, 0.5, 6.0);
			}
			break;
		case K::BossWindow:
		{
			const bool bNowVulnerable = (E.Flags & Flag::Shielded) == 0;
			Burst(C, At, bNowVulnerable ? FColorG(1.0f, 0.82f, 0.32f, 0.9f) : FColorG(0.45f, 0.85f, 1.0f, 0.75f), 150.0, 0.32, 5.0);
			break;
		}
		case K::BossPhase:
			Burst(C, At, FColorG(0.95f, 0.4f, 0.45f, 0.95f), 260.0, 0.5, 5.0);
			break;
		case K::BossDefeated:
		{
			// _play_boss_death_vfx: three rings, 0.12 s apart, each wider.
			const FColorG Colours[3] = { FColorG(1.0f, 0.95f, 0.8f, 0.95f), FColorG(1.0f, 0.7f, 0.3f, 0.85f), FColorG(0.9f, 0.4f, 0.7f, 0.7f) };
			for (int32 I = 0; I < 3; ++I)
			{
				Delayed.Add({ Clock + 0.12 * I, At, Colours[I], 180.0 + 170.0 * I });
			}
			break;
		}
		default:
			break;
		}
	}
}

void FPawVfx::Tick(const FContext& C)
{
	const Pc::PcGameData& D = *C.D;
	const Pc::PcProgress& P = *C.P;
	const Pc::PcField& F = C.Sim->Field;
	const double Dt = C.Dt;
	// The job ring (player.gd _on_job_taken): whenever the job worn changes.
	const Pc::PcJob* Job = Pc::EquippedJob(D, P);
	const std::string JobId = Job ? Job->Id : std::string();
	if (bJobKnown && JobId != LastJob && !JobId.empty())
	{
		Burst(C, C.Cat, JobColor(JobId), 96.0, 0.30, 3.0, true);
	}
	LastJob = JobId;
	bJobKnown = true;
	if (EdgeTier != F.TierIndex)
	{
		// VfxEdgeFire._ready: each biome's scene seeds its embers once, at the effects budget of that moment.
		EdgeTier = F.TierIndex;
		SeedEmbers(C.Budget);
	}
	if (Dt <= 0.0)
	{
		return;
	}
	Clock += Dt;
	for (int32 I = Effects.Num() - 1; I >= 0; --I)
	{
		Effects[I].Age += Dt;
		if (Effects[I].Age >= Effects[I].Life)
		{
			Effects.RemoveAt(I, EAllowShrinking::No); // order kept: it is the draw order
		}
	}
	for (int32 I = Delayed.Num() - 1; I >= 0; --I)
	{
		if (Clock >= Delayed[I].At)
		{
			Burst(C, Delayed[I].Where, Delayed[I].Color, Delayed[I].Radius, 0.55, 6.0);
			Delayed.RemoveAt(I);
		}
	}
	PrismCooldown -= Dt;

	// _tick_spawn_foresight: a slow pulse where the next special arrives.
	if (F.bForeseen && Pc::SpawnForesight(D, P) && F.ForeseenKind >= 0 && static_cast<size_t>(F.ForeseenKind) < D.Enemies.size())
	{
		const Pc::PcEnemy& Next = D.Enemies[static_cast<size_t>(F.ForeseenKind)];
		if (Next.bIsSignature || Next.bSparkle)
		{
			ForesightPulse -= Dt;
			if (ForesightPulse <= 0.0)
			{
				ForesightPulse = 0.5;
				Burst(C, FVector2D(F.ForeseenX, F.ForeseenY), FColorG(1.0f, 0.82f, 0.35f, 0.75f), 30.0, 0.45, 3.0);
			}
		}
	}
	// _tick_kitten_drag: a tether from each kitten to its quarry, every DRAG_TETHER_SEC.
	if (F.KDragSpeed > 0.0)
	{
		DragTether -= Dt;
		if (DragTether <= 0.0)
		{
			DragTether = DragTetherSec;
			for (int32 K = 0; K < static_cast<int32>(F.KActive.size()); ++K)
			{
				const int32 T = F.KTarget[K];
				if (!F.KActive[K] || T < 0 || static_cast<size_t>(T) >= F.Active.size() || !F.Active[T] || F.Serial[T] != F.KTargetSerial[K])
				{
					continue;
				}
				double KX = 0.0, KY = 0.0, MX = 0.0, MY = 0.0;
				C.Sim->KittenPos(K, KX, KY);
				C.Sim->MousePos(T, MX, MY);
				Beam(C, FVector2D(KX, KY), FVector2D(MX, MY), DragTetherColor, 3.5);
			}
		}
	}
	// _tick_infestation_pulse: the rush's ring round the cat, faster as it builds.
	const double Rush = P.InfestationBonus;
	if (Rush < RushVisibleAt)
	{
		RushPulse = 0.0;
	}
	else if ((RushPulse -= Dt) <= 0.0)
	{
		RushPulse = FMath::Max(RushPulseSec / (1.0 + Rush), 0.18);
		const double Strength = D.Code.InfestationCeiling > 0.0 ? FMath::Clamp(Rush / D.Code.InfestationCeiling, 0.0, 1.0) : 0.0;
		Burst(C, C.Cat, FColorG(0.86f, 0.60f, 0.40f, static_cast<float>(0.30 + 0.45 * Strength)), 90.0 + 60.0 * Strength, 0.45, 3.0);
	}

	// AuraRing: polled, the rainbow's clock always running.
	AuraTime += Dt;
	AuraPoll -= Dt;
	if (AuraPoll <= 0.0)
	{
		AuraPoll = AuraPollSec;
		AuraRadius = Pc::AuraRadius(D, P);
		bAuraRainbow = Pc::IsUnicornOwned(P);
		bAuraOwned = Pc::IsAuraOwned(P);
	}
	if (PoopLeft > 0.0)
	{
		PoopTime += Dt;
		PoopLeft -= Dt;
	}
	TelegraphTime += Dt;
	EdgeTime += Dt;
	bEdgeFire = Pc::CardEffectValue(D, P, Pc::CardEffect::EDGE_BURN) > 0.0 && C.Budget > 0.0;

	// GoldenSparkle, one per golden mouse on the field (set_active on each activation: a new life starts afresh).
	TSet<int32> Golden;
	for (const int32 S : F.Live)
	{
		if (!D.Enemies[static_cast<size_t>(F.Kind[S])].bSparkle)
		{
			continue;
		}
		Golden.Add(S);
		FSparkle& Sp = SparkleState.FindOrAdd(S);
		if (!Sp.bSeen || Sp.Serial != F.Serial[S])
		{
			Sp = FSparkle();
			Sp.Serial = F.Serial[S];
			Sp.bSeen = true;
		}
		double X = 0.0, Y = 0.0;
		C.Sim->MousePos(S, X, Y);
		Sp.Time += Dt;
		for (int32 I = Sp.Trail.Num() - 1; I >= 0; --I)
		{
			Sp.Trail[I].Age += Dt;
			if (Sp.Trail[I].Age >= TrailLifetime)
			{
				Sp.Trail.RemoveAt(I);
			}
		}
		Sp.TrailTimer -= Dt;
		if (Sp.TrailTimer <= 0.0)
		{
			Sp.TrailTimer = TrailInterval;
			FSparkle::FFleck Fl;
			Fl.Pos = FVector2D(X + Random.FRandRange(-6.0f, 6.0f), Y + Random.FRandRange(-6.0f, 6.0f));
			Fl.Size = Random.FRandRange(1.4f, 2.8f);
			Sp.Trail.Add(Fl);
			if (Sp.Trail.Num() > TrailMax)
			{
				Sp.Trail.RemoveAt(0);
			}
		}
	}
	for (auto It = SparkleState.CreateIterator(); It; ++It)
	{
		if (!Golden.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
}

void FPawVfx::DrawEffect(const FFx& E, const FContext& C, FPawFxCanvas& Out) const
{
	const double T = FMath::Clamp(E.Age / E.Life, 0.0, 1.0);
	switch (E.Kind)
	{
	case EKind::Burst:
	{
		// TRANS_CUBIC / EASE_OUT on both the radius (0 -> end) and the alpha (1 -> 0).
		const double Ease = EaseOutCubic(T);
		const double R = E.Radius * Ease;
		if (R <= 0.0)
		{
			return;
		}
		// A ring on the cat is drawn round the cat where it is now: Godot's added its spawn point to the cat's position, so it
		// drew at twice the cat's position (F39, a Godot fault the port does not copy: D16).
		const FVector2D Centre = E.bA ? C.Cat : E.At;
		// As many segments as its size shows (a 20-unit ring at 18 is round to a third of a unit; 48 from 80 units up).
		Out.Arc(Centre, R, 0.0, Tau, FMath::Clamp(FMath::CeilToInt32(R * 0.5) + 8, 16, BurstSegments), Scaled(E.Color, 1.0 - Ease), E.Width);
		return;
	}
	case EKind::Shock:
	{
		// Thunderclap (playtest 2026-11-26, note 32): the ring sweeps from a fifth of the aura out to just past its edge and
		// keeps its strength for PulseHold of its life (the first try's faded as it grew, gone inside the cat), over a flash
		// of the aura's yellow in its first third. Round the cat where it is now (the aura goes with it).
		const FVector2D ShockAt = E.bA ? C.Cat : E.At;
		const double R = E.Radius * (0.2 + 0.85 * EaseOutCubic(T));
		const double Strength = T < PawFxLook::PulseHold ? 1.0 : FMath::Max(0.0, 1.0 - (T - PawFxLook::PulseHold) / (1.0 - PawFxLook::PulseHold));
		if (T < 1.0 / 3.0)
		{
			Out.Circle(ShockAt, R, Scaled(PawFxLook::PulseFlash, 1.0 - T * 3.0));
		}
		if (Strength <= 0.0 || R <= 0.0)
		{
			return;
		}
		Out.Arc(ShockAt, R, 0.0, Tau, BurstSegments, Scaled(InkColor, Strength), PawFxLook::PulseRingWidth + 2.0 * PawFxLook::PulseInkEdge);
		Out.Arc(ShockAt, R, 0.0, Tau, BurstSegments, Scaled(PawFxLook::PulseRing, Strength), PawFxLook::PulseRingWidth);
		return;
	}
	case EKind::Slam:
	{
		const double Fade = 1.0 - T;
		const double BaseAlpha = E.bA ? 0.55 : 1.0;
		const double Grow = 1.0 - FMath::Pow(1.0 - T, 3.0);
		const double R = E.Radius * (0.25 + 0.75 * Grow);
		TArray<FVector2D, TInlineAllocator<49>> Ring;
		for (int32 I = 0; I < 49; ++I)
		{
			const double A = Tau * I / 48.0;
			Ring.Add(E.At + FVector2D(FMath::Cos(A) * R, FMath::Sin(A) * R * SlamSquash));
		}
		const double W = SlamRingWidth * (1.0 - 0.6 * T);
		Out.Polyline(Ring, WithAlpha(InkColor, 0.8 * Fade * BaseAlpha), W + SlamInkEdge * 2.0);
		Out.Polyline(Ring, WithAlpha(SlamRingColor, Fade * BaseAlpha), W);
		const double Reach = FMath::Clamp(T / 0.2, 0.0, 1.0);
		for (const TArray<FVector2D>& Crack : E.Cracks)
		{
			TArray<FVector2D, TInlineAllocator<8>> Pts;
			const int32 N = Crack.Num();
			const double Upto = 1.0 + (N - 1) * Reach;
			for (int32 I = 0; I < N && I <= Upto; ++I)
			{
				Pts.Add(E.At + Crack[I] * E.Radius);
			}
			if (Pts.Num() >= 2)
			{
				Out.Polyline(Pts, WithAlpha(InkColor, 0.85 * Fade * BaseAlpha), 3.5);
			}
		}
		return;
	}
	case EKind::Swipe:
	{
		if (T <= 0.0 || T >= 1.0)
		{
			return;
		}
		// 2026-12-01 ("make the basic attack arc much more visible"): the lead sweeps through the victim's side fast (eased out,
		// done by 60 % of the life), the arc trailing it a crescent on its ink edge over a soft swoosh filling the swept band;
		// it holds full strength for StrikeSolid of its life, then fades and thins.
		auto World = [&E](const FVector2D& Local) { return E.At + Rotate(Local, E.Angle); };
		const FColorG Stroke = E.bA ? PawFxLook::Crit : PawFxLook::StrikeArc; // D18: the concept's white (Godot's: SwipeColor)
		const double Late = FMath::Max(0.0, (T - PawFxLook::StrikeSolid) / (1.0 - PawFxLook::StrikeSolid));
		const double Alpha = 1.0 - Late;
		const double Width = PawFxLook::StrikeArcWidth * (E.bB ? EarnedWidthScale : E.bA ? CritWidthScale : 1.0) * (1.0 - 0.5 * Late);
		const double Lead = -PawFxLook::StrikeSweep * 0.5 + PawFxLook::StrikeSweep * PawLook::CubicEaseOut(T / 0.6);
		const double Span = PawFxLook::StrikeArcSpan;
		const double Start = Lead - Span;
		constexpr int32 N = SwipeSegments;
		const double Inner = E.Radius * PawFxLook::StrikeSwooshInner;
		// The arc goes round the cat where it is now (it sweeps round its body, which may have moved on since the strike); the
		// claw slashes stay on the victim where it was struck.
		auto At = [&](double A, double R) { return C.Cat + Rotate(FVector2D(FMath::Cos(A), FMath::Sin(A)) * R, E.Angle); };
		// The swoosh: the band under the arc, clear at its tail, strongest at the lead.
		for (int32 I = 0; I < N; ++I)
		{
			const double A0 = Start + Span * I / N, A1 = Start + Span * (I + 1) / N;
			const FVector2D Q[4] = { At(A0, Inner), At(A0, E.Radius), At(A1, E.Radius), At(A1, Inner) };
			const double S0 = PawFxLook::StrikeSwooshAlpha * Alpha * I / N, S1 = PawFxLook::StrikeSwooshAlpha * Alpha * (I + 1) / N;
			const FColorG Cs[4] = { WithAlpha(Stroke, 0.0), WithAlpha(Stroke, S0), WithAlpha(Stroke, S1), WithAlpha(Stroke, 0.0) };
			Out.Polygon(Q, Cs);
		}
		// The crescent: thickest in the middle, pointed at both ends; its ink edge first, then the white.
		const FColorG Ink = InkColor;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const double Edge = Pass == 0 ? PawFxLook::StrikeArcInk : 0.0;
			const FColorG Colour = Pass == 0 ? WithAlpha(Ink, 0.9 * Alpha) : Scaled(Stroke, Alpha);
			for (int32 I = 0; I < N; ++I)
			{
				const double A0 = Start + Span * I / N, A1 = Start + Span * (I + 1) / N;
				const double H0 = Width * 0.5 * FMath::Pow(FMath::Sin(UE_DOUBLE_PI * I / N), 0.7) + Edge;
				const double H1 = Width * 0.5 * FMath::Pow(FMath::Sin(UE_DOUBLE_PI * (I + 1) / N), 0.7) + Edge;
				const FVector2D Q[4] = { At(A0, E.Radius - H0), At(A0, E.Radius + H0), At(A1, E.Radius + H1), At(A1, E.Radius - H1) };
				Out.Polygon(Q, Colour);
			}
		}
		// _draw_claws: three slashes on the victim, growing in after CLAW_AT of the sweep.
		if (T >= ClawAt && E.Dist > 0.0)
		{
			const double Grow = FMath::Clamp((T - ClawAt) / 0.2, 0.0, 1.0);
			const FVector2D Centre(E.Dist, 0.0);
			const FVector2D Along = FVector2D(1.0, -1.0).GetSafeNormal();
			const FVector2D Across(Along.Y, -Along.X);
			const double ClawW = PawFxLook::StrikeClawWidth * Width / PawFxLook::StrikeArcWidth;
			for (int32 I = 0; I < ClawCount; ++I)
			{
				const FVector2D Off = Across * PawFxLook::StrikeClawGap * (I - (ClawCount - 1) * 0.5);
				const FVector2D Half = Along * PawFxLook::StrikeClawLength * 0.5;
				const FVector2D A = Centre + Off - Half;
				const FVector2D B = A + Along * PawFxLook::StrikeClawLength * Grow;
				if (PawFxLook::StrikeSlashInk) // D18: the concept's slashes, ink with no colour inside
				{
					Out.Line(World(A), World(B), WithAlpha(Ink, Alpha), ClawW);
					continue;
				}
				Out.Line(World(A), World(B), WithAlpha(Ink, 0.85 * Alpha), ClawW + PawFxLook::StrikeArcInk);
				Out.Line(World(A), World(B), Scaled(Stroke, Alpha), ClawW);
			}
		}
		// Restyle D3: the clutching paw (ui_cursor_paw_closed's drawing) at the arc's tip, its toes along the motion, on top.
		// Off since D18 (the concept's swipe has none): PawFxLook::StrikePaw.
		if (PawFxLook::StrikePaw)
		{
			DrawStrikePaw(Out, World(FVector2D(FMath::Cos(Lead), FMath::Sin(Lead)) * E.Radius),
				Rotate(FVector2D(-FMath::Sin(Lead), FMath::Cos(Lead)), E.Angle), FMath::Min(1.0, Alpha * PawFxLook::StrikePawFadeGain));
		}
		return;
	}
	case EKind::Beam:
	{
		const FVector2D Along = E.To - E.At;
		if (Along.Size() < MinLengthPx)
		{
			return;
		}
		const double Alpha = 1.0 - T;
		const FVector2D Side = FVector2D(Along.Y, -Along.X).GetSafeNormal(); // Vector2.orthogonal()
		const double HalfRoot = E.Width * 0.5, HalfTip = HalfRoot * TipFraction;
		const FVector2D Wide[4] = { E.At + Side * HalfRoot * 2.0, E.To + Side * HalfTip * 2.0, E.To - Side * HalfTip * 2.0,
			E.At - Side * HalfRoot * 2.0 };
		const FVector2D Quad[4] = { E.At + Side * HalfRoot, E.To + Side * HalfTip, E.To - Side * HalfTip, E.At - Side * HalfRoot };
		Out.Polygon(Wide, Scaled(E.Color, Alpha * 0.35));
		Out.Polygon(Quad, Scaled(E.Color, Alpha));
		return;
	}
	case EKind::CatnipBomb:
	{
		// The leaf burst over the creatures (its wash on the ground: DrawBombWash). Seconds from the kill.
		using namespace PawFxLook;
		const double Sec = E.Age, R = E.Radius;
		const double FlashAlpha = 1.0 - FMath::Clamp(Sec / BombFlashSec, 0.0, 1.0);
		if (FlashAlpha > 0.0)
		{
			const double Rf = R * (BombFlashFrom + BombFlashGrow * EaseOutOver(Sec, BombFlashSec));
			Out.Circle(E.At, Rf, Scaled(BombFlash, FlashAlpha));
			Out.Arc(E.At, Rf - BombFlashInk * 0.5, 0.0, Tau, BombRingSegments, WithAlpha(InkColor, FlashAlpha), BombFlashInk);
		}
		const double BandAlpha = FadeBetween(Sec, BombRingFade);
		if (BandAlpha > 0.0)
		{
			// The ring's outer ink edge on Outer, which runs out to the reach and stops there.
			const double Outer = R * (BombRingFrom + (1.0 - BombRingFrom) * EaseOutOver(Sec, BombRingGrowSec));
			const double Mid = Outer - BombRingInk - BombRingWidth * 0.5;
			if (Mid > 0.0)
			{
				Out.Arc(E.At, Mid, 0.0, Tau, BombRingSegments, WithAlpha(InkColor, BandAlpha), BombRingWidth + 2.0 * BombRingInk);
				Out.Arc(E.At, Mid, 0.0, Tau, BombRingSegments, Scaled(BombRing, BandAlpha), BombRingWidth);
			}
		}
		const double LeafAlpha = FadeBetween(Sec, BombLeafFade);
		if (LeafAlpha <= 0.0 || Sec <= 0.0)
		{
			return;
		}
		const double Throw = EaseOutOver(Sec, BombLeafThrowSec);
		TArray<FVector2D, TInlineAllocator<64>> Blade;
		for (const FShard& Leaf : E.Pieces)
		{
			const FVector2D Centre = E.At + Leaf.Dir * Leaf.Speed * Throw;
			const double Turn = Leaf.Phase + Leaf.Spin * Sec;
			Blade.Reset();
			for (const auto& P : BombLeafPoints)
			{
				Blade.Add(Centre + Rotate(FVector2D(P[0], P[1]) * BombLeafPx, Turn));
			}
			Out.Fan(Centre, Blade, Scaled(BombLeaf, LeafAlpha));
			const FVector2D Close = Blade[0]; // a copy: TArray refuses to add one of its own elements
			Blade.Add(Close);
			Out.Polyline(Blade, WithAlpha(InkColor, LeafAlpha), BombLeafInk);
			Out.Line(Centre + Rotate(FVector2D(-0.42, 0.0) * BombLeafPx, Turn), Centre + Rotate(FVector2D(0.38, 0.0) * BombLeafPx, Turn),
				Scaled(BombLeafVein, LeafAlpha), BombLeafVeinPx);
		}
		return;
	}
	case EKind::Shards:
	{
		const double Elapsed = T * E.Life, Fade = 1.0 - T;
		for (const FShard& S : E.Pieces)
		{
			FVector2D Off = S.Dir * S.Speed * Elapsed;
			Off.Y += 0.5 * E.Gravity * Elapsed * Elapsed;
			double Alpha = Fade;
			if (E.bA)
			{
				Alpha *= 0.55 + 0.45 * FMath::Sin(S.Phase + Elapsed * 18.0);
			}
			const double Half = E.Size * S.Scale * 0.5;
			const double Turn = S.Spin * Elapsed;
			const FVector2D Pts[4] = { E.At + Off + Rotate(FVector2D(0.0, -Half), Turn), E.At + Off + Rotate(FVector2D(Half * 0.6, 0.0), Turn),
				E.At + Off + Rotate(FVector2D(0.0, Half), Turn), E.At + Off + Rotate(FVector2D(-Half * 0.6, 0.0), Turn) };
			Out.Polygon(Pts, Scaled(E.Color, FMath::Clamp(Alpha, 0.0, 1.0)));
		}
		return;
	}
	}
}

void FPawVfx::DrawBombWash(const FFx& E, FPawFxCanvas& Under) const
{
	// The Catnip Bomb's light wash on the ground over what it hits (B2): up over BombWashInSec, out to the reach, then gone.
	using namespace PawFxLook;
	const double Sec = E.Age;
	const double Alpha = FadeBetween(Sec, BombWashFade) * FMath::Clamp(Sec / BombWashInSec, 0.0, 1.0);
	const double R = E.Radius * EaseOutOver(Sec, BombWashGrowSec);
	if (Alpha > 0.0 && R > 0.0)
	{
		Under.Circle(E.At, R, Scaled(BombWash, Alpha));
	}
}

void FPawVfx::DrawPoopRing(FPawFxCanvas& Out) const
{
	using namespace PawFxLook;
	// Rainbow Poop (designer, 2026-12-05: "a rainbow poop should appear at the end on the horse and the effect ring should
	// have a rainbow"). The ring at the zone's true reach (where the cat stood: the damage's centre), on the ground, growing
	// out on the drop and fading at the end; the swirl (DrawPoopSwirl) falls from under the tail to behind it.
	const double Fade = FMath::Clamp(PoopLeft / RingFadeSec, 0.0, 1.0);
	const double Grow = 1.0 - FMath::Pow(1.0 - FMath::Clamp(PoopTime / RingGrowSec, 0.0, 1.0), 3.0);
	const double R = PoopRadius * Grow;
	const double Bands = 6.0 * RingBandPx;
	const double Inner = R - RingInkPx * 2.0 - Bands;
	// Inside: the six colours as faint rings side by side (never stacked, so they stay colours), flowing outward.
	if (Inner > 1.0)
	{
		const double Width = Inner / 6.0;
		const double Flow = PoopTime * RingFlow;
		const int32 Cycle = FMath::FloorToInt32(Flow);
		const double Phase = Flow - Cycle;
		for (int32 K = 0; K <= 6; ++K)
		{
			const double Lo = FMath::Max(0.0, (K - 1 + Phase) * Width);
			const double Hi = FMath::Min(Inner, (K + Phase) * Width);
			if (Hi <= Lo)
			{
				continue;
			}
			// Red outermost, as the bands: a ring keeps its colour as it moves out (the index follows K - Cycle).
			const int32 Index = 5 - (((K - Cycle) % 6) + 6) % 6;
			const FColorG Col = WithAlpha(Rainbow[Index], RingFillAlpha * Fade);
			if (Lo < 0.5)
			{
				Out.Circle(PoopAt, Hi, Col);
			}
			else
			{
				Out.Arc(PoopAt, (Lo + Hi) * 0.5, 0.0, Tau, PoopSegments, Col, Hi - Lo);
			}
		}
	}
	// The rim: six solid bands, red outside to violet inside, between two ink lines.
	if (R > Bands + RingInkPx * 2.0)
	{
		Out.Arc(PoopAt, R - RingInkPx * 0.5, 0.0, Tau, PoopSegments, WithAlpha(RingInk, RingAlpha * Fade), RingInkPx);
		for (int32 I = 0; I < 6; ++I)
		{
			Out.Arc(PoopAt, R - RingInkPx - (I + 0.5) * RingBandPx, 0.0, Tau, PoopSegments, WithAlpha(Rainbow[I], RingAlpha * Fade),
				RingBandPx + 0.6); // a hair wider: no gap between bands
		}
		Out.Arc(PoopAt, Inner + RingInkPx * 0.5, 0.0, Tau, PoopSegments, WithAlpha(RingInk, RingAlpha * Fade), RingInkPx);
	}

}

void FPawVfx::DrawPoopSwirl(FPawFxCanvas& Out) const
{
	using namespace PawFxLook;
	// The swirl: falls under gravity, growing; lands with a squash that springs back; shrinks away as the ring fades. Drawn
	// over the creatures: the cat turns only by the stick (with the mouse it keeps facing left), so it often walks back over
	// what it dropped, and a swirl on the ground hid under the unicorn (the take of 2026-12-05).
	const double Fade = FMath::Clamp(PoopLeft / RingFadeSec, 0.0, 1.0);
	FVector2D At = PoopLand;
	double ScaleX = 1.0, ScaleY = 1.0;
	if (PoopTime < PoopFallSec)
	{
		const double U = PoopTime / PoopFallSec;
		At = FVector2D(FMath::Lerp(PoopFrom.X, PoopLand.X, U), FMath::Lerp(PoopFrom.Y, PoopLand.Y, U * U));
		ScaleX = ScaleY = FMath::Lerp(PoopFallScale, 1.0, U);
	}
	else if (PoopTime < PoopFallSec + PoopSettleSec)
	{
		const double S = (PoopTime - PoopFallSec) / PoopSettleSec;
		const double Squash = PoopSquash * (1.0 - S) * (1.0 - S) * FMath::Cos(S * Tau);
		ScaleX = 1.0 + Squash;
		ScaleY = 1.0 - Squash;
	}
	const double Away = Fade * Fade * (3.0 - 2.0 * Fade);
	ScaleX *= Away * PoopBack;
	ScaleY *= Away;
	if (Away <= 0.0)
	{
		return;
	}
	TArray<FVector2D, TInlineAllocator<64>> Points;
	for (const FPoopPart& Part : PoopParts)
	{
		Points.Reset();
		for (int32 I = 0; I < Part.Count; ++I)
		{
			Points.Add(At + FVector2D(PoopPoints[Part.First + I][0] * ScaleX, PoopPoints[Part.First + I][1] * ScaleY));
		}
		Out.Polygon(Points, FColorG(Part.R / 255.0f, Part.G / 255.0f, Part.B / 255.0f, 1.0f));
	}
	// Sparkles round it once it has landed, each twinkling in turn.
	if (PoopTime >= PoopFallSec)
	{
		static constexpr double Spots[3][2] = { { -0.55, -0.80 }, { 0.62, -0.95 }, { 0.70, -0.25 } }; // shares of PoopPx
		for (int32 G = 0; G < FMath::Min(PoopGlints, 3); ++G)
		{
			const double Tw = FMath::Sin((PoopTime / PoopGlintSec + static_cast<double>(G) / PoopGlints) * Tau);
			if (Tw <= 0.0)
			{
				continue;
			}
			const FVector2D C = PoopLand + FVector2D(Spots[G][0] * PoopBack, Spots[G][1]) * PoopPx * Away;
			const double Size = PoopGlintPx * Tw * Away;
			FVector2D Star[8];
			for (int32 P = 0; P < 8; ++P)
			{
				const double A = P * Tau / 8.0 - Tau / 4.0;
				Star[P] = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (P % 2 == 0 ? Size : Size * 0.28);
			}
			Out.Fan(C, Star, PoopGlint);
		}
	}
}

void FPawVfx::DrawAura(const FContext& C, FPawFxCanvas& Out) const
{
	// 2026-12-01 ("make the aura effect much more visible"): a stronger fill that breathes, its edge feathered to clear (note
	// 31: no ring of its own), and a soft wave rolling out from inside it to its edge, one after another. Effects off: the
	// fill alone, still (it shows the aura's reach, which is play).
	const bool bMoves = C.Budget > 0.0;
	const double Breath = bMoves ? 1.0 + PawFxLook::AuraBreathe * FMath::Sin(AuraTime * Tau * PawFxLook::AuraBreatheHz) : 1.0;
	const double BaseHue = Fposmod(AuraTime * RainbowHueCycle, 1.0);
	const FColorG Fill = bAuraRainbow ? WithAlpha(FPawFxCanvas::FromHsv(BaseHue, RainbowSaturation, 1.0), PawFxLook::AuraLift.A)
		: PawFxLook::AuraLift;
	Out.FeatherDisc(C.Cat, AuraRadius, AuraRadius * PawFxLook::AuraFeather, WithAlpha(Fill, Fill.A * Breath));
	// The rim glow: strongest toward the edge, where the aura shows past the cat's body; soft both ways (no line).
	auto RingAt = [&](double R, const FColorG& Colour, double Width, double Feather)
	{
		TArray<FVector2D, TInlineAllocator<AuraSegments + 1>> Ring;
		TArray<FLinearColor, TInlineAllocator<AuraSegments + 1>> Colours;
		for (int32 I = 0; I <= AuraSegments; ++I)
		{
			const double A = Tau * I / AuraSegments;
			Ring.Add(C.Cat + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R);
			Colours.Add(Colour);
		}
		Out.Polyline(Ring, Colours, Width, Feather);
	};
	RingAt(AuraRadius * PawFxLook::AuraRimAt, WithAlpha(Fill, PawFxLook::AuraRimAlpha * Breath), AuraRadius * PawFxLook::AuraRimWidth,
		AuraRadius * PawFxLook::AuraRimFeather);
	if (bMoves)
	{
		const double Phase = Fposmod(AuraTime / PawFxLook::AuraWaveSec, 1.0);
		const double R = AuraRadius * (PawFxLook::AuraWaveFrom + (1.0 - PawFxLook::AuraWaveFrom) * Phase);
		const double Strength = FMath::Min(1.0, Phase / 0.12) * (1.0 - 0.8 * Phase);
		const FColorG Wave = bAuraRainbow ? WithAlpha(FPawFxCanvas::FromHsv(Fposmod(BaseHue + 0.25, 1.0), RainbowSaturation, 1.0),
			PawFxLook::AuraWave.A) : PawFxLook::AuraWave;
		RingAt(R, WithAlpha(Wave, Wave.A * Strength), AuraRadius * PawFxLook::AuraWaveWidth, AuraRadius * PawFxLook::AuraWaveFeather);
	}
	if (bAuraRainbow)
	{
		// The Unicorn's rainbow ring keeps the first try's look.
		const double Step = Tau / RainbowArcCount;
		for (int32 I = 0; I < RainbowArcCount; ++I)
		{
			const double Hue = Fposmod(BaseHue + static_cast<double>(I) / RainbowArcCount * RainbowArcSpan, 1.0);
			Out.Arc(C.Cat, AuraRadius, Step * I, Step * I + Step * 1.05, FMath::Max(4, AuraSegments / RainbowArcCount),
				WithAlpha(FPawFxCanvas::FromHsv(Hue, RainbowSaturation, 1.0), RainbowRingAlpha), RainbowRingWidth);
		}
		return;
	}
	if (PawFxLook::AuraInkEdge > 0.0) // D3's Plum edge; the Sticker ring has none (D18)
	{
		Out.Arc(C.Cat, AuraRadius, 0.0, Tau, AuraSegments, WithAlpha(InkColor, PawFxLook::AuraInkAlpha),
			PawFxLook::AuraRingWidth + PawFxLook::AuraInkEdge * 2.0);
	}
	if (PawFxLook::AuraRingWidth > 0.0)
	{
		Out.Arc(C.Cat, AuraRadius, 0.0, Tau, AuraSegments, PawFxLook::AuraRing, PawFxLook::AuraRingWidth);
	}
}

void FPawVfx::Draw(const FContext& C, FPawFxCanvas& Ground, FPawFxCanvas& Under, FPawFxCanvas& Over)
{
	const Pc::PcGameData& D = *C.D;
	const Pc::PcField& F = C.Sim->Field;
	Ground.Reset();
	Under.Reset();
	Over.Reset();

	// GROUND: Edge Burn (the scene's node, before the creatures in the tree: under their shadows).
	Ground.SetZ(UPawSpriteRenderer::GroundFxZ);
	const Pc::PcRect& B = F.Bounds;
	if (bEdgeFire && B.W > EdgeBurnBandPx * 2.0 && B.H > EdgeBurnBandPx * 2.0)
	{
		const double Breath = 1.0 + FMath::Sin(EdgeTime * Tau * BreathPerSec) * BreathDepth;
		const FColorG Hot = WithAlpha(FireColor, EdgeAlpha * Breath), Cold = WithAlpha(FireColor, 0.0);
		const double Band = EdgeBurnBandPx;
		const FVector2D O0(B.X, B.Y), O1(B.X + B.W, B.Y + B.H), I0(B.X + Band, B.Y + Band), I1(B.X + B.W - Band, B.Y + B.H - Band);
		const FColorG Cols[4] = { Hot, Hot, Cold, Cold };
		const FVector2D Strips[4][4] = {
			{ FVector2D(O0.X, O0.Y), FVector2D(O1.X, O0.Y), FVector2D(I1.X, I0.Y), FVector2D(I0.X, I0.Y) },
			{ FVector2D(O0.X, O1.Y), FVector2D(O1.X, O1.Y), FVector2D(I1.X, I1.Y), FVector2D(I0.X, I1.Y) },
			{ FVector2D(O0.X, O0.Y), FVector2D(O0.X, O1.Y), FVector2D(I0.X, I1.Y), FVector2D(I0.X, I0.Y) },
			{ FVector2D(O1.X, O0.Y), FVector2D(O1.X, O1.Y), FVector2D(I1.X, I1.Y), FVector2D(I1.X, I0.Y) },
		};
		for (const auto& S : Strips)
		{
			Ground.Polygon(S, Cols);
		}
		// The embers: drifting round the perimeter, set into the band by their depth.
		const double Perimeter = 2.0 * (B.W + B.H);
		const double Drift = Perimeter > 0.0 ? EmberDriftPerSec / Perimeter : 0.0;
		const FVector2D InnerCentre((I0.X + I1.X) * 0.5, (I0.Y + I1.Y) * 0.5);
		const int32 Shown = FMath::RoundToInt(Embers.Num() * C.Budget);
		for (int32 I = 0; I < Shown && I < Embers.Num(); ++I)
		{
			const FEmber& Em = Embers[I];
			double Dd = Fposmod(Em.T + EdgeTime * Drift, 1.0) * Perimeter;
			FVector2D At;
			if (Dd < B.W) { At = FVector2D(B.X + Dd, B.Y); }
			else if ((Dd -= B.W) < B.H) { At = FVector2D(B.X + B.W, B.Y + Dd); }
			else if ((Dd -= B.H) < B.W) { At = FVector2D(B.X + B.W - Dd, B.Y + B.H); }
			else { Dd -= B.W; At = FVector2D(B.X, B.Y + B.H - Dd); }
			At += (InnerCentre - At).GetSafeNormal() * (Band * Em.Depth * 0.8);
			const double Pulse = 0.75 + 0.25 * FMath::Sin(EdgeTime * 2.1 + Em.Phase);
			Ground.Circle(At, Em.Size * Pulse, WithAlpha(FireColor, 0.42 * Breath * (0.4 + 0.6 * (1.0 - Em.Depth))));
		}
	}

	// UNDER: the aura (2026-12-01: on the ground, so a strong fill shows its reach without tinting the enemies in it), the
	// poop zone, then the damage zones (after the enemies in the tree: over their shadows).
	Under.SetZ(UPawSpriteRenderer::UnderFxZ);
	if (PawFxLook::AuraOnGround && bAuraOwned && AuraRadius > 0.0)
	{
		DrawAura(C, Under);
	}
	if (PoopLeft > 0.0 && PoopRadius > 0.0)
	{
		DrawPoopRing(Under);
	}
	for (const Pc::PcDamageZone& Z : F.Zones)
	{
		const double Life = Z.Duration > 0.0 ? FMath::Clamp(Z.Remaining / Z.Duration, 0.0, 1.0) : 0.0;
		if (Z.Radius <= 0.0 || Life <= 0.0)
		{
			continue;
		}
		// PawFxLook (tools/art/fx_look.py): Ember Trail red (playtest 2026-11-26, note 39), the crater orange, the echo pale.
		const FColorG Base = Z.Kind == Pc::PcZoneKind::Trail ? PawFxLook::ZoneTrail
			: Z.Kind == Pc::PcZoneKind::Crater ? PawFxLook::ZoneCrater : PawFxLook::ZoneEcho;
		const FVector2D At(Z.X, Z.Y);
		Under.Circle(At, Z.Radius, Scaled(Base, 0.28 * Life));
		for (int32 I = 0; I < ZoneBands; ++I)
		{
			const double T = static_cast<double>(I + 1) / ZoneBands;
			Under.Arc(At, Z.Radius * T, 0.0, Tau, ZoneSegments, Scaled(Base, 0.85 * Life * T), ZoneRingWidth);
		}
	}
	// The Catnip Bomb's wash (B2), on the ground under what it hits.
	for (const FFx& E : Effects)
	{
		if (E.Kind == EKind::CatnipBomb)
		{
			DrawBombWash(E, Under);
		}
	}

	// OVER, in Godot's z order. The Lone Hunter's halo (z 1, drawn before its kitten).
	using namespace PawLook;
	for (int32 K = 0; K < static_cast<int32>(F.KActive.size()); ++K)
	{
		if (!F.KActive[K] || !F.KLone[K])
		{
			continue;
		}
		double X = 0.0, Y = 0.0;
		C.Sim->KittenPos(K, X, Y);
		Over.SetZ(UPawSpriteRenderer::BodyZ(Order(ZKitten, K) - 0.5));
		for (const auto& Ring : HaloRings)
		{
			Over.Circle(FVector2D(X, Y), KittenPx * Ring[0], WithAlpha(HaloColour, Ring[1]));
		}
	}
	// The aura: on the ground since 2026-12-01 (PawFxLook::AuraOnGround, drawn first in the UNDER band above), else as the
	// first try drew it (z 2, behind the cat: show_behind_parent).
	if (!PawFxLook::AuraOnGround && bAuraOwned && AuraRadius > 0.0)
	{
		Over.SetZ(UPawSpriteRenderer::BodyZ(Order(ZCat, 0.0) - 0.5));
		DrawAura(C, Over);
	}
	// Rainbow Poop's swirl: over the cat's body (under its weapon and hat), over the creatures.
	if (PoopLeft > 0.0 && PoopRadius > 0.0)
	{
		Over.SetZ(UPawSpriteRenderer::BodyZ(Order(ZCat, 900.0)));
		DrawPoopSwirl(Over);
	}
	// The golden sparkles (z 2, children of the mice: after the cat in the tree), then the slams (z 2, spawned later still).
	Over.SetZ(UPawSpriteRenderer::BodyZ(Order(ZCat, 1000.0)));
	for (const TPair<int32, FSparkle>& Pair : SparkleState)
	{
		const FSparkle& Sp = Pair.Value;
		const int32 S = Pair.Key;
		// Only while that slot is still this golden mouse (a travel or a kill since the last tick leaves a stale entry).
		if (S < 0 || static_cast<size_t>(S) >= F.Active.size() || !F.Active[S] || F.Serial[S] != Sp.Serial)
		{
			continue;
		}
		double X = 0.0, Y = 0.0;
		C.Sim->MousePos(Pair.Key, X, Y);
		const FVector2D At(X, Y);
		for (const FSparkle::FFleck& Fl : Sp.Trail)
		{
			const double Life = 1.0 - Fl.Age / TrailLifetime;
			Over.Circle(Fl.Pos, Fl.Size * Life, WithAlpha(GoldCore, Life * 0.7));
		}
		const double Breathe = SparkleHalo + FMath::Sin(Sp.Time * 3.2) * HaloBreathe;
		Over.Circle(At, Breathe, WithAlpha(GoldEdge, 0.18 + 0.08 * FMath::Sin(Sp.Time * 3.2)));
		Over.Arc(At, Breathe, 0.0, Tau, HaloSegments, WithAlpha(GoldEdge, 0.55), 1.8);
		for (int32 I = 0; I < MoteCount; ++I)
		{
			const double Phase = static_cast<double>(I) / MoteCount * Tau;
			const double Speed = 1.6 + 0.35 * I;
			const double R = FMath::Lerp(OrbitMin, OrbitMax, static_cast<double>(I) / MoteCount);
			const double A = Phase + Sp.Time * Speed;
			const double Twinkle = 0.55 + 0.45 * FMath::Sin(Sp.Time * 7.0 + Phase);
			Over.Circle(At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R, MoteRadius * Twinkle, WithAlpha(GoldCore, Twinkle));
		}
	}
	Over.SetZ(UPawSpriteRenderer::BodyZ(Order(ZCat, 1500.0)));
	for (const FFx& E : Effects)
	{
		if (E.Kind == EKind::Slam)
		{
			DrawEffect(E, C, Over);
		}
	}
	// The boss's telegraph (z 5): the shield's countdown round the boss.
	if (F.bBossUp && F.TierIndex >= 0 && static_cast<size_t>(F.TierIndex) < D.Tiers.size())
	{
		if (const Pc::PcBoss* Boss = D.FindBoss(D.Tiers[static_cast<size_t>(F.TierIndex)].BossData); Boss && !Boss->PhaseVulnerableSec.empty())
		{
			double X = 0.0, Y = 0.0;
			C.Sim->BossPos(X, Y);
			const FVector2D At(X, Y);
			const int32 Phase = FMath::Clamp(static_cast<int32>(F.BossPhase) - 1, 0, static_cast<int32>(Boss->PhaseVulnerableSec.size()) - 1);
			const double Window = F.bBossShielded
				? (static_cast<size_t>(Phase) < Boss->PhaseShieldSec.size() ? Boss->PhaseShieldSec[static_cast<size_t>(Phase)] : 0.0)
				: Boss->PhaseVulnerableSec[static_cast<size_t>(Phase)];
			const double Remaining = FMath::Max(0.0, Window - F.BossInvulnTimer);
			FColorG Colour = F.bBossShielded ? ShieldedColor : OpenColor;
			double Alpha = 0.9;
			if (Remaining <= WarningSec && Window > 0.0)
			{
				const double Urgency = 1.0 - FMath::Clamp(Remaining / WarningSec, 0.0, 1.0);
				const double Hz = FMath::Lerp(PulseMinHz, PulseMaxHz, Urgency);
				Alpha = 0.45 + 0.55 * FMath::Abs(FMath::Sin(TelegraphTime * Hz * UE_DOUBLE_PI));
			}
			Colour.A = static_cast<float>(Alpha);
			Over.SetZ(UPawSpriteRenderer::BodyZ(Order(5, 0.0)));
			Over.Arc(At, TelegraphRadius, 0.0, Tau, TelegraphSegments, TrackColor, TelegraphWidth);
			if (Window > 0.0)
			{
				const double Fraction = FMath::Clamp(Remaining / Window, 0.0, 1.0);
				const double Start = -UE_DOUBLE_PI / 2.0;
				Over.Arc(At, TelegraphRadius, Start, Start + Tau * Fraction, TelegraphSegments, Colour, TelegraphWidth);
			}
			Over.Arc(At, TelegraphRadius - TelegraphWidth * 2.0, 0.0, Tau, TelegraphSegments, WithAlpha(Colour, Alpha * 0.55), 2.0);
		}
	}
	// On top: the swipes and beams (z 45, in the order they came), the bursts (50), the Catnip Bomb's leaf bursts (B2), the
	// shards (51), the cat's own rings (52).
	Over.SetZ(UPawSpriteRenderer::TopFxZ);
	for (const FFx& E : Effects)
	{
		if (E.Kind == EKind::Swipe || E.Kind == EKind::Beam)
		{
			DrawEffect(E, C, Over);
		}
	}
	for (const FFx& E : Effects)
	{
		if (E.Kind == EKind::Burst && !E.bA)
		{
			DrawEffect(E, C, Over);
		}
	}
	for (const FFx& E : Effects)
	{
		if (E.Kind == EKind::CatnipBomb)
		{
			DrawEffect(E, C, Over);
		}
	}
	for (const FFx& E : Effects)
	{
		if (E.Kind == EKind::Shards)
		{
			DrawEffect(E, C, Over);
		}
	}
	for (const FFx& E : Effects)
	{
		if ((E.Kind == EKind::Burst && E.bA) || E.Kind == EKind::Shock)
		{
			DrawEffect(E, C, Over);
		}
	}
}
