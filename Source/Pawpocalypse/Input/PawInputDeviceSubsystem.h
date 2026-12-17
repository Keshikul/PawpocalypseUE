#pragma once

// Which device the player is using (docs/05 §4-5; Godot InputDevice): PawCore's PcDevice, fed every Slate input event before
// any widget sees it (an input preprocessor that consumes nothing, as Godot's _input watches), and what it decides acted on:
//   the prompt FAMILY (OnFamilyChanged: the prompts redraw; Settings > Controls > Button prompts pins it);
//   the CURSOR SOURCE (the realm view steers the cat with the stick or follows the mouse);
//   the OS pointer hidden over the open field and while the stick steers (the cat IS the cursor there);
//   a toast on a pad connected (after the boot window) or the pad in hand disconnected;
//   the warp echo (the cat warps the pointer onto itself while the stick steers: that motion is not a hand on the mouse);
//   THE PAW CURSOR (input_device.gd _build_paw_cursor / _apply_paw): the OS pointer is a paw, open, closed with claws while
//   the left button is held; hardware cursors (a widget cursor lags), the arrow and the pointing hand both, from the loose
//   PNGs in Content/Pawpocalypse/UI/Cursors/<px>/ (tools/raster_svg.py --group cursor; staged), the size the UI's scale
//   asks for (a hardware cursor is drawn in screen pixels: one size would shrink on a larger screen). Never in the editor
//   or without rendering (Godot: never headless).
//
// Pads on Windows: Unreal reads XInput only (KB U/08 §5.1), and XInput names every pad "XInput Controller": a pad is the Xbox
// family (Godot's family_from_info on that name) unless Steam Input says otherwise (doc 10 §5: in the Steam build,
// UPawPlatformSubsystem::TranslatedPadFamily names a PlayStation pad or the Deck's). The Button prompts override still wins.
//
// In the editor (PIE) the preprocessor is not installed (it would watch the editor's own input); the tests call the Observe*
// entries directly.

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "PcBindings.h"
#include "PcDevice.h"

#include "PawInputDeviceSubsystem.generated.h"

class IInputProcessor;
class UPawPromptIcon;
class UPawToast;
class UWidget;
struct FAnalogInputEvent;
struct FKeyEvent;
struct FPointerEvent;

UCLASS()
class PAWPOCALYPSE_API UPawInputDeviceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const Pc::PcDeviceState& GetState() const { return State; }
	Pc::PcFamily GetFamily() const { return State.Family; }
	bool IsStickSteering() const { return State.Cursor == Pc::PcCursorSource::Stick; }
	bool IsPointerHidden() const { return State.bPointerHidden; }
	bool LastWasPointer() const { return State.bLastWasPointer; }

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnFamilyChanged, Pc::PcFamily);
	FOnFamilyChanged OnFamilyChanged;
	// The pad DETECTED changed, the family or not: the Controls page's controller column follows it (F37, a Godot fault the
	// port does not copy, D16: Godot's page heard only the family, which a pinned prompt style holds, and kept the old pad's
	// buttons).
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnDetectedChanged, Pc::PcFamily);
	FOnDetectedChanged OnDetectedChanged;
	// A setting changed and this subsystem has acted on it (the bindings applied, the prompt style read): what draws a prompt
	// or a binding listens HERE, not to the settings, so it never redraws from the map before the remap reached it (Godot's
	// InputDevice.bindings_changed).
	FSimpleMulticastDelegate OnControlsChanged;
	// How many times the bindings were applied (InputBindings.apply; the tests read it).
	int32 GetBindingsApplied() const { return BindingsApplied; }

	// What the preprocessor calls (and the tests). Each returns nothing and consumes nothing.
	void ObserveKey(const FKeyEvent& Event, bool bDown);
	void ObserveAnalog(const FAnalogInputEvent& Event);
	void ObserveMouseMove(const FPointerEvent& Event);
	void ObserveMouseButton(const FPointerEvent& Event, bool bDown);
	void ObserveConnection(int32 Device, bool bConnected);

	// The cat warps the pointer onto itself while the stick steers (player.gd _warp_pointer_here).
	void NoteWarp();
	// R3: the stick takes the cursor without an axis event.
	void ClaimStick();
	// The modal guard: may a press count for a modal that opened at OpenedMs (this subsystem's clock)?
	bool PressCountsFor(int64 OpenedMs) const;
	// The pointer is over the open field (the realm view answers every frame).
	void SetPointerOverField(bool bOver);
	// This subsystem's clock, in milliseconds (Godot's Time.get_ticks_msec); the tests replace it.
	TFunction<int64()> Clock;
	int64 NowMs() const;

	// THE PRESS PROMPT ON THE FOCUSED BUTTON (input_device.gd focus_prompt; the dock's dock_navigator.gd _row_prompt): shown
	// while keys or a pad drive the menus (not the pointer), on a button with focus. In the dock, which draws its own,
	// OUTSIDE the row on the field side (designer 2026-10-01: never on the words); anywhere else inside the button's right
	// edge. One prompt on the top layer, so every screen has it without wiring.
	void SetDockArea(UWidget* Dock, bool bDockOnLeft);
	// Where it goes for a button at TopLeft of Size (any one space), the prompt being PromptSize.
	static FVector2D FocusPromptAt(const FVector2D& TopLeft, const FVector2D& Size, const FVector2D& PromptSize, bool bInDock, bool bDockOnLeft);
	// Godot's test: a button (BaseButton) with focus, and the last thing used was not the pointer.
	static bool FocusPromptShown(bool bFocusedButton, bool bLastWasPointer) { return bFocusedButton && !bLastWasPointer; }
	UPawPromptIcon* GetFocusPrompt() const { return FocusPrompt; }
	// How many times the prompt's placing searched the widget tree for the focused button (the pad tour).
	int64 GetPromptPathSearches() const { return PromptPathSearches; }

	// The tests' hook: the pad last detected (Godot's fixtures name families XInput never reports), the family refreshed as a
	// claim would (OnFamilyChanged when it moves).
	void SetDetectedForTest(Pc::PcFamily Detected);
	// The family a pad registers with: the platform's answer (Steam Input), else XInput's Xbox. The tests pin the platform's.
	Pc::PcFamily PadFamilyNow() const;
	TOptional<Pc::PcFamily> PlatformPadFamily() const;
	void SetPadFamilyForTest(TOptional<Pc::PcFamily> Family) { PadFamilyForTest = Family; }

	// Godot's Input.is_action_pressed: a key or pad button of the action held, or one of its axis halves past its dead zone
	// (the analog value, never Slate's digital stand-in). Fed by every event observed; forgotten when the game loses focus.
	bool IsActionHeld(const TCHAR* Action) const;
	// Whether a key of the action went down since the last ask (and forget it): a tap that came and went between two polls
	// still counts as a press (Input.is_action_just_pressed).
	bool TakeActionDown(const TCHAR* Action);
	// THE DOCK TAKES ITS KEYS FIRST (dock_navigator.gd _input consumes them): while this answers true for a key, the event is
	// consumed here, before any widget, Slate's navigation or Common UI's analog cursor (which would turn pad A into a click:
	// a second press). This subsystem's processor is the FIRST registered. The HUD sets it when it activates and clears it when
	// it is destructed, its OWN only: on a travel a new HUD can activate before the old one goes (review CR13).
	// Active: whether the dock is live now (the field in play: the HUD up, nothing paused). While it is, the steer stick is
	// the cat's alone; in every menu both sticks move the selection (IsFieldSteered, FPawNavigationConfig).
	void SetDockConsumer(const UObject* Owner, TFunction<bool(const FKey&)> Consume, TFunction<bool()> Active = nullptr);
	void ClearDockConsumer(const UObject* Owner);
	bool HasDockConsumer() const { return static_cast<bool>(ConsumeForDock); }
	bool ConsumesKey(const FKey& Key) const { return ConsumeForDock && ConsumeForDock(Key); }
	// The field is in play: the steer stick moves the cat and must not move a menu's selection too.
	bool IsFieldSteered() const { return DockActiveNow && DockActiveNow(); }
	// The paw: closed while the left button is held (the tests read it; the engine's cursor follows only in a game).
	bool IsPawClosed() const { return bPawClosed; }
	int32 GetPawApplied() const { return PawApplied; }
	// The paw's size at the UI's scale 1 (a 1080p screen). Designer, 2026-12-13: "Make the paw cursor smaller" (it was 40,
	// input_device.gd PAW_PX). It follows the UI's scale (UUserInterfaceSettings' DPI curve: 64 at 2160p, 24 on a Deck).
	static constexpr double PawPx = 32.0;
	// The click point, a fraction of the image: the paw's top middle, (20, 4) of the first try's 40 px drawing.
	static FVector2D PawHotSpot() { return FVector2D(0.5, 0.1); }
	// The sizes raster_svg.py draws (Content/Pawpocalypse/UI/Cursors/<px>/): every one must be there.
	static const TArray<int32>& PawCursorSizes();
	// The size drawn for a UI scale: the nearest of PawCursorSizes to PawPx x the scale (the smaller on a tie).
	static int32 PawCursorPxFor(double UiScale);
	// The size for a game view of this many pixels: its UI scale by the project's rule, then PawCursorPxFor.
	static int32 PawCursorPxForView(const FVector2D& ViewPixels);
	static FName PawCursorPath(bool bClosed, int32 Px);
	int32 GetPawCursorPx() const { return PawCursorPx; }

	// The toast on screen, if any (the tests read it).
	FText GetToastText() const;
	UPawToast* GetToastWidget() const { return Toast; }
	bool IsToastShown() const;

	// _watch_for_pad_audio(): a pad connected after the boot window starts a watch: the output devices now, and again
	// Pc::DevicePadAudioWaitMs later (this subsystem's clock, real time: a paused game too); a device that appeared while the
	// game follows the system's says where to fix it (Pc::DevicePadAudioToast). Each connect watches on its own. The tick
	// runs the watches that are due; so do the tests.
	void RunPadAudioWatches();
	int32 GetPadAudioWatches() const { return PadAudioWatches.Num(); }

private:
	void Changed(Pc::PcFamily Before, Pc::PcCursorSource CursorBefore, bool bHiddenBefore, Pc::PcDeviceToast ToastBefore);
	void ApplyPointer();
	void ShowToast(Pc::PcDeviceToast Toast);
	void ReadSettings();
	void Observe(const Pc::PcDeviceEvent& E);
	bool Tick(float DeltaSeconds);
	void PlaceFocusPrompt();
	void NoteDetected();
	Pc::PcFamily NotifiedDetected = Pc::PcFamily::Keyboard; // PcDeviceState's start
	TOptional<Pc::PcFamily> PadFamilyForTest;

	Pc::PcDeviceState State;
	// What the bindings were last applied from (apply() runs again only when one of these changes: controls_changed).
	bool bBindingsApplied = false;
	Pc::PcSavedBindings AppliedBindings;
	bool bAppliedSteerLeft = false;
	bool bAppliedSwapConfirm = false;
	double AppliedDeadzone = 0.0;
	int32 BindingsApplied = 0;
	TSet<FKey> HeldKeys;
	TArray<FKey> DownsSinceAsked;
	TMap<FKey, float> AxisNow;
	FDelegateHandle ActivationHandle;
	bool bPawClosed = false;
	bool bPawReady = false;
	// The paw's size now (0: not applied yet) and the game view it was chosen for.
	int32 PawCursorPx = 0;
	FVector2D PawCursorView = FVector2D::ZeroVector;
	int32 PawApplied = 0;
	void ApplyPaw();
	TSharedPtr<IInputProcessor> Processor;
	FTSTicker::FDelegateHandle TickHandle;
	FDelegateHandle ConnectionHandle;
	UPROPERTY()
	TObjectPtr<UPawToast> Toast;
	UPROPERTY()
	TObjectPtr<UPawPromptIcon> FocusPrompt;
	TWeakObjectPtr<UWidget> DockArea;
	bool bDockLeft = false;
	TFunction<bool(const FKey&)> ConsumeForDock;
	TFunction<bool()> DockActiveNow;
	TWeakObjectPtr<const UObject> DockConsumerOwner;
	int64 PromptPathSearches = 0;
	double ToastLeft = 0.0;
	struct FPadAudioWatch
	{
		std::vector<std::string> Before;
		int64 DueMs = 0;
	};
	TArray<FPadAudioWatch> PadAudioWatches;
	std::vector<std::string> OutputDevices() const;
};
