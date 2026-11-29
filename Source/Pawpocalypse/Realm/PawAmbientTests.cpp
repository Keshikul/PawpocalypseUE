// Pawpocalypse.Realm.Look.Ambient (2026-11-27): the realms' moving parts (Realm/PawAmbient), the realm concepts' animation.
// Each realm moves (two moments differ), a moment is the same however often it is drawn (the motion is the time's alone),
// the effects setting off holds everything still and thins it, the particles are laid out by the concepts' own stream, and
// every drawing the realms name is in the field atlas. The realm view's own test (Pawpocalypse.Realm.View) travels to every
// biome and checks its picture and that its drawings are found there.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Realm/PawAmbient.h"
#include "Render/PawFxCanvas.h"
#include "Render/PawSpriteAtlas.h"
#include "Render/PawSpriteRenderer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawAmbientTest, "Pawpocalypse.Realm.Look.Ambient",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
	bool SameCanvas(const FPawFxCanvas& A, const FPawFxCanvas& B)
	{
		return A.Verts == B.Verts && A.Colors == B.Colors && A.Indices == B.Indices;
	}
}

bool FPawAmbientTest::RunTest(const FString& Parameters)
{
	// The concepts' stream (tools/art/realms/kit.js rng(29): node printed its first three).
	{
		FPawAmbient::FStream P(29);
		const double A = P(), B = P(), C = P();
		TestEqual(TEXT("the concepts' stream, 1st"), A, 0.210612024879, 1e-11);
		TestEqual(TEXT("2nd"), B, 0.150302405236, 1e-11);
		TestEqual(TEXT("3rd"), C, 0.313341608038, 1e-11);
	}
	TestEqual(TEXT("tier_7 is realm 7"), FPawAmbient::RealmOf("tier_7"), 7);
	TestEqual(TEXT("tier_12 is realm 12"), FPawAmbient::RealmOf("tier_12"), 12);
	TestEqual(TEXT("no tier_13"), FPawAmbient::RealmOf("tier_13"), 0);
	TestEqual(TEXT("the title's garden has none"), FPawAmbient::RealmOf("menu"), 0);

	UPawSpriteRenderer* Out = NewObject<UPawSpriteRenderer>();
	FPawAmbient Ambient;
	const FPawAmbient::FPlace At; // 1080p, 16:9: 1.5 px per concept unit from the top-left
	for (int32 Realm = 1; Realm <= 12; ++Realm)
	{
		FPawFxCanvas LowA, HighA, LowB, HighB, LowC, HighC;
		Ambient.Draw(Realm, 10.0, 1.0, At, LowA, HighA, *Out);
		Ambient.Draw(Realm, 10.0, 1.0, At, LowB, HighB, *Out);
		Ambient.Draw(Realm, 10.5, 1.0, At, LowC, HighC, *Out);
		const FString R = FString::Printf(TEXT("realm %d"), Realm);
		TestTrue(R + TEXT(": draws"), !LowA.IsEmpty() || !HighA.IsEmpty());
		TestTrue(R + TEXT(": a moment is the same drawn twice"), SameCanvas(LowA, LowB) && SameCanvas(HighA, HighB));
		TestFalse(R + TEXT(": half a second later it has moved"), SameCanvas(LowA, LowC) && SameCanvas(HighA, HighC));
		// The effects setting off: still (any two moments alike), and no more than with everything.
		FPawFxCanvas LowOff, HighOff, LowOff2, HighOff2;
		Ambient.Draw(Realm, 3.0, 0.0, At, LowOff, HighOff, *Out);
		Ambient.Draw(Realm, 47.0, 0.0, At, LowOff2, HighOff2, *Out);
		TestTrue(R + TEXT(": effects off, nothing moves"), SameCanvas(LowOff, LowOff2) && SameCanvas(HighOff, HighOff2));
		TestTrue(R + TEXT(": effects off draws no more"), LowOff.Indices.Num() + HighOff.Indices.Num() <= LowA.Indices.Num() + HighA.Indices.Num());
		// The low setting thins the particles.
		FPawFxCanvas LowLow, HighLow;
		Ambient.Draw(Realm, 10.0, 0.35, At, LowLow, HighLow, *Out);
		TestTrue(R + TEXT(": low effects draws no more than high"), LowLow.Indices.Num() + HighLow.Indices.Num() <= LowA.Indices.Num() + HighA.Indices.Num());
	}
	// The Mythic Realm (the designer: "Just dust clouds and stuff"): its air is particles alone, so effects off leaves only the
	// clouds.
	{
		FPawFxCanvas Low, High, LowOff, HighOff;
		Ambient.Draw(8, 10.0, 1.0, At, Low, High, *Out);
		Ambient.Draw(8, 10.0, 0.0, At, LowOff, HighOff, *Out);
		TestTrue(TEXT("Mythic: motes, wisps and sparkles float"), !High.IsEmpty());
		TestTrue(TEXT("Mythic, effects off: the clouds stay, nothing floats"), !LowOff.IsEmpty() && HighOff.IsEmpty());
	}
	// Where the picture lies moves the parts with it.
	{
		FPawFxCanvas LowA, HighA, LowB, HighB;
		FPawAmbient::FPlace Moved;
		Moved.X = 100.0;
		Moved.Y = -40.0;
		Ambient.Draw(9, 4.0, 1.0, At, LowA, HighA, *Out);
		Ambient.Draw(9, 4.0, 1.0, Moved, LowB, HighB, *Out);
		bool bShifted = LowA.Verts.Num() == LowB.Verts.Num() && LowA.Verts.Num() > 0;
		for (int32 I = 0; bShifted && I < LowA.Verts.Num(); ++I)
		{
			bShifted = FMath::IsNearlyEqual(LowB.Verts[I].X - LowA.Verts[I].X, 100.0, 1e-6) && FMath::IsNearlyEqual(LowB.Verts[I].Y - LowA.Verts[I].Y, -40.0, 1e-6);
		}
		TestTrue(TEXT("the picture moved, its parts with it"), bShifted);
	}
	// What it costs a frame (the game thread builds both bands' triangles): the busiest realm, measured, well under a millisecond
	// in a Development editor (the packaged bench is the real gate).
	{
		double Worst = 0.0;
		int32 WorstRealm = 0;
		for (int32 Realm = 1; Realm <= 12; ++Realm)
		{
			FPawFxCanvas Low, High;
			const double T0 = FPlatformTime::Seconds();
			for (int32 F = 0; F < 60; ++F)
			{
				Low.Reset();
				High.Reset();
				Ambient.Draw(Realm, 20.0 + F / 60.0, 1.0, At, Low, High, *Out);
			}
			const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0 / 60.0;
			if (Ms > Worst) { Worst = Ms; WorstRealm = Realm; }
			UE_LOG(LogTemp, Display, TEXT("PAW_AMBIENT realm %d: %.3f ms a frame, %d + %d triangles"), Realm, Ms, Low.Indices.Num() / 3, High.Indices.Num() / 3);
		}
		TestTrue(FString::Printf(TEXT("the busiest realm (%d) draws in %.3f ms < 1.5 ms"), WorstRealm, Worst), Worst < 1.5);
	}
	// Every drawing the realms name is in the field atlas (tools/art/realms -> tools/pack_atlas.py -> import_art atlas).
	if (const UPawSpriteAtlas* Atlas = LoadObject<UPawSpriteAtlas>(nullptr, TEXT("/Game/Pawpocalypse/Art/Field/DA_FieldAtlas.DA_FieldAtlas")))
	{
		TSet<FString> Names;
		for (const TPair<FString, double>& S : FPawAmbient::SpriteTable())
		{
			TestFalse(S.Key + TEXT(": one drawing per name"), Names.Contains(S.Key));
			Names.Add(S.Key);
			TestTrue(S.Key + TEXT(": in the field atlas"), Atlas->Find(S.Key) != INDEX_NONE);
			TestTrue(S.Key + TEXT(": a size"), S.Value > 0.0);
		}
		TestEqual(TEXT("21 drawings"), Names.Num(), 21);
	}
	else
	{
		AddError(TEXT("missing DA_FieldAtlas (py tools/import_art.py --run atlas)"));
	}
	return true;
}

#endif
