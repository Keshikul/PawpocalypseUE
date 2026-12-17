#include "Realm/PawRealmSubsystem.h"
#include "Dev/PawPerf.h"

#include "Audio/PawAudioSubsystem.h"

#include "Core/PawGameSubsystem.h"
#include "Core/PawLog.h"
#include "Dev/PawJournal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "PcCardDraw.h"
#include "PcField.h"
#include "PcHud.h"

bool UPawRealmSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE);
}

UPawGameSubsystem* UPawRealmSubsystem::GetGame() const
{
	const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPawGameSubsystem>() : nullptr;
}

bool UPawRealmSubsystem::StartRealm(uint64 Seed)
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		UE_LOG(LogPaw, Error, TEXT("Realm: no game data, the field cannot start"));
		return false;
	}
	// A fresh sim: its travel count seeds each biome, so a second start must not inherit the first one's (the bounds are
	// the window's and stay).
	Sim = FPawRealmSim();
	Remeasure(); // the bounds belong to the window and the dock, not to the run
	// A session replays from its seed (bug reports quote it: the debug HUD shows it).
	Sim.BaseSeed = Seed != 0 ? Seed : static_cast<uint64>(FPlatformTime::Cycles64());
	// SettingsManager's defaults until phase 4's settings: auto-bait on, auto-travel and auto-pick off.
	Sim.Input.bAutoBaitSetting = true;
	Sim.bPaused = PauseHolds.Num() > 0; // a fresh sim must not run under a screen that holds the pause
	Sim.Start(Game->Data(), Game->Progress());
	Sim.Input.CatX = Sim.Field.CatX;
	Sim.Input.CatY = Sim.Field.CatY;
	bRunning = true;
	// A tier scene's _ready plays its music: whatever played before (the title's), the first frame plays the biome's.
	if (UPawAudioSubsystem* Audio = UPawAudioSubsystem::Of(this))
	{
		Audio->SetRealmTier(FString());
	}
	UE_LOG(LogPaw, Log, TEXT("Realm started in %hs (seed %llu, %.2f ms)"), Game->Progress().CurrentBiomeId.c_str(),
		static_cast<unsigned long long>(Sim.BaseSeed), Sim.LastTravelMs);
	return true;
}

void UPawRealmSubsystem::AdvanceFrame(double RealDelta)
{
	UPawGameSubsystem* Game = GetGame();
	if (!bRunning || !Game)
	{
		return;
	}
	// The slot's automations, every frame: a load or a new game changes them under a running field.
	Sim.Input.bAutoTravelSetting = Game->Slot().bAutoTravel;
	Sim.Input.bAutoPickSetting = Game->Slot().bAutoPickCard;
#if !UE_BUILD_SHIPPING
	// The play journal (Dev/PawJournal.h) looks before the steps (what the player did since the last frame: every wallet
	// drop then is a purchase) and after them (the field's: bosses, biomes, cards dealt).
	UPawJournalSubsystem* JournalOwner = UPawJournalSubsystem::Of(this);
	FPawJournal* Journal = JournalOwner && JournalOwner->Get().IsOpen() ? &JournalOwner->Get() : nullptr;
	auto JournalFrame = [this, Game](bool bAfterSteps)
	{
		FPawJournalFrame F;
		F.Data = &Game->Data();
		F.Progress = &Game->Progress();
		F.Epoch = Game->ProgressEpoch();
		F.bAutoTravel = Game->Slot().bAutoTravel;
		F.bAutoPick = Game->Slot().bAutoPickCard;
		TArray<FName> Names = PauseHolds.Array();
		Names.Sort(FNameLexicalLess());
		for (const FName& N : Names)
		{
			F.Holds += (F.Holds.IsEmpty() ? TEXT("") : TEXT(", ")) + N.ToString();
		}
		if (bAfterSteps)
		{
			F.Field = &Sim.Field;
			F.Events = &Sim.FrameEvents;
		}
		F.Now = FPlatformTime::Seconds();
		return F;
	};
	if (Journal)
	{
		PAW_PERF("journal");
		Journal->Look(JournalFrame(false), true);
	}
#endif
	{
		PAW_PERF("sim");
		Sim.Advance(Game->Data(), Game->Progress(), RealDelta);
	}
#if !UE_BUILD_SHIPPING
	if (Journal)
	{
		PAW_PERF("journal");
		Journal->Look(JournalFrame(true), false);
	}
#endif
	// The sound of the frame (audio_manager.gd's hookups on the field), and the biome's music when the biome changed.
	if (UPawAudioSubsystem* Audio = UPawAudioSubsystem::Of(this))
	{
		PAW_PERF("audio");
		const FString Tier = CurrentTierId();
		Audio->OnFieldEvents(Sim.FrameEvents, Tier);
		Audio->SetRealmTier(Tier);
	}
}

FString UPawRealmSubsystem::CurrentTierId() const
{
	const UPawGameSubsystem* Game = GetGame();
	const int64_t T = Sim.Field.TierIndex;
	return Game && T >= 0 && static_cast<size_t>(T) < Game->Data().Tiers.size()
		? FString(UTF8_TO_TCHAR(Game->Data().Tiers[static_cast<size_t>(T)].Id.c_str())) : FString();
}

void UPawRealmSubsystem::SetAutoTravel(bool bOn)
{
	if (UPawGameSubsystem* Game = GetGame())
	{
		Game->Slot().bAutoTravel = bOn;
	}
	Sim.Input.bAutoTravelSetting = bOn;
}

bool UPawRealmSubsystem::GetAutoTravel() const
{
	const UPawGameSubsystem* Game = GetGame();
	return Game ? Game->Slot().bAutoTravel : Sim.Input.bAutoTravelSetting;
}

void UPawRealmSubsystem::SetAutoPick(bool bOn)
{
	if (UPawGameSubsystem* Game = GetGame())
	{
		Game->Slot().bAutoPickCard = bOn;
	}
	Sim.Input.bAutoPickSetting = bOn;
}

bool UPawRealmSubsystem::GetAutoPick() const
{
	const UPawGameSubsystem* Game = GetGame();
	return Game ? Game->Slot().bAutoPickCard : Sim.Input.bAutoPickSetting;
}

void UPawRealmSubsystem::SetViewSize(double LogicalW, double LogicalH)
{
	ViewW = LogicalW;
	ViewH = LogicalH;
	Remeasure();
}

void UPawRealmSubsystem::SetDock(const Pc::PcRect& Dock, bool bDockOnLeft)
{
	DockRect = Dock;
	bDockLeft = bDockOnLeft;
	Remeasure();
}

void UPawRealmSubsystem::Remeasure()
{
	if (const UPawGameSubsystem* Game = GetGame(); Game && Game->IsDataReady())
	{
		Sim.SetBounds(Pc::PlayfieldRect(Game->Data(), ViewW, ViewH, DockRect, 0.0, bDockLeft));
	}
}

void UPawRealmSubsystem::SetCat(double X, double Y)
{
	Sim.Input.CatX = X;
	Sim.Input.CatY = Y;
}

bool UPawRealmSubsystem::Travel(int32 Index)
{
	UPawGameSubsystem* Game = GetGame();
	return bRunning && Game && Sim.Travel(Game->Data(), Game->Progress(), Index);
}

bool UPawRealmSubsystem::SummonBoss()
{
	UPawGameSubsystem* Game = GetGame();
	return bRunning && Game && Pc::RealmSummonBoss(Sim, Game->Data(), Game->Progress());
}

void UPawRealmSubsystem::OnReawakened()
{
	if (UPawGameSubsystem* Game = GetGame(); bRunning && Game)
	{
		const bool bBossWasUp = Sim.Field.bBossUp;
		Sim.OnReawakened(Game->Data(), Game->Progress());
		BossDismissedSound(bBossWasUp);
	}
}

void UPawRealmSubsystem::BossDismissedSound(bool bBossWasUp)
{
	// _dismiss_boss: only a boss that was up brings the biome's music back.
	UPawAudioSubsystem* Audio = UPawAudioSubsystem::Of(this);
	if (bBossWasUp && Audio)
	{
		Audio->OnBossDismissed(CurrentTierId());
	}
}

int64 UPawRealmSubsystem::BuyShopRow(const std::string& UpgradeId, int64 BuyMultiplier)
{
	UPawGameSubsystem* Game = GetGame();
	return Game && Game->IsDataReady() ? Pc::RealmBuyShopRow(Sim, Game->Data(), Game->Progress(), UpgradeId, BuyMultiplier) : 0;
}

Pc::PcBranchPurchase UPawRealmSubsystem::BuyBranch(const std::string& Id)
{
	UPawGameSubsystem* Game = GetGame();
	return Game && Game->IsDataReady() ? Pc::RealmBuyBranch(Sim, Game->Data(), Game->Progress(), Id) : Pc::PcBranchPurchase();
}

double UPawRealmSubsystem::ClaimAll()
{
	UPawGameSubsystem* Game = GetGame();
	return Game && Game->IsDataReady() ? Pc::RealmClaimAll(Sim, Game->Data(), Game->Progress()) : 0.0;
}

bool UPawRealmSubsystem::BeginReawaken()
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return false;
	}
	const bool bBossWasUp = bRunning && Sim.Field.bBossUp;
	if (!Pc::RealmBeginReawaken(Sim, Game->Data(), Game->Progress()))
	{
		return false;
	}
	BossDismissedSound(bBossWasUp);
	return true;
}

void UPawRealmSubsystem::EndReawaken()
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return;
	}
	if (!bRunning)
	{
		// A realm not running yet (a resumed Reawaken that ends before StartRealm): the flag clears and nothing travels,
		// as Travel refuses a realm not running (the path before PcRealm did both; the review of 2026-12-16).
		Game->Progress().bReawakenInProgress = false;
		return;
	}
	Sim.EndReawaken(Game->Data(), Game->Progress());
}

bool UPawRealmSubsystem::ChooseCard(const FString& CardId)
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return false;
	}
	// The stats rebuilt and the kittens re-counted at once when a field runs (Pc::RealmChooseCard).
	return Pc::RealmChooseCard(Sim, Game->Data(), Game->Progress(), std::string(TCHAR_TO_UTF8(*CardId)));
}

bool UPawRealmSubsystem::PickJob(const FString& JobId, bool bSecond)
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return false;
	}
	return Pc::RealmPickJob(Sim, Game->Data(), Game->Progress(), std::string(TCHAR_TO_UTF8(*JobId)), bSecond);
}

bool UPawRealmSubsystem::RerollHand()
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return false;
	}
	// Every deal is its own roll stream off the field's seed (Pc::RealmRerollHand): a session replays from its seed.
	return Pc::RealmRerollHand(Sim, Game->Data(), Game->Progress());
}

FString UPawRealmSubsystem::AutoPickNow()
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return FString();
	}
	return UTF8_TO_TCHAR(Pc::RealmAutoPickNow(Sim, Game->Data(), Game->Progress()).c_str());
}

bool UPawRealmSubsystem::BanishFromHand(const FString& CardId)
{
	UPawGameSubsystem* Game = GetGame();
	if (!Game || !Game->IsDataReady())
	{
		return false;
	}
	return Pc::RealmBanishFromHand(Sim, Game->Data(), Game->Progress(), std::string(TCHAR_TO_UTF8(*CardId)));
}

void UPawRealmSubsystem::SetPauseHold(FName Holder, bool bHold)
{
	if (bHold)
	{
		PauseHolds.Add(Holder);
	}
	else
	{
		PauseHolds.Remove(Holder);
	}
	Sim.bPaused = PauseHolds.Num() > 0;
}

void UPawRealmSubsystem::SetPounceDown(bool bDown)
{
	if (!bDown)
	{
		// Let go: the next press is the player's own, once nothing holds the field.
		bPounceSwallowed = PauseHolds.Num() > 0 && bPounceSwallowed;
	}
	else if (PauseHolds.Num() > 0 || bPounceSwallowed)
	{
		bPounceSwallowed = true;
		bDown = false;
	}
	Sim.Input.bPounceDown = bDown;
}

void UPawRealmSubsystem::OnProgressChanged(bool bKittensMayHaveChanged)
{
	// The kittens and the stats when a field runs, then the achievements (Pc::RealmProgressChanged).
	if (UPawGameSubsystem* Game = GetGame(); Game && Game->IsDataReady())
	{
		Pc::RealmProgressChanged(Sim, Game->Data(), Game->Progress(), bKittensMayHaveChanged);
	}
}
