// Pawpocalypse.UI.Settings.*: the settings popup (UPawSettingsDialog, what ships: WBP_SettingsDialog) over the settings
// subsystem, on a sandboxed storage (memory). Its rules are PcSettings, proven against the real settings_manager.gd and
// settings_dialog.tscn in PawCore (PcSettingsTests, fixture `settings`); these prove the dialog and the subsystem carry them:
//
// Pawpocalypse.UI.Settings.MatchesGodot  300 fixture rows: the settings.cfg GODOT wrote, read from the storage; every change
//                                        made on the widget; every setting, volume line, slider, box, list and page as Godot's.
// Pawpocalypse.UI.Settings.Look          every part wired; Godot's words; the pages' selection rows; every slider easy to grab.
// Pawpocalypse.UI.Settings.Language      the language list (phase 7): System, English, every language in its own name, no
//                                        "(draft)" (D20); a pick saved and applied (never to the editor's engine), selected
//                                        on open; a click's pick a tick later; a stored language not available shows System.
// Pawpocalypse.UI.Settings.FromPause     the pause menu steps aside for it and comes back (the field held throughout).
// Pawpocalypse.UI.Settings.FromTitle     over the title; closing brings the selection home to Settings.
// Pawpocalypse.UI.Settings.Persists      a change writes the file; a new game instance reads it back; an unreadable file is the
//                                        defaults; the last slot used follows saves and loads and is where the next run starts.
// Pawpocalypse.UI.Settings.Applies       the menu side moves the HUD's dock, the Reawaken box writes the setting, the video
//                                        settings reach the applier on Apply (never the editor's engine), Effects off is no budget.
// Pawpocalypse.UI.Settings.WindowModeGreys  Window mode greys Resolution for Borderless at once (F35 not copied).
// Pawpocalypse.UI.Settings.ApplyBar      Reset / Back / Apply (2026-12-16, Brine Time's): the hold, "Keep your changes?",
//                                        Back there stays, a close by any other way discards, Reset per page, the last slot.
//
// Negative tests: tools/sabotage_realm.py (`settings_*`).

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/PawAudioSubsystem.h"
#include "Components/ComboBoxString.h"
#include "Components/PanelWidget.h"
#include "Core/PawGameSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericApplication.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Components/TextBlock.h"
#include "PcControls.h"
#include "UI/PawControlsPanel.h"
#include "UI/PawTokens.h"
#include "UI/PawUiKit.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "UI/PawUiConstants.h"
#include "Blueprint/WidgetTree.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PcProgress.h"
#include "PcSettings.h"
#include "Realm/PawRealmSubsystem.h"
#include "Save/PawSaveStorage.h"
#include "Save/PawSaveSubsystem.h"
#include "Save/PawSettingsSubsystem.h"
#include "UI/PawBoba.h"
#include "UI/PawButton.h"
#include "UI/PawConfirmDialog.h"
#include "UI/PawHudScreen.h"
#include "UI/PawMainMenu.h"
#include "UI/PawPauseMenu.h"
#include "UI/PawRootLayout.h"
#include "UI/PawSettingsDialog.h"
#include "UI/PawWidgets.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "UI/PawTextTesting.h"
#include "UI/PawText.h"
#include "Containers/Ticker.h"

#include <cstdlib>
#include <string>

namespace
{
	using Slider = Pc::PcSettingsSlider;

	struct FSettingsWorld
	{
		UGameInstance* GI = nullptr;
		UWorld* World = nullptr;
		UPawGameSubsystem* Game = nullptr;
		UPawRealmSubsystem* Realm = nullptr;
		UPawSaveSubsystem* Save = nullptr;
		UPawSettingsSubsystem* Settings = nullptr;
		UPawAudioSubsystem* Audio = nullptr;
		TArray<FString> SystemDevices; // the system's sound devices, by name ("Default" is always there)
		TArray<FString> Swaps;         // what the engine would have been told
		UPawRootLayout* Root = nullptr;
		UPawHudScreen* Hud = nullptr;
		TSharedPtr<SWidget> RootSlate;
		TSharedPtr<FPawMemorySaveStorage> Disk;

		// bHud: the realm, the root layout and the HUD (the pause menu's way in). Disk: a storage to share with an earlier
		// world (a second run on the same machine).
		bool Open(FAutomationTestBase& T, bool bHud, TSharedPtr<FPawMemorySaveStorage> InDisk = nullptr)
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->InitializeStandalone();
			World = GI->GetWorld();
			Realm = World ? World->GetSubsystem<UPawRealmSubsystem>() : nullptr;
			Game = GI->GetSubsystem<UPawGameSubsystem>();
			Save = GI->GetSubsystem<UPawSaveSubsystem>();
			Settings = GI->GetSubsystem<UPawSettingsSubsystem>();
			if (!T.TestNotNull(TEXT("the realm"), Realm) || !T.TestNotNull(TEXT("the game"), Game) || !T.TestNotNull(TEXT("the saves"), Save)
				|| !T.TestNotNull(TEXT("the settings"), Settings) || !T.TestTrue(TEXT("data"), Game->IsDataReady()))
			{
				return false;
			}
			T.TestFalse(TEXT("an automated run has no settings storage of its own (the sandbox)"), Settings->IsStored());
			// The system's sound devices: none but "Default" (Godot's fixture ran headless, its list is that), never this
			// machine's; no swap reaches the engine.
			Audio = GI->GetSubsystem<UPawAudioSubsystem>();
			if (!T.TestNotNull(TEXT("the audio"), Audio))
			{
				return false;
			}
			Audio->SystemDevices = [this]() { return SystemDevices; };
			Audio->SwapOutput = [this](const FString& Name) { Swaps.Add(Name); return true; };
			Disk = InDisk.IsValid() ? InDisk : MakeShared<FPawMemorySaveStorage>();
			Settings->UseStorageForTest(Disk); // the settings first: the saves start on their last slot
			Save->UseStorageForTest(Disk);
			Game->NewGame();
			Root = CreateWidget<UPawRootLayout>(GI, PawUi::Resolve<UPawRootLayout>());
			if (!T.TestNotNull(TEXT("root"), Root))
			{
				return false;
			}
			RootSlate = Root->TakeWidget();
			if (bHud)
			{
				Realm->SetViewSize(1920.0, 1080.0);
				if (!T.TestTrue(TEXT("the realm starts"), Realm->StartRealm(77)))
				{
					return false;
				}
				Hud = CreateWidget<UPawHudScreen>(GI, PawUi::Resolve<UPawHudScreen>());
				if (!T.TestNotNull(TEXT("HUD"), Hud))
				{
					return false;
				}
				Hud->SetMenuStack(Root->MenuStack);
				Hud->SetModalStack(Root->ModalStack);
				GFrameCounter += 2;
			}
			return true;
		}

		void Close()
		{
			RootSlate.Reset();
			if (Settings)
			{
				Settings->UseStorageForTest(nullptr);
			}
			if (Save)
			{
				Save->UseStorageForTest(nullptr);
			}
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

		void PutFile(const std::string& Text)
		{
			Disk->Put(UPawSettingsSubsystem::EntryName, TArray<uint8>(reinterpret_cast<const uint8*>(Text.data()), static_cast<int32>(Text.size())));
		}

		bool ReadFile(Pc::PcSettings& Out)
		{
			TArray<uint8> Bytes;
			if (!Disk->Read(UPawSettingsSubsystem::EntryName, Bytes))
			{
				return false;
			}
			return Pc::SettingsLoad(std::string(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<size_t>(Bytes.Num())), Out);
		}

		UPawSettingsDialog* OpenDialog(FAutomationTestBase& T)
		{
			UPawSettingsDialog* D = UPawSettingsDialog::Open(Root->ModalStack, nullptr);
			return T.TestTrue(TEXT("the dialog is up"), D && D->IsActivated()) ? D : nullptr;
		}
	};

	FString S(const FText& T) { return T.ToString(); }

	FString Unescape(const FString& In)
	{
		FString Out;
		for (int32 I = 0; I < In.Len(); ++I)
		{
			if (In[I] == TEXT('\\') && I + 1 < In.Len())
			{
				const TCHAR C = In[++I];
				Out.AppendChar(C == TEXT('n') ? TEXT('\n') : C == TEXT('t') ? TEXT('\t') : C);
			}
			else
			{
				Out.AppendChar(In[I]);
			}
		}
		return Out;
	}

	double Hex(const FString& V) { return std::strtod(TCHAR_TO_UTF8(*V), nullptr); }
	FString Flag(bool b) { return b ? TEXT("1") : TEXT("0"); }
	bool Ticked(const UPawButton* B) { return B && B->IsTicked(); }

	const TCHAR* SectionName(Pc::PcSettingsSection Sec)
	{
		return Sec == Pc::PcSettingsSection::Audio ? TEXT("Audio") : Sec == Pc::PcSettingsSection::Video ? TEXT("Video") : TEXT("Controls");
	}

	FString Options(const UComboBoxString* C)
	{
		FString Out;
		for (int32 I = 0; C && I < C->GetOptionCount(); ++I)
		{
			Out += (I ? TEXT("|") : TEXT("")) + C->GetOptionAtIndex(I);
		}
		return Out;
	}

	// A machine for the Resolution list (2026-12-16: the window's monitor's own sizes): these modes and this screen, never the
	// machine running the test.
	void UseMonitor(UPawSettingsSubsystem* Settings, TArray<FIntPoint> Modes, FIntPoint Screen)
	{
		Settings->MonitorModes = [Modes]() { return Modes; };
		Settings->ScreenSize = [Screen]() { return Screen; };
	}

	// The first try's five sizes and no screen known: the list is those five, largest first (the fixture's own list, upside down).
	void UseLegacyMonitor(UPawSettingsSubsystem* Settings)
	{
		TArray<FIntPoint> Modes;
		for (int64 I = 0; I < Pc::SettingsResolutionCount; ++I)
		{
			const Pc::PcIntSize R = Pc::SettingsLegacyResolution(I);
			Modes.Add(FIntPoint(static_cast<int32>(R.X), static_cast<int32>(R.Y)));
		}
		UseMonitor(Settings, Modes, FIntPoint(0, 0));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsGodotTest, "Pawpocalypse.UI.Settings.MatchesGodot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsGodotTest::RunTest(const FString& Parameters)
{
	// Godot's English for this run (UI/PawTextTesting.h): it compares with Godot's words; the port's own English is
	// Pawpocalypse.UI.Text.PortWords' (Data/TextOverrides.csv).
	const PawTextTesting::FGodotWords GodotWords(*this);
	FString Text;
	const FString Path = FPaths::ProjectDir() / TEXT("Source/PawCore/Tests/Data/settings_godot.tsv");
	if (!TestTrue(TEXT("the fixture"), FFileHelper::LoadFileToString(Text, *Path)))
	{
		return false;
	}
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	UseLegacyMonitor(W.Settings);
	// One dialog for every row, as in the fixture (its section survives from row to row).
	UPawSettingsDialog* D = CreateWidget<UPawSettingsDialog>(W.GI, PawUi::Resolve<UPawSettingsDialog>());
	if (!TestNotNull(TEXT("the dialog"), D))
	{
		W.Close();
		return false;
	}
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	TArray<FString> Header;
	int32 Rows = 0, Changes = 0, Mismatch = 0, WritesSeen = 0, WritesWrong = 0;
	for (const FString& Line : Lines)
	{
		if (Line.StartsWith(TEXT("#")))
		{
			continue;
		}
		TArray<FString> Cells;
		Line.ParseIntoArray(Cells, TEXT("\t"), false);
		if (Header.Num() == 0)
		{
			Header = Cells;
			continue;
		}
		TMap<FString, FString> V;
		for (int32 I = 0; I < Header.Num() && I < Cells.Num(); ++I)
		{
			V.Add(Header[I], Cells[I]);
		}
		const FString Op = V[TEXT("op")];
		if (Op == TEXT("load"))
		{
			if (Rows == 300)
			{
				break;
			}
			++Rows;
			// The file Godot wrote, as the subsystem finds it at startup; the dialog opens on it.
			if (D->IsActivated())
			{
				D->DeactivateWidget();
			}
			W.PutFile(std::string(TCHAR_TO_UTF8(*Unescape(V[TEXT("cfg")]))));
			W.Settings->Reload();
			D->ActivateWidget();
		}
		else
		{
			++Changes;
			const int32 Writes = W.Settings->GetWrites();
			const Pc::PcSettings Before = W.Settings->Get();
			const FString& Arg = V[TEXT("arg")];
			if (Op == TEXT("vol")) { D->MoveSlider(Slider::Master, Hex(Arg)); }
			else if (Op == TEXT("music")) { D->MoveSlider(Slider::Music, Hex(Arg)); }
			else if (Op == TEXT("sfx")) { D->MoveSlider(Slider::Sfx, Hex(Arg)); }
			else if (Op == TEXT("mute")) { D->ToggleMute(); }
			else if (Op == TEXT("effects")) { D->ToggleEffects(); }
			else if (Op == TEXT("quality")) { D->PickQuality(FCString::Atoi(*Arg)); }
			else if (Op == TEXT("fps")) { D->PickFps(FCString::Atoi(*Arg)); }
			else if (Op == TEXT("prompts")) { D->PickPrompts(FCString::Atoi(*Arg)); }
			else if (Op == TEXT("dock")) { D->PickDock(FCString::Atoi(*Arg)); }
			else if (Op == TEXT("section")) { D->StepSection(FCString::Atoi(*Arg)); }
			else if (Op == TEXT("reopen")) { D->DeactivateWidget(); D->ActivateWidget(); }
			// Godot wrote on every change; here a change is written on Apply (2026-12-16), and only a change is.
			if (W.Settings->GetWrites() != Writes && ++WritesWrong <= 5)
			{
				AddError(FString::Printf(TEXT("row %s (%s %s): written before Apply"), *V[TEXT("row")], *Op, *Arg));
			}
			const int32 BeforeApply = W.Settings->GetWrites();
			const bool bChanged = !Pc::SettingsSame(W.Settings->Get(), Before);
			D->PressApply();
			const bool bWrote = W.Settings->GetWrites() > BeforeApply;
			if (bWrote != bChanged && ++WritesWrong <= 5)
			{
				AddError(FString::Printf(TEXT("row %s (%s %s): Apply %s"), *V[TEXT("row")], *Op, *Arg,
					bChanged ? TEXT("wrote nothing after a change") : TEXT("wrote with nothing changed")));
			}
			WritesSeen += bWrote ? 1 : 0;
		}
		auto Same = [&](const TCHAR* What, const FString& Got, const FString& Want)
		{
			if (Got != Want && ++Mismatch <= 10)
			{
				AddError(FString::Printf(TEXT("row %s (%s %s) %s: '%s' vs Godot '%s'"), *V[TEXT("row")], *Op, *V[TEXT("arg")], What, *Got, *Want));
			}
		};
		const Pc::PcSettings& P = W.Settings->Get();
		auto H = [](double X) { return FString::Printf(TEXT("%.17g"), X); };
		Same(TEXT("master"), H(P.MasterVolume), H(Hex(V[TEXT("master")])));
		Same(TEXT("music"), H(P.MusicVolume), H(Hex(V[TEXT("music")])));
		Same(TEXT("sfx"), H(P.SfxVolume), H(Hex(V[TEXT("sfx")])));
		Same(TEXT("muted"), Flag(P.bMuted), V[TEXT("muted")]);
		Same(TEXT("output"), UTF8_TO_TCHAR(P.OutputDevice.c_str()), Unescape(V[TEXT("output")]));
		// The first try's fullscreen was a frameless window over the screen: Borderless (2026-12-16).
		Same(TEXT("fullscreen"), Flag(P.WindowMode == Pc::PcWindowMode::Borderless), V[TEXT("fullscreen")]);
		Same(TEXT("vsync"), Flag(P.bVsync), V[TEXT("vsync")]);
		Same(TEXT("quality"), FString::Printf(TEXT("%lld"), static_cast<long long>(P.GraphicsQuality)), V[TEXT("quality")]);
		Same(TEXT("max_fps"), FString::Printf(TEXT("%lld"), static_cast<long long>(P.MaxFps)), V[TEXT("max_fps")]);
		Same(TEXT("effects"), Flag(P.bEffectsEnabled), V[TEXT("effects")]);
		Same(TEXT("last_slot"), FString::Printf(TEXT("%lld"), static_cast<long long>(P.LastSlot)), V[TEXT("last_slot")]);
		Same(TEXT("res_index"), FString::Printf(TEXT("%lld"), static_cast<long long>(Pc::SettingsLegacyResolutionIndex(P.Resolution))), V[TEXT("res_index")]);
		Same(TEXT("confirm"), Flag(P.bConfirmReawaken), V[TEXT("confirm")]);
		Same(TEXT("prompt"), UTF8_TO_TCHAR(P.PromptStyle.c_str()), V[TEXT("prompt")]);
		Same(TEXT("dock"), UTF8_TO_TCHAR(P.DockSide.c_str()), V[TEXT("dock")]);
		Same(TEXT("deadzone"), H(P.StickDeadzone), H(Hex(V[TEXT("deadzone")])));
		Same(TEXT("budget"), H(W.Settings->EffectBudget()), H(Hex(V[TEXT("budget")])));
		// The dialog, as drawn.
		Same(TEXT("volume line"), S(D->GetVolumeLine(Slider::Master)), V[TEXT("vol_label")]);
		Same(TEXT("music line"), S(D->GetVolumeLine(Slider::Music)), V[TEXT("music_label")]);
		Same(TEXT("sfx line"), S(D->GetVolumeLine(Slider::Sfx)), V[TEXT("sfx_label")]);
		// A USlider holds a float: Godot's double, as a float.
		Same(TEXT("volume slider"), H(D->GetSliderValue(Slider::Master)), H(static_cast<float>(Hex(V[TEXT("vol_slider")]))));
		Same(TEXT("music slider"), H(D->GetSliderValue(Slider::Music)), H(static_cast<float>(Hex(V[TEXT("music_slider")]))));
		Same(TEXT("sfx slider"), H(D->GetSliderValue(Slider::Sfx)), H(static_cast<float>(Hex(V[TEXT("sfx_slider")]))));
		Same(TEXT("mute box"), Flag(Ticked(D->GetCheck(TEXT("MuteCheck")))), V[TEXT("mute_check")]);
		// The box's place: the Window mode list on Borderless (1) or Windowed (0).
		const UComboBoxString* Mode = D->GetOption(TEXT("WindowModeOption"));
		Same(TEXT("window mode list"), Mode ? FString::FromInt(Mode->GetSelectedIndex()) : TEXT("?"), V[TEXT("full_check")]);
		Same(TEXT("vsync box"), Flag(Ticked(D->GetCheck(TEXT("VsyncCheck")))), V[TEXT("vsync_check")]);
		Same(TEXT("effects box"), Flag(Ticked(D->GetCheck(TEXT("EffectsCheck")))), V[TEXT("effects_check")]);
		// The list is largest first since 2026-12-16; the fixture's was smallest first.
		const UComboBoxString* Res = D->GetOption(TEXT("ResolutionOption"));
		Same(TEXT("resolution"), Res ? FString::FromInt(Res->GetOptionCount() - 1 - Res->GetSelectedIndex()) : TEXT("?"), V[TEXT("res_sel")]);
		Same(TEXT("resolution text"), Res ? Res->GetSelectedOption() : TEXT("?"), V[TEXT("res_text")]);
		Same(TEXT("resolution disabled"), Flag(Res && !Res->GetIsEnabled()), V[TEXT("res_disabled")]);
		const UComboBoxString* Fps = D->GetOption(TEXT("MaxFpsOption"));
		Same(TEXT("fps"), Fps ? FString::FromInt(Fps->GetSelectedIndex()) : TEXT("?"), V[TEXT("fps_sel")]);
		Same(TEXT("fps text"), Fps ? Fps->GetSelectedOption() : TEXT("?"), V[TEXT("fps_text")]);
		const UComboBoxString* Quality = D->GetOption(TEXT("QualityOption"));
		Same(TEXT("quality list"), Quality ? FString::FromInt(Quality->GetSelectedIndex()) : TEXT("?"), V[TEXT("quality_sel")]);
		const UComboBoxString* Prompts = D->GetOption(TEXT("PromptsOption"));
		Same(TEXT("prompts list"), Prompts ? FString::FromInt(Prompts->GetSelectedIndex()) : TEXT("?"), V[TEXT("prompts_sel")]);
		const UComboBoxString* Dock = D->GetOption(TEXT("DockSideOption"));
		Same(TEXT("dock list"), Dock ? FString::FromInt(Dock->GetSelectedIndex()) : TEXT("?"), V[TEXT("dock_sel")]);
		const UComboBoxString* Output = D->GetOption(TEXT("OutputOption"));
		Same(TEXT("output items"), Options(Output), Unescape(V[TEXT("output_items")]));
		Same(TEXT("output"), Output ? FString::FromInt(Output->GetSelectedIndex()) : TEXT("?"), V[TEXT("output_sel")]);
		FString Shown;
		for (int32 I = 0; I < 3; ++I)
		{
			const Pc::PcSettingsSection Sec = static_cast<Pc::PcSettingsSection>(I);
			Shown += D->IsPageShown(Sec) ? SectionName(Sec) : TEXT("");
		}
		Same(TEXT("page"), Shown, V[TEXT("section")]);
	}
	// What the subsystem wrote is what it holds.
	Pc::PcSettings File;
	if (TestTrue(TEXT("the file is there"), W.ReadFile(File)))
	{
		TestEqual(TEXT("the file holds the volume"), File.MasterVolume, W.Settings->Get().MasterVolume);
		TestEqual(TEXT("and the menu side"), File.DockSide, W.Settings->Get().DockSide);
	}
	TestEqual(TEXT("rows"), Rows, 300);
	TestEqual(TEXT("every line as Godot's"), Mismatch, 0);
	TestEqual(TEXT("nothing written before Apply; Apply wrote every change and nothing else"), WritesWrong, 0);
	TestTrue(TEXT("changes were written"), WritesSeen > 0);
	AddInfo(FString::Printf(TEXT("%d rows, %d changes, %d written"), Rows, Changes, WritesSeen));
	if (D->IsActivated())
	{
		D->DeactivateWidget();
	}
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsWindowMonitorTest, "Pawpocalypse.UI.Settings.WindowMonitor", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsWindowMonitorTest::RunTest(const FString& Parameters)
{
	// Review CR20 (2026-11-10): fullscreen took the primary display's size, and a window was fitted and centred in the
	// primary's work area, wherever the window was. Godot uses the window's current screen (settings_manager.gd _usable_size,
	// _centre_window; WINDOW_MODE_FULLSCREEN). Two monitors: a 1080p primary, a 1440p one to its right.
	FDisplayMetrics M;
	M.PrimaryDisplayWidth = 1920;
	M.PrimaryDisplayHeight = 1080;
	M.PrimaryDisplayWorkAreaRect = FPlatformRect(0, 0, 1920, 1040);
	FMonitorInfo A;
	A.bIsPrimary = true;
	A.DisplayRect = FPlatformRect(0, 0, 1920, 1080);
	A.WorkArea = FPlatformRect(0, 0, 1920, 1040);
	FMonitorInfo B;
	B.DisplayRect = FPlatformRect(1920, 0, 4480, 1440);
	B.WorkArea = FPlatformRect(1920, 0, 4480, 1400);
	M.MonitorInfo = { A, B };
	FPlatformRect Display, Work;
	UPawSettingsSubsystem::WindowMonitor(M, FVector2D(3200.0, 700.0), Display, Work);
	TestTrue(TEXT("a window on the second monitor: fullscreen at its size"), Display.Left == 1920 && Display.Right == 4480
		&& Display.Bottom == 1440);
	TestTrue(TEXT("and a window fitted and centred in its work area"), Work.Left == 1920 && Work.Right == 4480 && Work.Bottom == 1400);
	UPawSettingsSubsystem::WindowMonitor(M, FVector2D(900.0, 500.0), Display, Work);
	TestTrue(TEXT("on the primary: the primary"), Display.Right == 1920 && Display.Bottom == 1080 && Work.Bottom == 1040);
	UPawSettingsSubsystem::WindowMonitor(M, FVector2D(-500.0, -500.0), Display, Work);
	TestTrue(TEXT("off every monitor: the primary"), Display.Right == 1920 && Work.Bottom == 1040);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsFirstRunTest, "Pawpocalypse.UI.Settings.FirstRun", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsFirstRunTest::RunTest(const FString& Parameters)
{
	// Playtest 2026-11-26 (note 1): "when the game first launches it should launch in the resolution the main monitor is".
	// Since 2026-12-16 that is Borderless (Brine Time's first run), not exclusive Fullscreen.
	Pc::PcSettings First;
	UPawSettingsSubsystem::FirstRunDefaults(First, false, false);
	TestTrue(TEXT("no settings file yet: Borderless, at the main monitor's own resolution"), First.WindowMode == Pc::PcWindowMode::Borderless);
	Pc::PcSettings Kept;
	UPawSettingsSubsystem::FirstRunDefaults(Kept, true, false);
	TestTrue(TEXT("a file read: the player's choice stands (the default window when it says nothing)"), Kept.WindowMode == Pc::PcWindowMode::Windowed);
	Pc::PcSettings Named;
	UPawSettingsSubsystem::FirstRunDefaults(Named, false, true);
	TestTrue(TEXT("a window named on the command line (the bench, a tour): that window"), Named.WindowMode == Pc::PcWindowMode::Windowed);
	// The read itself says whether a file was there.
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	TestFalse(TEXT("an empty storage: no file"), W.Settings->HadSettingsFile());
	W.Settings->SetWindowMode(Pc::PcWindowMode::Borderless);
	W.Settings->Reload();
	TestTrue(TEXT("once a setting is saved: a file"), W.Settings->HadSettingsFile());
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsWindowModeGreysTest, "Pawpocalypse.UI.Settings.WindowModeGreys", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsWindowModeGreysTest::RunTest(const FString& Parameters)
{
	// Resolution means nothing while Borderless owns the window's size (it is the screen's), and greys at once (F35: Godot
	// greyed it only as the dialog opened, so a size picked in the same visit changed nothing; a fault not copied, D16).
	// Windowed and Fullscreen both use the size. (No window moves: the editor never applies video.)
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	UseMonitor(W.Settings, { { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 } }, FIntPoint(2560, 1440));
	UPawSettingsDialog* D = W.OpenDialog(*this);
	UComboBoxString* Res = D ? D->GetOption(TEXT("ResolutionOption")) : nullptr;
	UComboBoxString* Mode = D ? D->GetOption(TEXT("WindowModeOption")) : nullptr;
	if (!TestNotNull(TEXT("the dialog's Resolution list"), Res) || !TestNotNull(TEXT("and its Window mode list"), Mode))
	{
		W.Close();
		return false;
	}
	D->PressSection(Pc::PcSettingsSection::Video);
	TestTrue(TEXT("opened Windowed: Resolution live, on 1920 x 1080"), Mode->GetSelectedIndex() == 0 && Res->GetIsEnabled()
		&& Res->GetSelectedOption() == TEXT("1920 x 1080"));
	TestTrue(TEXT("and a stop for the pad"), D->GetWired().Contains(Res));
	D->PickWindowMode(1);
	TestFalse(TEXT("Borderless: greyed at once"), Res->GetIsEnabled());
	TestEqual(TEXT("showing the screen's size, which Borderless uses"), Res->GetSelectedOption(), FString(TEXT("2560 x 1440")));
	TestFalse(TEXT("no stop for the pad"), D->GetWired().Contains(Res));
	TestTrue(TEXT("the size chosen is kept for the other modes"), W.Settings->Get().Resolution == Pc::PcIntSize{ 1920, 1080 });
	D->PickWindowMode(2);
	TestTrue(TEXT("Fullscreen: live again, on the size chosen"), Res->GetIsEnabled() && Res->GetSelectedOption() == TEXT("1920 x 1080")
		&& D->GetWired().Contains(Res));
	D->PickWindowMode(0);
	TestTrue(TEXT("Windowed: live"), Res->GetIsEnabled());
	TestFalse(TEXT("back as it was: nothing to apply"), W.Settings->HasUnkeptChanges());
	TestFalse(TEXT("and Apply greyed"), D->GetCheck(TEXT("ApplyButton"))->GetIsEnabled());
	D->PressClose();
	TestFalse(TEXT("nothing changed: Back closes without asking"), D->IsActivated() || D->GetKeepQuestion());
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsLookTest, "Pawpocalypse.UI.Settings.Look", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsLookTest::RunTest(const FString& Parameters)
{
	// Godot's English for this run (UI/PawTextTesting.h): it compares with Godot's words; the port's own English is
	// Pawpocalypse.UI.Text.PortWords' (Data/TextOverrides.csv).
	const PawTextTesting::FGodotWords GodotWords(*this);
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	UseMonitor(W.Settings, { { 1024, 768 }, { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } }, FIntPoint(2560, 1440));
	UPawSettingsDialog* D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	const TCHAR* Parts[] = { TEXT("SectionAudio"), TEXT("SectionVideo"), TEXT("SectionControls"), TEXT("VolumeSlider"), TEXT("MusicSlider"),
		TEXT("SfxSlider"), TEXT("MuteCheck"), TEXT("OutputOption"), TEXT("LanguageOption"), TEXT("WindowModeLabel"), TEXT("WindowModeOption"),
		TEXT("ResolutionOption"), TEXT("VsyncCheck"), TEXT("QualityOption"), TEXT("MaxFpsOption"), TEXT("EffectsCheck"), TEXT("PromptsOption"),
		TEXT("PromptsNote"), TEXT("DockSideOption"), TEXT("DockSideNote"), TEXT("ResetButton"), TEXT("CloseButton"), TEXT("ApplyButton") };
	for (const TCHAR* P : Parts)
	{
		if (!TestNotNull(FString::Printf(TEXT("%s is wired"), P), D->GetPart(P)))
		{
			W.Close();
			return false;
		}
	}
	// Boba never over Settings (playtest 2026-12-13, notes 19 and 32): it holds her off and is not one of her menus.
	if (const UPawBobaSubsystem* Boba = W.GI->GetSubsystem<UPawBobaSubsystem>())
	{
		TestTrue(TEXT("Boba held off over Settings"), Boba->GetState().Suppressors.count("settings") == 1
			&& Boba->GetState().Menus.count("settings") == 0);
	}
	// Playtest 2026-11-26 (note 4): no note under the video page; the scrolling pages leave room for the selection ring (a
	// scroll box clips to its bounds, and the ring is drawn FocusRingExpand px outside a row: its left edge was cut off).
	TestNull(TEXT("no note under the video page"), D->GetPart(TEXT("VideoNote")));
	const UUserWidget* ControlsList = Cast<UUserWidget>(D->GetPart(TEXT("ControlsPanel")));
	const TPair<const TCHAR*, const UWidget*> Scrolled[] = {
		{ TEXT("the pages"), D->GetPart(TEXT("Pages")) },
		{ TEXT("the controls list"), ControlsList && ControlsList->WidgetTree ? ControlsList->WidgetTree->FindWidget(TEXT("Body")) : nullptr },
	};
	for (const TPair<const TCHAR*, const UWidget*>& Part : Scrolled)
	{
		const UScrollBoxSlot* Slot = Part.Value ? Cast<UScrollBoxSlot>(Part.Value->Slot) : nullptr;
		TestTrue(FString::Printf(TEXT("%s leave the ring its room in the scroll box"), Part.Key), Slot
			&& Slot->GetPadding().Left >= PawUi::FocusRingExpand && Slot->GetPadding().Right >= PawUi::FocusRingExpand);
	}
	// Playtest 2026-12-13 (note 16): every slider easy to grab. A SettingsSliderHeight row, all of it taking clicks and drags
	// (an SSlider takes a press anywhere in its geometry, and it fills the row), a thick bar and a big handle. The asset (what
	// ships) and the code layout (what a graft copies).
	{
		PawUi::SetCodeLayoutForced(true);
		UPawSettingsDialog* CodeDialog = CreateWidget<UPawSettingsDialog>(W.GI, UPawSettingsDialog::StaticClass());
		PawUi::SetCodeLayoutForced(false);
		for (const UPawSettingsDialog* Dialog : { static_cast<const UPawSettingsDialog*>(D), static_cast<const UPawSettingsDialog*>(CodeDialog) })
		{
			const TCHAR* Mode = Dialog == D ? TEXT("asset") : TEXT("code");
			const UUserWidget* Panel = Dialog ? Cast<UUserWidget>(Dialog->GetPart(TEXT("ControlsPanel"))) : nullptr;
			TArray<TPair<const TCHAR*, const USlider*>> Sliders;
			for (const TCHAR* Name : { TEXT("VolumeSlider"), TEXT("MusicSlider"), TEXT("SfxSlider") })
			{
				Sliders.Add({ Name, Dialog ? Cast<USlider>(Dialog->GetPart(Name)) : nullptr });
			}
			for (const TCHAR* Name : { TEXT("CursorSpeedSlider"), TEXT("DeadzoneSlider") })
			{
				Sliders.Add({ Name, Panel && Panel->WidgetTree ? Cast<USlider>(Panel->WidgetTree->FindWidget(Name)) : nullptr });
			}
			for (const TPair<const TCHAR*, const USlider*>& Sl : Sliders)
			{
				const USizeBox* Row = Sl.Value ? Cast<USizeBox>(Sl.Value->GetParent()) : nullptr;
				TestTrue(FString::Printf(TEXT("%s's row is %.0f px tall (%s)"), Sl.Key, PawUi::SettingsSliderHeight, Mode), Row
					&& Row->IsMinDesiredHeightOverride() && Row->GetMinDesiredHeight() >= PawUi::SettingsSliderHeight - 0.5);
				const FSliderStyle* St = Sl.Value ? &Sl.Value->GetWidgetStyle() : nullptr;
				TestTrue(FString::Printf(TEXT("%s's bar is %.0f px thick (%s)"), Sl.Key, PawUi::SliderBarThickness, Mode),
					St && St->BarThickness >= PawUi::SliderBarThickness - 0.5);
				TestTrue(FString::Printf(TEXT("%s's handle is %.0f x %.0f (%s)"), Sl.Key, PawUi::SliderThumbWidth, PawUi::SliderThumbHeight, Mode),
					St && St->NormalThumbImage.ImageSize.X >= PawUi::SliderThumbWidth - 0.5 && St->NormalThumbImage.ImageSize.Y >= PawUi::SliderThumbHeight - 0.5
					&& St->HoveredThumbImage.ImageSize.X >= PawUi::SliderThumbWidth - 0.5 && St->HoveredThumbImage.ImageSize.Y >= PawUi::SliderThumbHeight - 0.5);
			}
		}
	}
	TestEqual(TEXT("the title"), S(D->GetTitleText()), FString(TEXT("SETTINGS")));
	TestEqual(TEXT("Audio"), S(D->GetCheck(TEXT("SectionAudio"))->GetLabel()), FString(TEXT("Audio")));
	TestEqual(TEXT("Video"), S(D->GetCheck(TEXT("SectionVideo"))->GetLabel()), FString(TEXT("Video")));
	TestEqual(TEXT("Controls"), S(D->GetCheck(TEXT("SectionControls"))->GetLabel()), FString(TEXT("Controls")));
	TestNull(TEXT("no Fullscreen box (the Window mode list, 2026-12-16)"), D->GetPart(TEXT("FullscreenCheck")));
	// The bar (2026-12-16, Brine Time's): Reset, Back, Apply.
	TestEqual(TEXT("Reset"), S(D->GetCheck(TEXT("ResetButton"))->GetLabel()), FString(TEXT("Reset")));
	TestEqual(TEXT("Back"), S(D->GetCheck(TEXT("CloseButton"))->GetLabel()), FString(TEXT("Back")));
	TestEqual(TEXT("Apply"), S(D->GetCheck(TEXT("ApplyButton"))->GetLabel()), FString(TEXT("Apply")));
	TestTrue(TEXT("Reset live, Back live, Apply greyed: nothing changed yet"), D->GetCheck(TEXT("ResetButton"))->GetIsEnabled()
		&& D->GetCheck(TEXT("CloseButton"))->GetIsEnabled() && !D->GetCheck(TEXT("ApplyButton"))->GetIsEnabled());
	const UWidget* Bar = D->GetPart(TEXT("FooterBar"));
	TestTrue(TEXT("the three in one row, in that order"), Bar && D->GetPart(TEXT("ResetButton"))->GetParent() == Bar
		&& D->GetPart(TEXT("CloseButton"))->GetParent() == Bar && D->GetPart(TEXT("ApplyButton"))->GetParent() == Bar
		&& Cast<UPanelWidget>(Bar)->GetChildIndex(D->GetPart(TEXT("ResetButton"))) < Cast<UPanelWidget>(Bar)->GetChildIndex(D->GetPart(TEXT("CloseButton")))
		&& Cast<UPanelWidget>(Bar)->GetChildIndex(D->GetPart(TEXT("CloseButton"))) < Cast<UPanelWidget>(Bar)->GetChildIndex(D->GetPart(TEXT("ApplyButton"))));
	TestEqual(TEXT("the defaults: master"), S(D->GetVolumeLine(Slider::Master)), FString(TEXT("Master Volume: 100%")));
	TestEqual(TEXT("music"), S(D->GetVolumeLine(Slider::Music)), FString(TEXT("Music  45%")));
	TestEqual(TEXT("sound effects"), S(D->GetVolumeLine(Slider::Sfx)), FString(TEXT("Sound Effects  100%")));
	TestEqual(TEXT("the mute box"), S(D->GetCheck(TEXT("MuteCheck"))->GetLabel()), FString(TEXT("Mute all audio")));
	TestEqual(TEXT("the output"), Options(D->GetOption(TEXT("OutputOption"))), FString(TEXT("Follow the system")));
	TestEqual(TEXT("the window modes"), Options(D->GetOption(TEXT("WindowModeOption"))), FString(TEXT("Windowed|Borderless|Fullscreen")));
	TestEqual(TEXT("Windowed when the file says nothing"), D->GetOption(TEXT("WindowModeOption"))->GetSelectedIndex(), 0);
	TestEqual(TEXT("the label"), S(Cast<UTextBlock>(D->GetPart(TEXT("WindowModeLabel")))->GetText()), FString(TEXT("Window mode")));
	// The monitor's own sizes, 1280 wide and up, none larger than the screen, largest first (Brine Time's list).
	TestEqual(TEXT("the resolutions"), Options(D->GetOption(TEXT("ResolutionOption"))), FString(TEXT("2560 x 1440|1920 x 1080|1280 x 720")));
	TestEqual(TEXT("1920 x 1080 by default"), D->GetOption(TEXT("ResolutionOption"))->GetSelectedOption(), FString(TEXT("1920 x 1080")));
	{
		// Window mode just before Resolution, which it greys (the page's order: Language, Window mode, Resolution).
		const UPanelWidget* Page = D->GetPart(TEXT("WindowModeOption"))->GetParent();
		const UWidget* ModeRow = D->GetPart(TEXT("WindowModeOption"));
		const UWidget* ResRow = D->GetPart(TEXT("ResolutionOption"));
		while (Page && Page->GetName() != TEXT("VideoPage"))
		{
			ModeRow = Page;
			Page = Page->GetParent();
		}
		for (const UPanelWidget* P = ResRow->GetParent(); P && P != Page; P = P->GetParent())
		{
			ResRow = P;
		}
		TestTrue(TEXT("Window mode above Resolution"), Page && Page->GetChildIndex(ModeRow) >= 0 && Page->GetChildIndex(ModeRow) < Page->GetChildIndex(ResRow));
	}
	TestEqual(TEXT("the qualities"), Options(D->GetOption(TEXT("QualityOption"))), FString(TEXT("Low|Medium|High")));
	TestEqual(TEXT("the caps"), Options(D->GetOption(TEXT("MaxFpsOption"))), FString(TEXT("Unlimited|30 FPS|60 FPS|120 FPS|144 FPS|240 FPS")));
	TestEqual(TEXT("the prompts"), Options(D->GetOption(TEXT("PromptsOption"))),
		FString(TEXT("Auto|Keyboard and mouse|Xbox|PlayStation|Steam Deck")));
	TestEqual(TEXT("the sides"), Options(D->GetOption(TEXT("DockSideOption"))), FString(TEXT("Left|Right")));
	// The language list (phase 7): System, then the languages (Pawpocalypse.UI.Settings.Language has them).
	TestTrue(TEXT("the language: System first"), Options(D->GetOption(TEXT("LanguageOption"))).StartsWith(TEXT("System|English")));
	TestTrue(TEXT("and open"), D->GetOption(TEXT("LanguageOption"))->GetIsEnabled());
	TestTrue(TEXT("V-Sync on by default"), Ticked(D->GetCheck(TEXT("VsyncCheck"))));
	TestTrue(TEXT("effects on by default"), Ticked(D->GetCheck(TEXT("EffectsCheck"))));
	// The selection: the section bar, the page's controls one per row, the bar (Apply left out while greyed).
	TestTrue(TEXT("Audio first"), D->IsPageShown(Pc::PcSettingsSection::Audio) && !D->IsPageShown(Pc::PcSettingsSection::Video));
	TestEqual(TEXT("Audio: 3 sections, 3 sliders, the box, the output, Reset and Back"), D->GetWired().Num(), 10);
	TestTrue(TEXT("opens on the master slider"), D->GetDesiredFocusTarget() == D->GetPart(TEXT("VolumeSlider")));
	TestFalse(TEXT("greyed Apply is no stop"), D->GetWired().Contains(D->GetPart(TEXT("ApplyButton"))));
	D->StepSection(1);
	TestTrue(TEXT("RB: Video"), D->IsPageShown(Pc::PcSettingsSection::Video));
	TestEqual(TEXT("Video: 3 + the language + the window mode + 6 + Reset and Back"), D->GetWired().Num(), 12);
	TestTrue(TEXT("opens on Language (Godot: the page's first control)"), D->GetDesiredFocusTarget() == D->GetPart(TEXT("LanguageOption")));
	D->StepSection(1);
	// The Controls panel's rows (controls_panel.gd focus_rows): 2 boxes, 10 rows x [keyboard, controller, Reset], 3 boxes
	// (Swap sticks left the page on 2026-12-13: the sticks follow Menu side), 2 sliders. Reset all left it on 2026-12-16
	// (the bar's Reset does it).
	TestEqual(TEXT("Controls: 3 + 2 + the panel's 37 + Reset and Back"), D->GetWired().Num(), 44);
	D->StepSection(1);
	TestTrue(TEXT("it wraps to Audio"), D->IsPageShown(Pc::PcSettingsSection::Audio));
	D->StepSection(-1);
	TestTrue(TEXT("LB: back to Controls"), D->IsPageShown(Pc::PcSettingsSection::Controls));
	D->PressSection(Pc::PcSettingsSection::Video);
	TestTrue(TEXT("a section button"), D->IsPageShown(Pc::PcSettingsSection::Video));
	// R4a: the open section is "the selected thing", on the Butter plate; the others are not.
	TestTrue(TEXT("the open section wears the call look"), D->GetCheck(TEXT("SectionVideo"))->HasCallLook()
		&& !D->GetCheck(TEXT("SectionAudio"))->HasCallLook() && !D->GetCheck(TEXT("SectionControls"))->HasCallLook());
	// D18 (S4, the UI concept's scrSettings): SETTINGS a sticker title; the thing to press when done (Apply since 2026-12-16)
	// on the yellow plate; the controls table's head on its raised band, in capitals; every other row on a faint band.
	const UTextBlock* TitleText = Cast<UTextBlock>(D->GetPart(TEXT("Title")));
	TestTrue(TEXT("the sticker title: yellow on its ink outline"), TitleText
		&& TitleText->GetColorAndOpacity().GetSpecifiedColor().Equals(PawTokens::UI_SELECTED)
		&& TitleText->GetFont().OutlineSettings.OutlineSize == PawUi::ButterTitleOutline);
	TestTrue(TEXT("Apply on the yellow plate, Back and Reset not"), D->GetCheck(TEXT("ApplyButton"))->HasCallLook()
		&& !D->GetCheck(TEXT("CloseButton"))->HasCallLook() && !D->GetCheck(TEXT("ResetButton"))->HasCallLook());
	if (const UPawControlsPanel* Panel = Cast<UPawControlsPanel>(D->GetPart(TEXT("ControlsPanel"))); TestNotNull(TEXT("the controls panel"), Panel))
	{
		TestTrue(TEXT("the table's head on its band"), Panel->IsHeadOnBand());
		TestTrue(TEXT("in capitals"), Panel->AreHeadsCapitals());
		TestEqual(TEXT("every other row banded"), Panel->GetBandedRowCount(), Pc::BindingRowCount / 2);
	}
	D->PressClose();
	TestFalse(TEXT("Back closes (nothing changed: no question)"), D->IsActivated());
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsOutputTest, "Pawpocalypse.UI.Settings.Output", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsOutputTest::RunTest(const FString& Parameters)
{
	// Settings > Audio > Output (settings_dialog.gd _fill_output_option, settings_manager.gd set_output_device): the system's
	// devices after "Follow the system", refilled on every open; a pick plays there at once; a device gone since it was
	// chosen stays on the list, chosen, while the sound goes to the system's.
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	const FString Speakers = TEXT("Speakers (Realtek(R) Audio)"), Headset = TEXT("Headset Earphone (Wireless Controller)");
	W.SystemDevices = { Speakers, Headset };
	UPawSettingsDialog* D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	UComboBoxString* Output = D->GetOption(TEXT("OutputOption"));
	TestEqual(TEXT("the system's devices after Follow the system"), Options(Output),
		FString(TEXT("Follow the system|Speakers (Realtek(R) Audio)|Headset Earphone (Wireless Controller)")));
	TestEqual(TEXT("Follow the system by default"), Output->GetSelectedIndex(), 0);
	TestEqual(TEXT("nothing told at startup"), W.Swaps.Num(), 0);
	D->PickOutput(1);
	TestEqual(TEXT("stored by name"), FString(UTF8_TO_TCHAR(W.Settings->Get().OutputDevice.c_str())), Speakers);
	TestEqual(TEXT("and played there at once"), W.Swaps, TArray<FString>{ Speakers });
	TestEqual(TEXT("shown chosen"), Output->GetSelectedIndex(), 1);
	D->MoveSlider(Pc::PcSettingsSlider::Music, 0.3);
	TestEqual(TEXT("another setting (apply_audio again) tells the engine nothing new"), W.Swaps.Num(), 1);
	D->PressApply();
	D->PressClose();
	// Unplugged: the next open still lists it, chosen (so plugging it back in finds it).
	W.SystemDevices = { Headset };
	W.Audio->ApplyOutputDevice();
	TestEqual(TEXT("gone: the system's device, never silence"), W.Audio->GetAppliedOutputDevice(), FString(TEXT("Default")));
	TestEqual(TEXT("the setting is kept"), FString(UTF8_TO_TCHAR(W.Settings->Get().OutputDevice.c_str())), Speakers);
	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	Output = D->GetOption(TEXT("OutputOption"));
	TestEqual(TEXT("refilled: the gone device last"), Options(Output),
		FString(TEXT("Follow the system|Headset Earphone (Wireless Controller)|Speakers (Realtek(R) Audio)")));
	TestEqual(TEXT("and chosen"), Output->GetSelectedIndex(), 2);
	D->PickOutput(0);
	TestEqual(TEXT("Follow the system: stored as Default"), FString(UTF8_TO_TCHAR(W.Settings->Get().OutputDevice.c_str())), FString(TEXT("Default")));
	TestEqual(TEXT("already following it: nothing more told"), W.Swaps, (TArray<FString>{ Speakers, TEXT("Default") }));
	D->PressApply();
	D->PressClose();
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsLanguageTest, "Pawpocalypse.UI.Settings.Language", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsLanguageTest::RunTest(const FString& Parameters)
{
	// Settings > Video > Language (phase 7; settings_dialog.gd _fill_language_option, settings_manager.gd set_language,
	// Locales): "System", then every language with translations in use in its own name (no "(draft)": D20); a pick is
	// saved and applied, never to the editor's engine; the stored value selected on open, "System" when it is not available.
	// Only complete languages are offered; this test asks for the unfinished ones too (-PawDraftLanguages), as a review does.
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	UPawSettingsDialog* D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	UComboBoxString* List = D->GetOption(TEXT("LanguageOption"));
	TestEqual(TEXT("only complete languages: System, English, then each complete one"), List->GetOptionCount(), PawText::Languages(false).Num() + 1);
	D->PressClose();
	PawText::SetShowUnfinishedLanguagesForTest(true);
	ON_SCOPE_EXIT { PawText::SetShowUnfinishedLanguagesForTest(false); };
	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	List = D->GetOption(TEXT("LanguageOption"));
	const TArray<FString> Codes = PawText::Languages();
	TestTrue(TEXT("English and the 23 translated languages (2026-12-02, HANDOFF-LOG (180): nb, ro, fi in; vi, zh-Hant out)"), Codes.Num() == 24 && Codes[0] == TEXT("en"));
	TestTrue(TEXT("open"), List->GetIsEnabled());
	TestEqual(TEXT("System, then one row per language"), List->GetOptionCount(), Codes.Num() + 1);
	TestEqual(TEXT("System first"), List->GetOptionAtIndex(0), FString(TEXT("System")));
	TestEqual(TEXT("English"), List->GetOptionAtIndex(1), FString(TEXT("English")));
	const int32 De = Codes.IndexOfByKey(TEXT("de")) + 1;
	TestEqual(TEXT("German in its own words, no (draft) (D20)"), List->GetOptionAtIndex(De), FString(TEXT("Deutsch")));
	TestEqual(TEXT("System by default"), List->GetSelectedIndex(), 0);
	TestEqual(TEXT("the default resolves to a language the list has"), Codes.Contains(W.Settings->GetLanguageApplied().Code), true);

	// A pick: shown at once, saved with Apply, shown chosen, the list filled again with the same rows.
	const int32 Count = W.Settings->GetLanguageApplied().Count;
	D->PickLanguage(De);
	Pc::PcSettings File;
	TestFalse(TEXT("not written before Apply"), W.ReadFile(File) && File.Language == "de");
	D->PressApply();
	TestTrue(TEXT("written with Apply: de"), W.ReadFile(File) && File.Language == "de");
	TestTrue(TEXT("applied: German"), W.Settings->GetLanguageApplied().Code == TEXT("de") && W.Settings->GetLanguageApplied().Culture == TEXT("de")
		&& W.Settings->GetLanguageApplied().Count == Count + 1);
	TestFalse(TEXT("never to the editor's engine"), W.Settings->GetLanguageApplied().bToEngine);
	TestEqual(TEXT("shown chosen"), List->GetSelectedIndex(), De);
	TestEqual(TEXT("the same rows"), List->GetOptionCount(), Codes.Num() + 1);
	const int32 Writes = W.Settings->GetWrites();
	D->PickLanguage(De);
	D->PressApply();
	TestEqual(TEXT("the same language again: nothing written (Godot returns early)"), W.Settings->GetWrites(), Writes);

	// Latin American Spanish: Godot's code stored, Unreal's culture applied.
	D->PickLanguage(Codes.IndexOfByKey(TEXT("es_MX")) + 1);
	D->PressApply();
	TestTrue(TEXT("es_MX stored, es-419 applied"), W.ReadFile(File) && File.Language == "es_MX"
		&& W.Settings->GetLanguageApplied().Culture == TEXT("es-419"));

	// A click picks a tick later (the list is refilled from outside its own selection callback).
	const int32 Ja = Codes.IndexOfByKey(TEXT("ja")) + 1;
	List->SetSelectedIndex(Ja);
	TestTrue(TEXT("a direct selection is not the player's"), W.Settings->Get().Language == "es_MX");
	List->OnSelectionChanged.Broadcast(List->GetOptionAtIndex(Ja), ESelectInfo::OnMouseClick);
	TestTrue(TEXT("the click: nothing yet"), W.Settings->Get().Language == "es_MX");
	FTSTicker::GetCoreTicker().Tick(0.0f);
	TestTrue(TEXT("a tick later: ja"), W.Settings->Get().Language == "ja");
	TestEqual(TEXT("and shown chosen"), List->GetSelectedIndex(), Ja);
	D->PressApply();
	TestTrue(TEXT("and stored with Apply"), W.ReadFile(File) && File.Language == "ja");

	// Back to System.
	D->PickLanguage(0);
	D->PressApply();
	TestTrue(TEXT("system stored"), W.ReadFile(File) && File.Language == "system");
	D->PressClose();

	// A stored language that is not available (a hand edit, a language withdrawn): System on the list, resolved as System.
	W.PutFile("[game]\nlanguage=\"xx\"\n");
	W.Settings->Reload();
	TestEqual(TEXT("an unknown language resolves as System does"), Codes.Contains(W.Settings->GetLanguageApplied().Code), true);
	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	TestEqual(TEXT("shown as System"), D->GetOption(TEXT("LanguageOption"))->GetSelectedIndex(), 0);
	TestEqual(TEXT("and kept as written"), FString(UTF8_TO_TCHAR(W.Settings->Get().Language.c_str())), FString(TEXT("xx")));
	D->PressClose();
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsFromPauseTest, "Pawpocalypse.UI.Settings.FromPause", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsFromPauseTest::RunTest(const FString& Parameters)
{
	FSettingsWorld W;
	if (!W.Open(*this, true))
	{
		W.Close();
		return false;
	}
	if (!TestTrue(TEXT("the pause menu opens"), W.Hud->OpenPauseMenu()))
	{
		W.Close();
		return false;
	}
	UPawPauseMenu* Pause = W.Hud->GetPauseMenu();
	TestTrue(TEXT("Settings is live"), Pause->GetButton(TEXT("SettingsButton"))->GetIsEnabled());
	Pause->PressSettings();
	UPawSettingsDialog* D = Cast<UPawSettingsDialog>(W.Root->ModalStack->GetActiveWidget());
	if (!TestTrue(TEXT("the dialog is up on the Modal stack"), D && D->IsActivated()))
	{
		W.Close();
		return false;
	}
	TestTrue(TEXT("the pause menu stepped aside"), Pause->IsSettingsUp() && Pause->GetVisibility() == ESlateVisibility::Collapsed);
	TestTrue(TEXT("still up underneath"), Pause->IsActivated());
	TestTrue(TEXT("the field held"), W.Realm->IsPaused());
	TestFalse(TEXT("no second pause menu over it"), W.Hud->OpenPauseMenu());
	D->PressClose();
	TestFalse(TEXT("the dialog is gone"), D->IsActivated());
	TestFalse(TEXT("the pause menu is back"), Pause->IsSettingsUp() || Pause->GetVisibility() == ESlateVisibility::Collapsed);
	TestTrue(TEXT("on its main page"), Pause->IsActivated() && Pause->IsPageShown(false));
	TestTrue(TEXT("the field still held: the player did not press Continue"), W.Realm->IsPaused());
	Pause->PressContinue();
	TestFalse(TEXT("Continue lets it go"), W.Realm->IsPaused());
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsGamePageTest, "Pawpocalypse.UI.Settings.GamePage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsGamePageTest::RunTest(const FString& Parameters)
{
	// D-e (2026-11-26): in a game the Game page holds the loaded game's Auto-pick box; on the title there is no such page.
	for (const bool bInGame : { true, false })
	{
		FSettingsWorld W;
		if (!W.Open(*this, bInGame))
		{
			W.Close();
			return false;
		}
		UPawSettingsDialog* D = UPawSettingsDialog::Open(W.Root->ModalStack, nullptr);
		if (!TestTrue(TEXT("the dialog is up"), D && D->IsActivated()))
		{
			W.Close();
			return false;
		}
		const FString Where = bInGame ? TEXT("in a game") : TEXT("on the title");
		const UWidget* Tab = D->GetPart(TEXT("SectionGame"));
		TestEqual(Where + TEXT(": the Game page"), Tab && Tab->GetVisibility() != ESlateVisibility::Collapsed, bInGame);
		TestEqual(Where + TEXT(": in a game"), D->IsInGame(), bInGame);
		D->PressSection(Pc::PcSettingsSection::Controls);
		D->StepSection(1);
		TestEqual(Where + TEXT(": RB from Controls"), static_cast<int32>(D->GetDialogState().Section),
			static_cast<int32>(bInGame ? Pc::PcSettingsSection::Game : Pc::PcSettingsSection::Audio));
		if (bInGame)
		{
			TestTrue(TEXT("its page shows"), D->IsPageShown(Pc::PcSettingsSection::Game));
			const UPawButton* Box = Cast<UPawButton>(D->GetPart(TEXT("AutoPickCheck")));
			TestTrue(TEXT("the box, its words"), Box && Box->GetLabel().ToString() == TEXT("Auto-pick cards"));
			TestFalse(TEXT("off in a new game"), W.Realm->GetAutoPick());
			D->ToggleAutoPick();
			TestTrue(TEXT("the box turns it on, in the loaded game"), W.Realm->GetAutoPick() && W.Game->Slot().bAutoPickCard);
			D->ToggleAutoPick();
			TestFalse(TEXT("and off"), W.Realm->GetAutoPick() || W.Game->Slot().bAutoPickCard);
		}
		else
		{
			D->PressSection(Pc::PcSettingsSection::Game);
			TestEqual(TEXT("no Game page to open on the title"), static_cast<int32>(D->GetDialogState().Section),
				static_cast<int32>(Pc::PcSettingsSection::Audio));
		}
		D->PressClose();
		W.Close();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsFromTitleTest, "Pawpocalypse.UI.Settings.FromTitle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsFromTitleTest::RunTest(const FString& Parameters)
{
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	UPawMainMenu* Menu = CreateWidget<UPawMainMenu>(W.GI, PawUi::Resolve<UPawMainMenu>());
	if (!TestNotNull(TEXT("the title"), Menu))
	{
		W.Close();
		return false;
	}
	Menu->SetModalStack(W.Root->ModalStack);
	Menu->Refresh();
	TestTrue(TEXT("Settings is live on the title"), Menu->GetMenuButton(4)->GetIsEnabled());
	Menu->PressSettings();
	UPawSettingsDialog* D = Cast<UPawSettingsDialog>(W.Root->ModalStack->GetActiveWidget());
	if (!TestTrue(TEXT("the dialog is up"), D && D->IsActivated()))
	{
		W.Close();
		return false;
	}
	D->PressClose();
	TestTrue(TEXT("closing brings the selection home to Settings"), Menu->GetTopDefault() == Menu->GetMenuButton(4));
	TestEqual(TEXT("the Modal stack is empty"), W.Root->ModalStack->GetNumWidgets(), 0);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsPersistsTest, "Pawpocalypse.UI.Settings.Persists", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsPersistsTest::RunTest(const FString& Parameters)
{
	TSharedPtr<FPawMemorySaveStorage> Disk = MakeShared<FPawMemorySaveStorage>();
	{
		FSettingsWorld W;
		if (!W.Open(*this, false, Disk))
		{
			W.Close();
			return false;
		}
		TestFalse(TEXT("nothing written by opening"), Disk->Exists(UPawSettingsSubsystem::EntryName));
		UPawSettingsDialog* D = W.OpenDialog(*this);
		if (!D)
		{
			W.Close();
			return false;
		}
		TestFalse(TEXT("nor by the dialog opening (no change is the player's)"), Disk->Exists(UPawSettingsSubsystem::EntryName));
		D->MoveSlider(Slider::Music, 0.2);
		D->PickDock(1);
		D->PickFps(2);
		D->ToggleEffects();
		TestFalse(TEXT("nor by a change before Apply"), Disk->Exists(UPawSettingsSubsystem::EntryName));
		D->PressApply();
		D->PressClose();
		Pc::PcSettings File;
		if (TestTrue(TEXT("Apply writes the file"), W.ReadFile(File)))
		{
			TestEqual(TEXT("the music"), File.MusicVolume, 0.2);
			TestEqual(TEXT("the side"), File.DockSide, std::string("right"));
			TestEqual(TEXT("the cap"), File.MaxFps, static_cast<int64_t>(60));
			TestFalse(TEXT("the effects"), File.bEffectsEnabled);
		}
		// The last slot used: saving into a slot, and loading one, move it.
		W.Game->Progress().LifetimeCatnipEver = 10.0;
		W.Save->SaveGame(3);
		W.Save->Flush();
		TestEqual(TEXT("saving into slot 4 makes it the last slot used"), W.Settings->Get().LastSlot, static_cast<int64_t>(3));
		W.Save->SaveGame(1);
		W.Save->Flush();
		W.Save->LoadGame(3);
		TestEqual(TEXT("loading slot 4 too"), W.Settings->Get().LastSlot, static_cast<int64_t>(3));
		W.Close();
	}
	{
		// The next run on the same machine.
		FSettingsWorld W;
		if (!W.Open(*this, false, Disk))
		{
			W.Close();
			return false;
		}
		TestEqual(TEXT("the music comes back"), W.Settings->Get().MusicVolume, 0.2);
		TestFalse(TEXT("the dock's side"), W.Settings->IsDockOnLeft());
		TestEqual(TEXT("the effects budget"), W.Settings->EffectBudget(), 0.0);
		TestEqual(TEXT("the run starts on the last slot used"), W.Save->GetActiveSlot(), 3);
		UPawSettingsDialog* D = W.OpenDialog(*this);
		if (D)
		{
			TestEqual(TEXT("the dialog shows it"), S(D->GetVolumeLine(Slider::Music)), FString(TEXT("Music  20%")));
			TestEqual(TEXT("the cap's item"), D->GetOption(TEXT("MaxFpsOption"))->GetSelectedOption(), FString(TEXT("60 FPS")));
			D->PressClose();
		}
		// An unreadable file: the defaults (Godot's ConfigFile.load() failing), the file left as it is.
		const char Junk[] = "\x89PNG";
		Disk->Put(UPawSettingsSubsystem::EntryName, TArray<uint8>(reinterpret_cast<const uint8*>(Junk), 4));
		AddExpectedError(TEXT("the settings file is unreadable"), EAutomationExpectedErrorFlags::Contains, 1);
		W.Settings->Reload();
		TestEqual(TEXT("unreadable: the default music"), W.Settings->Get().MusicVolume, 0.45);
		TestTrue(TEXT("the file is not rewritten by reading it"), Disk->Exists(UPawSettingsSubsystem::EntryName));
		W.Close();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsAppliesTest, "Pawpocalypse.UI.Settings.Applies", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawSettingsAppliesTest::RunTest(const FString& Parameters)
{
	FSettingsWorld W;
	if (!W.Open(*this, true))
	{
		W.Close();
		return false;
	}
	UseMonitor(W.Settings, { { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 } }, FIntPoint(2560, 1440));
	UPawSettingsDialog* D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	TestTrue(TEXT("the dialog holds the field"), W.Realm->IsPaused());
	// The menu side: the HUD's dock follows at once.
	// The dock starts on the right (the default since 2026-11-09, designer: "i want it to be on the right").
	TestTrue(TEXT("the dock starts on the right"), !W.Hud->IsDockOnLeft() && !W.Hud->IsDockDrawnOnLeft());
	D->PickDock(0);
	TestTrue(TEXT("Menu side: Left moves the dock"), W.Hud->IsDockOnLeft() && W.Hud->IsDockDrawnOnLeft());
	D->PickDock(1);
	TestFalse(TEXT("and back"), W.Hud->IsDockOnLeft() || W.Hud->IsDockDrawnOnLeft());
	// The video settings reach the applier on Apply (2026-12-16: the window waits, Brine Time's D-1115); in the editor never
	// the engine.
	const int32 Before = W.Settings->GetVideoApplied().Count;
	D->PressSection(Pc::PcSettingsSection::Video);
	const TArray<FString> Sizes = { TEXT("2560 x 1440"), TEXT("1920 x 1080"), TEXT("1280 x 720") };
	D->PickResolution(Sizes.IndexOfByKey(TEXT("1280 x 720")));
	D->PickWindowMode(2);
	D->PickFps(3);
	D->ToggleVsync();
	TestEqual(TEXT("picked: the window waits for Apply"), W.Settings->GetVideoApplied().Count, Before);
	TestTrue(TEXT("Apply live"), D->GetCheck(TEXT("ApplyButton"))->GetIsEnabled() && D->GetWired().Contains(D->GetPart(TEXT("ApplyButton"))));
	D->PressApply();
	const FPawVideoApplied& Video = W.Settings->GetVideoApplied();
	TestEqual(TEXT("Apply: the window's settings applied once"), Video.Count, Before + 1);
	TestTrue(TEXT("Fullscreen at 1280 x 720"), Video.Mode == Pc::PcWindowMode::Fullscreen && Video.Width == 1280 && Video.Height == 720);
	TestEqual(TEXT("the cap applied"), Video.MaxFps, static_cast<int64>(120));
	TestFalse(TEXT("V-Sync off applied"), Video.bVsync);
	TestFalse(TEXT("never the editor's own engine"), Video.bToEngine);
	TestFalse(TEXT("applied: Apply greys"), D->GetCheck(TEXT("ApplyButton"))->GetIsEnabled());
	D->PickWindowMode(1);
	TestFalse(TEXT("Borderless: Resolution greys at once (F35 fixed, D16; Godot waited for the dialog to open again)"),
		D->GetOption(TEXT("ResolutionOption"))->GetIsEnabled());
	D->PressApply();
	TestTrue(TEXT("Borderless: at the screen's size, whatever size was chosen"), Video.Mode == Pc::PcWindowMode::Borderless
		&& Video.Width == 2560 && Video.Height == 1440 && Video.Count == Before + 2);
	D->PickWindowMode(0);
	D->PickResolution(Sizes.IndexOfByKey(TEXT("1920 x 1080")));
	D->PressApply();
	TestTrue(TEXT("Windowed: the size chosen"), Video.Mode == Pc::PcWindowMode::Windowed && Video.Width == 1920 && Video.Height == 1080);
	D->PickWindowMode(1);
	D->PressApply();
	TestTrue(TEXT("a packaged run with its settings and a window applies"), UPawSettingsSubsystem::MayApplyToEngine(false, true, true));
	TestFalse(TEXT("the editor never"), UPawSettingsSubsystem::MayApplyToEngine(true, true, true));
	TestFalse(TEXT("a run with no settings storage (the bench, the tour) never"), UPawSettingsSubsystem::MayApplyToEngine(false, false, true));
	TestFalse(TEXT("no window, nothing to apply to"), UPawSettingsSubsystem::MayApplyToEngine(false, true, false));
	const int32 Applied = W.Settings->GetVideoApplied().Count;
	D->PickQuality(0);
	D->MoveSlider(Slider::Master, 0.5);
	D->PressApply();
	TestEqual(TEXT("audio and quality do not touch the window"), W.Settings->GetVideoApplied().Count, Applied);
	D->PressClose();
	TestFalse(TEXT("closing lets the field go"), W.Realm->IsPaused());
	D = W.OpenDialog(*this);
	if (D)
	{
		TestFalse(TEXT("reopened while Borderless: Resolution greyed"), D->GetOption(TEXT("ResolutionOption"))->GetIsEnabled());
		D->PressClose();
	}
	// The Reawaken page's box is the setting.
	const bool bAsk = W.Settings->Get().bConfirmReawaken;
	W.Hud->ToggleAskBeforeReawaken();
	TestEqual(TEXT("the HUD's box writes the setting"), W.Settings->Get().bConfirmReawaken, !bAsk);
	TestEqual(TEXT("the box shows it"), W.Hud->GetAskReawakenButton()->IsTicked(), !bAsk);
	W.Hud->ToggleAskBeforeReawaken();
	// Effects off: the budget is 0.
	W.Settings->SetEffectsEnabled(false);
	TestEqual(TEXT("effects off: no budget"), W.Settings->EffectBudget(), 0.0);
	W.Settings->SetEffectsEnabled(true);
	W.Settings->SetGraphicsQuality(1);
	TestEqual(TEXT("Medium: 0.70"), W.Settings->EffectBudget(), 0.70);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsApplyBarTest, "Pawpocalypse.UI.Settings.ApplyBar", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Playtest 2026-12-16 (note 1; the designer: Brine Time's settings as the blueprint, "Yes to all"): a change shows at once and
// is kept only with Apply; Back with changes not kept asks "Keep your changes?" Keep / Discard, and Back there stays; closed
// any other way nothing unkept is kept; Reset puts the open page back to its defaults; a game saved meanwhile keeps its slot.
bool FPawSettingsApplyBarTest::RunTest(const FString& Parameters)
{
	FSettingsWorld W;
	if (!W.Open(*this, true))
	{
		W.Close();
		return false;
	}
	UseMonitor(W.Settings, { { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 } }, FIntPoint(2560, 1440));
	auto Written = [&W](Pc::PcSettings& Out) { Out = Pc::PcSettings(); return W.ReadFile(Out); };
	Pc::PcSettings File;

	// --- the hold, and the question ---
	UPawSettingsDialog* D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	D->MoveSlider(Slider::Music, 0.2);
	TestEqual(TEXT("a change shows at once"), W.Settings->Get().MusicVolume, 0.2);
	TestFalse(TEXT("and is not written"), Written(File));
	TestTrue(TEXT("Apply goes live"), W.Settings->HasUnkeptChanges() && D->GetCheck(TEXT("ApplyButton"))->GetIsEnabled());
	D->PressClose();
	UPawConfirmDialog* Q = D->GetKeepQuestion();
	if (!TestNotNull(TEXT("Back with a change not kept: the question"), Q))
	{
		W.Close();
		return false;
	}
	TestEqual(TEXT("its words"), S(Q->GetPrompt()) + TEXT("|") + S(Q->GetYesLabel()) + TEXT("|") + S(Q->GetNoLabel()),
		FString(TEXT("Keep your changes?|Keep|Discard")));
	TestTrue(TEXT("on top of the Modal stack, Settings aside under it"), W.Root->ModalStack->GetActiveWidget() == Q && !D->IsActivated());
	TestTrue(TEXT("the field still held"), W.Realm->IsPaused());
	TestEqual(TEXT("nothing decided yet"), W.Settings->Get().MusicVolume, 0.2);
	Q->PressBack();
	TestTrue(TEXT("Back on the question: back in Settings, the change still there"), D->IsActivated() && !D->GetKeepQuestion()
		&& W.Settings->Get().MusicVolume == 0.2 && W.Settings->HasUnkeptChanges());
	TestFalse(TEXT("nothing written"), Written(File));
	D->PressClose();
	Q = D->GetKeepQuestion();
	if (!TestNotNull(TEXT("asked again"), Q))
	{
		W.Close();
		return false;
	}
	Q->PressNo();
	TestFalse(TEXT("Discard: Settings closes"), D->IsActivated());
	TestEqual(TEXT("the change gone"), W.Settings->Get().MusicVolume, 0.45);
	TestFalse(TEXT("nothing written"), Written(File));
	TestFalse(TEXT("the field let go"), W.Realm->IsPaused());
	TestEqual(TEXT("the Modal stack empty"), W.Root->ModalStack->GetNumWidgets(), 0);

	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	D->MoveSlider(Slider::Music, 0.2);
	D->PressClose();
	Q = D->GetKeepQuestion();
	if (!TestNotNull(TEXT("the question"), Q))
	{
		W.Close();
		return false;
	}
	Q->PressYes();
	TestFalse(TEXT("Keep: Settings closes"), D->IsActivated());
	TestTrue(TEXT("the change kept and written"), W.Settings->Get().MusicVolume == 0.2 && Written(File) && File.MusicVolume == 0.2);
	TestEqual(TEXT("the Modal stack empty"), W.Root->ModalStack->GetNumWidgets(), 0);

	// The next question on that stack (quitting, the tree's leave) gets the same dialog from the stack's pool: Back is No there.
	{
		bool bNo = false;
		UPawConfirmDialog* Next = UPawConfirmDialog::Open(W.Root->ModalStack, PawText::Ui(TEXT("PAUSE_quit_prompt")),
			PawText::Ui(TEXT("SETTINGS_keep")), PawText::Ui(TEXT("SETTINGS_discard")), []() {}, [&bNo]() { bNo = true; });
		if (TestNotNull(TEXT("another question"), Next))
		{
			TestTrue(TEXT("the pool's own dialog again"), Next == Q);
			Next->PressBack();
			TestTrue(TEXT("Back there is No again"), bNo && !Next->IsActivated());
		}
	}

	// Closed another way (the title's Settings replaced, a test): nothing unkept is kept, no question.
	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	D->MoveSlider(Slider::Music, 0.7);
	D->DeactivateWidget();
	TestTrue(TEXT("closed without Back: the change gone, no question"), W.Settings->Get().MusicVolume == 0.2 && !D->GetKeepQuestion()
		&& W.Root->ModalStack->GetNumWidgets() == 0);

	// A game saved while Settings is up: its slot is the saves', kept whatever the dialog's changes become.
	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	D->MoveSlider(Slider::Music, 0.7);
	W.Game->Progress().LifetimeCatnipEver = 10.0;
	W.Save->SaveGame(2);
	W.Save->Flush();
	D->DeactivateWidget();
	TestTrue(TEXT("the slot written, the change not"), Written(File) && File.LastSlot == 2 && File.MusicVolume == 0.2);
	TestEqual(TEXT("and held"), W.Settings->Get().LastSlot, static_cast<int64_t>(2));

	// --- Reset, page by page ---
	W.PutFile("[audio]\nmusic_volume=0.2\nmuted=true\n[video]\nwindow_mode=\"fullscreen\"\nresolution_width=1280\nresolution_height=720\n"
		"vsync=false\nmax_fps=60\neffects_enabled=false\n[controls]\nprompt_style=\"xbox\"\ndock_side=\"left\"\ninvert_y=true\n");
	W.Settings->Reload();
	D = W.OpenDialog(*this);
	if (!D)
	{
		W.Close();
		return false;
	}
	const int32 Applied = W.Settings->GetVideoApplied().Count;
	D->PressSection(Pc::PcSettingsSection::Audio);
	D->PressReset();
	const Pc::PcSettings& P = W.Settings->Get();
	TestTrue(TEXT("Audio's Reset: the volumes and Mute"), P.MusicVolume == 0.45 && !P.bMuted && S(D->GetVolumeLine(Slider::Music)) == TEXT("Music  45%"));
	TestTrue(TEXT("the other pages untouched"), P.WindowMode == Pc::PcWindowMode::Fullscreen && !P.bVsync && P.DockSide == "left");
	TestTrue(TEXT("Apply live"), D->GetCheck(TEXT("ApplyButton"))->GetIsEnabled());
	D->PressSection(Pc::PcSettingsSection::Video);
	D->PressReset();
	TestTrue(TEXT("Video's Reset: Borderless at the screen's size, V-Sync, no cap, effects"), P.WindowMode == Pc::PcWindowMode::Borderless
		&& P.Resolution == Pc::PcIntSize{ 2560, 1440 } && P.bVsync && P.MaxFps == 0 && P.bEffectsEnabled);
	TestTrue(TEXT("shown: Borderless, Resolution greyed"), D->GetOption(TEXT("WindowModeOption"))->GetSelectedIndex() == 1
		&& !D->GetOption(TEXT("ResolutionOption"))->GetIsEnabled() && Ticked(D->GetCheck(TEXT("VsyncCheck"))));
	TestEqual(TEXT("the window waits for Apply"), W.Settings->GetVideoApplied().Count, Applied);
	D->PressSection(Pc::PcSettingsSection::Controls);
	D->PressReset();
	TestTrue(TEXT("Controls' Reset: prompts, side, the sticks"), P.PromptStyle == "auto" && P.DockSide == "right" && !P.bInvertY);
	TestTrue(TEXT("the dock follows at once"), !W.Hud->IsDockOnLeft());
	TestTrue(TEXT("and the panel says what Reset all controls said (its button left the page, 2026-12-16)"), D->GetControlsPanel()
		&& D->GetControlsPanel()->GetStatusText().ToString() == TEXT("Every control is back to its default."));
	D->PressSection(Pc::PcSettingsSection::Game);
	TestFalse(TEXT("the Game page: no Reset (its one box is the loaded game's)"), D->GetCheck(TEXT("ResetButton"))->GetIsEnabled()
		|| D->GetWired().Contains(D->GetPart(TEXT("ResetButton"))));
	D->PressApply();
	TestTrue(TEXT("Apply: the defaults written"), Written(File) && File.MusicVolume == 0.45 && File.WindowMode == Pc::PcWindowMode::Borderless
		&& File.DockSide == "right");
	TestTrue(TEXT("and the window applied once, Borderless at the screen's size"), W.Settings->GetVideoApplied().Count == Applied + 1
		&& W.Settings->GetVideoApplied().Mode == Pc::PcWindowMode::Borderless && W.Settings->GetVideoApplied().Width == 2560);
	D->PressSection(Pc::PcSettingsSection::Audio);
	TestTrue(TEXT("back on a page with settings: Reset live"), D->GetCheck(TEXT("ResetButton"))->GetIsEnabled());
	const int32 Writes = W.Settings->GetWrites();
	D->PressReset();
	TestFalse(TEXT("Reset of a page at its defaults: nothing to apply"), W.Settings->HasUnkeptChanges());
	D->PressClose();
	TestTrue(TEXT("and Back closes without asking, writing nothing"), !D->IsActivated() && !D->GetKeepQuestion() && W.Settings->GetWrites() == Writes);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawSettingsBackgroundCapTest, "Pawpocalypse.UI.Settings.BackgroundCap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Q10 (designer, 2026-11-23: "try to fix"): behind another window or minimised, the game draws at paw.BackgroundFps (30), or
// at the player's own cap where that is lower; with focus the cap it had comes back. Never the editor's own engine.
bool FPawSettingsBackgroundCapTest::RunTest(const FString& Parameters)
{
	FSettingsWorld W;
	if (!W.Open(*this, false))
	{
		W.Close();
		return false;
	}
	IConsoleVariable* Rate = IConsoleManager::Get().FindConsoleVariable(TEXT("paw.BackgroundFps"));
	IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
	if (!TestNotNull(TEXT("paw.BackgroundFps"), Rate) || !TestNotNull(TEXT("t.MaxFPS"), MaxFps))
	{
		W.Close();
		return false;
	}
	TestEqual(TEXT("30 behind another window, by default"), Rate->GetInt(), 30);
	const float EngineCap = MaxFps->GetFloat();
	const FPawVideoApplied& V = W.Settings->GetVideoApplied();
	TestFalse(TEXT("in front: no background cap"), V.bBackground);
	W.Settings->NoteActivationForTest(false);
	TestTrue(TEXT("behind: the background cap"), V.bBackground);
	TestEqual(TEXT("the cap: 30, or the cap in force where lower"), V.BackgroundCap, Pc::BackgroundFrameCap(V.CapBefore, 30));
	TestEqual(TEXT("what was in force is what the engine held"), V.CapBefore, FMath::RoundToInt64(EngineCap));
	TestFalse(TEXT("never the editor's own engine"), V.bBackgroundToEngine);
	TestEqual(TEXT("the editor's cap untouched"), MaxFps->GetFloat(), EngineCap);
	W.Settings->NoteActivationForTest(false); // a second focus loss changes nothing
	TestEqual(TEXT("still what was in force before the first"), V.CapBefore, FMath::RoundToInt64(EngineCap));
	W.Settings->NoteActivationForTest(true);
	TestFalse(TEXT("in front again: the cap given back"), V.bBackground);
	// paw.BackgroundFps 0: no background cap (the bench measuring a window that opened behind another).
	const int32 Was = Rate->GetInt();
	Rate->Set(0, ECVF_SetByCode);
	W.Settings->NoteActivationForTest(false);
	TestFalse(TEXT("paw.BackgroundFps 0: none"), V.bBackground);
	Rate->Set(Was, ECVF_SetByCode);
	W.Settings->RefreshBackgroundCap();
	TestTrue(TEXT("set again while behind: the cap at once"), V.bBackground && V.BackgroundCap == Pc::BackgroundFrameCap(V.CapBefore, 30));
	W.Settings->NoteActivationForTest(true);
	TestFalse(TEXT("and gone with focus"), V.bBackground);
	TestTrue(TEXT("a packaged game with a window caps"), UPawSettingsSubsystem::MayCapInBackground(false, true));
	TestFalse(TEXT("the editor never"), UPawSettingsSubsystem::MayCapInBackground(true, true));
	TestFalse(TEXT("no window, nothing to cap"), UPawSettingsSubsystem::MayCapInBackground(false, false));
	W.Close();
	return true;
}

#endif
