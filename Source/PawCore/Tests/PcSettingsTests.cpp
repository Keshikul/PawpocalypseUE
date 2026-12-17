#if defined(PAWCORE_STANDALONE_TESTS)

#include "ThirdParty/doctest/doctest.h"
#include "PcCsv.h"
#include "PcRng.h"
#include "PcSettings.h"

#include <cmath>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// The settings against the REAL settings_manager.gd and settings_dialog.tscn (fixture `settings`): Godot's own ConfigFile
// wrote each row's settings.cfg; PcSettings reads that very text and must hold what Godot's load_settings() held, then each
// change made on Godot's live dialog is made here and every setting and everything the dialog shows compared.

namespace
{
	std::string DataDir()
	{
		const char* Env = std::getenv("PAWCORE_DATA_DIR");
		return Env ? std::string(Env) : std::string("Data");
	}

	std::vector<std::string> Cells(const std::string& S)
	{
		std::vector<std::string> Out;
		size_t Start = 0;
		while (true)
		{
			const size_t At = S.find('\t', Start);
			Out.push_back(S.substr(Start, At == std::string::npos ? std::string::npos : At - Start));
			if (At == std::string::npos)
			{
				return Out;
			}
			Start = At + 1;
		}
	}

	std::string Unescape(const std::string& In)
	{
		std::string Out;
		for (size_t I = 0; I < In.size(); ++I)
		{
			if (In[I] == '\\' && I + 1 < In.size())
			{
				const char C = In[++I];
				Out.push_back(C == 'n' ? '\n' : C == 't' ? '\t' : C);
			}
			else
			{
				Out.push_back(In[I]);
			}
		}
		return Out;
	}

	double Hex(const std::string& V) { return std::strtod(V.c_str(), nullptr); }
	bool Flag(const std::string& V) { return V == "1"; }
	long long Int(const std::string& V) { return std::atoll(V.c_str()); }

	struct FResult
	{
		int Rows = 0, Changes = 0, SlidersMoved = 0, SlidersStill = 0, OutOfRange = 0, UnknownFps = 0, FileFloats = 0;
	};

	const char* SectionName(Pc::PcSettingsSection S)
	{
		return S == Pc::PcSettingsSection::Audio ? "Audio" : S == Pc::PcSettingsSection::Video ? "Video"
			: S == Pc::PcSettingsSection::Controls ? "Controls" : "Game";
	}

	FResult RunSettingsFixture(const std::string& Path)
	{
		FResult R;
		std::string Text;
		REQUIRE_MESSAGE(Pc::ReadTextFile(Path, Text), "missing " << Path);
		std::istringstream In(Text);
		std::string Line;
		std::vector<std::string> Header;
		Pc::PcSettings S;
		Pc::PcSettingsDialog D;
		while (std::getline(In, Line))
		{
			if (Line.empty() || Line[0] == '#')
			{
				continue;
			}
			const std::vector<std::string> C = Cells(Line);
			if (Header.empty())
			{
				Header = C;
				continue;
			}
			REQUIRE(C.size() == Header.size());
			std::map<std::string, std::string> V;
			for (size_t I = 0; I < C.size(); ++I)
			{
				V[Header[I]] = C[I];
			}
			const std::string Op = V.at("op");
			CAPTURE(V.at("row"));
			CAPTURE(Op);
			if (Op == "load")
			{
				++R.Rows;
				S = Pc::PcSettings();
				const std::string Cfg = Unescape(V.at("cfg"));
				CHECK(Pc::SettingsLoad(Cfg, S));
				R.FileFloats += Cfg.find("_volume=0.") != std::string::npos ? 1 : 0;
				Pc::SettingsDialogSync(D, S);
				R.OutOfRange += (S.MasterVolume > 1.0 || S.MasterVolume < 0.0) ? 1 : 0;
				R.UnknownFps += Pc::SettingsFpsOption(Pc::SettingsFpsSelected(S)) != S.MaxFps ? 1 : 0;
				// Rewritten by the port and read back: every value Godot read from its own file survives.
				Pc::PcSettings Back;
				CHECK(Pc::SettingsLoad(Pc::SettingsWrite(S), Back));
				CHECK(Back.MasterVolume == S.MasterVolume);
				CHECK(Back.MusicVolume == S.MusicVolume);
				CHECK(Back.SfxVolume == S.SfxVolume);
				CHECK(Back.CursorSpeed == S.CursorSpeed);
				CHECK(Back.StickDeadzone == S.StickDeadzone);
				CHECK(Back.OutputDevice == S.OutputDevice);
				CHECK(Back.MaxFps == S.MaxFps);
			}
			else
			{
				++R.Changes;
				const std::string& Arg = V.at("arg");
				auto Slider = [&](Pc::PcSettingsSlider W)
				{
					if (Pc::SettingsDialogMoveSlider(D, S, W, Hex(Arg))) { ++R.SlidersMoved; } else { ++R.SlidersStill; }
				};
				if (Op == "vol") { Slider(Pc::PcSettingsSlider::Master); }
				else if (Op == "music") { Slider(Pc::PcSettingsSlider::Music); }
				else if (Op == "sfx") { Slider(Pc::PcSettingsSlider::Sfx); }
				else if (Op == "mute") { S.bMuted = !S.bMuted; }
				else if (Op == "effects") { S.bEffectsEnabled = !S.bEffectsEnabled; }
				else if (Op == "quality") { S.GraphicsQuality = Pc::SettingsClampQuality(Int(Arg)); }
				else if (Op == "fps") { S.MaxFps = Pc::SettingsClampFps(Pc::SettingsFpsOption(Int(Arg))); }
				else if (Op == "prompts") { S.PromptStyle = Pc::SettingsPromptStyle(Int(Arg)); }
				else if (Op == "dock") { S.DockSide = Pc::SettingsDockSide(Int(Arg)); }
				else if (Op == "section") { Pc::SettingsDialogStepSection(D, Int(Arg)); }
				else if (Op == "reopen") { Pc::SettingsDialogSync(D, S); }
				else { FAIL("unknown op " << Op); }
			}
			// Every setting, as Godot held it.
			CHECK(S.MasterVolume == Hex(V.at("master")));
			CHECK(S.MusicVolume == Hex(V.at("music")));
			CHECK(S.SfxVolume == Hex(V.at("sfx")));
			CHECK(S.bMuted == Flag(V.at("muted")));
			CHECK(S.OutputDevice == Unescape(V.at("output")));
			// The first try's Fullscreen box was borderless at the screen's size (2026-12-16: Window mode, Borderless).
			CHECK(S.WindowMode == (Flag(V.at("fullscreen")) ? Pc::PcWindowMode::Borderless : Pc::PcWindowMode::Windowed));
			CHECK(S.bVsync == Flag(V.at("vsync")));
			CHECK(S.GraphicsQuality == Int(V.at("quality")));
			CHECK(S.MaxFps == Int(V.at("max_fps")));
			CHECK(S.bEffectsEnabled == Flag(V.at("effects")));
			CHECK(S.Language == Unescape(V.at("language")));
			CHECK(S.LastSlot == Int(V.at("last_slot")));
			// Its index into five sizes is the size itself now (2026-12-16), and still written as that index.
			CHECK(S.Resolution == Pc::SettingsLegacyResolution(Int(V.at("res_index"))));
			CHECK(Pc::SettingsLegacyResolutionIndex(S.Resolution) == Int(V.at("res_index")));
			CHECK(S.bConfirmReawaken == Flag(V.at("confirm")));
			CHECK(S.bTutorialTips == Flag(V.at("tips")));
			CHECK(S.PromptStyle == V.at("prompt"));
			CHECK(S.DockSide == V.at("dock"));
			CHECK(S.bShowPrompts == Flag(V.at("show_prompts")));
			CHECK(S.bSwapConfirmBack == Flag(V.at("swap_cb")));
			CHECK(S.bSwapSticks == Flag(V.at("swap_sticks")));
			CHECK(S.bInvertX == Flag(V.at("invert_x")));
			CHECK(S.bInvertY == Flag(V.at("invert_y")));
			CHECK(S.CursorSpeed == Hex(V.at("cursor_speed")));
			CHECK(S.StickDeadzone == Hex(V.at("deadzone")));
			CHECK(Pc::EffectBudget(S) == Hex(V.at("budget")));
			// What the dialog shows.
			CHECK(V.at("vol_label") == "Master Volume: " + std::to_string(D.Percent[0]) + "%");
			CHECK(V.at("music_label") == "Music  " + std::to_string(D.Percent[1]) + "%");
			CHECK(V.at("sfx_label") == "Sound Effects  " + std::to_string(D.Percent[2]) + "%");
			CHECK(D.Slider[0] == Hex(V.at("vol_slider")));
			CHECK(D.Slider[1] == Hex(V.at("music_slider")));
			CHECK(D.Slider[2] == Hex(V.at("sfx_slider")));
			// == holds -0 equal to +0: the sign is checked too (a slider dragged below 0 rests at +0 in Godot).
			CHECK(std::signbit(D.Slider[0]) == std::signbit(Hex(V.at("vol_slider"))));
			CHECK(std::signbit(D.Slider[1]) == std::signbit(Hex(V.at("music_slider"))));
			CHECK(std::signbit(D.Slider[2]) == std::signbit(Hex(V.at("sfx_slider"))));
			CHECK(std::signbit(S.MasterVolume) == std::signbit(Hex(V.at("master"))));
			CHECK(std::signbit(S.MusicVolume) == std::signbit(Hex(V.at("music"))));
			CHECK(std::signbit(S.SfxVolume) == std::signbit(Hex(V.at("sfx"))));
			CHECK(Flag(V.at("mute_check")) == S.bMuted);
			// The box is the Window mode list's Borderless now; Resolution is greyed for Borderless, as it was for the box. The
			// list's rows come from the monitor (2026-12-16): with the first try's five as the monitor's sizes and no screen
			// size known, the row is the stored size's, as Godot's was.
			CHECK(Flag(V.at("full_check")) == (S.WindowMode == Pc::PcWindowMode::Borderless));
			CHECK(Flag(V.at("vsync_check")) == S.bVsync);
			std::vector<Pc::PcIntSize> Legacy;
			for (int64_t I = Pc::SettingsResolutionCount - 1; I >= 0; --I)
			{
				Legacy.push_back(Pc::SettingsLegacyResolution(I));
			}
			const std::vector<Pc::PcIntSize> List = Pc::SettingsResolutionList(Legacy, { 0, 0 }, S.Resolution);
			CHECK(List.size() == 5);
			CHECK(Pc::SettingsResolutionCount - 1 - Pc::SettingsResolutionSelected(List, S, { 0, 0 }) == Int(V.at("res_sel")));
			CHECK(Flag(V.at("res_disabled")) == Pc::SettingsResolutionLocked(S));
			const Pc::PcIntSize Res = Pc::SettingsResolutionShown(S, { 0, 0 });
			CHECK(V.at("res_text") == std::to_string(Res.X) + " x " + std::to_string(Res.Y));
			CHECK(Int(V.at("quality_sel")) == S.GraphicsQuality);
			const int64_t Fps = Pc::SettingsFpsSelected(S);
			CHECK(Int(V.at("fps_sel")) == Fps);
			CHECK(V.at("fps_text") == (Fps == 0 ? std::string("Unlimited") : std::to_string(Pc::SettingsFpsOption(Fps)) + " FPS"));
			CHECK(Flag(V.at("effects_check")) == S.bEffectsEnabled);
			CHECK(Int(V.at("prompts_sel")) == Pc::SettingsPromptsSelected(S));
			CHECK(Int(V.at("dock_sel")) == Pc::SettingsDockSelected(S));
			// Godot headless lists one device, "Default".
			const Pc::PcSettingsOutputList Out = Pc::SettingsOutputList({ "Default" }, S);
			std::string Items;
			for (size_t I = 0; I < Out.Devices.size(); ++I)
			{
				Items += (I ? "|" : "") + (Out.Devices[I] == "Default" ? std::string("Follow the system") : Out.Devices[I]);
			}
			CHECK(Unescape(V.at("output_items")) == Items);
			CHECK(Int(V.at("output_sel")) == Out.Selected);
			CHECK(V.at("section") == SectionName(D.Section));
		}
		return R;
	}
}

TEST_CASE("Settings: every load and change matches the real settings_manager.gd and settings_dialog.tscn")
{
	const FResult R = RunSettingsFixture(DataDir() + "/../Source/PawCore/Tests/Data/settings_godot.tsv");
	MESSAGE("rows " << R.Rows << ", changes " << R.Changes << ", sliders moved " << R.SlidersMoved << " / still " << R.SlidersStill
		<< ", master out of 0..1 " << R.OutOfRange << ", a cap not on the list " << R.UnknownFps << ", files with float volumes "
		<< R.FileFloats);
	CHECK(R.Rows == 1000);
	CHECK(R.SlidersMoved > 1000);
	CHECK(R.SlidersStill > 20);
	CHECK(R.OutOfRange > 30);
	CHECK(R.UnknownFps > 30);
	CHECK(R.FileFloats > 300);
}

TEST_CASE("Settings: the long suite runs all 3,000 settings rows" * doctest::test_suite("long") * doctest::skip())
{
	const FResult R = RunSettingsFixture(DataDir() + "/../../build/settings_godot_full.tsv");
	CHECK(R.Rows == 3000);
}

TEST_CASE("Settings: the window fits the screen as fit_to_screen and centred_position say")
{
	std::string Text;
	REQUIRE(Pc::ReadTextFile(DataDir() + "/../Source/PawCore/Tests/Data/settings_fit_godot.tsv", Text));
	std::istringstream In(Text);
	std::string Line;
	bool bHeader = true;
	int Rows = 0, Clamped = 0, NoScreen = 0;
	while (std::getline(In, Line))
	{
		if (Line.empty() || Line[0] == '#')
		{
			continue;
		}
		if (bHeader)
		{
			bHeader = false;
			continue;
		}
		const std::vector<std::string> C = Cells(Line);
		REQUIRE(C.size() == 14);
		auto N = [&](size_t I) { return static_cast<int64_t>(Int(C[I])); };
		const Pc::PcIntSize Fit = Pc::FitToScreen({ N(0), N(1) }, { N(2), N(3) }, { N(4), N(5) });
		CAPTURE(Line);
		CHECK(Fit.X == N(6));
		CHECK(Fit.Y == N(7));
		const Pc::PcIntSize At = Pc::CentredPosition({ N(8), N(9) }, { N(10), N(11) }, Fit);
		CHECK(At.X == N(12));
		CHECK(At.Y == N(13));
		++Rows;
		Clamped += (Fit.X != N(0) || Fit.Y != N(1)) ? 1 : 0;
		NoScreen += N(2) <= 0 ? 1 : 0;
	}
	CHECK(Rows == 3000);
	CHECK(Clamped > 500);
	CHECK(NoScreen > 50);
}

TEST_CASE("Settings: what the port writes reads back the same; anything else is not a settings file")
{
	auto Unit = [](int I, int Salt) { return Pc::RngUnit(20261104, static_cast<uint64_t>(I), 0, static_cast<uint64_t>(Salt)); };
	for (int I = 0; I < 500; ++I)
	{
		Pc::PcSettings S;
		Pc::PcSettingsDialog D;
		Pc::SettingsDialogMoveSlider(D, S, Pc::PcSettingsSlider::Master, Unit(I, 1));
		Pc::SettingsDialogMoveSlider(D, S, Pc::PcSettingsSlider::Music, Unit(I, 2));
		S.SfxVolume = static_cast<double>(I % 2);
		S.bMuted = I % 3 == 0;
		S.OutputDevice = I % 4 == 0 ? "Speakers \"Desk\" \\ 2\nline" : "Default";
		S.WindowMode = static_cast<Pc::PcWindowMode>(I % 3);
		S.bVsync = I % 2 == 1;
		S.GraphicsQuality = I % 3;
		S.MaxFps = Pc::SettingsFpsOption(I % 6) + (I % 11 == 0 ? 15 : 0);
		S.bEffectsEnabled = I % 7 != 0;
		S.Language = I % 2 ? "system" : "de";
		S.Resolution = I % 4 == 0 ? Pc::SettingsLegacyResolution(I % 5) : Pc::PcIntSize{ 1024 + (I * 37) % 3000, 600 + (I * 53) % 1600 };
		S.LastSlot = I % 5;
		S.bConfirmReawaken = I % 2 == 0;
		S.bTutorialTips = I % 3 != 1;
		S.PromptStyle = Pc::SettingsPromptStyle(I % 5);
		S.DockSide = Pc::SettingsDockSide(I % 2);
		S.bShowPrompts = I % 4 != 0;
		S.bSwapConfirmBack = I % 6 == 0;
		S.bSwapSticks = I % 8 == 0;
		S.bInvertX = I % 9 == 0;
		S.bInvertY = I % 10 == 0;
		S.CursorSpeed = std::round(50.0 + Unit(I, 3) * 150.0) / 100.0;
		S.StickDeadzone = I % 13 == 0 ? Pc::SettingsDeadzoneMin : std::max(std::round(5.0 + Unit(I, 4) * 45.0) / 100.0, Pc::SettingsDeadzoneMin);
		const std::string Text = Pc::SettingsWrite(S);
		Pc::PcSettings Back;
		Back.bVsync = !S.bVsync; // nothing may survive from the defaults
		REQUIRE(Pc::SettingsLoad(Text, Back));
		CAPTURE(Text);
		CHECK(Back.MasterVolume == S.MasterVolume);
		CHECK(Back.MusicVolume == S.MusicVolume);
		CHECK(Back.SfxVolume == S.SfxVolume);
		CHECK(Back.bMuted == S.bMuted);
		CHECK(Back.OutputDevice == S.OutputDevice);
		CHECK(Back.WindowMode == S.WindowMode);
		CHECK(Back.bVsync == S.bVsync);
		CHECK(Back.GraphicsQuality == S.GraphicsQuality);
		CHECK(Back.MaxFps == S.MaxFps);
		CHECK(Back.bEffectsEnabled == S.bEffectsEnabled);
		CHECK(Back.Language == S.Language);
		CHECK(Back.Resolution == S.Resolution);
		CHECK(Pc::SettingsSame(Back, S));
		CHECK(Back.LastSlot == S.LastSlot);
		CHECK(Back.bConfirmReawaken == S.bConfirmReawaken);
		CHECK(Back.bTutorialTips == S.bTutorialTips);
		CHECK(Back.PromptStyle == S.PromptStyle);
		CHECK(Back.DockSide == S.DockSide);
		CHECK(Back.bShowPrompts == S.bShowPrompts);
		CHECK(Back.bSwapConfirmBack == S.bSwapConfirmBack);
		CHECK(Back.bSwapSticks == S.bSwapSticks);
		CHECK(Back.bInvertX == S.bInvertX);
		CHECK(Back.bInvertY == S.bInvertY);
		CHECK(Back.CursorSpeed == S.CursorSpeed);
		CHECK(Back.StickDeadzone == S.StickDeadzone);
	}
	// Any double comes back within two units in the last place (measured 2026-11-04: 1,789 of 2,000 exactly, the rest one or two).
	// Godot's reader cannot be hit exactly from every decimal, nor can Godot's own files; no value the game holds is such a
	// double (the sliders hold steps; a Godot file's values come back exactly, checked in the replay above).
	int Exact = 0;
	for (int I = 0; I < 2000; ++I)
	{
		Pc::PcSettings S;
		S.MasterVolume = (Unit(I, 5) - 0.25) * 3.0;
		Pc::PcSettings Back;
		REQUIRE(Pc::SettingsLoad(Pc::SettingsWrite(S), Back));
		const double Ulp = std::nextafter(std::fabs(S.MasterVolume), 1e9) - std::fabs(S.MasterVolume);
		CHECK(std::fabs(Back.MasterVolume - S.MasterVolume) <= 2.0 * Ulp);
		Exact += Back.MasterVolume == S.MasterVolume ? 1 : 0;
	}
	MESSAGE("arbitrary doubles read back exactly: " << Exact << " of 2000");
	CHECK(Exact > 1700);
	Pc::PcSettings Kept;
	Kept.MusicVolume = 0.3;
	CHECK_FALSE(Pc::SettingsLoad("", Kept));
	CHECK_FALSE(Pc::SettingsLoad("\x89PNG\r\n\x1a\n", Kept));
	CHECK(Kept.MusicVolume == 0.3);
	// Godot's remapping and anything else settings never hold: skipped, brackets balanced across lines.
	Pc::PcSettings B;
	REQUIRE(Pc::SettingsLoad("[bindings]\n\npause=[\"key:4194305\", Object(InputEventKey,\"keycode\":4194305)]\nmap={\n\"a\": [1, 2],\n\"b\": \"]\"\n}\n"
		"[audio]\nmusic_volume=0.25 ; a comment\nsfx_volume=true\nmaster_volume=Vector2(1, 2)\n", B));
	CHECK(B.MusicVolume == 0.25);
	CHECK(B.SfxVolume == 1.0);    // the wrong kind keeps what was held
	CHECK(B.MasterVolume == 1.0);
}

TEST_CASE("Settings: the frame cap in the background (Q10, 2026-11-23): 30, or the player's lower cap; 0 leaves it")
{
	CHECK(Pc::BackgroundFrameCap(0, 30) == 30);    // no cap in front: 30 behind
	CHECK(Pc::BackgroundFrameCap(144, 30) == 30);  // a high cap: 30
	CHECK(Pc::BackgroundFrameCap(60, 30) == 30);
	CHECK(Pc::BackgroundFrameCap(30, 30) == 30);
	CHECK(Pc::BackgroundFrameCap(20, 30) == 20);   // the player's own lower cap is kept
	CHECK(Pc::BackgroundFrameCap(60, 0) == 60);    // no background rate: the cap as it is
	CHECK(Pc::BackgroundFrameCap(0, 0) == 0);
	CHECK(Pc::BackgroundFrameCap(-5, 0) == 0);     // a negative cap is no cap
	CHECK(Pc::BackgroundFrameCap(-5, 15) == 15);
}

TEST_CASE("Settings: the device played to is the stored one while the system lists it, else the system's (_apply_output_device)")
{
	// Godot's AudioServer.get_output_device_list() always begins with "Default"; the port's list does too.
	const std::vector<std::string> System = { "Default", "Speakers (Realtek(R) Audio)", "Headphones (Wireless Controller)" };
	Pc::PcSettings S;
	CHECK(Pc::SettingsOutputWant(System, S) == "Default");
	S.OutputDevice = "Speakers (Realtek(R) Audio)";
	CHECK(Pc::SettingsOutputWant(System, S) == "Speakers (Realtek(R) Audio)");
	S.OutputDevice = "Headphones (Wireless Controller)";
	CHECK(Pc::SettingsOutputWant(System, S) == "Headphones (Wireless Controller)");
	// Unplugged since it was saved: the system's device, never silence; the setting is kept (the list still shows it).
	S.OutputDevice = "USB Speakers";
	CHECK(Pc::SettingsOutputWant(System, S) == "Default");
	CHECK(S.OutputDevice == "USB Speakers");
	const Pc::PcSettingsOutputList L = Pc::SettingsOutputList(System, S);
	CHECK(L.Devices.size() == 4);
	CHECK(L.Selected == 3);
	// A name is matched whole: a prefix or another case is another device.
	S.OutputDevice = "Speakers";
	CHECK(Pc::SettingsOutputWant(System, S) == "Default");
	S.OutputDevice = "speakers (realtek(r) audio)";
	CHECK(Pc::SettingsOutputWant(System, S) == "Default");
	// No device at all (a headless run): "Default" still.
	S.OutputDevice = "Speakers (Realtek(R) Audio)";
	CHECK(Pc::SettingsOutputWant({ "Default" }, S) == "Default");
	CHECK(Pc::SettingsOutputWant({}, S) == "Default");
}

// Playtest 2026-12-16 (note 1): "the game opens in full screen mode and i can not change the resolution unless i turn it
// off. please look into brine time's settings and apply what we did there." Window mode and the monitor's own sizes.
TEST_CASE("Settings: the window mode and the size are stored by name and size; a file from before reads as it meant")
{
	// A file from before 2026-12-16: fullscreen=true was borderless at the screen's size; resolution_index its size.
	Pc::PcSettings Old;
	REQUIRE(Pc::SettingsLoad("[video]\n\nfullscreen=true\nresolution_index=3\n", Old));
	CHECK(Old.WindowMode == Pc::PcWindowMode::Borderless);
	CHECK(Old.Resolution == Pc::PcIntSize{ 2560, 1440 });
	Pc::PcSettings Windowed;
	REQUIRE(Pc::SettingsLoad("[video]\n\nfullscreen=false\nresolution_index=9\n", Windowed));
	CHECK(Windowed.WindowMode == Pc::PcWindowMode::Windowed);
	CHECK(Windowed.Resolution == Pc::PcIntSize{ 3840, 2160 }); // clamped, as before
	// The new keys win over the old ones, whatever their order in the file.
	Pc::PcSettings New;
	REQUIRE(Pc::SettingsLoad("[video]\n\nwindow_mode=\"fullscreen\"\nresolution_width=1366\nresolution_height=768\nfullscreen=false\n"
		"resolution_index=0\n", New));
	CHECK(New.WindowMode == Pc::PcWindowMode::Fullscreen);
	CHECK(New.Resolution == Pc::PcIntSize{ 1366, 768 });
	// An unknown name, a half size or a wrong kind keeps what was held; a hand-edited size is held to the window's limits.
	Pc::PcSettings Kept;
	Kept.WindowMode = Pc::PcWindowMode::Fullscreen;
	Kept.Resolution = { 1366, 768 };
	REQUIRE(Pc::SettingsLoad("[video]\n\nwindow_mode=\"huge\"\nresolution_width=1600\nfullscreen=1\nresolution_index=\"2\"\n", Kept));
	CHECK(Kept.WindowMode == Pc::PcWindowMode::Fullscreen);
	CHECK(Kept.Resolution == Pc::PcIntSize{ 1366, 768 });
	Pc::PcSettings Tiny;
	REQUIRE(Pc::SettingsLoad("[video]\n\nresolution_width=10\nresolution_height=99999\n", Tiny));
	CHECK(Tiny.Resolution == Pc::PcIntSize{ Pc::SettingsMinWindow().X, Pc::SettingsMaxResolution });
	// Written: the name, the size, and the two old keys for an older build (fullscreen for any mode but Windowed; the
	// largest of the old five that fits the size).
	Pc::PcSettings S;
	S.WindowMode = Pc::PcWindowMode::Fullscreen;
	S.Resolution = { 1366, 768 };
	const std::string Text = Pc::SettingsWrite(S);
	CHECK(Text.find("window_mode=\"fullscreen\"\n") != std::string::npos);
	CHECK(Text.find("resolution_width=1366\nresolution_height=768\n") != std::string::npos);
	CHECK(Text.find("fullscreen=true\n") != std::string::npos);
	CHECK(Text.find("resolution_index=0\n") != std::string::npos);
	for (const char* Name : { "windowed", "borderless", "fullscreen" })
	{
		Pc::PcWindowMode M = Pc::PcWindowMode::Windowed;
		CHECK(Pc::SettingsWindowModeFromName(Name, M));
		CHECK(std::string(Pc::SettingsWindowModeName(M)) == Name);
	}
	CHECK(Pc::SettingsLegacyResolutionIndex({ 1920, 1200 }) == 2);
	CHECK(Pc::SettingsLegacyResolutionIndex({ 2560, 1080 }) == 2); // 2560x1440 is too tall
	CHECK(Pc::SettingsLegacyResolutionIndex({ 3840, 2160 }) == 4);
	CHECK(Pc::SettingsLegacyResolutionIndex({ 1024, 600 }) == 0);
}

TEST_CASE("Settings: the Resolution list is the monitor's sizes, 1280 wide and up, none larger than the screen, largest first")
{
	// A 2560x1440 screen whose adapter also offers sizes too small, too large and repeated.
	const std::vector<Pc::PcIntSize> Modes = { { 800, 600 }, { 1024, 768 }, { 1280, 720 }, { 1280, 1024 }, { 1920, 1080 }, { 1920, 1080 },
		{ 2560, 1440 }, { 3840, 2160 }, { 1600, 900 } };
	const Pc::PcIntSize Screen{ 2560, 1440 };
	const std::vector<Pc::PcIntSize> List = Pc::SettingsResolutionList(Modes, Screen, { 1920, 1080 });
	const std::vector<Pc::PcIntSize> Want = { { 2560, 1440 }, { 1920, 1080 }, { 1600, 900 }, { 1280, 1024 }, { 1280, 720 } };
	CHECK(List == Want);
	// The chosen size is always there (fitted to the screen), as is the screen's own: an adapter that lists nothing still
	// has a list.
	CHECK(Pc::SettingsResolutionList({}, Screen, { 1366, 768 }) == std::vector<Pc::PcIntSize>{ { 2560, 1440 }, { 1366, 768 } });
	CHECK(Pc::SettingsResolutionList({}, Screen, { 3840, 2160 }) == std::vector<Pc::PcIntSize>{ { 2560, 1440 } });
	CHECK(Pc::SettingsFitToDesktop({ 3840, 2160 }, Screen) == Screen);
	CHECK(Pc::SettingsFitToDesktop({ 2560, 1600 }, Screen) == Screen); // too tall: the screen's size, never a squashed one
	CHECK(Pc::SettingsFitToDesktop({ 1920, 1080 }, Screen) == Pc::PcIntSize{ 1920, 1080 });
	CHECK(Pc::SettingsFitToDesktop({ 3840, 2160 }, { 0, 0 }) == Pc::PcIntSize{ 3840, 2160 }); // a screen not known
	// Greyed only for Borderless, which shows the screen's size; Windowed and Fullscreen show the stored size.
	Pc::PcSettings S;
	S.Resolution = { 1920, 1080 };
	for (int64_t M = 0; M < Pc::SettingsWindowModeCount; ++M)
	{
		S.WindowMode = static_cast<Pc::PcWindowMode>(M);
		const bool bBorderless = S.WindowMode == Pc::PcWindowMode::Borderless;
		CAPTURE(M);
		CHECK(Pc::SettingsResolutionLocked(S) == bBorderless);
		CHECK(Pc::SettingsResolutionShown(S, Screen) == (bBorderless ? Screen : Pc::PcIntSize{ 1920, 1080 }));
		CHECK(Pc::SettingsResolutionSelected(List, S, Screen) == (bBorderless ? 0 : 1));
	}
	// A stored size the list does not have (a smaller screen now): the first row.
	S.WindowMode = Pc::PcWindowMode::Windowed;
	S.Resolution = { 1440, 900 };
	CHECK(Pc::SettingsResolutionSelected(List, S, Screen) == 0);
}

TEST_CASE("Settings: Apply's tests: what the dialog changes, what moves the window, Reset of each page")
{
	Pc::PcSettings A, B;
	CHECK(Pc::SettingsSame(A, B));
	B.LastSlot = 3; // the saves', not the dialog's
	CHECK(Pc::SettingsSame(A, B));
	B.MusicVolume = 0.2;
	CHECK_FALSE(Pc::SettingsSame(A, B));
	CHECK(Pc::SettingsVideoSame(A, B));
	B = A;
	B.Bindings.push_back({ "press", {} });
	CHECK_FALSE(Pc::SettingsSame(A, B));
	B = A;
	B.Resolution = { 1280, 720 };
	CHECK_FALSE(Pc::SettingsVideoSame(A, B));
	B = A;
	B.WindowMode = Pc::PcWindowMode::Fullscreen;
	CHECK_FALSE(Pc::SettingsVideoSame(A, B));
	B = A;
	B.MaxFps = 60;
	CHECK_FALSE(Pc::SettingsVideoSame(A, B));
	B = A;
	B.GraphicsQuality = 0; // the effects' budget: no window change
	CHECK(Pc::SettingsVideoSame(A, B));

	const Pc::PcIntSize Screen{ 2560, 1440 };
	Pc::PcSettings S;
	S.MasterVolume = 0.3;
	S.bMuted = true;
	S.OutputDevice = "Headphones";
	S.WindowMode = Pc::PcWindowMode::Windowed;
	S.Resolution = { 1280, 720 };
	S.bVsync = false;
	S.MaxFps = 60;
	S.GraphicsQuality = 0;
	S.bEffectsEnabled = false;
	S.Language = "de";
	S.PromptStyle = "xbox";
	S.DockSide = "left";
	S.bInvertY = true;
	S.CursorSpeed = 1.5;
	S.Bindings.push_back({ "press", {} });
	S.LastSlot = 2;
	const Pc::PcSettings Was = S;
	// The Game page has no settings of its own here.
	CHECK_FALSE(Pc::SettingsResetSection(S, Pc::PcSettingsSection::Game, Screen));
	CHECK(Pc::SettingsSame(S, Was));
	// Audio: only the audio.
	CHECK(Pc::SettingsResetSection(S, Pc::PcSettingsSection::Audio, Screen));
	CHECK(S.MasterVolume == 1.0);
	CHECK(S.MusicVolume == 0.45);
	CHECK_FALSE(S.bMuted);
	CHECK(S.OutputDevice == "Default");
	CHECK(S.Resolution == Pc::PcIntSize{ 1280, 720 });
	CHECK(S.DockSide == "left");
	CHECK_FALSE(Pc::SettingsResetSection(S, Pc::PcSettingsSection::Audio, Screen)); // a second time: nothing left
	// Video: the first start's window, the language kept.
	CHECK(Pc::SettingsResetSection(S, Pc::PcSettingsSection::Video, Screen));
	CHECK(S.WindowMode == Pc::PcWindowMode::Borderless);
	CHECK(S.Resolution == Screen);
	CHECK(S.bVsync);
	CHECK(S.MaxFps == 0);
	CHECK(S.GraphicsQuality == 2);
	CHECK(S.bEffectsEnabled);
	CHECK(S.Language == "de");
	CHECK(S.PromptStyle == "xbox");
	// Controls: the lists and the panel's settings.
	CHECK(Pc::SettingsResetSection(S, Pc::PcSettingsSection::Controls, Screen));
	CHECK(S.PromptStyle == "auto");
	CHECK(S.DockSide == "right");
	CHECK(S.Bindings.empty());
	CHECK_FALSE(S.bInvertY);
	CHECK(S.CursorSpeed == 1.0);
	CHECK(S.LastSlot == 2);
	CHECK(S.Language == "de");
	// Every page reset: the defaults but for the language, the first start's window and the slot.
	Pc::PcSettings Defaults;
	Defaults.WindowMode = Pc::PcWindowMode::Borderless;
	Defaults.Resolution = Screen;
	Defaults.Language = "de";
	CHECK(Pc::SettingsSame(S, Defaults));
}

TEST_CASE("Settings: the Game page (D-e) steps in only when shown: four pages in a game, the first try's three elsewhere")
{
	Pc::PcSettingsDialog D;
	D.Section = Pc::PcSettingsSection::Controls;
	Pc::SettingsDialogStepSection(D, 1);
	CHECK(D.Section == Pc::PcSettingsSection::Audio); // three: Controls wraps to Audio
	D.Section = Pc::PcSettingsSection::Controls;
	Pc::SettingsDialogStepSection(D, 1, Pc::SettingsSectionCountInGame);
	CHECK(D.Section == Pc::PcSettingsSection::Game);
	Pc::SettingsDialogStepSection(D, 1, Pc::SettingsSectionCountInGame);
	CHECK(D.Section == Pc::PcSettingsSection::Audio);
	Pc::SettingsDialogStepSection(D, -1, Pc::SettingsSectionCountInGame);
	CHECK(D.Section == Pc::PcSettingsSection::Game);
}

#endif
