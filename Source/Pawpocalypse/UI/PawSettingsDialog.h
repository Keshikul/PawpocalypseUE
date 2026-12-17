#pragma once

// The settings popup (docs/05 §6.3, docs/08 §3; Godot settings_dialog.tscn / settings_dialog.gd; its rules are PcSettings,
// proven by fixture `settings`). Three sections, Audio / Video / Controls, a page each, and the bar: Reset / Back / Apply.
// Every control writes through UPawSettingsSubsystem (the one writer); nothing here touches the engine.
//
// APPLY (playtest 2026-12-16, the designer: Brine Time's settings as the blueprint, its D-1115): a change shows at once (the
// volumes, the language, the controls) but is kept only with Apply; the window's settings (Window mode, Resolution, V-Sync,
// the frame cap) wait for Apply. Apply is greyed while nothing changed. Reset puts the page's settings back to their defaults
// (Pc::SettingsResetSection; like any change, kept with Apply). Back (the button, Esc, pad B) closes; with changes not kept
// it asks "Keep your changes?" Keep / Discard, and Back there stays in Settings. Closed any other way, nothing unkept is kept.
//
// On the Modal stack, pause holder "settings". Opened by the pause menu (which steps aside until it closes) and the title's
// Settings. Page Up / Down and LB / RB turn the section (not A / D or the arrows: those move a slider). The selection: the
// section bar on top, the page's controls one per row, the bar; it opens on the page's first control. The question goes on
// the same stack: the dialog steps aside for it (deactivated, its edit and its hold kept) and comes back.
//
// A WIDGET BLUEPRINT from the start (WBP_SettingsDialog; PawWidgets.h): the parts below are bound by name.
//
// The Video page (2026-12-16): Window mode (Windowed / Borderless / Fullscreen) and Resolution, the window's monitor's own
// sizes (Pc::SettingsResolutionList), greyed for Borderless at once (F35 was Godot's late greying, D16). A stored volume out
// of 0..1 (a hand-edited file) shows as such on its line while its slider sits at the end (as Godot has it).
// The Controls page ends in the Controls panel (UPawControlsPanel, controls_panel.gd: the binding table, the stick switches
// and sliders). While one of its cells listens the dialog hands it every key, click and analog value first (Godot: the panel
// takes the event before the dialog's own Back and page keys), so Esc cancels the listening, not the dialog.
// The Output list: "Follow the system", the system's devices (UPawAudioSubsystem::OutputDeviceList), and the stored one if it
// is gone (unplugged since it was saved); picking one plays there at once (the audio subsystem applies it).
// The Language list (phase 7; _fill_language_option): "System", then every language with translations in use in its own
// name, nothing beside it (D20; PawText::Languages, LanguageLabel). Picking one saves it and shows it
// at once (UPawSettingsSubsystem::SetLanguage); every list is filled again in the new language. A click's pick waits one
// tick: the list is refilled from outside its own selection callback.
// The lists hold their words as strings (a combo box's options), so they follow a language only when filled again: while
// the dialog is up it hears every settings change (OnChanged) and fills them again when the language changed, whoever
// changed it (Godot: its lists hear SettingsManager.language_changed). Pawpocalypse.UI.Language.Switch.

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Components/ComboBoxString.h"

#include "PcSettings.h"

#include "PawSettingsDialog.generated.h"

class UBorder;
class UComboBoxString;
class UCommonActivatableWidgetStack;
class UPawButton;
class UPawConfirmDialog;
class UPawControlsPanel;
class UPawSettingsSubsystem;
class USlider;
class UTextBlock;
class UVerticalBox;

// A list (Godot's OptionButton) in the game theme: a theme button's plate, the theme's popup panel, the 16 px label. Its
// look is set where a combo box allows it, in the constructor (the font and colour are fixed before its Slate exists).
UCLASS()
class PAWPOCALYPSE_API UPawOption : public UComboBoxString
{
	GENERATED_BODY()

public:
	UPawOption(const FObjectInitializer& ObjectInitializer);
};

UCLASS()
class PAWPOCALYPSE_API UPawSettingsDialog : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	static const FName PauseHolder; // "settings"

	// Pushes the dialog on a Modal stack; OnClosed runs once when it closes, however it was closed. Null without a stack.
	static UPawSettingsDialog* Open(UCommonActivatableWidgetStack* Modal, TFunction<void()> OnClosed);

	virtual bool Initialize() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	TFunction<void()> OnClosed;

	// What a player does (the controls call these; so do the tests).
	void PressSection(Pc::PcSettingsSection Section);
	// D-e (2026-11-26): in a game (the realm running) the Game page is there: its Auto-pick box switches the loaded
	// game's auto-pick.
	bool IsInGame() const;
	void ToggleAutoPick();
	void StepSection(int64 Direction);
	// Back (the bar's middle button, Esc, pad B): closes; with changes not kept it asks first (GetKeepQuestion).
	void PressClose();
	void PressApply();
	void PressReset();
	void MoveSlider(Pc::PcSettingsSlider Which, double Value);
	void ToggleMute();
	void PickWindowMode(int32 Index); // Windowed, Borderless, Fullscreen
	void ToggleVsync();
	void ToggleEffects();
	void PickResolution(int32 Index); // a row of GetResolutionList
	void PickQuality(int32 Index);
	void PickFps(int32 Index);
	void PickPrompts(int32 Index);
	void PickDock(int32 Index);
	void PickOutput(int32 Index);
	void PickLanguage(int32 Index);

	// What the tests read (and only read).
	const Pc::PcSettingsDialog& GetDialogState() const { return Dialog; }
	FText GetVolumeLine(Pc::PcSettingsSlider Which) const;
	double GetSliderValue(Pc::PcSettingsSlider Which) const;
	bool IsPageShown(Pc::PcSettingsSection Section) const;
	UWidget* GetPart(const TCHAR* Name) const;
	UPawButton* GetCheck(const TCHAR* Name) const;
	UComboBoxString* GetOption(const TCHAR* Name) const;
	// Whether a list wears the selection ring (the dialog paints it over the list's plate: hovered, as a button's).
	bool OptionShowsRing(const UComboBoxString* List) const;
	UPawControlsPanel* GetControlsPanel() const { return ControlsPanel; }
	FText GetTitleText() const;
	const TArray<UWidget*>& GetWired() const { return Wired; }
	const std::vector<Pc::PcIntSize>& GetResolutionList() const { return ResolutionSizes; }
	// "Keep your changes?" while it is up, else null.
	UPawConfirmDialog* GetKeepQuestion() const { return KeepQuestion.Get(); }

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
	virtual FReply NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual FReply NativeOnAnalogValueChanged(const FGeometry& Geometry, const FAnalogInputEvent& Event) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;

private:
	void OnLayoutReady();
	void Sync();
	// The language setting and the language shown, as one key: the lists were filled for ShownLanguage.
	FString LanguageKey() const;
	void OnSettingsChanged();
	void FillOptions();
	void ShowSection();
	void FocusPage();
	// The selection's rows (the bar's greyed buttons left out) and the page's first control, without moving the selection.
	void WireFocus();
	// Apply live only with changes not kept; Reset live on a page that has settings of its own (not Game). Rewires the rows
	// when either changes.
	void RefreshBar();
	// Keep / Discard answered: the dialog closes for good (now, or as it comes back from the question).
	void CloseAfterQuestion();
	void RefreshVolumeLines();
	void ShowPicked(UComboBoxString* List, int64 Index);
	bool CanTakeFocus() const;
	UPawSettingsSubsystem* Settings() const;
	UVerticalBox* PageOf(Pc::PcSettingsSection Section) const;
	// A cell of the Controls panel listens, on the page shown (is_visible_in_tree): the panel takes every input first.
	bool PanelListening() const;

	UFUNCTION()
	void OnMasterSlider(float Value);
	UFUNCTION()
	void OnMusicSlider(float Value);
	UFUNCTION()
	void OnSfxSlider(float Value);
	UFUNCTION()
	void OnOutputPicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnWindowModePicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnResolutionPicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnQualityPicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnFpsPicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnPromptsPicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnDockPicked(FString Item, ESelectInfo::Type How);
	UFUNCTION()
	void OnLanguagePicked(FString Item, ESelectInfo::Type How);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Scrim;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Window;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Title;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> SectionAudio;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> SectionVideo;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> SectionControls;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> SectionGame;     // D-e: shown in a game only
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> GamePage;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> AutoPickCheck;   // the loaded game's auto-pick
	TWeakObjectPtr<UWidget> FirstControl;   // the page's first control (the desired focus)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> AudioPage;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> VideoPage;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> ControlsPage;
	// Audio
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> VolumeLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> VolumeSlider;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MusicLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> MusicSlider;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SfxLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> SfxSlider;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> MuteCheck;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OutputLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> OutputOption;
	// Video
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LanguageLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> LanguageOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WindowModeLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> WindowModeOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ResolutionLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> ResolutionOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> VsyncCheck;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QualityLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> QualityOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxFpsLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> MaxFpsOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> EffectsCheck;
	// Controls
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PromptsLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> PromptsOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PromptsNote;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DockSideLabel;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> DockSideOption;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DockSideNote;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawControlsPanel> ControlsPanel;
	// The bar: Reset, Back (the part's name from before the bar: Close), Apply.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> ResetButton;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawButton> ApplyButton;

	Pc::PcSettingsDialog Dialog;
	std::vector<Pc::PcIntSize> ResolutionSizes; // the Resolution list's sizes, in its order
	TWeakObjectPtr<UCommonActivatableWidgetStack> Stack; // the stack it was opened on (the question goes there)
	TWeakObjectPtr<UPawConfirmDialog> KeepQuestion;
	bool bAsking = false;        // stepped aside for "Keep your changes?": its deactivation is no close
	bool bCloseOnReturn = false; // answered while it was still aside: it closes as it comes back
	TArray<FString> OutputDevices; // the Output list's devices by name, in its order
	TArray<FString> LanguageCodes; // the Language list's settings values, in its order: "system", then the languages
	bool bSyncing = false;         // the controls are being set from the settings: no change is the player's
	FString ShownLanguage;         // LanguageKey() when the lists were last filled
	FDelegateHandle SettingsHandle; // OnChanged, while the dialog is up
	TArray<UWidget*> Wired;
};
