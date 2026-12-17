#pragma once

// The player's preferences (docs/08 §3; Godot SettingsManager): PawCore's PcSettings, kept in the entry "settings" of the
// same storage as the slots (Godot: user://settings.cfg beside them, in Godot's ConfigFile text), so the sandbox rules are
// the slots' (PawStorageForThisRun: -NoSave, -PawSaveDir=, off in automated runs; tests hand in their own).
//
// The ONE writer: every change goes through a setter here, which stores the value (with Godot's clamp), writes the whole
// file and applies what the engine owns. While the settings dialog is up (BeginEdit .. EndEdit; playtest 2026-12-16, the
// designer: Brine Time's Apply bar) a change shows at once but is not written, and the window waits: Apply keeps them
// (KeepEdit: the file written, the window applied), Discard puts back what was kept. What it applies, and when:
//   the window (Windowed at the fitted, centred size; Borderless at the screen's size; Fullscreen: the screen switched to the
//   chosen size), V-Sync, the frame cap: at startup (one frame after it, once the window exists) and on change (in the
//   dialog: on Apply); never in the editor, never in a run with no settings storage (the bench, the tour: the command line
//   rules), and the window never when the command line names one (-ResX, -windowed ...). The window stays minimisable in
//   Borderless and Fullscreen (KeepWindowMinimisable: Show desktop, Win+D, leaves it otherwise);
//   the menu side: the HUD listens (OnChanged);
//   the effects budget: read where effects spawn (EffectBudget);
//   ask before Reawakening: read by the HUD;
//   the last slot used: read by the save subsystem at startup, written when a slot is saved into or loaded.
//   the controls (the bindings, the swaps, the dead zone, the prompts): UPawInputDeviceSubsystem listens and applies them;
//   the stick's inversion and the cursor speed: read where the stick steers (the cat, the skill tree's pan).
//   the volumes and mute: read live by UPawAudioSubsystem; the output device: UPawAudioSubsystem listens and applies it.
//   the language (phase 7, settings_manager.gd apply_language): resolved (Pc::LocaleResolve: the setting, else the system's)
//   and shown (PawText::ShowCulture) at startup and on change; a -culture= on the command line wins (the tour, the shots);
//   never in the editor (the designer's own editor keeps its language). Under Steam, Steam's language for the game will
//   feed the resolve once the game talks to Steam (Godot's build had no Steam either).
// NOT YET, each with its phase: the tutorial tips (stored; the tutorial is phase 6).

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "PcSettings.h"

struct FDisplayMetrics;
struct FPlatformRect;

#include "PawSettingsSubsystem.generated.h"

class IPawSaveStorage;

// What the engine was last told (or would have been, where applying is off): the tests read it.
struct FPawVideoApplied
{
	Pc::PcWindowMode Mode = Pc::PcWindowMode::Windowed;
	int32 Width = 0;
	int32 Height = 0;
	bool bVsync = true;
	int64 MaxFps = 0;
	int32 Count = 0;          // how many times the video settings were applied
	bool bToEngine = false;   // the last one reached the engine
	// Q10, the background cap: while the window is not active, the frame cap is BackgroundCap (Pc::BackgroundFrameCap of
	// CapBefore, the cap in force when the window went to the back, and paw.BackgroundFps); CapBefore comes back with focus.
	bool bBackground = false;
	int64 BackgroundCap = 0;
	int64 CapBefore = 0;
	bool bBackgroundToEngine = false; // the background cap reached the engine (never in the editor)
};

// The language the game was last set to show (the tests read it).
struct FPawLanguageApplied
{
	FString Code;            // the setting resolved, Godot's code: "de", "es_MX", "en"
	FString Culture;         // Unreal's culture for it: "de", "es-419", "en"
	int32 Count = 0;         // how many times the language was applied
	bool bToEngine = false;  // the last one reached the engine (never in the editor)
};

UCLASS()
class PAWPOCALYPSE_API UPawSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const TCHAR* const EntryName; // "settings"

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const Pc::PcSettings& Get() const { return Settings; }
	// EffectBudget(): 0 with effects off, else by quality (0.35 / 0.70 / 1).
	double EffectBudget() const { return Pc::EffectBudget(Settings); }
	bool IsDockOnLeft() const { return Settings.DockSide == "left"; }

	// The setters (settings_manager.gd set_*): store with Godot's clamp, write the file, apply.
	void SetMasterVolume(double V);
	void SetMusicVolume(double V);
	void SetSfxVolume(double V);
	void SetMuted(bool b);
	void SetOutputDevice(const FString& Name);
	void SetWindowMode(Pc::PcWindowMode Mode);
	void SetVsync(bool b);
	void SetResolution(Pc::PcIntSize Size); // held to the window's limits, as a file's
	void SetGraphicsQuality(int64 Quality);
	void SetMaxFps(int64 Fps);
	void SetEffectsEnabled(bool b);
	void SetLastSlot(int64 Slot);
	void SetConfirmReawaken(bool b);
	void SetPromptStyle(const FString& Style);
	void SetDockSide(const FString& Side);
	// set_language(): "system" or a language's code; the same value changes nothing (Godot returns early), any other is saved
	// and applied.
	void SetLanguage(const FString& Code);
	// Settings > Controls (controls_panel.gd through set_control): nothing happens when the value is the one held (Godot
	// returns early), else it is stored (the two sliders clamped), saved and applied. The prompts and the bindings follow
	// through UPawInputDeviceSubsystem (OnControlsChanged).
	void SetShowPrompts(bool b);
	void SetTutorialTips(bool b);
	void SetSwapConfirmBack(bool b);
	void SetInvertX(bool b);
	void SetInvertY(bool b);
	void SetCursorSpeed(double V);   // 0.5 .. 2
	void SetStickDeadzone(double V); // 0.05 .. 0.5
	// set_bindings(): the actions that differ from the defaults (Pc::BindingDiff), stored and saved whatever they were.
	void SetBindings(const Pc::PcSavedBindings& Bindings);
	// "Reset all controls" (_on_reset_all): no bindings; the two help switches on; every swap and inversion off; the cursor
	// speed 1 and the stick dead zone 0.2.
	void ResetControls();
	// Every value at once (the dialog's Reset): stored, the language shown, the listeners told; written, and the window
	// applied when it changed, unless the dialog is editing (then on Apply).
	void Replace(const Pc::PcSettings& NewSettings);

	// The settings dialog's edit (Brine Time's D-1115: "changes show at once but are kept only with Apply"). BeginEdit when
	// it opens; KeepEdit on Apply (the file written, the window applied when its settings changed; the kept settings are
	// the new ones); DiscardEdit puts back what was kept (never last_slot, which saving a game moves); EndEdit when it
	// closes: anything not kept goes back. Outside an edit every setter writes and applies at once.
	void BeginEdit();
	void KeepEdit();
	void DiscardEdit();
	void EndEdit();
	bool IsEditing() const { return bEditing; }
	// Something the player changed in the dialog is not kept yet (Pc::SettingsSame).
	bool HasUnkeptChanges() const;
	const Pc::PcSettings& GetKept() const { return Kept; }

	// The window's screen, as the Resolution list needs it: the display modes its adapter offers
	// (UKismetSystemLibrary::GetSupportedFullscreenResolutions) and the size of the monitor the window is on. A headless run
	// has neither; the tests set their own here.
	TFunction<TArray<FIntPoint>()> MonitorModes;
	TFunction<FIntPoint()> ScreenSize;
	std::vector<Pc::PcIntSize> GetMonitorModes() const;
	Pc::PcIntSize GetScreenSize() const;
	// The engine takes the minimise box off the game's window in Borderless and Fullscreen, and Windows' Show desktop (Win+D)
	// then leaves the window on screen (Brine Time's playtest 2026-10-19). Put back twice a second; true when it had to be.
	// Windows only; never the editor's window.
	static bool KeepWindowMinimisable();

	// Anything changed (the HUD re-reads the menu side, the dialog its controls).
	DECLARE_MULTICAST_DELEGATE(FOnSettingsChanged);
	FOnSettingsChanged OnChanged;

	const FPawVideoApplied& GetVideoApplied() const { return Video; }
	const FPawLanguageApplied& GetLanguageApplied() const { return Language; }
	// Whether the video settings may reach the engine: never in the editor (the designer's own editor), never in a run with
	// no settings storage (the bench, the tour: the command line rules), and only with a game viewport.
	static bool MayApplyToEngine(bool bEditor, bool bStored, bool bViewport);
	// The window's monitor (Godot's DisplayServer.window_get_current_screen()): its whole rectangle (fullscreen's size) and its
	// work area (where a window is fitted and centred). True when the window's centre is on a known monitor.
	static bool WindowMonitor(const FDisplayMetrics& Metrics, const FVector2D& WindowCentre, FPlatformRect& OutDisplay,
		FPlatformRect& OutWork);
	int32 GetWrites() const { return Writes; }
	bool IsStored() const { return Storage.IsValid(); }
	// Whether the last read found a settings file (false on this PC's first run, or with no storage).
	bool HadSettingsFile() const { return bHadFile; }
	// The first run on a PC (no settings file yet, the window not named on the command line): borderless fullscreen on the
	// main monitor, at its own resolution (playtest 2026-11-26, note 1: the 1920 x 1080 window was small on a bigger
	// monitor). PcSettings' own default stays the first try's window, so a file without the key still reads as windowed.
	static void FirstRunDefaults(Pc::PcSettings& InOut, bool bHadFile, bool bWindowFromCommandLine);

	// The tests' sandbox: their own storage, read now (as at startup); null: none, the defaults.
	void UseStorageForTest(TSharedPtr<IPawSaveStorage> InStorage);
	// Reads the file again (a test that put one in its storage).
	void Reload();
	// The window going to the back (false) or the front (true), as the focus event says it (the tests; the bench's
	// `background` run). RefreshBackgroundCap: paw.BackgroundFps changed (the bench turns it off).
	void NoteActivationForTest(bool bActive) { OnActivationChanged(bActive); }
	void RefreshBackgroundCap() { ApplyBackgroundCap(); }
	// Whether the background cap may reach the engine: never in the editor, only with a game viewport. Unlike the video
	// settings it also applies with no settings storage: it lowers the cap the command line set, and gives it back.
	static bool MayCapInBackground(bool bEditor, bool bViewport) { return !bEditor && bViewport; }

private:
	void Save();      // the file, unless the dialog is editing
	void WriteFile(); // the file, now
	void Changed(bool bVideo);
	void ApplyVideo();
	void ApplyLanguage();
	void OnActivationChanged(bool bActive);
	void ApplyBackgroundCap();

	Pc::PcSettings Settings;
	TSharedPtr<IPawSaveStorage> Storage;
	FPawVideoApplied Video;
	FPawLanguageApplied Language;
	int32 Writes = 0;
	bool bWindowFromCommandLine = false;
	bool bHadFile = false;
	FTSTicker::FDelegateHandle StartupApply;
	FTSTicker::FDelegateHandle MinimiseTicker;
	FDelegateHandle ActivationHandle;
	bool bAppActive = true;
	bool bEditing = false;
	Pc::PcSettings Kept; // what the file holds while the dialog edits
};
