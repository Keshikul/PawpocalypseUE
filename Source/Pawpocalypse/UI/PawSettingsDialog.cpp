#include "UI/PawSettingsDialog.h"

#include "Audio/PawAudioSubsystem.h"
#include "Input/PawInputDeviceSubsystem.h"
#include "Input/PawInputMap.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "PcLocales.h"
#include "Realm/PawRealmSubsystem.h"
#include "Save/PawSettingsSubsystem.h"
#include "UI/PawBoba.h"
#include "UI/PawButton.h"
#include "UI/PawConfirmDialog.h"
#include "UI/PawControlsPanel.h"
#include "UI/PawText.h"
#include "UI/PawTokens.h"
#include "Rendering/DrawElements.h"
#include "UI/PawUiConstants.h"
#include "UI/PawUiKit.h"
#include "UI/PawIcons.h"
#include "UI/PawWidgets.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

const FName UPawSettingsDialog::PauseHolder(TEXT("settings"));

namespace
{
	using namespace PawUi;


	const TCHAR* const SectionKeys[] = { TEXT("SETTINGS_section_audio"), TEXT("SETTINGS_section_video"), TEXT("SETTINGS_section_controls"),
		TEXT("SETTINGS_section_game") };

	FString Str(const FText& T) { return T.ToString(); }

	bool Shown(const UWidget* W)
	{
		return W && W->GetVisibility() != ESlateVisibility::Collapsed && W->GetVisibility() != ESlateVisibility::Hidden;
	}

	// A player's pick, not the dialog filling or syncing a list (Godot's item_selected fires only for the player).
	bool ByPlayer(ESelectInfo::Type How) { return How != ESelectInfo::Direct; }

	UTextBlock* PageLabel(UWidgetTree* T, UVerticalBox* Page, const TCHAR* Name, const TCHAR* Key, bool bFirst)
	{
		UTextBlock* L = MakeText(T, LabelPx, PawTokens::UI_TEXT, false, Name);
		if (Key)
		{
			L->SetText(PawText::Ui(Key));
		}
		Page->AddChildToVerticalBox(L)->SetPadding(FMargin(0.0f, bFirst ? 0.0f : static_cast<float>(SettingsPageSeparation), 0.0f, 0.0f));
		return L;
	}

	UTextBlock* PageNote(UWidgetTree* T, UVerticalBox* Page, const TCHAR* Name, const TCHAR* Key)
	{
		UTextBlock* L = PageLabel(T, Page, Name, Key, false);
		L->SetAutoWrapText(false);
		L->SetWrapTextAt(static_cast<float>(SettingsWindowWidth - 2.0 * PausePadX - 2.0 * SettingsRingRoom)); // a fixed width (KB U/09 §3)
		return L;
	}

	USlider* PageSlider(UWidgetTree* T, UVerticalBox* Page, const TCHAR* Name, Pc::PcSettingsSlider Which)
	{
		USlider* S = T->ConstructWidget<USlider>(USlider::StaticClass(), Name);
		S->SetMinValue(0.0f);
		S->SetMaxValue(1.0f);
		S->SetStepSize(static_cast<float>(Pc::SettingsSliderStep(Which)));
		// Left / right move it at once (Godot's HSlider), no "press to lock" first; a drag lands on a step too.
		S->RequiresControllerLock = false;
		S->MouseUsesStep = true;
		S->IsFocusable = true;
		S->SetSliderBarColor(PawTokens::UI_TEXT_MUTED);
		S->SetSliderHandleColor(PawTokens::UI_BUTTON_FRAME);
		StyleSlider(S); // a thick bar, a big handle (playtest 2026-12-13, note 16)
		USizeBox* Box = T->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(*(FString(Name) + TEXT("Box"))));
		Box->SetMinDesiredHeight(static_cast<float>(SettingsSliderHeight));
		Box->SetContent(S);
		Page->AddChildToVerticalBox(Box)->SetPadding(FMargin(0.0f, static_cast<float>(SettingsPageSeparation), 0.0f, 0.0f));
		return S;
	}

	UPawButton* PageCheck(UWidgetTree* T, UVerticalBox* Page, const TCHAR* Name, const TCHAR* Key)
	{
		UPawButton* B = T->ConstructWidget<UPawButton>(PawUi::Resolve<UPawButton>(), Name);
		B->SetLabel(PawText::Ui(Key));
		B->SetLabelSize(SettingsCheckPx);
		B->SetAlignLeft(true);
		B->SetFlat(true);
		B->SetCheck(true, false);
		B->SetMinDimensions(0, static_cast<int32>(SettingsRowHeight));
		UVerticalBoxSlot* S = Page->AddChildToVerticalBox(B);
		S->SetHorizontalAlignment(HAlign_Left);
		S->SetPadding(FMargin(0.0f, static_cast<float>(SettingsPageSeparation), 0.0f, 0.0f));
		return B;
	}

	UComboBoxString* PageOption(UWidgetTree* T, UVerticalBox* Page, const TCHAR* Name)
	{
		UComboBoxString* C = T->ConstructWidget<UPawOption>(UPawOption::StaticClass(), Name);
		USizeBox* Box = T->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(*(FString(Name) + TEXT("Box"))));
		Box->SetMinDesiredHeight(static_cast<float>(SettingsRowHeight));
		Box->SetContent(C);
		Page->AddChildToVerticalBox(Box)->SetPadding(FMargin(0.0f, static_cast<float>(SettingsPageSeparation), 0.0f, 0.0f));
		return C;
	}

	UVerticalBox* MakePage(UWidgetTree* T, UOverlay* Pages, const TCHAR* Name)
	{
		UVerticalBox* P = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), Name);
		UOverlaySlot* S = Pages->AddChildToOverlay(P);
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Top);
		return P;
	}

	// Fills a list without it counting as the player's pick, and selects Index.
	void Fill(UComboBoxString* C, const TArray<FString>& Items, int32 Index)
	{
		if (!C)
		{
			return;
		}
		C->ClearOptions();
		for (const FString& I : Items)
		{
			C->AddOption(I);
		}
		C->SetSelectedIndex(Items.IsValidIndex(Index) ? Index : -1);
	}
}

UPawOption::UPawOption(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	using namespace PawUi;
	FSlateFontInfo LabelFont = GetFont();
	LabelFont.Size = FontPt(SettingsCheckPx);
	InitFont(LabelFont);
	InitForegroundColor(FSlateColor(PawTokens::UI_TEXT));
	// The theme's OptionButton: the theme button's plates (normal, hover, pressed, disabled; phase 6 slice 5a: the chrome) and
	// the theme's popup panel (PopupMenu: SBT_panel, its hover SBT_button_hover). The selection ring is the dialog's to paint
	// (UPawSettingsDialog::NativePaint): a combo box draws one brush per state.
	FComboBoxStyle Style = GetWidgetStyle();
	Style.ComboButtonStyle.ButtonStyle.Normal = Chrome(EPawChrome::ButtonNormal);
	Style.ComboButtonStyle.ButtonStyle.Hovered = Chrome(EPawChrome::ButtonHover);
	Style.ComboButtonStyle.ButtonStyle.Pressed = Chrome(EPawChrome::ButtonPressed);
	Style.ComboButtonStyle.ButtonStyle.Disabled = Chrome(EPawChrome::ButtonDisabled);
	Style.ComboButtonStyle.ButtonStyle.NormalForeground = FSlateColor(PawTokens::UI_TEXT);
	Style.ComboButtonStyle.ButtonStyle.HoveredForeground = FSlateColor(PawTokens::UI_TEXT);
	Style.ComboButtonStyle.ButtonStyle.PressedForeground = FSlateColor(PawTokens::UI_TEXT_MUTED);
	Style.ComboButtonStyle.ButtonStyle.DisabledForeground = FSlateColor(PawTokens::UI_TEXT_DISABLED);
	Style.ComboButtonStyle.MenuBorderBrush = Chrome(EPawChrome::Panel);
	Style.ComboButtonStyle.MenuBorderPadding = FMargin(14.0f, 12.0f); // SBT_panel content margins
	SetWidgetStyle(Style);
	SetContentPadding(FMargin(16.0f, 8.0f));
	FTableRowStyle Row = GetItemStyle();
	const FSlateBrush Plain = NoBrush();
	const FSlateBrush Lit = Chrome(EPawChrome::ButtonHover); // PopupMenu/styles/hover
	const FSlateBrush Picked = Rounded(PawTokens::UI_BUTTON_PRESSED, PawTokens::UI_FOCUS, 0.0f, 4.0f);
	Row.SetEvenRowBackgroundBrush(Plain).SetOddRowBackgroundBrush(Plain).SetEvenRowBackgroundHoveredBrush(Lit)
		.SetOddRowBackgroundHoveredBrush(Lit).SetActiveBrush(Picked).SetActiveHoveredBrush(Picked).SetInactiveBrush(Picked)
		.SetInactiveHoveredBrush(Picked).SetActiveHighlightedBrush(Lit).SetInactiveHighlightedBrush(Lit)
		.SetTextColor(FSlateColor(PawTokens::UI_TEXT)).SetSelectedTextColor(FSlateColor(PawTokens::UI_TEXT));
	SetItemStyle(Row);
	// Up / down leave the list for the next row (MenuFocus); A opens it, as Godot's OptionButton.
	SetEnableGamepadNavigationMode(true);
}

int32 UPawSettingsDialog::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Layer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	// The selection ring over a list (the theme's OptionButton focus: SBF_focus), as UPawButton paints its own.
	static const FSlateBrush Ring = PawUi::FocusRing();
	const FVector2f E(PawUi::FocusRingExpand, PawUi::FocusRingExpand);
	for (const UComboBoxString* List : { OutputOption.Get(), LanguageOption.Get(), WindowModeOption.Get(), ResolutionOption.Get(),
		QualityOption.Get(), MaxFpsOption.Get(), PromptsOption.Get(), DockSideOption.Get() })
	{
		if (OptionShowsRing(List))
		{
			// Paint space (the window), never GetCachedGeometry (tick space: the DESKTOP): with it the ring sat off the list by
			// the window's place on the desktop, in every windowed game (found 2026-11-23: +319, +117 px in a 1280x800 window).
			// The lists were painted just above (Super::NativePaint), so this is this frame's geometry.
			const FGeometry& G = List->GetPaintSpaceGeometry();
			FSlateDrawElement::MakeBox(OutDrawElements, Layer + 1, G.ToPaintGeometry(G.GetLocalSize() + 2.0f * E, FSlateLayoutTransform(-E)), &Ring,
				ESlateDrawEffect::None, Ring.GetTint(InWidgetStyle));
		}
	}
	return Layer + 1;
}

bool UPawSettingsDialog::OptionShowsRing(const UComboBoxString* List) const
{
	if (!List)
	{
		return false;
	}
	const UGameInstance* GI = GetGameInstance();
	const UPawInputDeviceSubsystem* Device = GI ? GI->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
	return UPawButton::RingRule(List->IsHovered(), List->HasAnyUserFocus() || List->HasFocusedDescendants(), Device && Device->LastWasPointer());
}

bool UPawSettingsDialog::Initialize()
{
	if (!HasAnyFlags(RF_ClassDefaultObject) && !WidgetTree && PawUi::BuildsInCode(this))
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
		UWidgetTree* T = WidgetTree;
		UOverlay* Root = T->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;

		// The scrim (Color(SKY base, 0.8)): it eats every click.
		Scrim = T->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Scrim"));
		Scrim->SetBrush(Rounded(PawTokens::INK.CopyWithNewOpacity(static_cast<float>(PauseScrimAlpha)), PawTokens::INK, 0.0f, 0.0f));
		Scrim->SetVisibility(ESlateVisibility::Visible);
		UOverlaySlot* ScrimSlot = Root->AddChildToOverlay(Scrim);
		ScrimSlot->SetHorizontalAlignment(HAlign_Fill);
		ScrimSlot->SetVerticalAlignment(VAlign_Fill);

		// The window: 1000 x 980 at the centre (StyleBoxFlat_window: paper, a 3 px ink frame, radius 10, margins 24 / 20).
		USizeBox* Size = T->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WindowSize"));
		Size->SetWidthOverride(static_cast<float>(SettingsWindowWidth));
		Size->SetHeightOverride(static_cast<float>(SettingsWindowHeight));
		UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size);
		SizeSlot->SetHorizontalAlignment(HAlign_Center);
		SizeSlot->SetVerticalAlignment(VAlign_Center);
		Window = T->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Window"));
		Window->SetBrush(Chrome(EPawChrome::Window)); // R3: the plum plate
		Window->SetPadding(PlatePadding(FMargin(static_cast<float>(PausePadX), static_cast<float>(PausePadY)), EPawChrome::Window));
		Window->SetVisibility(ESlateVisibility::Visible);
		Size->SetContent(Window);
		UVerticalBox* Body = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Body"));
		Window->SetContent(Body);
		const float Gap = static_cast<float>(PauseBodySeparation);

		// D18 (S4): SETTINGS as the concept's sticker title, yellow on its ink outline.
		Title = ButterTitle(MakeText(T, SettingsTitlePx, PawTokens::UI_SELECTED, false, TEXT("Title")), ButterTitleOutline);
		Title->SetJustification(ETextJustify::Center);
		Title->SetText(PawText::Ui(TEXT("SETTINGS_title")));
		Body->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

		// The section bar: one toggle per section, sharing the width.
		UHorizontalBox* Bar = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SectionBar"));
		Body->AddChildToVerticalBox(Bar)->SetPadding(FMargin(0.0f, Gap, 0.0f, 0.0f));
		const TCHAR* SectionNames[] = { TEXT("SectionAudio"), TEXT("SectionVideo"), TEXT("SectionControls"), TEXT("SectionGame") };
		UPawButton* Sections[4] = {};
		for (int32 I = 0; I < 4; ++I)
		{
			UPawButton* B = T->ConstructWidget<UPawButton>(PawUi::Resolve<UPawButton>(), SectionNames[I]);
			B->SetLabel(PawText::Ui(SectionKeys[I]));
			B->SetMinDimensions(0, static_cast<int32>(SettingsRowHeight));
			UHorizontalBoxSlot* S = Bar->AddChildToHorizontalBox(B);
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(I == 0 ? 0.0f : static_cast<float>(SettingsSectionSeparation), 0.0f, 0.0f, 0.0f));
			Sections[I] = B;
		}
		SectionAudio = Sections[0];
		SectionVideo = Sections[1];
		SectionControls = Sections[2];
		SectionGame = Sections[3]; // D-e: in a game only (ShowSection)

		// The HSeparator: the theme's separator (phase 6 slice 5a). Godot draws it 4 px tall, the texture's 2 + 2 px margins
		// and nothing between, so the line in the middle of ui_separator.svg never shows (finding F41).
		UBorder* Rule = T->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SectionSeparator"));
		Rule->SetBrush(Chrome(EPawChrome::Separator));
		USizeBox* RuleBox = T->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SectionSeparatorBox"));
		RuleBox->SetHeightOverride(static_cast<float>(SettingsRuleHeight));
		RuleBox->SetContent(Rule);
		Body->AddChildToVerticalBox(RuleBox)->SetPadding(FMargin(0.0f, Gap, 0.0f, 0.0f));

		// The pages share one place; one shows at a time. R4h: that place scrolls (at 150 % UI the window is the screen's
		// height and a page is taller than what is left above Close; the selection pulls its row into view).
		UScrollBox* PagesScroll = T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("PagesScroll"));
		PagesScroll->SetScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll);
		UVerticalBoxSlot* PagesSlot = Body->AddChildToVerticalBox(PagesScroll);
		PagesSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		PagesSlot->SetPadding(FMargin(0.0f, Gap, 0.0f, 0.0f));
		UOverlay* Pages = T->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Pages"));
		// Room for the selection ring, which the scroll box would clip (SettingsRingRoom).
		Cast<UScrollBoxSlot>(PagesScroll->AddChild(Pages))->SetPadding(FMargin(static_cast<float>(SettingsRingRoom)));

		AudioPage = MakePage(T, Pages, TEXT("AudioPage"));
		VolumeLabel = PageLabel(T, AudioPage, TEXT("VolumeLabel"), nullptr, true);
		VolumeSlider = PageSlider(T, AudioPage, TEXT("VolumeSlider"), Pc::PcSettingsSlider::Master);
		MusicLabel = PageLabel(T, AudioPage, TEXT("MusicLabel"), nullptr, false);
		MusicSlider = PageSlider(T, AudioPage, TEXT("MusicSlider"), Pc::PcSettingsSlider::Music);
		SfxLabel = PageLabel(T, AudioPage, TEXT("SfxLabel"), nullptr, false);
		SfxSlider = PageSlider(T, AudioPage, TEXT("SfxSlider"), Pc::PcSettingsSlider::Sfx);
		MuteCheck = PageCheck(T, AudioPage, TEXT("MuteCheck"), TEXT("SETTINGS_mute"));
		OutputLabel = PageLabel(T, AudioPage, TEXT("OutputLabel"), TEXT("SETTINGS_output"), false);
		OutputOption = PageOption(T, AudioPage, TEXT("OutputOption"));

		VideoPage = MakePage(T, Pages, TEXT("VideoPage"));
		LanguageLabel = PageLabel(T, VideoPage, TEXT("LanguageLabel"), TEXT("SETTINGS_language"), true);
		LanguageOption = PageOption(T, VideoPage, TEXT("LanguageOption"));
		// Playtest 2026-12-16 (note 1): Window mode before Resolution, which it greys for Borderless (Brine Time's order).
		WindowModeLabel = PageLabel(T, VideoPage, TEXT("WindowModeLabel"), TEXT("SETTINGS_window_mode"), false);
		WindowModeOption = PageOption(T, VideoPage, TEXT("WindowModeOption"));
		ResolutionLabel = PageLabel(T, VideoPage, TEXT("ResolutionLabel"), TEXT("SETTINGS_resolution"), false);
		ResolutionOption = PageOption(T, VideoPage, TEXT("ResolutionOption"));
		VsyncCheck = PageCheck(T, VideoPage, TEXT("VsyncCheck"), TEXT("SETTINGS_vsync"));
		QualityLabel = PageLabel(T, VideoPage, TEXT("QualityLabel"), TEXT("SETTINGS_quality"), false);
		QualityOption = PageOption(T, VideoPage, TEXT("QualityOption"));
		MaxFpsLabel = PageLabel(T, VideoPage, TEXT("MaxFpsLabel"), TEXT("SETTINGS_max_fps"), false);
		MaxFpsOption = PageOption(T, VideoPage, TEXT("MaxFpsOption"));
		EffectsCheck = PageCheck(T, VideoPage, TEXT("EffectsCheck"), TEXT("SETTINGS_effects"));

		ControlsPage = MakePage(T, Pages, TEXT("ControlsPage"));
		PromptsLabel = PageLabel(T, ControlsPage, TEXT("PromptsLabel"), TEXT("SETTINGS_prompts"), true);
		PromptsOption = PageOption(T, ControlsPage, TEXT("PromptsOption"));
		PromptsNote = PageNote(T, ControlsPage, TEXT("PromptsNote"), TEXT("SETTINGS_prompts_note"));
		DockSideLabel = PageLabel(T, ControlsPage, TEXT("DockSideLabel"), TEXT("SETTINGS_dock"), false);
		DockSideOption = PageOption(T, ControlsPage, TEXT("DockSideOption"));
		DockSideNote = PageNote(T, ControlsPage, TEXT("DockSideNote"), TEXT("SETTINGS_dock_note"));
		// controls_panel.gd, below the two lists.
		ControlsPanel = T->ConstructWidget<UPawControlsPanel>(PawUi::Resolve<UPawControlsPanel>(), TEXT("ControlsPanel"));
		ControlsPage->AddChildToVerticalBox(ControlsPanel)->SetPadding(FMargin(0.0f, static_cast<float>(SettingsPageSeparation), 0.0f, 0.0f));

		// D-e (playtest 2026-11-26, note 36): the loaded game's options.
		GamePage = MakePage(T, Pages, TEXT("GamePage"));
		AutoPickCheck = PageCheck(T, GamePage, TEXT("AutoPickCheck"), TEXT("SETTINGS_auto_pick"));

		// The bar (2026-12-16; Brine Time's Reset / Back / Apply): three buttons sharing the width, as the section bar's.
		UHorizontalBox* Footer = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("FooterBar"));
		UVerticalBoxSlot* FooterSlot = Body->AddChildToVerticalBox(Footer);
		FooterSlot->SetHorizontalAlignment(HAlign_Fill);
		FooterSlot->SetPadding(FMargin(0.0f, Gap, 0.0f, 0.0f));
		auto BarButton = [&](const TCHAR* Name, const TCHAR* Key, bool bFirst)
		{
			UPawButton* B = T->ConstructWidget<UPawButton>(PawUi::Resolve<UPawButton>(), Name);
			B->SetLabel(PawText::Ui(Key));
			B->SetMinDimensions(0, static_cast<int32>(SettingsRowHeight));
			UHorizontalBoxSlot* S = Footer->AddChildToHorizontalBox(B);
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(bFirst ? 0.0f : static_cast<float>(SettingsSectionSeparation), 0.0f, 0.0f, 0.0f));
			return B;
		};
		ResetButton = BarButton(TEXT("ResetButton"), TEXT("SETTINGS_reset"), true);
		CloseButton = BarButton(TEXT("CloseButton"), TEXT("SETTINGS_back"), false);
		ApplyButton = BarButton(TEXT("ApplyButton"), TEXT("SETTINGS_apply"), false);
	}
	const bool bOk = Super::Initialize();
	// The screen itself takes the keys when a click lands on nothing focusable (its scrim, a plate): Slate gives focus to
	// the first focusable widget under the click, and without this that was the game's viewport, so Back / Esc never
	// reached NativeOnPreviewKeyDown (playtest 2026-11-26, note 11; KB U/24).
	SetIsFocusable(true);
	if (bOk && PawUi::ShouldWire(this))
	{
		PawUi::UseAtlasIcons(this); // the asset's saved icon and plate brushes: the atlas's cells (one batch)
		OnLayoutReady();
	}
	return bOk;
}

void UPawSettingsDialog::OnLayoutReady()
{
	auto Click = [this](UPawButton* B, TFunction<void()> Do)
	{
		if (B)
		{
			B->OnClicked().AddWeakLambda(this, MoveTemp(Do));
		}
	};
	// D18 (S4): the thing to press when done on the yellow plate (the concept's): Apply since the bar (2026-12-16).
	if (CloseButton)
	{
		CloseButton->SetCallLook(false);
	}
	if (ApplyButton)
	{
		ApplyButton->SetCallLook(true);
	}
	Click(SectionAudio, [this]() { PressSection(Pc::PcSettingsSection::Audio); });
	Click(SectionVideo, [this]() { PressSection(Pc::PcSettingsSection::Video); });
	Click(SectionControls, [this]() { PressSection(Pc::PcSettingsSection::Controls); });
	Click(CloseButton, [this]() { PressClose(); });
	Click(ResetButton, [this]() { PressReset(); });
	Click(ApplyButton, [this]() { PressApply(); });
	Click(MuteCheck, [this]() { ToggleMute(); });
	Click(SectionGame, [this]() { PressSection(Pc::PcSettingsSection::Game); });
	Click(AutoPickCheck, [this]() { ToggleAutoPick(); });
	Click(VsyncCheck, [this]() { ToggleVsync(); });
	Click(EffectsCheck, [this]() { ToggleEffects(); });
	if (VolumeSlider) { VolumeSlider->OnValueChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnMasterSlider); }
	if (MusicSlider) { MusicSlider->OnValueChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnMusicSlider); }
	if (SfxSlider) { SfxSlider->OnValueChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnSfxSlider); }
	if (OutputOption) { OutputOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnOutputPicked); }
	if (WindowModeOption) { WindowModeOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnWindowModePicked); }
	if (ResolutionOption) { ResolutionOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnResolutionPicked); }
	if (QualityOption) { QualityOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnQualityPicked); }
	if (MaxFpsOption) { MaxFpsOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnFpsPicked); }
	if (PromptsOption) { PromptsOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnPromptsPicked); }
	if (DockSideOption) { DockSideOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnDockPicked); }
	if (LanguageOption)
	{
		LanguageOption->OnSelectionChanged.AddUniqueDynamic(this, &UPawSettingsDialog::OnLanguagePicked);
		// The asset was baked while the list was a door that could not open (phase 7): it opens now.
		LanguageOption->SetIsEnabled(true);
	}
	Dialog.Section = Pc::PcSettingsSection::Audio; // _ready(): show_section("Audio")
	FillOptions();
	ShowSection();
}

UPawSettingsSubsystem* UPawSettingsDialog::Settings() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
}

UPawSettingsDialog* UPawSettingsDialog::Open(UCommonActivatableWidgetStack* Modal, TFunction<void()> InOnClosed)
{
	if (!Modal)
	{
		return nullptr;
	}
	return Modal->AddWidget<UPawSettingsDialog>(PawUi::Resolve<UPawSettingsDialog>(), [&InOnClosed, Modal](UPawSettingsDialog& D)
	{
		D.OnClosed = MoveTemp(InOnClosed);
		D.Stack = Modal;
	});
}

TOptional<FUIInputConfig> UPawSettingsDialog::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

bool UPawSettingsDialog::CanTakeFocus() const
{
	return IsActivated() && GetOwningLocalPlayer() != nullptr;
}

void UPawSettingsDialog::NativeOnActivated()
{
	Super::NativeOnActivated();
	if (bAsking)
	{
		// Back from "Keep your changes?": the edit, the hold and the listening are as they were. Answered: it closes now
		// (CloseAfterQuestion runs next); Back there: the selection back on Back.
		bAsking = false;
		KeepQuestion.Reset();
		if (bCloseOnReturn)
		{
			bCloseOnReturn = false;
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
			{
				if (IsActivated())
				{
					DeactivateWidget();
				}
				return false;
			}));
			return;
		}
		RefreshBar();
		if (CanTakeFocus() && CloseButton)
		{
			CloseButton->SetFocus();
		}
		return;
	}
	if (UPawBobaSubsystem* Boba = UPawBobaSubsystem::Of(this))
	{
		Boba->Suppress(TEXT("settings"), true); // never over Settings (playtest 2026-12-13, notes 19 and 32)
	}
	// open(): the controls from the settings (without counting as changes), the tree paused, the page's first control.
	if (const UWorld* W = GetWorld())
	{
		if (UPawRealmSubsystem* R = W->GetSubsystem<UPawRealmSubsystem>())
		{
			R->SetPauseHold(PauseHolder, true);
		}
	}
	if (UPawSettingsSubsystem* S = Settings())
	{
		// What is kept now: a change shows at once and is kept only with Apply (2026-12-16).
		S->BeginEdit();
		if (!SettingsHandle.IsValid())
		{
			SettingsHandle = S->OnChanged.AddWeakLambda(this, [this]() { OnSettingsChanged(); });
		}
	}
	Sync();
	ShowSection();
}

FString UPawSettingsDialog::LanguageKey() const
{
	const UPawSettingsSubsystem* S = Settings();
	return S ? FString(UTF8_TO_TCHAR(S->Get().Language.c_str())) + TEXT("|") + S->GetLanguageApplied().Culture : FString();
}

void UPawSettingsDialog::OnSettingsChanged()
{
	// language_changed: every list's words again (only a new language: a slider's change leaves the lists alone).
	if (IsActivated() && LanguageKey() != ShownLanguage)
	{
		Sync();
	}
	// Any change (the dialog's own, the Controls panel's, Discard's): Apply live or not.
	if (IsActivated())
	{
		RefreshBar();
	}
}

void UPawSettingsDialog::NativeOnDeactivated()
{
	if (bAsking)
	{
		// Stepped aside for its own question (the stack shows one screen at a time): nothing closes.
		Super::NativeOnDeactivated();
		return;
	}
	if (UPawBobaSubsystem* Boba = UPawBobaSubsystem::Of(this))
	{
		Boba->Suppress(TEXT("settings"), false);
	}
	if (UPawSettingsSubsystem* S = Settings())
	{
		// Closed: anything not kept goes back (Back's Discard did it already; a close by any other way does it here).
		S->EndEdit();
		S->OnChanged.Remove(SettingsHandle);
	}
	SettingsHandle.Reset();
	if (const UWorld* W = GetWorld())
	{
		if (UPawRealmSubsystem* R = W->GetSubsystem<UPawRealmSubsystem>())
		{
			R->SetPauseHold(PauseHolder, false);
		}
	}
	Super::NativeOnDeactivated();
	// closed: however it was dismissed, once.
	TFunction<void()> Then = MoveTemp(OnClosed);
	OnClosed = nullptr;
	if (Then)
	{
		Then();
	}
}

// --- the controls from the settings ----------------------------------------------------------------------------------------

void UPawSettingsDialog::FillOptions()
{
	// The lists' words (rebuilt on a language change in Godot; here on every open, which is the same while there is one).
	const UPawSettingsSubsystem* S = Settings();
	const Pc::PcSettings P = S ? S->Get() : Pc::PcSettings();
	bSyncing = true;
	Fill(WindowModeOption, { Str(PawText::Ui(TEXT("SETTINGS_window_windowed"))), Str(PawText::Ui(TEXT("SETTINGS_window_borderless"))),
		Str(PawText::Ui(TEXT("SETTINGS_fullscreen"))) }, static_cast<int32>(P.WindowMode));
	// The window's monitor's own sizes (2026-12-16; Brine Time's list): refilled on every open (the window may be on another
	// monitor now).
	const Pc::PcIntSize Screen = S ? S->GetScreenSize() : Pc::PcIntSize{ 0, 0 };
	ResolutionSizes = Pc::SettingsResolutionList(S ? S->GetMonitorModes() : std::vector<Pc::PcIntSize>(), Screen, P.Resolution);
	TArray<FString> Items;
	for (const Pc::PcIntSize& R : ResolutionSizes)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("w"), PawText::Count(R.X));
		Args.Add(TEXT("h"), PawText::Count(R.Y));
		Items.Add(Str(PawText::Ui(TEXT("SETTINGS_resolution_size"), Args)));
	}
	Fill(ResolutionOption, Items, static_cast<int32>(Pc::SettingsResolutionSelected(ResolutionSizes, P, Screen)));
	Fill(QualityOption, { Str(PawText::Ui(TEXT("SETTINGS_quality_low"))), Str(PawText::Ui(TEXT("SETTINGS_quality_medium"))),
		Str(PawText::Ui(TEXT("SETTINGS_quality_high"))) }, static_cast<int32>(P.GraphicsQuality));
	Items.Reset();
	for (int64 I = 0; I < Pc::SettingsFpsOptionCount; ++I)
	{
		const int64 Fps = Pc::SettingsFpsOption(I);
		FFormatNamedArguments Args;
		Args.Add(TEXT("n"), PawText::Count(Fps));
		Items.Add(Str(Fps == 0 ? PawText::Ui(TEXT("SETTINGS_fps_unlimited")) : PawText::Ui(TEXT("SETTINGS_fps"), Args)));
	}
	Fill(MaxFpsOption, Items, static_cast<int32>(Pc::SettingsFpsSelected(P)));
	Fill(PromptsOption, { Str(PawText::Ui(TEXT("SETTINGS_prompts_auto"))), Str(PawText::Ui(TEXT("SETTINGS_prompts_keyboard"))),
		Str(PawText::Ui(TEXT("SETTINGS_prompts_xbox"))), Str(PawText::Ui(TEXT("SETTINGS_prompts_playstation"))),
		Str(PawText::Ui(TEXT("SETTINGS_prompts_steam_deck"))) }, static_cast<int32>(Pc::SettingsPromptsSelected(P)));
	Fill(DockSideOption, { Str(PawText::Ui(TEXT("SETTINGS_dock_left"))), Str(PawText::Ui(TEXT("SETTINGS_dock_right"))) },
		static_cast<int32>(Pc::SettingsDockSelected(P)));
	// _fill_language_option(): "System" (a translation), then the languages in their own names; the stored value selected,
	// else "System" (_select_language_item: a language no longer available shows as System).
	LanguageCodes = { FString(UTF8_TO_TCHAR(Pc::LocaleSystem)) };
	Items = { Str(PawText::Ui(TEXT("SETTINGS_language_system"))) };
	for (const FString& Code : PawText::Languages())
	{
		LanguageCodes.Add(Code);
		Items.Add(Str(PawText::LanguageLabel(Code)));
	}
	Fill(LanguageOption, Items, FMath::Max(LanguageCodes.IndexOfByKey(FString(UTF8_TO_TCHAR(P.Language.c_str()))), 0));
	// _fill_output_option(): refilled on every open (devices come and go): the system's devices, "Default" first.
	std::vector<std::string> System = { "Default" };
	if (const UPawAudioSubsystem* Audio = UPawAudioSubsystem::Of(this))
	{
		System.clear();
		for (const FString& Name : Audio->OutputDeviceList())
		{
			System.push_back(TCHAR_TO_UTF8(*Name));
		}
	}
	const Pc::PcSettingsOutputList Out = Pc::SettingsOutputList(System, P);
	OutputDevices.Reset();
	Items.Reset();
	for (const std::string& D : Out.Devices)
	{
		const FString Name = UTF8_TO_TCHAR(D.c_str());
		OutputDevices.Add(Name);
		Items.Add(D == "Default" ? Str(PawText::Ui(TEXT("SETTINGS_output_system"))) : Name);
	}
	Fill(OutputOption, Items, static_cast<int32>(Out.Selected));
	bSyncing = false;
}

void UPawSettingsDialog::RefreshVolumeLines()
{
	UTextBlock* Lines[3] = { VolumeLabel.Get(), MusicLabel.Get(), SfxLabel.Get() };
	const TCHAR* Keys[3] = { TEXT("SETTINGS_master"), TEXT("SETTINGS_music"), TEXT("SETTINGS_sfx") };
	USlider* Sliders[3] = { VolumeSlider.Get(), MusicSlider.Get(), SfxSlider.Get() };
	bSyncing = true;
	for (int32 I = 0; I < 3; ++I)
	{
		if (Lines[I])
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("n"), PawText::Count(Dialog.Percent[I]));
			Lines[I]->SetText(PawText::Ui(Keys[I], Args));
		}
		if (Sliders[I])
		{
			Sliders[I]->SetValue(static_cast<float>(Dialog.Slider[I]));
		}
	}
	bSyncing = false;
}

void UPawSettingsDialog::Sync()
{
	// _sync_from_settings(): every control from the stored value, firing nothing.
	const UPawSettingsSubsystem* S = Settings();
	const Pc::PcSettings P = S ? S->Get() : Pc::PcSettings();
	ShownLanguage = LanguageKey();
	Pc::SettingsDialogSync(Dialog, P);
	RefreshVolumeLines();
	FillOptions();
	if (MuteCheck) { MuteCheck->SetCheck(true, P.bMuted); }
	if (AutoPickCheck)
	{
		const UPawRealmSubsystem* R = GetWorld() ? GetWorld()->GetSubsystem<UPawRealmSubsystem>() : nullptr;
		AutoPickCheck->SetCheck(true, R && R->GetAutoPick());
	}
	if (VsyncCheck) { VsyncCheck->SetCheck(true, P.bVsync); }
	if (EffectsCheck) { EffectsCheck->SetCheck(true, P.bEffectsEnabled); }
	// open(): controls_panel.sync().
	if (ControlsPanel) { ControlsPanel->Sync(); }
	// Resolution means nothing while Borderless owns the window's size (it shows the screen's).
	if (ResolutionOption)
	{
		ResolutionOption->SetIsEnabled(!Pc::SettingsResolutionLocked(P));
	}
	RefreshBar();
}

// --- sections and the selection ------------------------------------------------------------------------------------------

UVerticalBox* UPawSettingsDialog::PageOf(Pc::PcSettingsSection Section) const
{
	switch (Section)
	{
	case Pc::PcSettingsSection::Audio: return AudioPage;
	case Pc::PcSettingsSection::Video: return VideoPage;
	case Pc::PcSettingsSection::Game: return GamePage;
	default: return ControlsPage;
	}
}

bool UPawSettingsDialog::IsInGame() const
{
	const UPawRealmSubsystem* R = GetWorld() ? GetWorld()->GetSubsystem<UPawRealmSubsystem>() : nullptr;
	return R && R->IsRunning();
}

void UPawSettingsDialog::ToggleAutoPick()
{
	UPawRealmSubsystem* R = GetWorld() ? GetWorld()->GetSubsystem<UPawRealmSubsystem>() : nullptr;
	if (R && IsInGame())
	{
		R->SetAutoPick(!R->GetAutoPick());
		AutoPickCheck->SetCheck(true, R->GetAutoPick());
	}
}

void UPawSettingsDialog::ShowSection()
{
	// show_section(): the page shown, its toggle pressed (the theme's pressed plate). The Game page only in a game (D-e).
	const bool bInGame = IsInGame();
	if (!bInGame && Dialog.Section == Pc::PcSettingsSection::Game)
	{
		Dialog.Section = Pc::PcSettingsSection::Audio;
	}
	if (SectionGame)
	{
		SectionGame->SetVisibility(bInGame ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	UPawButton* Toggles[4] = { SectionAudio.Get(), SectionVideo.Get(), SectionControls.Get(), SectionGame.Get() };
	for (int32 I = 0; I < 4; ++I)
	{
		const Pc::PcSettingsSection S = static_cast<Pc::PcSettingsSection>(I);
		if (UVerticalBox* Page = PageOf(S))
		{
			Page->SetVisibility(S == Dialog.Section ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (Toggles[I])
		{
			Toggles[I]->SetCallLook(S == Dialog.Section); // R4a: the open section on the Butter plate
		}
	}
	RefreshBar(); // Reset: none on the Game page
	FocusPage();
}

void UPawSettingsDialog::FocusPage()
{
	// _focus_page(): rewired on every section change (a hidden page's controls must not be in the loop). Opens on the
	// page's first control.
	WireFocus();
	if (CanTakeFocus())
	{
		if (UWidget* Target = FirstControl.IsValid() ? FirstControl.Get() : static_cast<UWidget*>(CloseButton.Get()))
		{
			Target->SetFocus();
		}
	}
}

void UPawSettingsDialog::WireFocus()
{
	// The section bar on top, then every live control of the page, one per row, then the bar (its greyed buttons left out:
	// a dead stop for a pad).
	TArray<TArray<UWidget*>> Rows;
	TArray<UWidget*> Bar;
	for (UPawButton* B : { SectionAudio.Get(), SectionVideo.Get(), SectionControls.Get(), SectionGame.Get() })
	{
		if (B && B->GetVisibility() != ESlateVisibility::Collapsed)
		{
			Bar.Add(B);
		}
	}
	Rows.Add(Bar);
	UWidget* First = nullptr;
	TArray<UWidget*> Controls;
	switch (Dialog.Section)
	{
	case Pc::PcSettingsSection::Audio:
		Controls = { VolumeSlider.Get(), MusicSlider.Get(), SfxSlider.Get(), MuteCheck.Get(), OutputOption.Get() };
		break;
	case Pc::PcSettingsSection::Video:
		Controls = { LanguageOption.Get(), WindowModeOption.Get(), ResolutionOption.Get(), VsyncCheck.Get(), QualityOption.Get(),
			MaxFpsOption.Get(), EffectsCheck.Get() };
		break;
	case Pc::PcSettingsSection::Game:
		Controls = { AutoPickCheck.Get() };
		break;
	default:
		Controls = { PromptsOption.Get(), DockSideOption.Get() };
		break;
	}
	for (UWidget* C : Controls)
	{
		// A door that cannot open (a disabled list) is a dead stop for a pad: MenuFocus.interactive() leaves it out.
		if (C && C->GetIsEnabled())
		{
			Rows.Add({ C });
			First = First ? First : C;
		}
	}
	// The binding table is a table: keyboard, controller and Reset side by side, so left and right move along a row.
	if (Dialog.Section == Pc::PcSettingsSection::Controls && ControlsPanel)
	{
		Rows.Append(ControlsPanel->FocusRows());
	}
	TArray<UWidget*> Footer;
	for (UPawButton* B : { ResetButton.Get(), CloseButton.Get(), ApplyButton.Get() })
	{
		if (B && (B->GetIsEnabled() || B == CloseButton.Get()))
		{
			Footer.Add(B);
		}
	}
	Rows.Add(Footer);
	Wired = WireRows(Rows);
	FirstControl = First;
}

void UPawSettingsDialog::RefreshBar()
{
	const UPawSettingsSubsystem* S = Settings();
	const bool bApply = S && S->HasUnkeptChanges();
	const bool bReset = Dialog.Section != Pc::PcSettingsSection::Game;
	bool bChanged = false;
	for (const TPair<UPawButton*, bool>& B : { TPair<UPawButton*, bool>(ApplyButton.Get(), bApply), TPair<UPawButton*, bool>(ResetButton.Get(), bReset) })
	{
		if (B.Key && B.Key->GetIsEnabled() != B.Value)
		{
			// The selection on a button going grey moves to Back first (a greyed button takes no keys).
			if (!B.Value && (B.Key->HasAnyUserFocus() || B.Key->HasFocusedDescendants()) && CloseButton && CanTakeFocus())
			{
				CloseButton->SetFocus();
			}
			B.Key->SetIsEnabled(B.Value);
			bChanged = true;
		}
	}
	if (bChanged && Wired.Num() > 0)
	{
		WireFocus();
	}
}

UWidget* UPawSettingsDialog::NativeGetDesiredFocusTarget() const
{
	return FirstControl.IsValid() ? FirstControl.Get() : static_cast<UWidget*>(CloseButton.Get());
}

void UPawSettingsDialog::PressSection(Pc::PcSettingsSection Section)
{
	Dialog.Section = Section;
	ShowSection();
}

void UPawSettingsDialog::StepSection(int64 Direction)
{
	Pc::SettingsDialogStepSection(Dialog, Direction, IsInGame() ? Pc::SettingsSectionCountInGame : Pc::SettingsSectionCount);
	ShowSection();
}

void UPawSettingsDialog::PressClose()
{
	if (!IsActivated() || bAsking)
	{
		return;
	}
	UPawSettingsSubsystem* S = Settings();
	if (S && S->HasUnkeptChanges() && Stack.IsValid())
	{
		// Brine Time's D-1115: "Keep your changes?" Keep / Discard; Back there stays in Settings. The question opens with
		// its No (Discard) selected, as every question does. The dialog steps aside for it (bAsking: not a close).
		bAsking = true;
		const TWeakObjectPtr<UPawSettingsDialog> Self(this);
		UPawConfirmDialog* Q = UPawConfirmDialog::Open(Stack.Get(), PawText::Ui(TEXT("SETTINGS_keep_question")),
			PawText::Ui(TEXT("SETTINGS_keep")), PawText::Ui(TEXT("SETTINGS_discard")),
			[Self]()
			{
				if (UPawSettingsDialog* D = Self.Get())
				{
					if (UPawSettingsSubsystem* Sub = D->Settings())
					{
						Sub->KeepEdit();
					}
					D->CloseAfterQuestion();
				}
			},
			[Self]()
			{
				if (UPawSettingsDialog* D = Self.Get())
				{
					if (UPawSettingsSubsystem* Sub = D->Settings())
					{
						Sub->DiscardEdit();
					}
					D->CloseAfterQuestion();
				}
			});
		if (Q)
		{
			Q->SetBackStays(true);
			KeepQuestion = Q;
			return;
		}
		bAsking = false; // no question could open: closing throws the changes away, as any other close does
	}
	DeactivateWidget();
}

void UPawSettingsDialog::CloseAfterQuestion()
{
	if (bAsking)
	{
		bCloseOnReturn = true; // still aside (a stack with a transition): it closes as it comes back
		return;
	}
	if (IsActivated())
	{
		DeactivateWidget();
	}
}

void UPawSettingsDialog::PressApply()
{
	if (UPawSettingsSubsystem* S = Settings(); S && S->HasUnkeptChanges())
	{
		S->KeepEdit();
		RefreshBar();
	}
}

void UPawSettingsDialog::PressReset()
{
	UPawSettingsSubsystem* S = Settings();
	if (!S || Dialog.Section == Pc::PcSettingsSection::Game)
	{
		return;
	}
	// The page's settings to their defaults (Brine Time's ResetTab), shown at once and kept with Apply like any change.
	// The Controls page: first the panel's own reset (the bindings, its switches and sliders, and its line "Every control
	// is back to its default."): its "Reset all controls" button left the page for this one (designer, 2026-12-16).
	if (Dialog.Section == Pc::PcSettingsSection::Controls && ControlsPanel)
	{
		ControlsPanel->PressResetAll();
	}
	Pc::PcSettings P = S->Get();
	if (Pc::SettingsResetSection(P, Dialog.Section, S->GetScreenSize()))
	{
		S->Replace(P);
		Sync();
	}
}

FReply UPawSettingsDialog::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	// settings_dialog.gd _process, through the input map: back closes; section_prev / section_next turn the page.
	// A key being BOUND is not a command: the Controls panel takes it first (Esc cancels the listening, not the dialog).
	if (PanelListening())
	{
		return ControlsPanel->CaptureKey(KeyEvent, true) ? FReply::Handled() : FReply::Unhandled();
	}
	const FKey K = KeyEvent.GetKey();
	if (!KeyEvent.IsRepeat())
	{
		if (PawInput::KeyIs(K, TEXT("back")))
		{
			PressClose();
			return FReply::Handled();
		}
		if (PawInput::KeyIs(K, TEXT("section_prev")))
		{
			StepSection(-1);
			return FReply::Handled();
		}
		if (PawInput::KeyIs(K, TEXT("section_next")))
		{
			StepSection(1);
			return FReply::Handled();
		}
	}
	return Super::NativeOnPreviewKeyDown(Geometry, KeyEvent);
}

bool UPawSettingsDialog::PanelListening() const
{
	return ControlsPanel && ControlsPanel->IsListening() && Dialog.Section == Pc::PcSettingsSection::Controls;
}

FReply UPawSettingsDialog::NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	if (PanelListening())
	{
		return ControlsPanel->CaptureKey(KeyEvent, false) ? FReply::Handled() : FReply::Unhandled();
	}
	return Super::NativeOnKeyUp(Geometry, KeyEvent);
}

FReply UPawSettingsDialog::NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	// A click while a cell listens is the panel's (a mouse button bound, or a controller cell's listening cancelled).
	if (PanelListening() && ControlsPanel->CaptureMouse(MouseEvent.GetEffectingButton(), true))
	{
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(Geometry, MouseEvent);
}

FReply UPawSettingsDialog::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	// Godot's wheel is a mouse BUTTON (4 up, 5 down): it cancels a controller cell's listening, and is never a binding.
	if (PanelListening() && MouseEvent.GetWheelDelta() != 0.0f
		&& ControlsPanel->CaptureMouse(MouseEvent.GetWheelDelta() > 0.0f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown, true))
	{
		return FReply::Handled();
	}
	return Super::NativeOnMouseWheel(Geometry, MouseEvent);
}

FReply UPawSettingsDialog::NativeOnAnalogValueChanged(const FGeometry& Geometry, const FAnalogInputEvent& Event)
{
	// A trigger being bound: its analog value decides (past half way).
	if (PanelListening() && ControlsPanel->CaptureAnalog(Event))
	{
		return FReply::Handled();
	}
	return Super::NativeOnAnalogValueChanged(Geometry, Event);
}

// --- the changes -----------------------------------------------------------------------------------------------------------

void UPawSettingsDialog::MoveSlider(Pc::PcSettingsSlider Which, double Value)
{
	UPawSettingsSubsystem* S = Settings();
	Pc::PcSettings P = S ? S->Get() : Pc::PcSettings();
	const bool bMoved = Pc::SettingsDialogMoveSlider(Dialog, P, Which, Value);
	if (bMoved && S)
	{
		switch (Which)
		{
		case Pc::PcSettingsSlider::Master: S->SetMasterVolume(P.MasterVolume); break;
		case Pc::PcSettingsSlider::Music: S->SetMusicVolume(P.MusicVolume); break;
		default: S->SetSfxVolume(P.SfxVolume); break;
		}
	}
	// The slider sits on its step either way (a drag between steps lands on one).
	RefreshVolumeLines();
}

void UPawSettingsDialog::OnMasterSlider(float Value) { if (!bSyncing) { MoveSlider(Pc::PcSettingsSlider::Master, Value); } }
void UPawSettingsDialog::OnMusicSlider(float Value) { if (!bSyncing) { MoveSlider(Pc::PcSettingsSlider::Music, Value); } }
void UPawSettingsDialog::OnSfxSlider(float Value) { if (!bSyncing) { MoveSlider(Pc::PcSettingsSlider::Sfx, Value); } }

void UPawSettingsDialog::ToggleMute()
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetMuted(!S->Get().bMuted);
		if (MuteCheck) { MuteCheck->SetCheck(true, S->Get().bMuted); }
	}
}

void UPawSettingsDialog::PickWindowMode(int32 Index)
{
	UPawSettingsSubsystem* S = Settings();
	if (!S || Index < 0 || Index >= Pc::SettingsWindowModeCount)
	{
		return;
	}
	S->SetWindowMode(static_cast<Pc::PcWindowMode>(Index));
	ShowPicked(WindowModeOption, Index);
	// Resolution greys at once for Borderless (Godot greyed it only as the dialog opened, so in the same visit a size picked
	// there changed nothing: F35, a Godot fault the port does not copy, D16) and shows the size the mode will use.
	if (ResolutionOption)
	{
		const bool bLive = !Pc::SettingsResolutionLocked(S->Get());
		ShowPicked(ResolutionOption, Pc::SettingsResolutionSelected(ResolutionSizes, S->Get(), S->GetScreenSize()));
		if (ResolutionOption->GetIsEnabled() != bLive)
		{
			ResolutionOption->SetIsEnabled(bLive);
			WireFocus(); // a greyed list is no stop for the pad
		}
	}
}

void UPawSettingsDialog::ToggleVsync()
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetVsync(!S->Get().bVsync);
		if (VsyncCheck) { VsyncCheck->SetCheck(true, S->Get().bVsync); }
	}
}

void UPawSettingsDialog::ToggleEffects()
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetEffectsEnabled(!S->Get().bEffectsEnabled);
		if (EffectsCheck) { EffectsCheck->SetCheck(true, S->Get().bEffectsEnabled); }
	}
}

void UPawSettingsDialog::ShowPicked(UComboBoxString* List, int64 Index)
{
	// The list shows the item picked (whoever picked it: a click, a key, a test), never counted as a second pick.
	if (List && List->GetSelectedIndex() != static_cast<int32>(Index))
	{
		bSyncing = true;
		List->SetSelectedIndex(static_cast<int32>(Index));
		bSyncing = false;
	}
}

void UPawSettingsDialog::PickResolution(int32 Index)
{
	if (UPawSettingsSubsystem* S = Settings(); S && Index >= 0 && Index < static_cast<int32>(ResolutionSizes.size()))
	{
		S->SetResolution(ResolutionSizes[Index]);
		ShowPicked(ResolutionOption, Pc::SettingsResolutionSelected(ResolutionSizes, S->Get(), S->GetScreenSize()));
	}
}

void UPawSettingsDialog::PickQuality(int32 Index)
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetGraphicsQuality(Index);
		ShowPicked(QualityOption, S->Get().GraphicsQuality);
	}
}

void UPawSettingsDialog::PickFps(int32 Index)
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetMaxFps(Pc::SettingsFpsOption(Index));
		ShowPicked(MaxFpsOption, Pc::SettingsFpsSelected(S->Get()));
	}
}

void UPawSettingsDialog::PickPrompts(int32 Index)
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetPromptStyle(UTF8_TO_TCHAR(Pc::SettingsPromptStyle(Index)));
		ShowPicked(PromptsOption, Pc::SettingsPromptsSelected(S->Get()));
	}
}

void UPawSettingsDialog::PickDock(int32 Index)
{
	if (UPawSettingsSubsystem* S = Settings())
	{
		S->SetDockSide(UTF8_TO_TCHAR(Pc::SettingsDockSide(Index)));
		ShowPicked(DockSideOption, Pc::SettingsDockSelected(S->Get()));
	}
}

void UPawSettingsDialog::PickOutput(int32 Index)
{
	if (UPawSettingsSubsystem* S = Settings(); S && OutputDevices.IsValidIndex(Index))
	{
		S->SetOutputDevice(OutputDevices[Index]);
		ShowPicked(OutputOption, Index);
	}
}

void UPawSettingsDialog::PickLanguage(int32 Index)
{
	// _on_language_selected(): SettingsManager.set_language(); its change fills every list again in the new language
	// (OnSettingsChanged; Godot refills the Language, Prompts and Dock lists on language_changed; here every list and line,
	// the same as an open).
	if (UPawSettingsSubsystem* S = Settings(); S && LanguageCodes.IsValidIndex(Index))
	{
		S->SetLanguage(LanguageCodes[Index]);
	}
}

void UPawSettingsDialog::OnLanguagePicked(FString, ESelectInfo::Type How)
{
	if (bSyncing || !ByPlayer(How) || !LanguageOption)
	{
		return;
	}
	// Refilling a list from inside its own selection callback re-enters it: the pick waits one tick.
	const int32 Index = LanguageOption->GetSelectedIndex();
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, Index](float)
	{
		PickLanguage(Index);
		return false;
	}));
}

void UPawSettingsDialog::OnOutputPicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && OutputOption) { PickOutput(OutputOption->GetSelectedIndex()); }
}
void UPawSettingsDialog::OnWindowModePicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && WindowModeOption) { PickWindowMode(WindowModeOption->GetSelectedIndex()); }
}
void UPawSettingsDialog::OnResolutionPicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && ResolutionOption) { PickResolution(ResolutionOption->GetSelectedIndex()); }
}
void UPawSettingsDialog::OnQualityPicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && QualityOption) { PickQuality(QualityOption->GetSelectedIndex()); }
}
void UPawSettingsDialog::OnFpsPicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && MaxFpsOption) { PickFps(MaxFpsOption->GetSelectedIndex()); }
}
void UPawSettingsDialog::OnPromptsPicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && PromptsOption) { PickPrompts(PromptsOption->GetSelectedIndex()); }
}
void UPawSettingsDialog::OnDockPicked(FString, ESelectInfo::Type How)
{
	if (!bSyncing && ByPlayer(How) && DockSideOption) { PickDock(DockSideOption->GetSelectedIndex()); }
}

// --- test views ------------------------------------------------------------------------------------------------------------

FText UPawSettingsDialog::GetVolumeLine(Pc::PcSettingsSlider Which) const
{
	const UTextBlock* L = Which == Pc::PcSettingsSlider::Master ? VolumeLabel.Get() : Which == Pc::PcSettingsSlider::Music ? MusicLabel.Get() : SfxLabel.Get();
	return L ? L->GetText() : FText::GetEmpty();
}

double UPawSettingsDialog::GetSliderValue(Pc::PcSettingsSlider Which) const
{
	const USlider* S = Which == Pc::PcSettingsSlider::Master ? VolumeSlider.Get() : Which == Pc::PcSettingsSlider::Music ? MusicSlider.Get() : SfxSlider.Get();
	return S ? S->GetValue() : -1.0;
}

bool UPawSettingsDialog::IsPageShown(Pc::PcSettingsSection Section) const
{
	return Shown(PageOf(Section));
}

UWidget* UPawSettingsDialog::GetPart(const TCHAR* Name) const
{
	return WidgetTree ? WidgetTree->FindWidget(FName(Name)) : nullptr;
}

UPawButton* UPawSettingsDialog::GetCheck(const TCHAR* Name) const { return Cast<UPawButton>(GetPart(Name)); }
UComboBoxString* UPawSettingsDialog::GetOption(const TCHAR* Name) const { return Cast<UComboBoxString>(GetPart(Name)); }
FText UPawSettingsDialog::GetTitleText() const { return Title ? Title->GetText() : FText::GetEmpty(); }
