#pragma once

// P4.4, the tutorial's cue (playtest 2026-11-26, note 7; PawCore PcTutorial has the rules): a paw that taps on the ONE
// thing to do next, and at most one short line on a paper plate beside it. In the viewport above the HUD, the card hand
// and the skill tree, under nothing that takes input: it takes none (hit-test invisible, never focusable).
//
// A WIDGET BLUEPRINT (WBP_TutorialOverlay; PawWidgets.h): Root, Paw, Plate, Line bound by name. The HUD drives it
// (UPawHudScreen::TickTutorial): Show(at, line) each think, Hide() when no step is up.

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "PawTutorialOverlay.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UPawPromptText;

UCLASS()
class PAWPOCALYPSE_API UPawTutorialOverlay : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	// The cue at Target (a rect in this widget's own space, which is the viewport's): the paw on its left edge's middle,
	// tapping; the line on its plate on the side with room. An empty line shows the paw alone.
	void Show(const FBox2D& Target, const FText& Line);
	void Hide();

	// What the tests read.
	bool IsCueShown() const;
	FText GetLine() const;
	FVector2D GetPawAt() const { return PawAt; }

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> Root;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Paw;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Plate;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPawPromptText> Line;

	FVector2D PawAt = FVector2D::ZeroVector;
	double TapClock = 0.0;
	bool bShown = false;
};
