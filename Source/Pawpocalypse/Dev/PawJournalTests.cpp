// The play journal (Dev/PawJournal.h, 2026-12-13) on the real realm: what a line says is PawCore's (PcJournalTests);
// these prove the frame hands it over at the right moments and the file holds it.
//
// Pawpocalypse.Realm.Journal   an automated run opens no journal of its own (a test never writes the designer's folder);
//                              opened in a sandbox folder, a real frame loop writes: the session's start, the progress as
//                              it starts and a status line; a purchase made between two frames with its level and its price;
//                              the skill tree's hold opened and closed; auto-pick switched; the window away and back (one
//                              line each, however often told); a boss summoned and beaten through
//                              the field's events; a load (the progress replaced, with HIGHER levels) as one line, never as
//                              purchases; the session's end. Every row has the header's columns.
//
// Negative tests: tools/sabotage_realm.py (`journal_*`).

#include "Dev/PawJournal.h"

#include "Core/PawGameSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "PcCheats.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcHud.h"
#include "PcProgress.h"
#include "Realm/PawRealmSim.h"
#include "Realm/PawRealmSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using FRow = TArray<FString>;

	// The first row from From on with this event (and this "what", when given); INDEX_NONE when none.
	int32 FindRow(const TArray<FRow>& Rows, const TCHAR* Event, const FString& What = FString(), int32 From = 0)
	{
		for (int32 I = FMath::Max(From, 0); I < Rows.Num(); ++I)
		{
			if (Rows[I].Num() > 4 && Rows[I][3] == Event && (What.IsEmpty() || Rows[I][4] == What))
			{
				return I;
			}
		}
		return INDEX_NONE;
	}

	FString Col(const TArray<FRow>& Rows, int32 Row, int32 Column)
	{
		return Rows.IsValidIndex(Row) && Rows[Row].IsValidIndex(Column) ? Rows[Row][Column] : FString();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawJournalTest, "Pawpocalypse.Realm.Journal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawJournalTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation/PawJournal");
	ON_SCOPE_EXIT
	{
		GI->Shutdown();
		if (World)
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
		IFileManager::Get().DeleteDirectory(*Folder, false, true);
	};
	UPawRealmSubsystem* Realm = World ? World->GetSubsystem<UPawRealmSubsystem>() : nullptr;
	UPawGameSubsystem* Game = GI->GetSubsystem<UPawGameSubsystem>();
	UPawJournalSubsystem* Owner = UPawJournalSubsystem::Of(Realm);
	if (!TestNotNull(TEXT("the realm"), Realm) || !TestNotNull(TEXT("the game"), Game) || !TestNotNull(TEXT("the journal"), Owner)
		|| !TestTrue(TEXT("data"), Game->IsDataReady()))
	{
		return false;
	}
	FPawJournal& J = Owner->Get();
	FString Why;
	TestTrue(TEXT("an automated run picks no folder"), UPawJournalSubsystem::FolderForThisRun(Why).IsEmpty());
	TestFalse(TEXT("and opened no journal"), J.IsOpen());

	Game->NewGame();
	Realm->SetViewSize(1920.0, 1080.0);
	if (!TestTrue(TEXT("the realm starts"), Realm->StartRealm(77)))
	{
		return false;
	}
	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	if (!TestTrue(TEXT("opened in the sandbox"), J.Start(Folder, TEXT("test"), FDateTime(2026, 12, 13, 10, 0, 0), FPlatformTime::Seconds())))
	{
		return false;
	}
	TestTrue(TEXT("named for its start"), J.GetPath().EndsWith(TEXT("journal_2026-12-13_10-00-00.tsv")));

	const Pc::PcGameData& D = Game->Data();
	Pc::PcProgress& P = Game->Progress();
	P.Catnip = 1e12;
	Realm->AdvanceFrame(FPawRealmSim::Step); // the first look: the starting point

	// A purchase between two frames, as the shop's press makes it.
	std::string Bought;
	double Price = 0.0;
	for (const Pc::PcUpgrade& U : D.Upgrades)
	{
		const Pc::PcShopRow Row = Pc::ShopRow(D, P, U.Id, 1);
		if (Bought.empty() && Row.Kind == Pc::PcShopRowKind::Price && Row.bEnabled)
		{
			Bought = U.Id;
			Price = Row.Price;
		}
	}
	if (!TestFalse(TEXT("a line on sale"), Bought.empty()))
	{
		return false;
	}
	const int64 Level = Pc::UpgradeLevel(P, Bought);
	TestTrue(TEXT("bought"), Pc::PurchaseUpgrade(D, P, Bought));
	Realm->AdvanceFrame(FPawRealmSim::Step);

	// The tree open over the field, then closed; auto-pick switched.
	Realm->SetPauseHold(TEXT("tree"), true);
	Realm->AdvanceFrame(FPawRealmSim::Step);
	Realm->SetPauseHold(TEXT("tree"), false);
	Realm->AdvanceFrame(FPawRealmSim::Step);
	const bool bPick = Realm->GetAutoPick();
	Realm->SetAutoPick(!bPick);
	Realm->AdvanceFrame(FPawRealmSim::Step);
	Realm->SetAutoPick(bPick);
	// The window: away (twice told, one line), back 42 s later (what the activation hook calls; PawSaveTests the same way).
	const double AwayAt = FPlatformTime::Seconds();
	J.NoteFocus(false, AwayAt);
	J.NoteFocus(false, AwayAt + 1.0);
	J.NoteFocus(true, AwayAt + 42.0);

	// A boss summoned and beaten (UI/PawVictoryTests.cpp KillBoss): its lines come from the field's events.
	const std::string BossTier = D.Code.BossRealms.front();
	const int32 Index = static_cast<int32>(Pc::RealmIndex(D, BossTier));
	const Pc::PcBoss* Boss = Index >= 0 ? D.FindBoss(D.Tiers[static_cast<size_t>(Index)].BossData) : nullptr;
	if (!TestNotNull(TEXT("the boss"), Boss))
	{
		return false;
	}
	Pc::CheatUnlockAllTiers(D, P);
	P.BossesDefeated.erase(BossTier);
	if (Realm->GetSim().Field.TierIndex != Index && !TestTrue(TEXT("travel to the boss biome"), Realm->Travel(Index)))
	{
		return false;
	}
	Pc::PcGameData& Rules = const_cast<Pc::PcGameData&>(D);
	const int64_t FreeWas = Rules.Code.BossSummonFree;
	Rules.Code.BossSummonFree = 0;
	P.BaitKillsByBiome[P.CurrentBiomeId] += Pc::BaitShortfall(D, P, *Boss) * Boss->KillsPerBait;
	P.Catnip = 1e300;
	const bool bSummoned = Realm->SummonBoss();
	Rules.Code.BossSummonFree = FreeWas;
	if (!TestTrue(TEXT("summoned"), bSummoned))
	{
		return false;
	}
	Realm->AdvanceFrame(FPawRealmSim::Step);
	Pc::PcField& F = Realm->GetSim().Field;
	for (int32 I = 0; I < 4 && F.bBossUp; ++I)
	{
		F.bBossShielded = false;
		F.BossInvulnTimer = 0.0;
		Pc::DamageFieldBoss(F, D, P, Realm->GetSim().Input, 1e300, 1.0);
	}
	Realm->AdvanceFrame(FPawRealmSim::Step);
	TestFalse(TEXT("the boss is down"), F.bBossUp);

	// A load: the progress replaced by one with more levels. One line, never a purchase.
	P.UpgradeLevels[Bought] += 5;
	Game->MarkProgressReplaced();
	Realm->AdvanceFrame(FPawRealmSim::Step);
	J.Stop(FPlatformTime::Seconds());
	TestFalse(TEXT("closed"), J.IsOpen());

	TArray<FString> Lines;
	if (!TestTrue(TEXT("the file reads"), FFileHelper::LoadFileToStringArray(Lines, *J.GetPath())) || !TestTrue(TEXT("lines"), Lines.Num() > 1))
	{
		return false;
	}
	TestEqual(TEXT("the header"), Lines[0], FString(FPawJournal::Header));
	TArray<FString> HeaderCols;
	Lines[0].ParseIntoArray(HeaderCols, TEXT("\t"), false);
	TArray<FRow> Rows;
	for (int32 I = 1; I < Lines.Num(); ++I)
	{
		FRow& R = Rows.AddDefaulted_GetRef();
		Lines[I].ParseIntoArray(R, TEXT("\t"), false);
		TestEqual(FString::Printf(TEXT("row %d has every column"), I), R.Num(), HeaderCols.Num());
	}
	const FString BoughtId = UTF8_TO_TCHAR(Bought.c_str());
	const FString BossId = UTF8_TO_TCHAR(Boss->Id.c_str());
	TestEqual(TEXT("the session's start first"), FindRow(Rows, TEXT("session start")), 0);
	TestEqual(TEXT("then the progress"), FindRow(Rows, TEXT("progress")), 1);
	TestTrue(TEXT("as it starts"), Col(Rows, 1, 5).StartsWith(TEXT("as the session starts")));
	TestEqual(TEXT("then where the player stands"), FindRow(Rows, TEXT("status")), 2);

	const int32 Buy = FindRow(Rows, TEXT("upgrade"), BoughtId);
	if (TestTrue(TEXT("the purchase"), Buy != INDEX_NONE))
	{
		TestEqual(TEXT("its levels"), Col(Rows, Buy, 5), FString::Printf(TEXT("%lld -> %lld"), Level, Level + 1));
		TestEqual(TEXT("its currency"), Col(Rows, Buy, 7), FString(TEXT("catnip")));
		const double Cost = FCString::Atod(*Col(Rows, Buy, 6));
		TestTrue(FString::Printf(TEXT("its price (%s, the shop said %g)"), *Col(Rows, Buy, 6), Price),
			FMath::Abs(Cost - Price) <= Price * 1e-3);
	}
	const int32 Opened = FindRow(Rows, TEXT("opened"), TEXT("tree"));
	const int32 Closed = FindRow(Rows, TEXT("closed"), TEXT("tree"), Opened);
	TestTrue(TEXT("the tree opened after the purchase"), Opened > Buy && Buy != INDEX_NONE);
	TestTrue(TEXT("and closed"), Closed > Opened && Col(Rows, Closed, 5).StartsWith(TEXT("after ")));
	const int32 Setting = FindRow(Rows, TEXT("setting"), TEXT("auto_pick"));
	TestEqual(TEXT("auto-pick switched"), Col(Rows, Setting, 5), FString(bPick ? TEXT("off") : TEXT("on")));
	const int32 Away = FindRow(Rows, TEXT("window"));
	const int32 Back = FindRow(Rows, TEXT("window"), FString(), Away + 1);
	TestTrue(TEXT("away"), Away > Setting && Col(Rows, Away, 5).StartsWith(TEXT("away")));
	TestEqual(TEXT("then back, once"), Col(Rows, Back, 5), FString(TEXT("back after 42 s")));
	TestEqual(TEXT("and nothing more of the window"), FindRow(Rows, TEXT("window"), FString(), Back + 1), INDEX_NONE);
	const int32 Summon = FindRow(Rows, TEXT("boss summoned"), BossId);
	const int32 Beaten = FindRow(Rows, TEXT("boss beaten"), BossId, Summon);
	TestTrue(TEXT("the boss summoned"), Summon != INDEX_NONE);
	TestTrue(TEXT("then beaten, a first clear"), Beaten > Summon && Col(Rows, Beaten, 5).Contains(TEXT("first clear")));
	const int32 Load = FindRow(Rows, TEXT("progress"), FString(), 2);
	TestTrue(TEXT("the load is one line"), Load > Beaten && Col(Rows, Load, 5).StartsWith(TEXT("replaced")));
	TestEqual(TEXT("and no purchase after it"), FindRow(Rows, TEXT("upgrade"), BoughtId, Load), INDEX_NONE);
	TestEqual(TEXT("the session's end last"), FindRow(Rows, TEXT("session end")), Rows.Num() - 1);
	return true;
}

#endif
