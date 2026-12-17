#pragma once

// The small kit every screen is built from (docs/05 §7; KB U/09 §4): the theme's nine-patch chrome where Godot's theme draws
// it (phase 6 slice 5a), rounded-box brushes with an ink frame where Godot draws a StyleBoxFlat, text blocks in the palette,
// the progress bar. Colours come only from PawTokens (generated); sizes from PawUiConstants.

#include "CoreMinimal.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "Rendering/SlateRenderTransform.h"
#include "Styling/SlateTypes.h"

class FPawFxCanvas;
class FSlateWindowElementList;
class UTextBlock;
class UProgressBar;
class USlider;
class UWidget;
class UWidgetTree;

namespace PawUi
{
	// Godot's font_size is pixels; Slate's is points at 96 DPI.
	inline float FontPt(double GodotPx) { return static_cast<float>(GodotPx * 0.75); }

	// A filled rounded box with an ink frame (Width 0 = no frame).
	FSlateBrush Rounded(const FLinearColor& Fill, const FLinearColor& Frame, float FrameWidth, float Radius);
	// The same with its own corner radii (top-left, top-right, bottom-right, bottom-left): a card's header band.
	FSlateBrush RoundedCorners(const FLinearColor& Fill, const FLinearColor& Frame, float FrameWidth, const FVector4& Radii);
	// A brush that draws nothing (a default FSlateBrush draws white: KB U/09 §3).
	FSlateBrush NoBrush();

	// THE CHROME (phase 6 slice 5a): pawpocalypse_theme.tres's StyleBoxTextures over Godot's own SVGs, rasterised at the SVG's
	// own size (tools/raster_svg.py group chrome; tools/import_art.py chrome -> /Game/Pawpocalypse/Art/UI/Chrome/T_<name>).
	// Godot draws texture_margin 1:1 in the source and on screen; a Box brush does the same with ImageSize = the SVG's size and
	// Margin = texture_margin / size per side. Only what Godot's theme draws wears it: a screen that overrides the theme with
	// a StyleBoxFlat (the dock, the title's and the pause menu's windows, the toast, the boss panel) keeps its Rounded brush.
	// ui_dock.svg has no entry: hud.tscn's DockPanel overrides it, so Godot draws it nowhere.
	// RESTYLE R3's shapes (2026-11-08): the pieces are tools/art/sweet_ui.py's plum plates (a Deep Plum edge, one solid shadow
	// straight down INSIDE the bottom margin, the pressed button sunk onto it), the margins read off those drawings, and the
	// plates the code drew as flat rounded boxes (the dock, the windows, the boss panel, the tree's plates, the title's, the
	// toast, the zone plate) wear them too: a rounded box cannot carry a shadow. PlatePadding keeps content off the shadow.
	enum class EPawChrome : uint8
	{
		ButtonNormal, ButtonHover, ButtonPressed, ButtonDisabled, // Button / OptionButton (and PopupMenu's hover)
		Panel,                                                    // Panel, PanelContainer, PopupMenu's panel
		Window,                                                   // the WindowPanel variation (the job picker, the victory)
		BarTrack, BarFill,                                        // ProgressBar background / fill
		Separator,                                                // HSeparator
		PlateSmall,                                               // R3: the small plate (the toast, the zone plate)
		ButtonSelected,                                           // R4a: the held toggle (the open tab), Butter, sunk
		ButtonPrimary,                                            // D18 (S4): the raised yellow, the thing to press (a price)
		Count
	};
	struct FPawChromeSpec
	{
		const TCHAR* Name;        // the SVG's stem; the texture is T_<Name>
		int32 Width, Height;      // the SVG's size, px
		int32 Left, Top, Right, Bottom; // texture_margin_*, px
		int32 Shadow;             // R3: the solid shadow drawn below the plate, inside the bottom margin, px
	};
	// R3: the transparent gap the plates keep all round inside their texture, px; the Deep Plum edge's width inside it.
	inline constexpr int32 ChromeGap = 1;
	inline constexpr int32 ChromeEdge = 3; // sweet_ui.EDGE_W
	const FPawChromeSpec& ChromeSpec(EPawChrome Which);
	FString ChromeTexturePath(EPawChrome Which); // the object path of T_<Name>
	// The Box brush for a piece of chrome; its texture loaded once (a missing texture leaves the brush empty: the
	// Pawpocalypse.UI.Chrome test names it).
	FSlateBrush Chrome(EPawChrome Which);
	// Content margins measured from a plate's EDGE -> a border's padding on that plate: the gap on every side and the shadow
	// below added, so the content sits centred on the plate and never on its shadow (R3).
	FMargin PlatePadding(const FMargin& Content, EPawChrome Which);
	// The theme button's content margins on its plate (16 x 6, the label raised by half the 4 px shadow: 16 / 4 / 16 / 8).
	inline FMargin ButtonContentPadding() { return FMargin(16.0f, 4.0f, 16.0f, 8.0f); }
	// R4a: a fill laid over a button's content (its Plate: the call's Butter) reaches out to the plate's FACE exactly: the
	// content margins less the gap and the edge (and the 4 px shadow below), so the Deep Plum edge stays round it.
	inline FMargin ButtonFacePadding()
	{
		const FMargin C = ButtonContentPadding();
		const float In = static_cast<float>(ChromeGap + ChromeEdge);
		return FMargin(In - C.Left, In - C.Top, In - C.Right, In + 4.0f - C.Bottom);
	}
	inline constexpr float ButtonFaceRadius = 6.0f; // the plate's radius 9 less its edge
	// The focus ring: no fill, FocusRingWidth px of UI_FOCUS (Sticker Box's focus blue #3D7BFF, palette.py "focus"; Butter in
	// R4a; Godot's SBF_focus was 3 px coral), corner radius 12, drawn FocusRingExpand px outside the control. A button paints
	// it over its plate when selected (UPawButton::NativePaint); the settings dialog over its lists, in paint space.
	FSlateBrush FocusRing();
	inline constexpr float FocusRingWidth = 4.0f;
	inline constexpr float FocusRingExpand = 4.0f;

	// Godot's Color.from_hsv(h, s, v) (sRGB, as every Godot colour), in Slate's linear space.
	FLinearColor FromHsv(double H, double S, double V);

	// The theme's WindowPanel plate (Chrome Window) and its content margins (SBT_window: 22 / 20).
	FSlateBrush WindowBrush();
	FMargin WindowPadding();

	// A text block in the palette. bOverField: the light fill and ink outline every label over the live field wears
	// (hud.gd _outline_over_playfield); the dock's text sits on paper and needs none.
	// Name: the widget's name (a bound part carries its property's name, so a Widget Blueprint binds it: PawWidgets.h).
	UTextBlock* MakeText(UWidgetTree* Tree, double GodotPx, const FLinearColor& Colour, bool bOverField = false, FName Name = NAME_None);
	void SetTextColour(UTextBlock* Text, const FLinearColor& Colour);
	// A title or a number (the plum spec): the font's Black weight; with a solid Deep Plum shadow straight down when the text
	// wears an outline (light text). Its words, size and colour stay. Returns the text, for chaining at the call site.
	UTextBlock* Heavy(UTextBlock* Text);
	// R4g: a screen's title as the boards draw it: Butter, Black, an ink outline of Outline px and the solid shadow.
	UTextBlock* ButterTitle(UTextBlock* Text, int32 Outline);
	inline constexpr int32 ButterTitleOutline = 3;

	// A bar: a framed track and a rounded fill. Never takes input.
	UProgressBar* MakeBar(UWidgetTree* Tree, const FLinearColor& Track, const FLinearColor& Fill, const FLinearColor& Frame,
		float FrameWidth, float Radius, FName Name = NAME_None);
	void SetBarFill(UProgressBar* Bar, const FLinearColor& Fill, float Radius);
	// The theme's ProgressBar: the chrome's track and fill (Godot's bars that keep the theme: the wave bar).
	UProgressBar* MakeThemeBar(UWidgetTree* Tree, FName Name = NAME_None);
	// A slider in the game's look (playtest 2026-12-13, note 16: the engine's 2 px bar and 8 x 14 handle were hard to grab): a
	// SliderBarThickness bar and a SliderThumbWidth x SliderThumbHeight handle, both rounded with an ink frame. Their colours
	// stay the slider's bar and handle colours, which tint these white brushes.
	void StyleSlider(USlider* Slider);
	// A Godot ProgressBar's value and fill (phase 6 slice 5d). Range.set_value snaps the value to the bar's step from 0 (a
	// ProgressBar's default 0.01; the XP bar's 0.0001) and holds it in 0..1; Godot then draws the fill StyleBox
	// round(r * (w - m)) + m wide, nothing below one px (m: the fill style's minimum width: 16 for the theme's nine-patch, 0
	// for a flat fill), both caps kept: MakeBar sets UMG's Scale fill style (Mask cut the cap off square). Needs the bar's
	// laid-out width (before its first layout: the plain ratio). Returns the value the bar kept.
	double SetBarValue(UProgressBar* Bar, double Value, double Step, double FillMinWidth);
	double ThemeFillMinWidth();
	inline constexpr double XpBarStep = 0.0001; // hud.tscn XPBar/Bar step

	// Paints a canvas of Godot draw calls (FPawFxCanvas: phase 6's effects, the rainbows, the tree's sky) in Slate at Layer,
	// in the space of Transform (a geometry's accumulated render transform); its sRGB vertex colours as they are.
	void PaintCanvas(const FPawFxCanvas& Canvas, FSlateWindowElementList& Out, int32 Layer, const FSlateRenderTransform& Transform);

	// MenuFocus.wire() (menu_focus.gd): a screen described as ROWS (top to bottom, each left to right) gets explicit
	// navigation on every widget, wrapping at every edge so focus never leaves the screen. Collapsed or hidden widgets and
	// rows left empty drop out first. Up / down land on the widget of the next row nearest in x, rows centred and their
	// widgets of equal width (the card pick's hand, its Banish row, the Reroll button): Godot measures the laid-out rects,
	// which for such rows is the same as comparing (k + 0.5) / count. Returns the wired widgets in reading order.
	TArray<UWidget*> WireRows(const TArray<TArray<UWidget*>>& Rows);
	// The widget of Row nearest (by centred share) to the From-th of FromCount.
	int32 NearestInRow(int32 RowCount, int32 From, int32 FromCount);
}
