#pragma once

// How the field's creatures LOOK (phase 6): Godot's presentation constants and the small pure functions the realm view draws
// with, kept here so the tests can check each against the Godot code it came from. Presentation only (Data/CodeConstantsMap.csv
// routes every one of these to "presentation"): nothing here changes a rule.

#include "CoreMinimal.h"

namespace PawLook
{
	// sprite_liveliness.gd: art faces LEFT; a mover flips when its horizontal speed passes the dead zone. The breathing pulse is
	// VERTICAL only, 3 % of the height at 1.4 Hz.
	constexpr double FacingDeadzonePxPerSec = 8.0;
	constexpr double PulseAmplitude = 0.03;
	constexpr double PulseHz = 1.4;

	// enemy.gd; D31 (playtest 2026-11-26, notes 17 and 20; C3 option B, designer 2026-11-27: "Make the outline thinner (b)
	// and change color to gold"): the signature glow a GOLD silhouette (PawTokens::GOLD) 1.10x (was a white 1.24x), at half
	// its alpha (was 0.65-1.0), behind.
	constexpr double GlowScale = 1.10;
	constexpr double GlowAlphaMin = 0.325;    // breathing between the two
	constexpr double GlowAlphaMax = 0.5;
	constexpr double GlowHz = 1.1;
	inline const FLinearColor ShieldTint(0.55f, 0.9f, 1.0f, 0.6f); // a Godot modulate (sRGB space); also boss.gd's
	inline const FLinearColor SnareTint(0.46f, 0.64f, 0.95f, 1.0f);

	// ground_shadow.gd
	constexpr double ShadowAlpha = 0.7;
	constexpr double ShadowWidthShare = 0.8;
	constexpr double ShadowFeet = 0.46;
	constexpr double ShadowFlierWidth = 0.55;
	constexpr double ShadowFlierAlpha = 0.6;
	constexpr double ShadowFlierDrop = 0.18;

	// player.gd
	constexpr double CatPx = 175.0;           // SPRITE_TARGET_PX
	constexpr double HopSec = 0.42;
	constexpr double HopHeightPx = 26.0;
	constexpr double HopSquash = 0.16;
	constexpr double HopCrouchShare = 0.12;
	constexpr double HopLandShare = 0.12;
	constexpr int32 MountedFromStage = 4;     // MOUNTED_FROM_STAGE
	// In sprite sizes from the cat's centre (x left of centre is forward: the art faces left), and as a share of its width.
	// Sticker Box (D18, 2026-11-18): worked out from the approved Bestiary's cat by tools/art/sticker_art.py (--overlays),
	// which stops the art build when these differ: the weapon where the concept holds it (behind the standing cat; the
	// lance over the rider's shoulder); the approved job hats (2026-11-18) where the concept puts them on the Tiny Kitten's
	// head, all ten in one square, and on the rider's through riderFig's transform. Godot's were (-0.10, -0.31) 0.62 and
	// (0.045, -0.29) 0.36 for the hat, (-0.38, 0.14) 0.405 and (-0.14, -0.26) 0.352 for the weapon.
	constexpr double HatOffsetX = -0.189, HatOffsetY = -0.202, HatWidth = 0.775;
	constexpr double HatOffsetMountedX = -0.010, HatOffsetMountedY = -0.220, HatWidthMounted = 0.366;
	constexpr double WeaponOffsetX = 0.323, WeaponOffsetY = 0.135, WeaponWidth = 0.517;
	constexpr double WeaponOffsetMountedX = 0.223, WeaponOffsetMountedY = -0.144, WeaponWidthMounted = 0.559;

	// The strike paw (designer, 2026-12-01: "on basic attack the paw swipes together with the arc (but close to body, not too
	// much movement)"): tools/art/sticker_art.py strike_paw (player_paw), drawn over the cat only while it strikes, turned
	// about its shoulder (PawPivotU, PawPivotV in its square). Placed like the hat (sticker_art.py --overlays; the art build
	// stops when these differ): the standing cat's chest, and the rider's through riderFig's transform.
	constexpr double PawOffsetX = -0.191, PawOffsetY = 0.211, PawWidth = 0.410;
	constexpr double PawOffsetMountedX = -0.011, PawOffsetMountedY = -0.025, PawWidthMounted = 0.193;
	constexpr double PawPivotU = 0.733, PawPivotV = 0.511;
	// The swing over StrikeAnimSec (the swipe's life, PawFxLook::StrikeSec): the paw pops out raised (PawInShare), swats down
	// through the swipe (to PawSwingEnd), and pulls back into the chest; the cat leans into it, its head dipping forward
	// ("the head maybe can bob a bit"), after a small wind-up back, and squashes a little at the blow. Degrees are clockwise
	// on screen as drawn (the art faces left): the paw's + lifts it, the lean's + tips the cat forward.
	constexpr double StrikeAnimSec = 0.30;
	constexpr double PawRaisedDeg = 15.0;
	constexpr double PawThroughDeg = -35.0;
	constexpr double PawInShare = 0.12;
	constexpr double PawSwingEnd = 0.55;
	constexpr double PawRetrigger = 0.7;   // a strike starts the swing again only once this share of it has passed
	constexpr double LeanForwardDeg = 6.0;
	constexpr double LeanBackDeg = 2.0;
	constexpr double LeanPeakShare = 0.40;
	constexpr double StrikeSquash = 0.05;
	constexpr double FeetShare = 0.47;     // the cat's feet below its centre, a share of its height (the fit's bottom margin)

	// An enemy's death (designer, 2026-12-01: "when an enemy dies it very quickly flips on it's back and the eyes become X X
	// and it vanishes quickly after that"): it hops and turns over (CorpseFlipSec), lies on its back with X eyes
	// (CorpseHoldSec), then pops away (CorpseVanishSec: a back ease, so it swells a touch before it shrinks to nothing).
	constexpr double CorpseFlipSec = 0.10;
	constexpr double CorpseHoldSec = 0.14;
	constexpr double CorpseVanishSec = 0.16;
	constexpr double CorpseHopPx = 12.0;
	constexpr double CorpseTiltDeg = 16.0; // the turn's lean, gone when it lands
	constexpr double CorpseEyesFrom = 0.55; // the X eyes from this share of the flip (on its back)
	constexpr int32 MaxCorpses = 96;

	// kitten.gd
	constexpr double KittenPx = 96.0;
	inline const FLinearColor GoldenKittenTint(1.30f, 1.06f, 0.40f, 1.0f); // overbright on purpose
	inline const FLinearColor IllusionTint(0.72f, 0.80f, 1.0f, 0.45f);
	inline const FLinearColor HaloColour(0.62f, 0.84f, 1.0f, 1.0f);
	constexpr double HaloRings[3][2] = { { 0.78, 0.10 }, { 0.62, 0.13 }, { 0.46, 0.16 } }; // radius share of KittenPx, alpha

	// boss.gd / boss.tscn
	// A boss's drawn size over its SVG's own (every boss is 256 px art). D25 (designer, 2026-11-25: "make the bosses larger.
	// They should be bigger than we are"): x0.9 (Godot's boss.tscn, 230 px) left the Park Tyrant no bigger than the 175 px cat;
	// x1.4 (358 px) draws the smallest boss twice the cat's width. tools/pack_atlas.py reads this line (the cells' resolution).
	// D35 (C5, designer 2026-11-27; playtest note 42: "the boss should be large"): 1.4 -> 1.8 (460 px drawn).
	constexpr double BossScale = 1.8;
	constexpr double TwitchInterval = 0.09;
	constexpr double TwitchIdlePx = 2.0;
	constexpr double TwitchAngryPx = 11.0;
	constexpr double AngerDecayPerSec = 1.6;
	constexpr double DeathShakeSec = 0.45;    // six random offsets, then 0.05 s back to the centre
	constexpr double DeathCollapseSec = 0.55; // scale to 0.05 (back ease-in) while fading out
	constexpr double DeathReturnSec = 0.05;

	// boss_add.gd: a texture drawn RADIUS x 1.5 x pulse from the centre, pulse 0.85 + 0.15 sin(age x 6).
	constexpr double AddRadius = 15.0;

	// Godot's z_index of each thing on the field (scene files and scripts); the order inside a z is the scene tree's.
	constexpr int32 ZMice = 0;     // enemy.tscn; the boss is a later child of the same node
	constexpr int32 ZKitten = 1;   // kitten.tscn
	constexpr int32 ZCat = 2;      // player.tscn; its weapon at +1, its hat at +2 (relative)
	constexpr int32 ZAdd = 3;      // boss_add.gd _ready
	constexpr double TreeSpan = 2000.0;

	// Draw order for the renderer (FPawSprite::Order): z first, then the position in the tree.
	inline double Order(int32 GodotZ, double TreePosition) { return GodotZ * TreeSpan + FMath::Clamp(TreePosition, 0.0, TreeSpan - 1.0); }

	// A Godot modulate (multiplied with the texture in sRGB space, values over 1 allowed) as the linear tint the sprite
	// material multiplies a LINEAR texel by: (tex x m)^2.2 = tex^2.2 x m^2.2. Alpha is opacity, unchanged.
	inline FLinearColor Modulate(const FLinearColor& M)
	{
		auto L = [](float V) { return V <= 0.0f ? 0.0f : FMath::Pow(V, 2.2f); };
		return FLinearColor(L(M.R), L(M.G), L(M.B), M.A);
	}
	inline FLinearColor Multiply(const FLinearColor& A, const FLinearColor& B) { return A * B; }

	// SpriteLiveliness.pulsed_scale: the vertical factor at time T (seconds) for a phase in turns.
	inline double PulseY(double T, double Phase) { return 1.0 + PulseAmplitude * FMath::Sin((T * PulseHz + Phase) * UE_DOUBLE_TWO_PI); }
	// SpriteLiveliness.phase_for: stable per instance, in [0, 1).
	inline double PhaseFor(uint64 Key) { return static_cast<double>((Key * 2654435761ull) % 1000ull) / 1000.0; }
	// The rig (restyle R5, 2026-11-09, the port's own look: Godot has none): a layer's turn in degrees, clockwise on screen as
	// drawn, at time T (seconds) for a creature whose own phase is Own (turns). Swing: Amp sin; lift: Amp (1 - cos) / 2, so 0
	// at rest. tools/art/review_rig.py draws with the same formula.
	inline double RigAngleDeg(bool bLift, double Amp, double Hz, double Phase, double Own, double T)
	{
		const double A = (Hz * T + Phase + Own) * UE_DOUBLE_TWO_PI;
		return bLift ? Amp * (1.0 - FMath::Cos(A)) * 0.5 : Amp * FMath::Sin(A);
	}
	// Where a rig layer's quad goes: the drawing is centred at (X, Y), W x H, mirrored when bFlip; the layer turns Deg degrees
	// (as drawn) about its pivot (U, V across the square). The pivot stays put; the quad's centre swings round it.
	struct FRigPose
	{
		double X = 0.0, Y = 0.0;
		double Angle = 0.0;  // radians, clockwise on screen (FPawSprite::Angle)
	};
	inline FRigPose RigPose(double X, double Y, double W, double H, bool bFlip, double U, double V, double Deg)
	{
		double Px = (U - 0.5) * W;
		const double Py = (V - 0.5) * H;
		double A = FMath::DegreesToRadians(Deg);
		if (bFlip)
		{
			Px = -Px;
			A = -A;
		}
		// The centre sits at -P from the pivot; clockwise on screen with y down is (x cos - y sin, x sin + y cos).
		const double C = FMath::Cos(A), S = FMath::Sin(A);
		return { X + Px - Px * C + Py * S, Y + Py - Px * S - Py * C, A };
	}

	// SpriteLiveliness.face: the new flip state given the old one and a horizontal speed.
	inline bool Face(bool bFlipped, double Dx) { return FMath::Abs(Dx) < FacingDeadzonePxPerSec ? bFlipped : Dx > 0.0; }

	// Player._apply_hop with HopLeft already decremented this frame: the lift (px up) and the stretch (x, y factors).
	struct FHop
	{
		double Lift = 0.0;
		double ScaleX = 1.0, ScaleY = 1.0;
	};
	inline FHop Hop(double HopLeft, bool bHopping)
	{
		FHop H;
		if (!bHopping)
		{
			return H;
		}
		const double P = FMath::Clamp(1.0 - HopLeft / HopSec, 0.0, 1.0);
		const double Lift = FMath::Sin(P * UE_DOUBLE_PI);
		H.Lift = Lift * HopHeightPx;
		double Stretch = HopSquash * Lift * 0.5;
		if (P < HopCrouchShare)
		{
			Stretch = -HopSquash * (1.0 - P / HopCrouchShare);
		}
		else if (P > 1.0 - HopLandShare)
		{
			Stretch = -HopSquash * ((P - (1.0 - HopLandShare)) / HopLandShare);
		}
		H.ScaleX = 1.0 - Stretch;
		H.ScaleY = 1.0 + Stretch;
		return H;
	}

	// GroundShadow.place: the shadow under a creature CreaturePx tall standing at its centre, for a shadow texture of the
	// given aspect (height / width). Out: the shadow's centre offset below the creature, its size, its alpha.
	struct FShadow
	{
		double OffsetY = 0.0, Width = 0.0, Height = 0.0, Alpha = 0.0;
	};
	inline FShadow Shadow(double CreaturePx, bool bFlier, double Aspect)
	{
		FShadow S;
		S.Width = CreaturePx * ShadowWidthShare * (bFlier ? ShadowFlierWidth : 1.0);
		S.Height = S.Width * Aspect;
		S.OffsetY = CreaturePx * ShadowFeet + (bFlier ? CreaturePx * ShadowFlierDrop : 0.0);
		S.Alpha = ShadowAlpha * (bFlier ? ShadowFlierAlpha : 1.0);
		return S;
	}

	// The signature glow's alpha (enemy.gd _tick_glow) at a glow clock in seconds.
	inline double GlowAlpha(double Clock, double Phase)
	{
		const double T = 0.5 + 0.5 * FMath::Sin(Clock * UE_DOUBLE_TWO_PI * GlowHz + Phase);
		return FMath::Lerp(GlowAlphaMin, GlowAlphaMax, T);
	}

	// Godot's Tween TRANS_BACK + EASE_IN (s = 1.70158).
	inline double BackEaseIn(double T)
	{
		constexpr double S = 1.70158;
		return T * T * ((S + 1.0) * T - S);
	}

	// Godot's Tween TRANS_CUBIC + EASE_OUT.
	inline double CubicEaseOut(double T)
	{
		const double U = 1.0 - FMath::Clamp(T, 0.0, 1.0);
		return 1.0 - U * U * U;
	}

	// The cat's strike at Age seconds into it: the paw's size (0: not drawn) and turn, the body's lean and squash.
	struct FStrikePose
	{
		double PawScale = 0.0;
		double PawDeg = 0.0;
		double LeanDeg = 0.0;
		double ScaleX = 1.0, ScaleY = 1.0;
	};
	inline FStrikePose StrikePose(double Age)
	{
		FStrikePose S;
		if (Age < 0.0 || Age >= StrikeAnimSec)
		{
			return S;
		}
		const double P = Age / StrikeAnimSec;
		if (P < PawInShare)
		{
			S.PawScale = FMath::Lerp(0.55, 1.0, CubicEaseOut(P / PawInShare));
			S.PawDeg = PawRaisedDeg;
		}
		else if (P < PawSwingEnd)
		{
			S.PawScale = 1.0;
			S.PawDeg = FMath::Lerp(PawRaisedDeg, PawThroughDeg, CubicEaseOut((P - PawInShare) / (PawSwingEnd - PawInShare)));
		}
		else
		{
			const double Q = (P - PawSwingEnd) / (1.0 - PawSwingEnd);
			S.PawScale = 1.0 - Q * Q;
			S.PawDeg = PawThroughDeg * (1.0 - 0.3 * Q);
		}
		if (P < PawInShare)
		{
			S.LeanDeg = -LeanBackDeg * FMath::Sin(P / PawInShare * UE_DOUBLE_HALF_PI);
		}
		else if (P < LeanPeakShare)
		{
			S.LeanDeg = FMath::Lerp(-LeanBackDeg, LeanForwardDeg, CubicEaseOut((P - PawInShare) / (LeanPeakShare - PawInShare)));
		}
		else
		{
			const double Q = (P - LeanPeakShare) / (1.0 - LeanPeakShare);
			S.LeanDeg = LeanForwardDeg * (1.0 - Q) * (1.0 - Q);
		}
		const double Blow = FMath::Sin(P * UE_DOUBLE_PI);
		S.ScaleX = 1.0 + StrikeSquash * 0.8 * Blow;
		S.ScaleY = 1.0 - StrikeSquash * Blow;
		return S;
	}

	// A dead enemy at Age seconds: its lift (px up), its height's cosine through the turn (1 upright, -1 on its back), the
	// turn's tilt (degrees, clockwise as drawn), its size, whether its eyes are X, whether it is gone.
	struct FCorpsePose
	{
		double Lift = 0.0;
		double Flip = 1.0;
		double TiltDeg = 0.0;
		double Scale = 1.0;
		bool bEyesX = false;
		bool bGone = false;
	};
	inline FCorpsePose CorpsePose(double Age)
	{
		FCorpsePose C;
		const double Total = CorpseFlipSec + CorpseHoldSec + CorpseVanishSec;
		if (Age >= Total)
		{
			C.bGone = true;
			C.Scale = 0.0;
			return C;
		}
		const double F = FMath::Clamp(Age / CorpseFlipSec, 0.0, 1.0);
		C.Flip = FMath::Cos(F * UE_DOUBLE_PI);
		C.TiltDeg = CorpseTiltDeg * FMath::Sin(F * UE_DOUBLE_PI);
		// The hop: up through the turn, down by the middle of the hold.
		const double Rise = CorpseFlipSec + CorpseHoldSec * 0.5;
		C.Lift = Age < Rise ? CorpseHopPx * FMath::Sin(Age / Rise * UE_DOUBLE_PI) : 0.0;
		C.bEyesX = F >= CorpseEyesFrom;
		const double Gone = Age - CorpseFlipSec - CorpseHoldSec;
		if (Gone > 0.0)
		{
			C.Scale = FMath::Max(0.0, 1.0 - BackEaseIn(Gone / CorpseVanishSec));
		}
		return C;
	}

	// The cat's hat or weapon (player.gd _apply_hat / _apply_weapon): offset from the cat's centre and width, in field px,
	// for the cat's current scale factors relative to its fit (the breathing and the hop). Children of the sprite: they scale
	// with it but do NOT mirror when it flips (flip_h is the texture's, not the node's).
	struct FOverlay
	{
		double X = 0.0, Y = 0.0, Width = 0.0, Height = 0.0;
	};
	inline FOverlay CatOverlay(bool bHat, bool bMounted, double RelX, double RelY)
	{
		const double OX = bHat ? (bMounted ? HatOffsetMountedX : HatOffsetX) : (bMounted ? WeaponOffsetMountedX : WeaponOffsetX);
		const double OY = bHat ? (bMounted ? HatOffsetMountedY : HatOffsetY) : (bMounted ? WeaponOffsetMountedY : WeaponOffsetY);
		const double W = bHat ? (bMounted ? HatWidthMounted : HatWidth) : (bMounted ? WeaponWidthMounted : WeaponWidth);
		FOverlay O;
		O.X = CatPx * OX * RelX;
		O.Y = CatPx * OY * RelY;
		O.Width = CatPx * W * RelX;
		O.Height = CatPx * W * RelY; // hats and weapons are square drawings
		return O;
	}
	// The strike paw's square (unturned), as CatOverlay places the hat.
	inline FOverlay PawOverlay(bool bMounted, double RelX, double RelY)
	{
		const double W = bMounted ? PawWidthMounted : PawWidth;
		FOverlay O;
		O.X = CatPx * (bMounted ? PawOffsetMountedX : PawOffsetX) * RelX;
		O.Y = CatPx * (bMounted ? PawOffsetMountedY : PawOffsetY) * RelY;
		O.Width = CatPx * W * RelX;
		O.Height = CatPx * W * RelY;
		return O;
	}
	// A point turned Rad radians (clockwise on screen, y down) about Pivot.
	inline FVector2D TurnAbout(const FVector2D& P, const FVector2D& Pivot, double Rad)
	{
		const double C = FMath::Cos(Rad), S = FMath::Sin(Rad);
		const FVector2D D = P - Pivot;
		return Pivot + FVector2D(D.X * C - D.Y * S, D.X * S + D.Y * C);
	}

	// Where an overlay is drawn for the cat facing right (bFlip) or left (its drawing's own way): the hat and the weapon mirror
	// with the cat, as one figure (F38, a Godot fault the port does not copy, D16: Godot flipped only the cat's picture, so a
	// cat steered right wore its hat behind its ears and held its weapon behind its back).
	inline FOverlay FacingOverlay(const FOverlay& O, bool bFlip)
	{
		FOverlay M = O;
		M.X = bFlip ? -O.X : O.X;
		return M;
	}
	// The weapon is drawn in the cat's own frame, facing its way (Sticker Box, D18: cut out of the concept's cat), so it
	// mirrors as the cat does; so does the hat. (Godot's weapons leaned right and were mirrored while the cat faced left.)
	inline bool WeaponFlipX(bool bFlip) { return bFlip; }
	inline bool HatFlipX(bool bFlip) { return bFlip; }
}
