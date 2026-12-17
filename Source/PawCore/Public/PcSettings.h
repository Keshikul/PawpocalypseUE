#pragma once

// The player's preferences (Godot settings_manager.gd, and the rules of settings_dialog.gd; proven against both, fixture
// `settings`). Per machine, never in the save: wiping a game keeps the volume. The game module stores the file
// (UPawSettingsSubsystem), applies what the engine owns (the window, V-Sync, the frame cap) and draws the dialog
// (UPawSettingsDialog); everything that decides a value is here.
//
// The file is Godot's settings.cfg format (ConfigFile: [section] then key=value), read the way load_settings() reads it:
// a key missing keeps the value already held, and only the values Godot clamps are clamped (volumes are NOT: a file can hold
// 1.3, and the dialog then says 130%). A value of the wrong kind keeps the value already held (Godot would stop on it).
// [bindings] (the remapping, PcBindings) is read as Godot reads it: a list per action is kept, anything else is dropped. A
// list that is not of flat dictionaries (Godot keeps it, then fails on it when it applies) is dropped here too.

#include "PcBindings.h"
#include "PcCore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Pc
{
	struct PcIntSize
	{
		int64_t X = 0;
		int64_t Y = 0;
		bool operator==(const PcIntSize& O) const { return X == O.X && Y == O.Y; }
		bool operator!=(const PcIntSize& O) const { return !(*this == O); }
	};

	// The window (playtest 2026-12-16, note 1; the designer: Brine Time's settings as the blueprint). Windowed: a window of
	// the chosen size. Borderless: a window over the whole screen at the screen's own size (the Resolution list is greyed).
	// Fullscreen: the screen itself switches to the chosen size. Stored by name ([video] window_mode).
	enum class PcWindowMode : uint8_t { Windowed, Borderless, Fullscreen };
	constexpr int64_t SettingsWindowModeCount = 3;

	struct PcSettings
	{
		// Audio. Three sliders, not one: music and effects are the two things players want apart.
		double MasterVolume = 1.0;
		double MusicVolume = 0.45;
		double SfxVolume = 1.0;
		bool bMuted = false;
		std::string OutputDevice = "Default"; // the device by the name the system lists, or "Default": follow the system
		// Video. A file from before 2026-12-16 has no window_mode: its fullscreen=true reads as Borderless (what that box
		// was), false as Windowed. Both old keys are still written (an older build reads them).
		PcWindowMode WindowMode = PcWindowMode::Windowed;
		bool bVsync = true;
		int64_t GraphicsQuality = 2;          // 0 Low, 1 Medium, 2 High: how much transient effect work is allowed
		int64_t MaxFps = 0;                   // 0 = unlimited (V-Sync already paces an idle screen)
		bool bEffectsEnabled = true;
		std::string Language = "system";
		// The size in Windowed (the window's client area) and Fullscreen (the screen's mode): [video] resolution_width and
		// resolution_height. A file without them reads resolution_index, an index into the first try's five sizes.
		PcIntSize Resolution = { 1920, 1080 };
		// Game
		int64_t LastSlot = 0;                 // the slot in play last: a machine preference, not progression
		bool bConfirmReawaken = true;
		bool bTutorialTips = true;
		// Controls
		std::string PromptStyle = "auto";
		std::string DockSide = "right";      // settings_manager.gd: right by default (designer, 2026-11-09)
		bool bShowPrompts = true;
		bool bSwapConfirmBack = false;
		bool bSwapSticks = false;            // saved, never read (designer, 2026-12-13: the sticks follow DockSide; SettingsSteerOnLeftStick)
		bool bInvertX = false;
		bool bInvertY = false;
		double CursorSpeed = 1.0;
		double StickDeadzone = 0.2;
		// [bindings]: the actions the player rebound, as saved (PcBindings: only what differs from the defaults).
		PcSavedBindings Bindings;
	};

	// The first try's five window sizes (1280x720 .. 3840x2160): what an old file's resolution_index means, and what that
	// key still says (the largest of them that fits the chosen size, else the first).
	constexpr int64_t SettingsResolutionCount = 5;
	PAWCORE_API PcIntSize SettingsLegacyResolution(int64_t Index);     // clamped
	PAWCORE_API int64_t SettingsLegacyResolutionIndex(PcIntSize Size);
	// The window mode's name in the file (windowed, borderless, fullscreen); false for any other word (Out kept).
	PAWCORE_API const char* SettingsWindowModeName(PcWindowMode Mode);
	PAWCORE_API bool SettingsWindowModeFromName(const std::string& Name, PcWindowMode& Out);
	// A stored size is held to SettingsMinWindow .. SettingsMaxResolution each way (a hand-edited file).
	constexpr int64_t SettingsMaxResolution = 16384;

	// --- the Resolution list (2026-12-16; Brine Time's KCOptionsScreen::BuildGraphics) --------------------------------------
	// The monitor's own sizes (its display modes) at least SettingsListMinWidth wide and none larger than the screen (a
	// window that big hangs off it), plus the chosen size fitted to the screen and the screen's own size; no repeats,
	// largest first (by width, then height). A screen of unknown size (0) filters nothing.
	constexpr int64_t SettingsListMinWidth = 1280;
	PAWCORE_API std::vector<PcIntSize> SettingsResolutionList(const std::vector<PcIntSize>& Modes, PcIntSize Screen, PcIntSize Chosen);
	// A size larger than the screen either way becomes the screen's size; one that fits (or an unknown screen) is kept.
	PAWCORE_API PcIntSize SettingsFitToDesktop(PcIntSize Size, PcIntSize Screen);
	// Borderless: the window is the screen's size, so the list is greyed and shows that size.
	PAWCORE_API bool SettingsResolutionLocked(const PcSettings& S);
	PAWCORE_API PcIntSize SettingsResolutionShown(const PcSettings& S, PcIntSize Screen);
	// The row of List the list shows selected: the shown size's, else the first.
	PAWCORE_API int64_t SettingsResolutionSelected(const std::vector<PcIntSize>& List, const PcSettings& S, PcIntSize Screen);

	// --- the dialog's Apply (2026-12-16; Brine Time's D-1115) ----------------------------------------------------------------
	// Every setting the dialog changes is the same in both (all but last_slot, which saving a game moves).
	PAWCORE_API bool SettingsSame(const PcSettings& A, const PcSettings& B);
	// The window's settings (mode, size, V-Sync, the frame cap) are the same: Apply leaves the window alone.
	PAWCORE_API bool SettingsVideoSame(const PcSettings& A, const PcSettings& B);
	constexpr int64_t SettingsFpsOptionCount = 6;
	PAWCORE_API int64_t SettingsFpsOption(int64_t Index);             // 0 (Unlimited), 30, 60, 120, 144, 240
	constexpr int64_t SettingsPromptStyleCount = 5;
	PAWCORE_API const char* SettingsPromptStyle(int64_t Index);       // auto, keyboard, xbox, playstation, steam_deck
	constexpr int64_t SettingsDockSideCount = 2;
	PAWCORE_API const char* SettingsDockSide(int64_t Index);          // left, right
	constexpr int64_t SettingsSlotCount = 5;                          // last_slot is clamped to 0..4
	constexpr int64_t SettingsQualityCount = 3;
	PAWCORE_API PcIntSize SettingsMinWindow();                        // 1024 x 600: never shrink a window below it
	constexpr double SettingsCursorSpeedMin = 0.5, SettingsCursorSpeedMax = 2.0;
	// Godot keeps both ranges in a Vector2, whose parts are 32-bit floats: the dead zone's floor is float(0.05), measured.
	constexpr double SettingsDeadzoneMin = static_cast<double>(0.05f), SettingsDeadzoneMax = static_cast<double>(0.5f);

	// load_settings(): the file read over S (a missing key keeps S's value). False when the text is not a settings file at
	// all (nothing read); S is then untouched.
	PAWCORE_API bool SettingsLoad(const std::string& Text, PcSettings& S);
	// save_settings(): the whole file, in Godot's layout; doubles written so they read back exactly.
	PAWCORE_API std::string SettingsWrite(const PcSettings& S);

	// The setters' own clamps (set_*): what a value becomes once stored.
	PAWCORE_API double SettingsClampVolume(double V);                 // 0..1
	PAWCORE_API int64_t SettingsClampQuality(int64_t V);              // 0..2
	PAWCORE_API int64_t SettingsClampFps(int64_t V);                  // >= 0
	// Q10 (designer, 2026-11-23: "try to fix"): the frame cap while the game's window is not active (unfocused or
	// minimised; an idle game is left running for hours): the background rate, or the cap already in force where that is
	// lower (0 = no cap). A background rate of 0 leaves the cap as it is. The fixed-step simulation keeps time exactly.
	PAWCORE_API int64_t BackgroundFrameCap(int64_t Cap, int64_t BackgroundFps);
	PAWCORE_API int64_t SettingsClampSlot(int64_t V);                 // 0..4
	PAWCORE_API int64_t SettingsClampResolution(int64_t V);           // 0..4 (an old file's resolution_index)
	PAWCORE_API bool SettingsIsPromptStyle(const std::string& V);
	PAWCORE_API bool SettingsIsDockSide(const std::string& V);
	// The sticks follow the menu's side (designer, 2026-12-13: "The menu's stick is on the menu's side"): with the menu on
	// the right (the default) the LEFT stick moves the cat and the right one drives the menu; on the left they swap. The
	// saved swap_sticks switch is gone from the page and is not read.
	PAWCORE_API bool SettingsSteerOnLeftStick(const PcSettings& S);

	// effect_budget(): how much decorative effect the settings allow, 0..1 (Effects off: 0; Low 0.35, Medium 0.70, High 1).
	PAWCORE_API double EffectBudget(const PcSettings& S);

	// fit_to_screen(): the largest CLIENT area that fits once the decorations are added, never below the minimum window; a
	// screen with no size leaves the target alone.
	PAWCORE_API PcIntSize FitToScreen(PcIntSize Target, PcIntSize Usable, PcIntSize Decoration);
	// centred_position(): top-left for a centred window, never off the top or left of the screen.
	PAWCORE_API PcIntSize CentredPosition(PcIntSize ScreenPos, PcIntSize ScreenSize, PcIntSize Size);

	// --- the dialog (settings_dialog.gd) -------------------------------------------------------------------------------
	enum class PcSettingsSlider : uint8_t { Master, Music, Sfx };
	// Audio, Video, Controls (the first try's three, always there) and, since D-e (2026-11-26), Game: what the loaded game
	// keeps (auto-pick), shown only in a game.
	enum class PcSettingsSection : uint8_t { Audio, Video, Controls, Game };
	constexpr int64_t SettingsSectionCount = 3;
	constexpr int64_t SettingsSectionCountInGame = 4;

	struct PcSettingsDialog
	{
		// What the sliders hold (snapped to their step, clamped to 0..1) and the percent each line shows.
		double Slider[3] = { 1.0, 0.45, 1.0 };
		int64_t Percent[3] = { 100, 45, 100 };
		PcSettingsSection Section = PcSettingsSection::Audio;
	};

	// The slider's step: Master 0.05, Music and Sound Effects 0.01 (settings_dialog.tscn).
	PAWCORE_API double SettingsSliderStep(PcSettingsSlider Which);
	// Godot's Range: a value snapped to the step from 0 (rounded half away from zero), then held to 0..1.
	PAWCORE_API double SettingsSliderSnap(double Value, double Step);
	// roundi(value * 100): the number on a volume line.
	PAWCORE_API int64_t SettingsPercent(double Value);
	// _sync_from_settings(): the sliders take the stored volumes (snapped, clamped); the lines say the STORED volume.
	PAWCORE_API void SettingsDialogSync(PcSettingsDialog& D, const PcSettings& S);
	// A slider moved to Value (by a drag, a key, a stick): false when it did not move (the snapped value is the one it
	// held; Godot emits nothing then, so nothing is stored). Moved: the line says the slider's value, the volume is stored.
	PAWCORE_API bool SettingsDialogMoveSlider(PcSettingsDialog& D, PcSettings& S, PcSettingsSlider Which, double Value);
	// _step_section(): the dialog's own pages, wrapping (LB / RB, Page Up / Down), over the Count it shows.
	PAWCORE_API void SettingsDialogStepSection(PcSettingsDialog& D, int64_t Direction, int64_t Count = SettingsSectionCount);
	// Reset (the bar under the pages): the page's own settings back to their defaults. Audio: the three volumes, sound on,
	// the system's device. Video: Borderless at the screen's size (the first start's), V-Sync on, no frame cap, High,
	// effects on; the language stays. Controls: the prompts Auto, the menu on the right, and Reset all controls. Game:
	// nothing (its box is the loaded game's). False when nothing changed.
	PAWCORE_API bool SettingsResetSection(PcSettings& S, PcSettingsSection Section, PcIntSize Screen);

	// The item each list shows selected (_sync_from_settings).
	PAWCORE_API int64_t SettingsFpsSelected(const PcSettings& S);      // a cap not on the list shows Unlimited, and stays
	PAWCORE_API int64_t SettingsPromptsSelected(const PcSettings& S);
	PAWCORE_API int64_t SettingsDockSelected(const PcSettings& S);
	// The Output list (_fill_output_option): the system's devices, then the stored one if it is not among them (unplugged
	// since it was saved: kept, so plugging it back in finds it). "Default" is shown as "Follow the system".
	struct PcSettingsOutputList
	{
		std::vector<std::string> Devices;
		int64_t Selected = -1;
	};
	PAWCORE_API PcSettingsOutputList SettingsOutputList(const std::vector<std::string>& SystemDevices, const PcSettings& S);
	// _apply_output_device(): the device the game should play to now. The stored one while the system lists it, else
	// "Default" (unplugged since it was saved: the system's device, never silence; the setting itself is kept).
	PAWCORE_API std::string SettingsOutputWant(const std::vector<std::string>& SystemDevices, const PcSettings& S);
}
