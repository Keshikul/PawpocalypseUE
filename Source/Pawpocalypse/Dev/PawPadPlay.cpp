// THE PAD-ONLY PLAYTHROUGH (docs/09 L4 `padplay`; Godot ci/check_padplay.gd, gate 18): the Steam Deck rule "all content is
// reachable with the default controller configuration", as an assertion. From the title screen, with nothing but pad buttons
// and a trigger sent THROUGH SLATE (FSlateApplication: the path XInput's events take, so focus, navigation, Common UI and the
// device subsystem all see them), it starts a new game, buys in the shop (a press, a held trigger, the buy amount), takes a
// card, travels, summons the first boss with Bait, Reawakens, buys in the tree, visits Settings through the pause menu, saves
// and quits to the title, which then offers Continue. At every screen it walks the selection with the D-pad and checks it is
// never lost (THE FOCUS TOUR).
//
// WHAT IS SEEDED: as Godot's, the economy (Catnip, kills, the XP that deals a hand, a run worth Reawakening) is set directly
// where earning it would take an hour; every DECISION is made with the pad.
//
//   UnrealEditor.exe <uproject> -game -windowed -PawSaveDir=<sandbox> -ExecCmds="paw.PadPlay"     (tools/padplay_tour.py)
//
// Each check logs "PADPLAY PASS|FAIL <label>"; the end logs "PADPLAY RESULT PASS|FAIL <n> checks" and quits.

#include "Containers/Ticker.h"
#include "Core/PawGameSubsystem.h"
#include "Core/PawLog.h"
#include "Core/PawPlayerController.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Input/PawInputDeviceSubsystem.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "PcCardDraw.h"
#include "PcData.h"
#include "PcField.h"
#include "PcHud.h"
#include "PcStats.h"
#include "Realm/PawRealmSubsystem.h"
#include "Save/PawSaveSubsystem.h"
#include "Save/PawSettingsSubsystem.h"
#include "UI/PawBoba.h"
#include "UI/PawButton.h"
#include "UI/PawCardPickScreen.h"
#include "UI/PawHudScreen.h"
#include "UI/PawMainMenu.h"
#include "UI/PawPauseMenu.h"
#include "UI/PawPrompts.h"
#include "UI/PawRootLayout.h"
#include "UI/PawSettingsDialog.h"
#include "UI/PawSkillTreeScreen.h"
#include "UI/PawConfirmDialog.h"
#include "UI/PawControlsPanel.h"
#include "UnrealClient.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

#if !UE_BUILD_SHIPPING

namespace
{
	constexpr int32 Pad = 0;
	constexpr int32 PressFrames = 3;   // a button held this many frames, then let go
	constexpr int32 SettleFrames = 6;  // after a press: Slate's focus and the screens catch up
	constexpr int32 SceneFrames = 900; // a map load or a screen opening: up to ~15 s at 60 fps

	APawPlayerController* PC()
	{
		UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		return World ? Cast<APawPlayerController>(World->GetFirstPlayerController()) : nullptr;
	}

	UPawHudScreen* Hud() { APawPlayerController* P = PC(); return P ? P->GetHud() : nullptr; }
	UPawMainMenu* Title() { APawPlayerController* P = PC(); return P ? P->GetMainMenu() : nullptr; }

	UPawRealmSubsystem* Realm()
	{
		UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UPawRealmSubsystem>() : nullptr;
	}

	UPawGameSubsystem* Game() { UPawRealmSubsystem* R = Realm(); return R ? R->GetGame() : nullptr; }

	// The settings dialog, while it is the modal on top.
	UPawSettingsDialog* SettingsDialog()
	{
		APawPlayerController* P = PC();
		UPawRootLayout* Root = P ? P->GetRootLayout() : nullptr;
		return Root && Root->ModalStack ? Cast<UPawSettingsDialog>(Root->ModalStack->GetActiveWidget()) : nullptr;
	}

	// Every skill level bought (the tree's purchases).
	int64 TreeLevels()
	{
		int64 N = 0;
		if (const UPawGameSubsystem* G = Game())
		{
			for (const auto& B : G->Progress().BranchLevels)
			{
				N += B.second;
			}
		}
		return N;
	}

	UGameInstance* GI()
	{
		UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		return World ? World->GetGameInstance() : nullptr;
	}

	bool Focused(const UWidget* W)
	{
		return W && (W->HasAnyUserFocus() || W->HasFocusedDescendants());
	}

	// Whatever has the pad's focus, if anything (the focus tour's question: never nothing).
	bool SomethingFocused()
	{
		return FSlateApplication::IsInitialized() && FSlateApplication::Get().GetUserFocusedWidget(0).IsValid();
	}

	void SendKey(const FKey& Key, bool bDown)
	{
		const FKeyEvent E(Key, FModifierKeysState(), FInputDeviceId::CreateFromInternalId(Pad), false, 0, 0, TOptional<int32>(0));
		if (bDown)
		{
			FSlateApplication::Get().ProcessKeyDownEvent(E);
		}
		else
		{
			FSlateApplication::Get().ProcessKeyUpEvent(E);
		}
	}

	void SendAxis(const FKey& Axis, float Value)
	{
		FSlateApplication::Get().ProcessAnalogInputEvent(FAnalogInputEvent(Axis, FModifierKeysState(),
			FInputDeviceId::CreateFromInternalId(Pad), false, 0, 0, Value, TOptional<int32>(0)));
	}

	// --- the sticks (playtest 2026-12-13, notes 17 / 20 / 23) ----------------------------------------------------------------
	// A stick pushed one way AS XINPUT REPORTS IT (XInputInterface.cpp): the digital stand-in key of that half
	// (Gamepad_LeftStick_Up ...) and the axis value, up = +1 on both sticks; let go: the key up and the axis at 0.
	static FKey StickAxis(bool bLeft, EUINavigation Dir)
	{
		const bool bAcross = Dir == EUINavigation::Left || Dir == EUINavigation::Right;
		return bLeft ? (bAcross ? EKeys::Gamepad_LeftX : EKeys::Gamepad_LeftY) : (bAcross ? EKeys::Gamepad_RightX : EKeys::Gamepad_RightY);
	}

	static float StickValue(EUINavigation Dir)
	{
		return (Dir == EUINavigation::Right || Dir == EUINavigation::Up) ? 1.0f : -1.0f;
	}

	static FKey StickStandIn(bool bLeft, EUINavigation Dir)
	{
		switch (Dir)
		{
		case EUINavigation::Up: return bLeft ? EKeys::Gamepad_LeftStick_Up : EKeys::Gamepad_RightStick_Up;
		case EUINavigation::Down: return bLeft ? EKeys::Gamepad_LeftStick_Down : EKeys::Gamepad_RightStick_Down;
		case EUINavigation::Left: return bLeft ? EKeys::Gamepad_LeftStick_Left : EKeys::Gamepad_RightStick_Left;
		default: return bLeft ? EKeys::Gamepad_LeftStick_Right : EKeys::Gamepad_RightStick_Right;
		}
	}

	static FKey DPadKey(EUINavigation Dir)
	{
		switch (Dir)
		{
		case EUINavigation::Up: return EKeys::Gamepad_DPad_Up;
		case EUINavigation::Down: return EKeys::Gamepad_DPad_Down;
		case EUINavigation::Left: return EKeys::Gamepad_DPad_Left;
		default: return EKeys::Gamepad_DPad_Right;
		}
	}

	static const TCHAR* DirName(EUINavigation Dir)
	{
		switch (Dir)
		{
		case EUINavigation::Up: return TEXT("up");
		case EUINavigation::Down: return TEXT("down");
		case EUINavigation::Left: return TEXT("left");
		default: return TEXT("right");
		}
	}

	static void SendStick(bool bLeft, EUINavigation Dir, bool bPushed)
	{
		SendKey(StickStandIn(bLeft, Dir), bPushed);
		SendAxis(StickAxis(bLeft, Dir), bPushed ? StickValue(Dir) : 0.0f);
	}

	static FString Describe(const TSharedPtr<SWidget>& W)
	{
		return W.IsValid() ? FString::Printf(TEXT("%s@%p"), *W->GetTypeAsString(), W.Get()) : FString(TEXT("nothing"));
	}

	// One step: Run is called every frame until it returns true (or its frame budget runs out: a FAIL, and the run stops).
	struct FStep
	{
		FString Name;
		TFunction<bool()> Run;
		int32 Budget = 1;
	};

	struct FPadPlay
	{
		TArray<FStep> Steps;
		int32 Index = 0;
		int32 Frames = 0;      // frames spent in the current step
		int32 Hold = 0;        // frames to wait before the next step
		int32 Checks = 0;
		TArray<FString> Failures;
		bool bDone = false;
		// scratch the steps share
		int64 Level = 0;
		int64 Count = 0;
		int32 Presses = 0;
		double HeldSeconds = 0.0;
		double HoldStarted = 0.0; // the tree's hold to buy (D39): when A went down
		std::string Biome;
		TArray<FString> Urls; // the title's links, caught instead of opened (its OnOpenUrl seam)

		void Check(const FString& Label, bool bOk, const FString& Detail = FString())
		{
			++Checks;
			UE_LOG(LogPaw, Display, TEXT("PADPLAY %s %s%s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Label, Detail.IsEmpty() ? TEXT("") : *(TEXT(" - ") + Detail));
			if (!bOk)
			{
				Failures.Add(Label + (Detail.IsEmpty() ? FString() : TEXT(" - ") + Detail));
			}
		}

		// --- the step builders ---
		void Do(const FString& Name, TFunction<void()> Fn, int32 Wait = SettleFrames)
		{
			Steps.Add({ Name, [this, Fn = MoveTemp(Fn), Wait]() { Fn(); Hold = Wait; return true; }, 1 });
		}

		void Until(const FString& Name, TFunction<bool()> Cond, int32 Budget = SceneFrames)
		{
			Steps.Add({ Name, MoveTemp(Cond), Budget });
		}

		void Press(const FKey& Key, int32 Wait = SettleFrames)
		{
			Do(TEXT("press ") + Key.ToString(), [Key]() { SendKey(Key, true); }, PressFrames);
			Do(TEXT("let go ") + Key.ToString(), [Key]() { SendKey(Key, false); }, Wait);
		}

		// Press a direction until Target has the focus, up to Limit presses (_walk_to).
		void WalkTo(const FString& Label, TFunction<UWidget*()> Target, const FKey& Key, int32 Limit = 30)
		{
			Do(TEXT("walk ") + Label, [this]() { Presses = 0; }, 0);
			Steps.Add({ TEXT("walk ") + Label, [this, Label, Target, Key, Limit]()
			{
				if (Frames % (PressFrames + SettleFrames + 2) != 0)
				{
					return false; // a press in flight
				}
				if (Focused(Target()))
				{
					Check(Label, true);
					return true;
				}
				if (Presses >= Limit)
				{
					Check(Label, false, FString::Printf(TEXT("%d presses"), Presses));
					return true;
				}
				// The focus never lost on the way (the focus tour).
				if (!SomethingFocused())
				{
					Check(Label + TEXT(": the focus was lost"), false);
					return true;
				}
				++Presses;
				SendKey(Key, true);
				SendKey(Key, false);
				return false;
			}, (Limit + 2) * (PressFrames + SettleFrames + 2) });
		}

		// The focus tour: every direction pressed N times on this screen, and the focus is never lost.
		void FocusTour(const FString& Screen, TFunction<bool()> StillUp, int32 Each = 4)
		{
			const FKey Directions[] = { EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Left };
			Do(TEXT("tour ") + Screen, [this]() { Presses = 0; }, 0);
			Steps.Add({ TEXT("tour ") + Screen, [this, Screen, StillUp, Each, Directions]()
			{
				if (Frames % (SettleFrames + 2) != 0)
				{
					return false;
				}
				if (!SomethingFocused())
				{
					Check(Screen + TEXT(": the focus survives every direction"), false, FString::Printf(TEXT("lost after %d presses"), Presses));
					return true;
				}
				if (Presses >= Each * 4)
				{
					Check(Screen + TEXT(": the focus survives every direction"), StillUp(), StillUp() ? FString() : TEXT("the screen went away"));
					return true;
				}
				const FKey Key = Directions[Presses / Each];
				++Presses;
				SendKey(Key, true);
				SendKey(Key, false);
				return false;
			}, Each * 4 * (SettleFrames + 2) + 4 });
		}

		// A stick pushed and let go (held PressFrames, as a hand's flick).
		void PushStick(bool bLeft, EUINavigation Dir, int32 Wait = SettleFrames)
		{
			const FString Name = FString::Printf(TEXT("the %s stick %s"), bLeft ? TEXT("left") : TEXT("right"), DirName(Dir));
			Do(Name, [bLeft, Dir]() { SendStick(bLeft, Dir, true); }, PressFrames);
			Do(Name + TEXT(": let go"), [bLeft, Dir]() { SendStick(bLeft, Dir, false); }, Wait);
		}

		// A stick flicked one way until Target has the focus, up to Limit flicks (each held PressFrames: the dock polls what is
		// held, so a flick must last a frame).
		void StickWalkTo(const FString& Label, TFunction<UWidget*()> Target, bool bLeft, EUINavigation Dir, int32 Limit = 30)
		{
			const int32 Period = PressFrames + SettleFrames + 2;
			Do(TEXT("walk ") + Label, [this]() { Presses = 0; }, 0);
			Steps.Add({ TEXT("walk ") + Label, [this, Label, Target, bLeft, Dir, Limit, Period]()
			{
				const int32 Phase = Frames % Period;
				if (Phase == PressFrames)
				{
					SendStick(bLeft, Dir, false);
					return false;
				}
				if (Phase != 0)
				{
					return false;
				}
				if (Focused(Target()))
				{
					Check(Label, true);
					return true;
				}
				if (Presses >= Limit || !SomethingFocused())
				{
					Check(Label, false, SomethingFocused() ? FString::Printf(TEXT("%d flicks"), Presses) : FString(TEXT("the focus was lost")));
					return true;
				}
				++Presses;
				SendStick(bLeft, Dir, true);
				return false;
			}, (Limit + 2) * Period });
		}

		// EVERY MENU WORKS WITH BOTH STICKS (designer, 2026-12-13): from the same selection, the D-pad, the left stick and the
		// right stick each pressed one way land on the SAME widget, for every direction given; at least one direction moves
		// (so "nothing moved anywhere" cannot pass), and the focus is never lost.
		void BothSticks(const FString& Screen, TFunction<bool()> StillUp, TArray<EUINavigation> Dirs = { EUINavigation::Down, EUINavigation::Up,
			EUINavigation::Right, EUINavigation::Left })
		{
			struct FState
			{
				TWeakPtr<SWidget> From;
				TWeakPtr<SWidget> Got[3];
				int32 Moved = 0;
				TArray<FString> Wrong;
			};
			const TSharedRef<FState> St = MakeShared<FState>();
			for (const EUINavigation Dir : Dirs)
			{
				Do(Screen + TEXT(": where the selection is"), [St]() { St->From = FSlateApplication::Get().GetUserFocusedWidget(0); }, 0);
				for (int32 Dev = 0; Dev < 3; ++Dev)
				{
					const FString Name = FString::Printf(TEXT("%s: %s %s"), *Screen, Dev == 0 ? TEXT("the D-pad") : Dev == 1 ? TEXT("the left stick") : TEXT("the right stick"), DirName(Dir));
					Do(Name, [Dev, Dir]() { if (Dev == 0) { SendKey(DPadKey(Dir), true); } else { SendStick(Dev == 1, Dir, true); } }, PressFrames);
					Do(Name + TEXT(": let go"), [Dev, Dir]() { if (Dev == 0) { SendKey(DPadKey(Dir), false); } else { SendStick(Dev == 1, Dir, false); } }, SettleFrames + 2);
					Do(Name + TEXT(": where it went"), [St, Dev]()
					{
						St->Got[Dev] = FSlateApplication::Get().GetUserFocusedWidget(0);
						if (const TSharedPtr<SWidget> From = St->From.Pin())
						{
							FSlateApplication::Get().SetUserFocus(0, From, EFocusCause::SetDirectly); // back where it was, for the next one
						}
					}, SettleFrames);
				}
				Do(Screen + TEXT(": the same place"), [St, Dir]()
				{
					const TSharedPtr<SWidget> From = St->From.Pin(), D = St->Got[0].Pin(), L = St->Got[1].Pin(), R = St->Got[2].Pin();
					if (!D.IsValid() || D != L || D != R)
					{
						St->Wrong.Add(FString::Printf(TEXT("%s: the D-pad %s, the left stick %s, the right stick %s"), DirName(Dir), *Describe(D), *Describe(L), *Describe(R)));
					}
					St->Moved += (D.IsValid() && D != From) ? 1 : 0;
				}, 0);
			}
			Do(Screen + TEXT(": both sticks"), [this, St, Screen, StillUp, Dirs]()
			{
				Check(Screen + TEXT(": each stick moves the selection as the D-pad does"), St->Wrong.Num() == 0 && St->Moved >= 1 && StillUp(),
					St->Wrong.Num() > 0 ? FString::Join(St->Wrong, TEXT("; ")) : FString::Printf(TEXT("%d of %d directions moved the selection%s"), St->Moved, Dirs.Num(),
						StillUp() ? TEXT("") : TEXT("; the screen went away")));
			}, 0);
		}

		// THE STICKS IN PLAY (the dock live, the field running). The steer stick (the one AWAY from the menu's side) moves the
		// cat the way it is pushed and leaves the dock's selection alone; the menu's stick moves the dock's selection and leaves
		// the cat alone. The field's +Y is down the screen.
		void SticksInPlay(bool bMenuOnRight)
		{
			const bool bSteerLeft = bMenuOnRight;
			const FString Side = bMenuOnRight ? TEXT("the menu on the right") : TEXT("the menu on the left");
			const FString SteerName = bSteerLeft ? TEXT("the left stick") : TEXT("the right stick");
			const FString MenuName = bSteerLeft ? TEXT("the right stick") : TEXT("the left stick");
			struct FSeen { double X = 0.0, Y = 0.0; TWeakPtr<SWidget> Focus; };
			const TSharedRef<FSeen> Seen = MakeShared<FSeen>();
			auto Note = [Seen]()
			{
				const Pc::PcField& F = Realm()->GetSim().Field;
				Seen->X = F.CatX;
				Seen->Y = F.CatY;
				Seen->Focus = FSlateApplication::Get().GetUserFocusedWidget(0);
			};
			Expect(Side + TEXT(": the settings say so"), [bMenuOnRight]()
			{
				const UPawSettingsSubsystem* S = GI() ? GI()->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
				return S && S->IsDockOnLeft() == !bMenuOnRight;
			});
			WalkTo(Side + TEXT(": a dock row selected"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, EKeys::Gamepad_DPad_Up, 40);
			struct FWay { EUINavigation Dir; int32 Dx; int32 Dy; };
			const FWay Ways[] = { { EUINavigation::Up, 0, -1 }, { EUINavigation::Down, 0, 1 }, { EUINavigation::Right, 1, 0 }, { EUINavigation::Left, -1, 0 } };
			for (const FWay& Way : Ways)
			{
				const FString Label = FString::Printf(TEXT("%s: %s %s moves the cat %s, and not the dock's selection"), *Side, *SteerName, DirName(Way.Dir), DirName(Way.Dir));
				Do(TEXT("the cat to the middle"), []()
				{
					const Pc::PcField& F = Realm()->GetSim().Field;
					Realm()->SetCat(F.Bounds.X + F.Bounds.W * 0.5, F.Bounds.Y + F.Bounds.H * 0.5);
				}, 4);
				Do(TEXT("note"), Note, 0);
				Do(Label, [bSteerLeft, Way]() { SendStick(bSteerLeft, Way.Dir, true); }, 20);
				Do(Label, [this, Seen, Way, Label]()
				{
					const Pc::PcField& F = Realm()->GetSim().Field;
					const double Dx = F.CatX - Seen->X, Dy = F.CatY - Seen->Y;
					const bool bCat = Way.Dx != 0 ? (Dx * Way.Dx > 20.0 && FMath::Abs(Dy) < 1.0) : (Dy * Way.Dy > 20.0 && FMath::Abs(Dx) < 1.0);
					const TSharedPtr<SWidget> Now = FSlateApplication::Get().GetUserFocusedWidget(0);
					const bool bDock = Now.IsValid() && Now == Seen->Focus.Pin();
					Check(Label, bCat && bDock, FString::Printf(TEXT("the cat moved %+.1f, %+.1f; the selection %s"), Dx, Dy, bDock ? TEXT("stayed") : TEXT("MOVED")));
				}, 0);
				Do(TEXT("let go"), [bSteerLeft, Way]() { SendStick(bSteerLeft, Way.Dir, false); }, SettleFrames);
			}
			// The menu's stick: down a row and back, the cat where it was.
			Do(TEXT("note"), Note, 0);
			StickWalkTo(Side + TEXT(": ") + MenuName + TEXT(" down moves the dock's selection down a row"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(1) : nullptr; },
				!bSteerLeft, EUINavigation::Down, 1);
			StickWalkTo(Side + TEXT(": ") + MenuName + TEXT(" up moves it back"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, !bSteerLeft,
				EUINavigation::Up, 1);
			for (const EUINavigation Dir : { EUINavigation::Left, EUINavigation::Right })
			{
				PushStick(!bSteerLeft, Dir);
			}
			Expect(Side + TEXT(": ") + MenuName + TEXT(" never moves the cat"), [Seen]()
			{
				const Pc::PcField& F = Realm()->GetSim().Field;
				return FMath::Abs(F.CatX - Seen->X) < 1.0 && FMath::Abs(F.CatY - Seen->Y) < 1.0;
			}, [Seen]()
			{
				const Pc::PcField& F = Realm()->GetSim().Field;
				return FString::Printf(TEXT("the cat moved %+.1f, %+.1f"), F.CatX - Seen->X, F.CatY - Seen->Y);
			});
			WalkTo(Side + TEXT(": back on the first row"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, EKeys::Gamepad_DPad_Up, 40);
			// The quick bar under the shop (note 18) with the menu's stick: down to it (the dock's own navigator), and back up.
			StickWalkTo(Side + TEXT(": ") + MenuName + TEXT(" reaches the quick bar"), []() -> UWidget* { return Hud() ? Hud()->GetQuickButton(0) : nullptr; }, !bSteerLeft,
				EUINavigation::Down, 40);
			StickWalkTo(Side + TEXT(": and back up to the first row"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, !bSteerLeft, EUINavigation::Up, 40);
		}

		void Expect(const FString& Label, TFunction<bool()> Cond, TFunction<FString()> Detail = nullptr)
		{
			Do(Label, [this, Label, Cond, Detail]() { const bool bOk = Cond(); Check(Label, bOk, !bOk && Detail ? Detail() : FString()); }, 0);
		}

		bool Tick()
		{
			if (bDone)
			{
				return false;
			}
			if (Hold > 0)
			{
				--Hold;
				return true;
			}
			if (Index >= Steps.Num())
			{
				Finish();
				return false;
			}
			FStep& S = Steps[Index];
			const bool bOk = S.Run();
			++Frames;
			if (bOk)
			{
				++Index;
				Frames = 0;
			}
			else if (Frames > S.Budget)
			{
				Check(S.Name, false, TEXT("timed out: the run stops here"));
				Finish();
				return false;
			}
			return true;
		}

		void Finish()
		{
			bDone = true;
			UE_LOG(LogPaw, Display, TEXT("PADPLAY RESULT %s %d checks, %d failed"), Failures.Num() == 0 ? TEXT("PASS") : TEXT("FAIL"), Checks, Failures.Num());
			for (const FString& F : Failures)
			{
				UE_LOG(LogPaw, Display, TEXT("PADPLAY FAILED %s"), *F);
			}
			FPlatformMisc::RequestExitWithStatus(false, Failures.Num() == 0 ? 0 : 1);
		}

		void Build();
	};

	TUniquePtr<FPadPlay> GPlay;
	FTSTicker::FDelegateHandle GPlayHandle;

	int64 UpgradeLevel(const char* Id)
	{
		const UPawGameSubsystem* G = Game();
		if (!G)
		{
			return -1;
		}
		const auto It = G->Progress().UpgradeLevels.find(Id);
		return It == G->Progress().UpgradeLevels.end() ? 0 : It->second;
	}

	void FPadPlay::Build()
	{
		// --- the title screen ---------------------------------------------------------------------------------------------
		Until(TEXT("the title screen loads"), []() { UPawMainMenu* M = Title(); return M && M->IsActivated(); });
		Do(TEXT("settle"), []() {}, 30);
		Press(EKeys::Gamepad_DPad_Down);
		Press(EKeys::Gamepad_DPad_Up);
		Expect(TEXT("the prompts are the pad's"), []()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			return D && D->GetFamily() == Pc::PcFamily::Xbox;
		});
		Expect(TEXT("the title opens on New Game (no save yet)"), []() { return Title() && Focused(Title()->GetMenuButton(1)); });
		FocusTour(TEXT("the title"), []() { return Title() && Title()->IsActivated(); });
		BothSticks(TEXT("the title"), []() { return Title() && Title()->IsActivated() && Title()->GetTopLayer() == UPawMainMenu::ELayer::Menu; });
		// Steam's Full Controller Support review (2026-12-08) failed 0.1.8 on these four: "The user is unable to interact
		// with the 'Boba, CEO & General Manager', 'Report a bug', 'Discord', and 'Language' buttons in the Main Menu using
		// only the controller". Each reached with the D-pad and pressed with A; the links are caught, never opened.
		Do(TEXT("catch the title's links"), [this]()
		{
			if (UPawMainMenu* M = Title())
			{
				M->OnOpenUrl = [this](const FString& Url) { Urls.Add(Url); };
			}
		}, 0);
		WalkTo(TEXT("the D-pad reaches Boba's card"), []() -> UWidget* { return Title() ? Title()->GetBobaButton() : nullptr; }, EKeys::Gamepad_DPad_Down, 10);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A on Boba's card brings her"), []() { const UPawBobaSubsystem* B = UPawBobaSubsystem::Of(Title()); return B && B->IsShowing(); });
		// Down from the card lands on the cluster's middle plate (PawUi::WireRows: the nearest by share), Discord.
		WalkTo(TEXT("down from Boba's card: Discord"), []() -> UWidget* { return Title() ? Title()->GetClusterButton(1) : nullptr; }, EKeys::Gamepad_DPad_Down, 1);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A on Discord opens the Discord invite"), [this]() { return Urls.Num() == 1 && Urls[0] == UPawMainMenu::DiscordUrl; },
			[this]() { return FString::Join(Urls, TEXT(", ")); });
		WalkTo(TEXT("the D-pad reaches Report a bug"), []() -> UWidget* { return Title() ? Title()->GetClusterButton(0) : nullptr; }, EKeys::Gamepad_DPad_Left, 1);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A on Report a bug opens the bug page"), [this]() { return Urls.Num() == 2 && Urls[1] == UPawMainMenu::BugReportUrl; },
			[this]() { return FString::Join(Urls, TEXT(", ")); });
		WalkTo(TEXT("the D-pad reaches Language"), []() -> UWidget* { return Title() ? Title()->GetClusterButton(2) : nullptr; }, EKeys::Gamepad_DPad_Right, 2);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A on Language opens the list, a row selected"), []()
		{
			UPawMainMenu* M = Title();
			return M && M->GetTopLayer() == UPawMainMenu::ELayer::Language && M->GetLanguageRows().ContainsByPredicate([](const TObjectPtr<UPawButton>& R) { return Focused(R); });
		});
		Press(EKeys::Gamepad_DPad_Down);
		Press(EKeys::Gamepad_FaceButton_Right);
		Expect(TEXT("B closes the list, back on Language"), []()
		{
			UPawMainMenu* M = Title();
			return M && M->GetTopLayer() == UPawMainMenu::ELayer::Menu && Focused(M->GetClusterButton(2));
		});
		WalkTo(TEXT("back to New Game"), []() -> UWidget* { return Title() ? Title()->GetMenuButton(1) : nullptr; }, EKeys::Gamepad_DPad_Up, 8);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A on New Game opens the save slots"), []() { return Title() && Title()->IsLayerShown(UPawMainMenu::ELayer::Slots); });
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Until(TEXT("A on a slot starts a new game in the Backyard"), []()
		{
			UPawHudScreen* H = Hud();
			const UPawRealmSubsystem* R = Realm();
			return H && H->IsActivated() && R && R->IsRunning();
		});
		Do(TEXT("settle"), []() {}, 30);

		// --- the shop ------------------------------------------------------------------------------------------------------
		Do(TEXT("SEEDED: the shop's first buys, without the hour"), []()
		{
			if (UPawGameSubsystem* G = Game())
			{
				G->Progress().Catnip = 1.0e7;
			}
			if (UPawHudScreen* H = Hud())
			{
				H->RefreshNow();
			}
		});
		Do(TEXT("level before"), [this]() { Level = UpgradeLevel("paw_damage"); }, 0);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("the first A selects a row (a shop row is focused)"), []()
		{
			UPawHudScreen* H = Hud();
			for (int32 I = 0; H && I < 20; ++I)
			{
				if (Focused(H->GetRowButton(I)) || Focused(H->GetAmountButton(I % 4)))
				{
					return true;
				}
			}
			return false;
		});
		WalkTo(TEXT("D-pad reaches Paw Damage"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, EKeys::Gamepad_DPad_Down);
		// THE PRESS PROMPT AFTER THE TRAVEL (review CR1, 2026-11-10): the prompt was made and added to the viewport once, on the
		// title, and the viewport removes a game-instance widget with the world it was added in, so after the travel to the
		// realm keys and pad players never saw it again. Here, after that travel: on screen, at the focused dock row.
		Expect(TEXT("the press prompt is on screen at the focused dock row (after the travel from the title)"), []()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			const UPawPromptIcon* P = D ? D->GetFocusPrompt() : nullptr;
			return P && P->IsInViewport() && P->GetVisibility() == ESlateVisibility::HitTestInvisible;
		}, []()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			const UPawPromptIcon* P = D ? D->GetFocusPrompt() : nullptr;
			return P ? FString::Printf(TEXT("in the viewport %d, visibility %d"), P->IsInViewport() ? 1 : 0, static_cast<int32>(P->GetVisibility()))
				: FString(TEXT("no prompt"));
		});
		Do(TEXT("a picture of the dock and its prompt"), []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("PadPlay/dock_prompt.png"), true, false);
		}, 10);
		Do(TEXT("level"), [this]() { Level = UpgradeLevel("paw_damage"); }, 0);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A buys the selected row"), [this]() { return UpgradeLevel("paw_damage") == Level + 1; },
			[this]() { return FString::Printf(TEXT("%lld -> %lld"), Level, UpgradeLevel("paw_damage")); });
		// Holding LT keeps buying (hold-to-buy: PcDockRepeat). The trigger's analog value, and its digital stand-in, as XInput.
		Do(TEXT("level"), [this]() { Level = UpgradeLevel("paw_damage"); HeldSeconds = 0.0; }, 0);
		Do(TEXT("LT down"), []() { SendAxis(EKeys::Gamepad_LeftTriggerAxis, 1.0f); SendKey(EKeys::Gamepad_LeftTrigger, true); }, 0);
		Until(TEXT("LT held 1.4 s"), [this]() { HeldSeconds += FApp::GetDeltaTime(); return HeldSeconds >= 1.4; }, 600);
		Do(TEXT("LT up"), []() { SendAxis(EKeys::Gamepad_LeftTriggerAxis, 0.0f); SendKey(EKeys::Gamepad_LeftTrigger, false); });
		Expect(TEXT("holding LT keeps buying"), [this]() { return UpgradeLevel("paw_damage") >= Level + 3; },
			[this]() { return FString::Printf(TEXT("%lld -> %lld"), Level, UpgradeLevel("paw_damage")); });
		// Playtest 2026-12-13 (note 18): the quick bar (Settings, Skills, Save, Quit) is in the pad's reach, under the rows.
		WalkTo(TEXT("the D-pad reaches the quick bar"), []() -> UWidget* { return Hud() ? Hud()->GetQuickButton(0) : nullptr; }, EKeys::Gamepad_DPad_Down, 40);
		WalkTo(TEXT("along it to Quit"), []() -> UWidget* { return Hud() ? Hud()->GetQuickButton(3) : nullptr; }, EKeys::Gamepad_DPad_Right, 3);
		WalkTo(TEXT("and back up to Paw Damage"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, EKeys::Gamepad_DPad_Up, 40);
		FocusTour(TEXT("the dock"), []() { return Hud() && !Hud()->IsMenuUp(); }, 3);
		// THE STICKS FOLLOW THE MENU'S SIDE (designer, 2026-12-13): the menu on the right (the default), the left stick moves
		// the cat and the right one drives the menu; Menu side: left swaps them. (Found here first: the right stick steered the
		// cat upside down, the viewport handing the game its Y negated.)
		SticksInPlay(true);
		Do(TEXT("SEEDED: Settings > Controls > Menu side: left"), []()
		{
			if (UPawSettingsSubsystem* S = GI() ? GI()->GetSubsystem<UPawSettingsSubsystem>() : nullptr)
			{
				S->SetDockSide(TEXT("left"));
			}
		}, 20);
		SticksInPlay(false);
		Do(TEXT("SEEDED: Menu side back on the right"), []()
		{
			if (UPawSettingsSubsystem* S = GI() ? GI()->GetSubsystem<UPawSettingsSubsystem>() : nullptr)
			{
				S->SetDockSide(TEXT("right"));
			}
		}, 20);
		WalkTo(TEXT("the dock again: Paw Damage"), []() -> UWidget* { return Hud() ? Hud()->GetRowButton(0) : nullptr; }, EKeys::Gamepad_DPad_Up, 40);
		Do(TEXT("multiplier"), [this]() { Count = Hud() ? Hud()->GetBuyMultiplier() : -1; }, 0);
		Press(EKeys::Gamepad_FaceButton_Left);
		Expect(TEXT("X changes the buy amount"), [this]() { return Hud() && Hud()->GetBuyMultiplier() != Count; });

		// --- a card -----------------------------------------------------------------------------------------------------------
		Do(TEXT("SEEDED: the level-up that deals a hand"), [this]()
		{
			UPawRealmSubsystem* R = Realm();
			UPawGameSubsystem* G = Game();
			if (R && G)
			{
				Count = static_cast<int64>(G->Progress().CardLevels.size());
				Pc::PcRngCardRolls Rolls(R->GetSim().Field.Seed, ++R->GetSim().Field.Deals);
				Pc::OfferHand(G->Data(), G->Progress(), Rolls, false);
			}
		}, 10);
		Until(TEXT("a level-up deals a hand"), []() { return Hud() && Hud()->IsCardPickUp(); }, 120);
		Expect(TEXT("the hand opens on a card"), []() { return Hud() && Focused(Hud()->GetCardPick()) && SomethingFocused(); });
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("A inside the guard does not take a card"), []() { return Hud() && Hud()->IsCardPickUp(); });
		Do(TEXT("wait out the guard"), []() {}, 40);
		FocusTour(TEXT("the card pick"), []() { return Hud() && Hud()->IsCardPickUp(); }, 2);
		BothSticks(TEXT("the card pick"), []() { return Hud() && Hud()->IsCardPickUp(); });
		Do(TEXT("guard"), []() {}, 40);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Until(TEXT("A takes the card"), [this]()
		{
			const UPawGameSubsystem* G = Game();
			return Hud() && !Hud()->IsCardPickUp() && G && static_cast<int64>(G->Progress().CardLevels.size()) > Count;
		}, 120);

		// --- travel -------------------------------------------------------------------------------------------------------------
		Do(TEXT("SEEDED: the Catnip that opens biomes 2-3"), [this]()
		{
			if (UPawGameSubsystem* G = Game())
			{
				G->Progress().LifetimeCatnipThisCycle = 1.0e7;
				// D46 (2026-12-14): biomes open one at a time on the Catnip earned since the one before; seeded open here.
				G->Progress().OpenBiomeIndex = FMath::Max<int64>(G->Progress().OpenBiomeIndex, 2);
				Biome = G->Progress().CurrentBiomeId;
			}
			if (UPawHudScreen* H = Hud())
			{
				H->RefreshNow();
			}
		});
		for (int32 I = 0; I < 6; ++I)
		{
			Do(TEXT("RB to Realms"), []()
			{
				if (Hud() && Hud()->GetActiveTab() != Pc::PcDockTab::Realms)
				{
					SendKey(EKeys::Gamepad_RightShoulder, true);
					SendKey(EKeys::Gamepad_RightShoulder, false);
				}
			});
		}
		Expect(TEXT("RB reaches the Realms tab"), []() { return Hud() && Hud()->GetActiveTab() == Pc::PcDockTab::Realms; });
		WalkTo(TEXT("the D-pad reaches the third realm"), []() -> UWidget* { return Hud() ? Hud()->GetRealmButton(2) : nullptr; }, EKeys::Gamepad_DPad_Down);
		Press(EKeys::Gamepad_FaceButton_Bottom, 30);
		Until(TEXT("A travels there"), [this]() { const UPawGameSubsystem* G = Game(); return G && G->Progress().CurrentBiomeId != Biome; }, 300);

		// --- the first boss ------------------------------------------------------------------------------------------------------
		Do(TEXT("SEEDED: the kills that earn the Bait"), []()
		{
			if (UPawGameSubsystem* G = Game())
			{
				G->Progress().TierKillCount = 100000;
				// D17 E2: Bait comes from the biome's own kill bank (the wave count above earns none since 2026-11-12).
				G->Progress().BaitKillsByBiome[G->Progress().CurrentBiomeId] = 100000;
				G->Progress().Catnip = 1.0e7;
			}
			if (UPawHudScreen* H = Hud())
			{
				H->RefreshNow();
			}
		});
		Expect(TEXT("the Realms tab survived the travel"), []() { return Hud() && Hud()->GetActiveTab() == Pc::PcDockTab::Realms; });
		Expect(TEXT("the Bait button is live"), []()
		{
			const UPawButton* B = Hud() ? Hud()->GetBaitButton() : nullptr;
			return B && B->GetVisibility() != ESlateVisibility::Collapsed && !B->IsLocked();
		});
		WalkTo(TEXT("the D-pad reaches Bait"), []() -> UWidget* { return Hud() ? Hud()->GetBaitButton() : nullptr; }, EKeys::Gamepad_DPad_Up);
		Press(EKeys::Gamepad_FaceButton_Bottom, 20);
		Expect(TEXT("A summons the first boss"), []() { const UPawRealmSubsystem* R = Realm(); return R && R->GetSim().Field.bBossUp; });

		// --- Reawaken ---------------------------------------------------------------------------------------------------------
		Do(TEXT("SEEDED: a run deep enough to Reawaken"), [this]()
		{
			if (UPawGameSubsystem* G = Game())
			{
				G->Progress().LifetimeCatnipEver = 1.0e12;
				G->Progress().LifetimeCatnipThisCycle = 1.0e12;
				Count = G->Progress().ReawakenCount;
			}
			if (UPawHudScreen* H = Hud())
			{
				H->RefreshNow();
			}
		});
		for (int32 I = 0; I < 8; ++I)
		{
			Do(TEXT("LB to Reawaken"), []()
			{
				if (Hud() && Hud()->GetActiveTab() != Pc::PcDockTab::Reawaken)
				{
					SendKey(EKeys::Gamepad_LeftShoulder, true);
					SendKey(EKeys::Gamepad_LeftShoulder, false);
				}
			});
		}
		Expect(TEXT("LB reaches the Reawaken tab"), []() { return Hud() && Hud()->GetActiveTab() == Pc::PcDockTab::Reawaken; });
		WalkTo(TEXT("the D-pad reaches Reawaken"), []() -> UWidget* { return Hud() ? Hud()->GetReawakenButton() : nullptr; }, EKeys::Gamepad_DPad_Up);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("the first A only arms it, with the selection on Cancel"), [this]()
		{
			const UPawGameSubsystem* G = Game();
			return G && G->Progress().ReawakenCount == Count && Hud() && Focused(Hud()->GetCancelReawakenButton());
		});
		Press(EKeys::Gamepad_DPad_Up);
		Expect(TEXT("up from Cancel is Reawaken"), []() { return Hud() && Focused(Hud()->GetReawakenButton()); });
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("the second A Reawakens"), [this]() { const UPawGameSubsystem* G = Game(); return G && G->Progress().ReawakenCount == Count + 1; });

		// --- the tree ---------------------------------------------------------------------------------------------------------
		Until(TEXT("the ceremony hands over to the tree"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			return T && T->IsActivated() && T->IsSpendMode();
		}, 1200);
		Do(TEXT("settle"), []() {}, 20);
		Expect(TEXT("the tree opens on a node"), []() { return Hud() && Focused(Hud()->GetSkillTree()) && SomethingFocused(); });
		Do(TEXT("levels"), [this]() { Count = TreeLevels(); }, 0);
		// D39: a node is HELD to buy. A tap of A buys nothing; A held buys one level after a second (the pad's A reaches the
		// node's own press and release, as the mouse does).
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Expect(TEXT("a tap of A buys nothing (hold to buy)"), [this]() { return TreeLevels() == Count; });
		Do(TEXT("hold A"), [this]() { SendKey(EKeys::Gamepad_FaceButton_Bottom, true); HoldStarted = FPlatformTime::Seconds(); }, 0);
		Expect(TEXT("A held starts the hold"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			return T && T->IsHolding();
		});
		Until(TEXT("A held buys the selected node"), [this]() { return TreeLevels() == Count + 1; }, 240);
		Expect(TEXT("after the hold's second"), [this]() { return FPlatformTime::Seconds() - HoldStarted >= UPawSkillTreeScreen::HoldSec * 0.9; },
			[this]() { return FString::Printf(TEXT("bought after %.2f s"), FPlatformTime::Seconds() - HoldStarted); });
		Do(TEXT("hold on"), []() {}, 90);
		Expect(TEXT("held on, one level a press"), [this]() { return TreeLevels() == Count + 1; });
		Do(TEXT("let go of A"), []() { SendKey(EKeys::Gamepad_FaceButton_Bottom, false); });
		FocusTour(TEXT("the tree"), []() { const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr; return T && T->IsActivated(); }, 2);
		BothSticks(TEXT("the tree"), []() { const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr; return T && T->IsActivated(); });
		// No stick pans the tree any more: the RIGHT stick moves the selection and the view follows it (it panned the view
		// before 2026-12-13, the selection staying where it was).
		Do(TEXT("the tree: where the selection and the view are"), [this]()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			Biome = T ? std::string(TCHAR_TO_UTF8(*T->LastSelected())) : std::string();
			HeldSeconds = T ? T->GetPan().X : 0.0;
			HoldStarted = T ? T->GetPan().Y : 0.0;
			Presses = 0;
		}, 0);
		Steps.Add({ TEXT("the tree: the right stick, each way until the selection moves"), [this]()
		{
			const EUINavigation Ways[] = { EUINavigation::Up, EUINavigation::Right, EUINavigation::Down, EUINavigation::Left };
			const int32 Period = PressFrames + SettleFrames + 2;
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			const int32 Phase = Frames % Period;
			if (Phase == PressFrames && Presses > 0)
			{
				SendStick(false, Ways[Presses - 1], false);
				return false;
			}
			if (Phase != 0)
			{
				return false;
			}
			if (!T || std::string(TCHAR_TO_UTF8(*T->LastSelected())) != Biome || Presses >= 4)
			{
				return true;
			}
			SendStick(false, Ways[Presses++], true);
			return false;
		}, 6 * (PressFrames + SettleFrames + 2) });
		Do(TEXT("the view glides"), []() {}, 60);
		Expect(TEXT("the tree: the right stick moves the selection (it panned the view before; the view moves only to keep the selection in sight)"), [this]()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			return T && std::string(TCHAR_TO_UTF8(*T->LastSelected())) != Biome && Focused(T->GetNode(T->LastSelected()));
		}, [this]()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			return T ? FString::Printf(TEXT("the selection %hs -> %s, the view moved %+.1f, %+.1f"), Biome.c_str(), *T->LastSelected(), T->GetPan().X - HeldSeconds,
				T->GetPan().Y - HoldStarted) : FString(TEXT("no tree"));
		});
		// Review CR9: the selection and the docked tooltip follow the pad's focus by the node's focus event (no scan): after
		// the tour, both are the focused node's.
		Expect(TEXT("the tree's selection and tooltip follow the focus"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			if (!T)
			{
				return false;
			}
			for (const std::string& Id : T->GetLayout().Order)
			{
				const FString Name = UTF8_TO_TCHAR(Id.c_str());
				if (Focused(T->GetNode(Name)))
				{
					return T->LastSelected() == Name && T->GetTipBranch() == Name;
				}
			}
			return false;
		});
		Press(EKeys::Gamepad_FaceButton_Right);
		Expect(TEXT("B asks before starting the next run (the leave question, Stay selected)"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			const UPawConfirmDialog* D = T ? T->GetLeaveDialog() : nullptr;
			return D && Focused(D->GetNoButton());
		});
		BothSticks(TEXT("a dialog (the leave question)"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			return T && T->GetLeaveDialog() != nullptr;
		}, { EUINavigation::Left, EUINavigation::Right });
		Press(EKeys::Gamepad_DPad_Left);
		Expect(TEXT("the D-pad reaches Leave"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			const UPawConfirmDialog* D = T ? T->GetLeaveDialog() : nullptr;
			return D && Focused(D->GetYesButton());
		});
		Press(EKeys::Gamepad_FaceButton_Bottom, 30);
		Until(TEXT("B leaves the tree; the new run starts"), []()
		{
			const UPawSkillTreeScreen* T = Hud() ? Hud()->GetSkillTree() : nullptr;
			return (!T || !T->IsActivated()) && Hud() && !Hud()->IsMenuUp();
		}, 600);
		Do(TEXT("settle"), []() {}, 30);

		// --- Settings, through the pause menu --------------------------------------------------------------------------------
		Press(EKeys::Gamepad_Special_Right);
		Expect(TEXT("Start pauses"), []() { const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr; return P && P->IsActivated(); });
		Expect(TEXT("the pause menu opens on Continue"), []()
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P && Focused(P->GetButton(TEXT("ContinueButton")));
		});
		FocusTour(TEXT("the pause menu"), []() { const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr; return P && P->IsActivated(); }, 2);
		BothSticks(TEXT("the pause menu"), []() { const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr; return P && P->IsActivated(); },
			{ EUINavigation::Down, EUINavigation::Up });
		WalkTo(TEXT("the D-pad reaches Settings"), []() -> UWidget*
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P ? P->GetButton(TEXT("SettingsButton")) : nullptr;
		}, EKeys::Gamepad_DPad_Down);
		Press(EKeys::Gamepad_FaceButton_Bottom, 12);
		Expect(TEXT("A opens Settings"), []() { const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr; return P && P->IsSettingsUp(); });
		// A slider moves with either stick (the Audio page's Volume).
		WalkTo(TEXT("settings: the D-pad reaches the Volume slider"), []() -> UWidget*
		{
			const UPawSettingsDialog* D = SettingsDialog();
			return D ? D->GetPart(TEXT("VolumeSlider")) : nullptr;
		}, EKeys::Gamepad_DPad_Down, 12);
		for (int32 Stick = 0; Stick < 2; ++Stick)
		{
			const bool bLeft = Stick == 0;
			const FString Which = bLeft ? TEXT("the left stick") : TEXT("the right stick");
			Do(TEXT("the volume"), [this]() { const UPawSettingsDialog* D = SettingsDialog(); HeldSeconds = D ? D->GetSliderValue(Pc::PcSettingsSlider::Master) : -1.0; }, 0);
			PushStick(bLeft, EUINavigation::Left);
			Expect(TEXT("settings: ") + Which + TEXT(" left lowers the Volume slider"), [this]()
			{
				const UPawSettingsDialog* D = SettingsDialog();
				return D && D->GetSliderValue(Pc::PcSettingsSlider::Master) < HeldSeconds - 1.0e-6 && Focused(D->GetPart(TEXT("VolumeSlider")));
			}, [this]() { const UPawSettingsDialog* D = SettingsDialog(); return FString::Printf(TEXT("%.3f -> %.3f"), HeldSeconds, D ? D->GetSliderValue(Pc::PcSettingsSlider::Master) : -1.0); });
			PushStick(bLeft, EUINavigation::Right);
			Expect(TEXT("settings: ") + Which + TEXT(" right raises it back"), [this]()
			{
				const UPawSettingsDialog* D = SettingsDialog();
				return D && FMath::Abs(D->GetSliderValue(Pc::PcSettingsSlider::Master) - HeldSeconds) < 1.0e-6;
			}, [this]() { const UPawSettingsDialog* D = SettingsDialog(); return FString::Printf(TEXT("%.3f -> %.3f"), HeldSeconds, D ? D->GetSliderValue(Pc::PcSettingsSlider::Master) : -1.0); });
		}
		Press(EKeys::Gamepad_RightShoulder);
		Press(EKeys::Gamepad_RightShoulder);
		Expect(TEXT("RB turns to the Controls page"), []()
		{
			APawPlayerController* P = PC();
			UPawRootLayout* Root = P ? P->GetRootLayout() : nullptr;
			const UPawSettingsDialog* D = Root ? Cast<UPawSettingsDialog>(Root->ModalStack->GetActiveWidget()) : nullptr;
			return D && D->GetDialogState().Section == Pc::PcSettingsSection::Controls;
		});
		FocusTour(TEXT("the settings dialog"), []()
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P && P->IsSettingsUp();
		}, 3);
		BothSticks(TEXT("the settings dialog"), []()
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P && P->IsSettingsUp();
		}, { EUINavigation::Down, EUINavigation::Up });
		Expect(TEXT("the Controls page has no Swap sticks box"), []()
		{
			const UPawSettingsDialog* D = SettingsDialog();
			const UPawControlsPanel* C = D ? D->GetControlsPanel() : nullptr;
			return C && C->GetCheck(Pc::PcControlsCheck::SwapSticks) == nullptr && C->GetCheck(Pc::PcControlsCheck::InvertY) != nullptr;
		});
		Press(EKeys::Gamepad_FaceButton_Right, 12);
		Expect(TEXT("B closes Settings and returns to the pause menu"), []()
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P && P->IsActivated() && !P->IsSettingsUp();
		});
		Expect(TEXT("...with the selection back on Settings"), []()
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P && Focused(P->GetButton(TEXT("SettingsButton")));
		});

		// Playtest 2026-12-13 (note 31): Quit game is in the column (Down from Back to Main Menu went to Continue before).
		WalkTo(TEXT("the D-pad reaches Quit game"), []() -> UWidget*
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P ? P->GetButton(TEXT("QuitGameButton")) : nullptr;
		}, EKeys::Gamepad_DPad_Down, 8);

		// --- save and quit ----------------------------------------------------------------------------------------------------
		WalkTo(TEXT("the D-pad reaches Quit to menu"), []() -> UWidget*
		{
			const UPawPauseMenu* P = Hud() ? Hud()->GetPauseMenu() : nullptr;
			return P ? P->GetButton(TEXT("MainMenuButton")) : nullptr;
		}, EKeys::Gamepad_DPad_Down);
		Press(EKeys::Gamepad_FaceButton_Bottom);
		Press(EKeys::Gamepad_FaceButton_Bottom, 20);
		Until(TEXT("A, A saves and quits to the title"), []() { UPawMainMenu* M = Title(); return M && M->IsActivated(); });
		Do(TEXT("settle"), []() {}, 30);
		Expect(TEXT("the save is on disk"), []()
		{
			UGameInstance* G = GI();
			UPawSaveSubsystem* S = G ? G->GetSubsystem<UPawSaveSubsystem>() : nullptr;
			return S && S->HasSlot(0);
		});
		Expect(TEXT("the title now opens on Continue"), []() { return Title() && Focused(Title()->GetMenuButton(0)); });

		// THE POINTER TAKES OVER (review CR10, 2026-11-10): with the pointer the last thing used the press prompt is hidden, and
		// the search of the window's widgets that places it is not made at all (it ran every frame a button had the focus).
		Do(TEXT("the pointer moves"), []()
		{
			FSlateApplication& S = FSlateApplication::Get();
			for (int32 I = 0; I < 3; ++I)
			{
				const FVector2D From(400.0 + I * 12.0, 300.0), To(412.0 + I * 12.0, 306.0);
				S.ProcessMouseMoveEvent(FPointerEvent(0, To, From, TSet<FKey>(), FKey(), 0.0f, FModifierKeysState()));
			}
		}, 10);
		Expect(TEXT("the pointer is the last thing used"), []()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			return D && D->GetFocusPrompt() && D->GetFocusPrompt()->GetVisibility() == ESlateVisibility::Collapsed;
		});
		Do(TEXT("searches so far"), [this]()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			Count = D ? D->GetPromptPathSearches() : -1;
		}, 20);
		Expect(TEXT("with the pointer last used, the prompt searches nothing"), [this]()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			return D && D->GetPromptPathSearches() == Count;
		}, [this]()
		{
			const UGameInstance* G = GI();
			const UPawInputDeviceSubsystem* D = G ? G->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
			return FString::Printf(TEXT("%lld searches in 20 frames"), D ? D->GetPromptPathSearches() - Count : -1);
		});
	}

	FAutoConsoleCommand PadPlayCommand(TEXT("paw.PadPlay"), TEXT("paw.PadPlay: the pad-only playthrough and the focus tour (logs PADPLAY ...; quits)."),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			if (GPlay.IsValid())
			{
				return;
			}
			GPlay = MakeUnique<FPadPlay>();
			GPlay->Build();
			UE_LOG(LogPaw, Display, TEXT("PADPLAY start: %d steps"), GPlay->Steps.Num());
			GPlayHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
			{
				return GPlay.IsValid() && GPlay->Tick();
			}));
		}));
}

#endif
