#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "PcJournal.h"

#include <vector>

#include "PawJournal.generated.h"

// The play journal (designer, 2026-12-13: "write something that will take note of what i bought and when and maybe some
// other stuff"): while the designer plays, a tab-separated file of what happened and when: each purchase with its
// level and price, skills, cards offered and taken, jobs, biomes, bosses, Reawakens, achievements, the screens opened
// and for how long, the automation switches, and every 30 s a status line (income, DPS, the cheapest thing on sale).
// Read afterwards to see the pacing as it was played. PawCore decides what a line says (PcJournal); this writes it.
//
// Development builds only: the subsystem is never created in Shipping. One file per session, in
//   <Saved>/PawJournal/journal_<date>_<time>.tsv   (the editor: Pawpocalypse/Saved; a Development package: beside the exe)
// Off with -NoPawJournal or -NoSave; -PawJournalDir=<folder> writes there. A sandboxed or automated run (-PawSaveDir,
// an automation test, -unattended) writes none unless given -PawJournalDir: tools never write into the designer's folder.

// What the realm hands the journal at a look.
struct FPawJournalFrame
{
	const Pc::PcGameData* Data = nullptr;
	const Pc::PcProgress* Progress = nullptr;
	int64 Epoch = 0;                                    // UPawGameSubsystem::ProgressEpoch(): a change = a load or a new game
	bool bAutoTravel = false;
	bool bAutoPick = false;
	FString Holds;                                      // the pause's holders, sorted, ", " between ("" = the field runs)
	const Pc::PcField* Field = nullptr;                 // after a step: the field and the frame's events
	const std::vector<Pc::PcFieldEvent>* Events = nullptr;
	double Now = 0.0;                                   // seconds, any steady clock
};

class PAWPOCALYPSE_API FPawJournal
{
public:
	static constexpr double StatusEvery = 30.0;
	static const TCHAR* const Header;

	~FPawJournal();

	// Opens <Folder>/journal_<When>.tsv (a number added if it exists), writes the header and "session start".
	bool Start(const FString& Folder, const FString& Version, const FDateTime& When, double Now);
	// One look: bBetweenSteps before the frame's field steps (the player's own changes), false after them (the field's).
	void Look(const FPawJournalFrame& F, bool bBetweenSteps);
	// The game's window lost or got back the focus (alt-tab, minimise, the Steam overlay): "away", then "back after n s",
	// so a long gap between purchases reads as time away, not as waiting.
	void NoteFocus(bool bActive, double Now);
	// "session end" and the file closed. Safe to call twice.
	void Stop(double Now);
	bool IsOpen() const { return Writer.IsValid(); }
	const FString& GetPath() const { return Path; }

private:
	void Write(const FString& Event, const FString& What, const FString& Detail, double Cost, const FString& Currency,
		const Pc::PcProgress* P, double Now);
	void WriteLine(const Pc::PcJournalLine& L, const Pc::PcProgress& P, double Now);
	void Status(const FPawJournalFrame& F);

	TUniquePtr<FArchive> Writer;
	FString Path;
	Pc::PcJournalWatch Watch;
	bool bLooked = false;
	int64 Epoch = 0;
	bool bAutoTravel = false;
	bool bAutoPick = false;
	FString Holds;
	TMap<FString, double> OpenedAt;  // each holder of the pause: when it took hold
	double StartedAt = 0.0;
	double NextStatus = 0.0;
	double StatusAt = 0.0;
	double StatusCatnipEver = 0.0;
	bool bAway = false;
	double AwaySince = 0.0;
};

UCLASS()
class PAWPOCALYPSE_API UPawJournalSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Null in Shipping, and in a world without a game instance.
	static UPawJournalSubsystem* Of(const UObject* WorldContext);
	// Where this run writes, "" for none; OutWhy says why (the log line at start).
	static FString FolderForThisRun(FString& OutWhy);

	FPawJournal& Get() { return Journal; }

private:
	FPawJournal Journal;
	FDelegateHandle ActivationHandle;
};
