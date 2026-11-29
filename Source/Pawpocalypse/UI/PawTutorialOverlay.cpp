#include "UI/PawTutorialOverlay.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "UI/PawIcons.h"
#include "UI/PawPrompts.h"
#include "UI/PawText.h"
#include "UI/PawTokens.h"
#include "UI/PawUiKit.h"
#include "UI/PawWidgets.h"

namespace
{
	// tutorial.gd's tap (WORKLIST-SLICE6 6d): the paw taps every 0.9 s, closed for 0.16 s, dipping 6 px at 0.88 scale.
	constexpr double TapPeriod = 0.9;
	constexpr double TapClosed = 0.16;
	constexpr double TapDipPx = 6.0;
	constexpr double TapScale = 0.88;
	constexpr double PawPx = 64.0;
	constexpr double LinePx = 22.0;            // the plate's line (Godot's 22 px ink)
	constexpr double LineWrap = 300.0;
	constexpr double Gap = 10.0;               // paw to target, plate to paw
	const TCHAR* PawIcon = TEXT("ui_icon_upgrade_paw_damage"); // the game's own paw (the Paw Damage icon)
}

bool UPawTutorialOverlay::Initialize()
{
	if (!HasAnyFlags(RF_ClassDefaultObject) && !WidgetTree && PawUi::BuildsInCode(this))
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
		Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;
		Paw = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Paw"));
		Paw->SetBrush(PawUi::IconBrush(PawIcon, PawPx));
		Paw->SetRenderTransformPivot(FVector2D(0.5, 1.0)); // the toes: the tap dips from them
		UCanvasPanelSlot* PS = Root->AddChildToCanvas(Paw);
		PS->SetSize(FVector2D(PawPx, PawPx));
		// The line on a paper plate (the game's small plate, ink text).
		Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Plate"));
		Plate->SetBrush(PawUi::Chrome(PawUi::EPawChrome::PlateSmall));
		Plate->SetPadding(PawUi::PlatePadding(FMargin(16.0f, 9.0f), PawUi::EPawChrome::PlateSmall));
		Line = WidgetTree->ConstructWidget<UPawPromptText>(PawUi::Resolve<UPawPromptText>(), TEXT("Line"));
		Line->TextPx = static_cast<float>(LinePx);
		Line->IconPx = static_cast<int32>(LinePx);
		Line->TextColour = PawTokens::UI_TEXT;
		Line->bCentred = false;
		Line->bHideWithPrompts = false;
		Line->WrapAt = static_cast<float>(LineWrap);
		Plate->SetContent(Line);
		UCanvasPanelSlot* LS = Root->AddChildToCanvas(Plate);
		LS->SetAutoSize(true);
	}
	const bool bOk = Super::Initialize();
	if (bOk)
	{
		SetVisibility(ESlateVisibility::HitTestInvisible); // never takes a click or the focus
		SetIsFocusable(false);
		if (PawUi::ShouldWire(this))
		{
			PawUi::UseAtlasIcons(this); // the asset's saved paw and plate brushes: the atlas's cells (one batch)
		}
		if (Paw)
		{
			Paw->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Plate)
		{
			Plate->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	return bOk;
}

void UPawTutorialOverlay::Show(const FBox2D& Target, const FText& Text)
{
	const FVector2D View = GetCachedGeometry().GetLocalSize().X > 0.0 ? GetCachedGeometry().GetLocalSize() : FVector2D(1920.0, 1080.0);
	// The paw left of the target, pointing at its middle (a target at the left edge: right of it).
	const FVector2D Mid = Target.GetCenter();
	const bool bLeft = Target.Min.X - Gap - PawPx >= 0.0;
	PawAt = FVector2D(bLeft ? Target.Min.X - Gap - PawPx : Target.Max.X + Gap, Mid.Y - PawPx * 0.5);
	PawAt.X = FMath::Clamp(PawAt.X, 0.0, FMath::Max(0.0, View.X - PawPx));
	PawAt.Y = FMath::Clamp(PawAt.Y, 0.0, FMath::Max(0.0, View.Y - PawPx));
	if (UCanvasPanelSlot* PS = Paw ? Cast<UCanvasPanelSlot>(Paw->Slot) : nullptr)
	{
		PS->SetPosition(PawAt);
	}
	if (Paw)
	{
		Paw->SetRenderScale(bLeft ? FVector2D(1.0, 1.0) : FVector2D(-1.0, 1.0)); // it faces the target
		Paw->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	const bool bLine = !Text.IsEmpty();
	if (Line && bLine)
	{
		Line->SetTemplate(Text);
	}
	if (Plate)
	{
		Plate->SetVisibility(bLine ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bLine)
		{
			Plate->ForceLayoutPrepass();
			const FVector2D Size = Plate->GetDesiredSize();
			// Beside the paw, away from the target; kept on screen.
			FVector2D At(bLeft ? PawAt.X - Gap - Size.X : PawAt.X + PawPx + Gap, Mid.Y - Size.Y * 0.5);
			if (At.X < 0.0)
			{
				At = FVector2D(PawAt.X, PawAt.Y + PawPx + Gap); // no room beside: under the paw
			}
			At.X = FMath::Clamp(At.X, 0.0, FMath::Max(0.0, View.X - Size.X));
			At.Y = FMath::Clamp(At.Y, 0.0, FMath::Max(0.0, View.Y - Size.Y));
			if (UCanvasPanelSlot* LS = Cast<UCanvasPanelSlot>(Plate->Slot))
			{
				LS->SetPosition(At);
			}
		}
	}
	if (!bShown)
	{
		TapClock = 0.0;
	}
	bShown = true;
}

void UPawTutorialOverlay::Hide()
{
	bShown = false;
	if (Paw)
	{
		Paw->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Plate)
	{
		Plate->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool UPawTutorialOverlay::IsCueShown() const
{
	return bShown && Paw && Paw->GetVisibility() != ESlateVisibility::Collapsed;
}

FText UPawTutorialOverlay::GetLine() const
{
	return Line && Plate && Plate->GetVisibility() != ESlateVisibility::Collapsed ? PawText::Verbatim(Line->GetNeutral()) : FText::GetEmpty();
}

void UPawTutorialOverlay::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bShown || !Paw)
	{
		return;
	}
	// The tap: closed (dipped, smaller) for the first TapClosed of every period.
	TapClock = FMath::Fmod(TapClock + InDeltaTime, TapPeriod);
	const bool bClosed = TapClock < TapClosed;
	const double S = bClosed ? TapScale : 1.0;
	const FVector2D Facing(Paw->GetRenderTransform().Scale.X < 0.0 ? -1.0 : 1.0, 1.0);
	Paw->SetRenderScale(FVector2D(Facing.X * S, S));
	Paw->SetRenderTranslation(FVector2D(0.0, bClosed ? TapDipPx : 0.0));
}
