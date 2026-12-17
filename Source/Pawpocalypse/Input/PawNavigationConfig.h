#pragma once

// Godot's GUI navigation (its ui_up / ui_down / ui_left / ui_right / ui_accept / ui_cancel actions, as the project overrides
// them) for Slate (docs/05 §3): the keys that move the selection, press it and back out are the map's, not Slate's defaults.
// Godot adds W / A / S / D to the arrows and the D-pad, and keypad Enter to Enter / Space / A; Slate alone has neither. The
// sticks past the ui_* dead zone navigate, as Slate's analog navigation does. Tab keeps moving the selection (Godot's
// built-in ui_focus_next).
//
// BOTH STICKS (designer, 2026-12-13, playtest note 23: "the menus and pause and cards and skill tree should work with both
// sticks"): either stick moves the selection in every menu. One exception: while the field is in play (the HUD's dock
// live, nothing paused) the STEER stick is the cat's alone, and only the menu's stick moves the dock.
//
// Read from the live bindings (PawInput::KeysOf), so a remap (slice 4) reaches the menus with a new config. Installed by the
// game instance in a game (FSlateApplication::SetNavigationConfig), never in the editor: it would change the editor's own UI.

#include "CoreMinimal.h"
#include "Framework/Application/NavigationConfig.h"

class PAWPOCALYPSE_API FPawNavigationConfig : public FNavigationConfig
{
public:
	// FieldSteered: whether the field is in play now (asked on every stick event); none: never.
	explicit FPawNavigationConfig(TFunction<bool()> InFieldSteered = nullptr);

	// What a key does in a menu (the tests read it): a direction, or Invalid.
	EUINavigation DirectionOf(const FKey& Key) const;
	// Accept, Back, or Invalid.
	EUINavigationAction ActionOf(const FKey& Key) const;
	float AnalogThreshold() const { return AnalogNavigationVerticalThreshold; }
	// Whether a stick axis moves the selection now (the tests read it): left / right, up / down.
	bool NavigatesAcrossOn(const FKey& Axis) const { return IsAnalogHorizontalKey(Axis); }
	bool NavigatesAlongOn(const FKey& Axis) const { return IsAnalogVerticalKey(Axis); }

protected:
	virtual bool IsAnalogHorizontalKey(const FKey& InKey) const override;
	virtual bool IsAnalogVerticalKey(const FKey& InKey) const override;

private:
	bool SteerOnly(const FKey& Axis) const; // the steer stick's axis while the field is in play
	TFunction<bool()> FieldSteered;
};
