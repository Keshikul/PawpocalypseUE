#include "Dev/PawJournal.h"

#include "Core/PawLog.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GeneralProjectSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "PcProgress.h"

namespace
{
	FString Utf(const std::string& S)
	{
		return FString(UTF8_TO_TCHAR(S.c_str()));
	}

	FString Num(double V)
	{
		return Utf(Pc::JournalNumber(V));
	}

	// A field never holds a tab or a line break (the file is one line per event).
	FString Field(const FString& S)
	{
		return S.Replace(TEXT("\t"), TEXT(" ")).Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
	}

	TArray<FString> Split(const FString& Holds)
	{
		TArray<FString> Out;
		Holds.ParseIntoArray(Out, TEXT(", "), true);
		return Out;
	}
}

const TCHAR* const FPawJournal::Header =
	TEXT("clock\tsession_s\trun_s\tevent\twhat\tdetail\tcost\tcurrency\tcatnip\tstardust\tbiome");

FPawJournal::~FPawJournal()
{
	Stop(FPlatformTime::Seconds());
}

bool FPawJournal::Start(const FString& Folder, const FString& Version, const FDateTime& When, double Now)
{
	Stop(Now);
	IFileManager& Files = IFileManager::Get();
	Files.MakeDirectory(*Folder, true);
	const FString Stem = FPaths::Combine(Folder, TEXT("journal_") + When.ToString(TEXT("%Y-%m-%d_%H-%M-%S")));
	Path = Stem + TEXT(".tsv");
	for (int32 N = 2; Files.FileExists(*Path); ++N)
	{
		Path = FString::Printf(TEXT("%s_%d.tsv"), *Stem, N);
	}
	Writer.Reset(Files.CreateFileWriter(*Path, FILEWRITE_AllowRead));
	if (!Writer.IsValid())
	{
		return false;
	}
	StartedAt = Now;
	bLooked = false;
	bAway = false;
	Watch = Pc::PcJournalWatch();
	Holds.Reset();
	OpenedAt.Reset();
	const FTCHARToUTF8 Head(*(FString(Header) + TEXT("\n")));
	Writer->Serialize(const_cast<ANSICHAR*>(Head.Get()), Head.Length());
	Write(TEXT("session start"), FString(), TEXT("v") + Version + TEXT(", ") + When.ToString(TEXT("%Y-%m-%d"))
		+ (WITH_EDITOR ? TEXT(", editor") : TEXT(", packaged")), -1.0, FString(), nullptr, Now);
	return true;
}

void FPawJournal::NoteFocus(bool bActive, double Now)
{
	if (!Writer.IsValid() || bAway == !bActive)
	{
		return;
	}
	bAway = !bActive;
	if (bAway)
	{
		AwaySince = Now;
		Write(TEXT("window"), FString(), TEXT("away (the game lost the focus)"), -1.0, FString(), nullptr, Now);
	}
	else
	{
		Write(TEXT("window"), FString(), FString::Printf(TEXT("back after %.0f s"), Now - AwaySince), -1.0, FString(), nullptr, Now);
	}
}

void FPawJournal::Stop(double Now)
{
	if (!Writer.IsValid())
	{
		return;
	}
	Write(TEXT("session end"), FString(), FString::Printf(TEXT("%.0f min"), (Now - StartedAt) / 60.0), -1.0, FString(),
		nullptr, Now);
	Writer->Close();
	Writer.Reset();
}

void FPawJournal::Write(const FString& Event, const FString& What, const FString& Detail, double Cost,
	const FString& Currency, const Pc::PcProgress* P, double Now)
{
	if (!Writer.IsValid())
	{
		return;
	}
	const FString Line = FString::Join(TArray<FString>{
		FDateTime::Now().ToString(TEXT("%H:%M:%S")),
		FString::Printf(TEXT("%.1f"), Now - StartedAt),
		P ? FString::Printf(TEXT("%.0f"), P->PlaySecondsThisCycle) : FString(),
		Field(Event),
		Field(What),
		Field(Detail),
		Cost >= 0.0 ? Num(Cost) : FString(),
		Cost >= 0.0 ? Currency : FString(),
		P ? Num(P->Catnip) : FString(),
		P ? Num(P->Stardust) : FString(),
		P ? Utf(P->CurrentBiomeId) : FString(),
	}, TEXT("\t")) + TEXT("\n");
	const FTCHARToUTF8 Utf8(*Line);
	Writer->Serialize(const_cast<ANSICHAR*>(Utf8.Get()), Utf8.Length());
	Writer->Flush(); // a crash keeps every line written before it
}

void FPawJournal::WriteLine(const Pc::PcJournalLine& L, const Pc::PcProgress& P, double Now)
{
	Write(Utf(L.Event), Utf(L.What), Utf(L.Detail), L.Cost, Utf(L.Currency), &P, Now);
}

void FPawJournal::Status(const FPawJournalFrame& F)
{
	const Pc::PcProgress& P = *F.Progress;
	const double Seconds = F.Now - StatusAt;
	FString Detail = Utf(Pc::JournalStatus(*F.Data, P).Detail);
	if (Seconds > 0.0)
	{
		Detail += TEXT("; income_per_s=") + Num((P.LifetimeCatnipEver - StatusCatnipEver) / Seconds);
	}
	Detail += FString::Printf(TEXT("; wave=%lld; kills=%lld"), static_cast<long long>(P.CurrentWaveIndex),
		static_cast<long long>(P.LifetimeKills));
	Write(TEXT("status"), FString(), Detail, -1.0, FString(), &P, F.Now);
	StatusAt = F.Now;
	StatusCatnipEver = P.LifetimeCatnipEver;
	NextStatus = F.Now + StatusEvery;
}

void FPawJournal::Look(const FPawJournalFrame& F, bool bBetweenSteps)
{
	if (!Writer.IsValid() || !F.Data || !F.Progress)
	{
		return;
	}
	const Pc::PcGameData& D = *F.Data;
	const Pc::PcProgress& P = *F.Progress;
	if (!bLooked || F.Epoch != Epoch)
	{
		// The session's first look, or a load / a new game: the progress is the new starting point, never a purchase.
		Write(TEXT("progress"), FString(), FString::Printf(TEXT("%s; reawakens=%lld; stage=%lld; played_min=%.0f"),
			bLooked ? TEXT("replaced (a load or a new game)") : TEXT("as the session starts"),
			static_cast<long long>(P.ReawakenCount), static_cast<long long>(Pc::EvolutionStage(D, P)),
			P.TotalPlaySeconds / 60.0), -1.0, FString(), &P, F.Now);
		Pc::JournalRemember(D, P, Watch);
		bLooked = true;
		Epoch = F.Epoch;
		bAutoTravel = F.bAutoTravel;
		bAutoPick = F.bAutoPick;
		StatusAt = F.Now;
		StatusCatnipEver = P.LifetimeCatnipEver;
		NextStatus = F.Now; // a status line at once: where the player stands
	}
	if (F.Field && F.Events)
	{
		std::vector<Pc::PcJournalLine> Boss;
		Pc::JournalFieldEvents(D, *F.Field, *F.Events, Boss);
		for (const Pc::PcJournalLine& L : Boss)
		{
			WriteLine(L, P, F.Now);
		}
	}
	for (const Pc::PcJournalLine& L : Pc::JournalLook(D, P, Watch, bBetweenSteps))
	{
		WriteLine(L, P, F.Now);
	}
	if (F.bAutoTravel != bAutoTravel)
	{
		Write(TEXT("setting"), TEXT("auto_travel"), F.bAutoTravel ? TEXT("on") : TEXT("off"), -1.0, FString(), &P, F.Now);
		bAutoTravel = F.bAutoTravel;
	}
	if (F.bAutoPick != bAutoPick)
	{
		Write(TEXT("setting"), TEXT("auto_pick"), F.bAutoPick ? TEXT("on") : TEXT("off"), -1.0, FString(), &P, F.Now);
		bAutoPick = F.bAutoPick;
	}
	if (F.Holds != Holds)
	{
		// A screen (or anything else) holding the pause: when it opened, and how long the field waited for it.
		const TArray<FString> Was = Split(Holds), Is = Split(F.Holds);
		for (const FString& H : Was)
		{
			if (!Is.Contains(H))
			{
				Write(TEXT("closed"), H, FString::Printf(TEXT("after %.0f s"), F.Now - OpenedAt.FindRef(H)), -1.0,
					FString(), &P, F.Now);
				OpenedAt.Remove(H);
			}
		}
		for (const FString& H : Is)
		{
			if (!Was.Contains(H))
			{
				Write(TEXT("opened"), H, FString(), -1.0, FString(), &P, F.Now);
				OpenedAt.Add(H, F.Now);
			}
		}
		Holds = F.Holds;
	}
	if (F.Now >= NextStatus)
	{
		Status(F);
	}
}

// --- the subsystem ------------------------------------------------------------------------------------------------------

bool UPawJournalSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return Super::ShouldCreateSubsystem(Outer);
#endif
}

FString UPawJournalSubsystem::FolderForThisRun(FString& OutWhy)
{
	const TCHAR* Cmd = FCommandLine::Get();
	FString Folder;
	if (FParse::Param(Cmd, TEXT("NoPawJournal")) || FParse::Param(Cmd, TEXT("NoSave")))
	{
		OutWhy = TEXT("off (-NoPawJournal or -NoSave)");
		return FString();
	}
	if (FParse::Value(Cmd, TEXT("PawJournalDir="), Folder) && !Folder.IsEmpty())
	{
		OutWhy = TEXT("-PawJournalDir");
		return Folder;
	}
	if (FParse::Value(Cmd, TEXT("PawSaveDir="), Folder) || GIsAutomationTesting || FApp::IsUnattended())
	{
		OutWhy = TEXT("off (a sandboxed or automated run with no -PawJournalDir)");
		return FString();
	}
	OutWhy = TEXT("the project's Saved folder");
	return FPaths::ProjectSavedDir() / TEXT("PawJournal");
}

void UPawJournalSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FString Why;
	const FString Folder = FolderForThisRun(Why);
	if (Folder.IsEmpty())
	{
		UE_LOG(LogPaw, Log, TEXT("Journal: %s"), *Why);
		return;
	}
	if (FSlateApplication::IsInitialized())
	{
		ActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(this, [this](bool bActive)
		{
			Journal.NoteFocus(bActive, FPlatformTime::Seconds());
		});
	}
	const FString Version = GetDefault<UGeneralProjectSettings>()->ProjectVersion;
	if (Journal.Start(Folder, Version, FDateTime::Now(), FPlatformTime::Seconds()))
	{
		UE_LOG(LogPaw, Display, TEXT("Journal: writing %s"), *FPaths::ConvertRelativePathToFull(Journal.GetPath()));
	}
	else
	{
		UE_LOG(LogPaw, Warning, TEXT("Journal: cannot write in %s"), *Folder);
	}
}

void UPawJournalSubsystem::Deinitialize()
{
	if (ActivationHandle.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(ActivationHandle);
	}
	Journal.Stop(FPlatformTime::Seconds());
	Super::Deinitialize();
}

UPawJournalSubsystem* UPawJournalSubsystem::Of(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPawJournalSubsystem>() : nullptr;
}
