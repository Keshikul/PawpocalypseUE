#if defined(PAWCORE_STANDALONE_TESTS)

#include "ThirdParty/doctest/doctest.h"
#include "PcCsv.h"
#include "PcLocales.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// The languages against the REAL locales.gd (fixture `locales`, with the port's fix F52 and change D20): available() for 104
// loaded sets, from_system() over 85 OS locales and from_steam() over 28 Steam names in each, and every language's picker
// label (its name alone, D20). Then what Godot does not have: Dutch and Danish, Unreal's '-' spellings, and
// apply_language()'s choice (LocaleResolve).

namespace
{
	std::string DataDir()
	{
		const char* Env = std::getenv("PAWCORE_DATA_DIR");
		return Env ? std::string(Env) : std::string("Data");
	}

	std::vector<std::string> Split(const std::string& S, char By)
	{
		std::vector<std::string> Out;
		size_t Start = 0;
		while (true)
		{
			const size_t At = S.find(By, Start);
			Out.push_back(S.substr(Start, At == std::string::npos ? std::string::npos : At - Start));
			if (At == std::string::npos)
			{
				return Out;
			}
			Start = At + 1;
		}
	}

	std::vector<std::string> List(const std::string& Joined)
	{
		return Joined.empty() ? std::vector<std::string>() : Split(Joined, ',');
	}

	std::string Join(const std::vector<std::string>& Items)
	{
		std::string Out;
		for (size_t I = 0; I < Items.size(); ++I)
		{
			Out += (I ? "," : "") + Items[I];
		}
		return Out;
	}

	std::vector<std::string> AvailableFor(const std::string& LoadedJoined)
	{
		const std::vector<std::string> Loaded = List(LoadedJoined);
		return Pc::LocalesAvailable(std::set<std::string>(Loaded.begin(), Loaded.end()));
	}

	std::vector<std::string> All()
	{
		std::set<std::string> Every;
		for (const Pc::PcLanguage& L : Pc::Languages())
		{
			Every.insert(L.Code);
		}
		return Pc::LocalesAvailable(Every);
	}
}

TEST_CASE("Locales: available, from_system, from_steam and the picker's labels match the REAL locales.gd (fixture locales)")
{
	std::string Text;
	REQUIRE_MESSAGE(Pc::ReadTextFile(DataDir() + "/../Source/PawCore/Tests/Data/locales_godot.tsv", Text), "missing locales_godot.tsv");
	std::istringstream In(Text);
	std::string Line;
	int Avail = 0, System = 0, Steam = 0, Labels = 0, Fixed = 0, Unmarked = 0;
	std::set<std::string> Results;
	while (std::getline(In, Line))
	{
		if (Line.empty() || Line[0] == '#')
		{
			continue;
		}
		const std::vector<std::string> C = Split(Line, '\t');
		REQUIRE(C.size() >= 4);
		if (C[0] == "avail")
		{
			CHECK_MESSAGE(Join(AvailableFor(C[1])) == C[3], "available() with " << C[1]);
			++Avail;
		}
		else if (C[0] == "system")
		{
			const std::string Got = Pc::LocaleFromSystem(C[1], AvailableFor(C[2]));
			CHECK_MESSAGE(Got == C[3], "from_system(" << C[1] << ") with " << C[2]);
			// The same locale as Unreal's platform spells it ("pt-PT"): the same answer.
			std::string Dashed = C[1];
			for (char& Ch : Dashed)
			{
				Ch = Ch == '_' ? '-' : Ch;
			}
			CHECK_MESSAGE(Pc::LocaleFromSystem(Dashed, AvailableFor(C[2])) == C[3], "from_system(" << Dashed << ")");
			Results.insert(Got);
			// Rows where Godot itself (with the fix) gives the fixed answer: proof the fixture was made with F52.
			Fixed += (C[1] == "pt_PT" && C[3] == "pt") || (C[1] == "es_AR" && C[3] == "es_MX") || (C[1] == "zh_MO" && C[3] == "zh_Hant") ? 1 : 0;
			++System;
		}
		else if (C[0] == "steam")
		{
			CHECK_MESSAGE(Pc::LocaleFromSteam(C[1], AvailableFor(C[2])) == C[3], "from_steam(" << C[1] << ") with " << C[2]);
			++Steam;
		}
		else if (C[0] == "label")
		{
			REQUIRE(C.size() == 5);
			CHECK(Pc::LocaleNativeName(C[1]) == C[2]);
			CHECK_MESSAGE(Pc::LocalePickerLabel(C[1]) == C[3], "picker_label(" << C[1] << ")");
			// Proof the fixture was made with D20: Godot has a "(draft)" for this language, and its label (with the change)
			// leaves it out.
			Unmarked += C[1] != "en" && !C[4].empty() && C[3] == C[2] ? 1 : 0;
			const Pc::PcLanguage* L = Pc::LanguageByCode(C[1]);
			REQUIRE(L != nullptr);
			CHECK(Pc::LanguageByCulture(L->Culture) == L);
			++Labels;
		}
	}
	// Coverage: every kind of row, every language labelled, and from_system reached every language and English.
	CHECK(Avail == 104);
	CHECK(System == 104 * 85);
	CHECK(Steam == 104 * 28);
	CHECK(Labels == 21);
	CHECK(Unmarked == 20);
	CHECK(Results.size() == 21);
	CHECK(Fixed > 0);
}

TEST_CASE("Locales: F52, the variant a region asks for (the port's fix, docs/01 §5)")
{
	const std::vector<std::string> Every = All();
	CHECK(Pc::LocaleFromSystem("pt_PT", Every) == "pt");     // Godot: pt_BR
	CHECK(Pc::LocaleFromSystem("pt-AO", Every) == "pt");     // Godot: pt_BR
	CHECK(Pc::LocaleFromSystem("pt_BR", Every) == "pt_BR");
	CHECK(Pc::LocaleFromSystem("es_AR", Every) == "es_MX");  // Godot: es
	CHECK(Pc::LocaleFromSystem("es-419", Every) == "es_MX"); // Windows' Latin American Spanish; Godot: es
	CHECK(Pc::LocaleFromSystem("es_ES", Every) == "es");
	CHECK(Pc::LocaleFromSystem("es", Every) == "es");
	CHECK(Pc::LocaleFromSystem("zh_MO", Every) == "zh_Hant"); // Godot: zh_Hans
	CHECK(Pc::LocaleFromSystem("zh-Hant-TW", Every) == "zh_Hant");
	CHECK(Pc::LocaleFromSystem("zh-CN", Every) == "zh_Hans");
	// Without the Latin American file, Spain's; without Portugal's, Brazil's.
	std::vector<std::string> NoLatam = Every;
	NoLatam.erase(std::find(NoLatam.begin(), NoLatam.end(), "es_MX"));
	CHECK(Pc::LocaleFromSystem("es_AR", NoLatam) == "es");
	std::vector<std::string> NoPortugal = Every;
	NoPortugal.erase(std::find(NoPortugal.begin(), NoPortugal.end(), "pt"));
	CHECK(Pc::LocaleFromSystem("pt_PT", NoPortugal) == "pt_BR");
}

TEST_CASE("Locales: Dutch and Danish (the port's two, designer 2026-11-18)")
{
	const std::vector<Pc::PcLanguage>& L = Pc::Languages();
	REQUIRE(L.size() == 26);
	CHECK(std::string(L[21].Code) == "nl");
	CHECK(std::string(L[22].Code) == "da");
	CHECK(Pc::LocaleNativeName("nl") == "Nederlands");
	CHECK(Pc::LocaleNativeName("da") == "Dansk");
	CHECK(Pc::LocalePickerLabel("nl") == "Nederlands");
	CHECK(Pc::LocalePickerLabel("da") == "Dansk");
	// Listed only once loaded, after Swedish.
	CHECK(Join(Pc::LocalesAvailable({ "nl", "da", "sv" })) == "en,sv,nl,da");
	CHECK(Join(Pc::LocalesAvailable({})) == "en");
	const std::vector<std::string> Every = All();
	CHECK(Pc::LocaleFromSystem("nl_BE", Every) == "nl");
	CHECK(Pc::LocaleFromSystem("da-DK", Every) == "da");
	CHECK(Pc::LocaleFromSystem("da-DK", Pc::LocalesAvailable({ "de" })) == "en");
	CHECK(Pc::LocaleFromSteam("dutch", Every) == "nl");
	CHECK(Pc::LocaleFromSteam("danish", Every) == "da");
	CHECK(Pc::LocaleFromSteam("danish", Pc::LocalesAvailable({ "nl" })) == "en");
	// Every culture is unique and finds its language back.
	std::set<std::string> Cultures;
	for (const Pc::PcLanguage& One : L)
	{
		CHECK(Cultures.insert(One.Culture).second);
		CHECK(Pc::LanguageByCulture(One.Culture) == &One);
	}
	CHECK(Pc::LanguageByCode("xa") == nullptr);
	CHECK(Pc::LocaleNativeName("xx") == "xx");
}

TEST_CASE("Locales: Norwegian, Romanian and Finnish (the designer's Steam languages, 2026-12-02)")
{
	const std::vector<Pc::PcLanguage>& L = Pc::Languages();
	REQUIRE(L.size() == 26);
	CHECK(std::string(L[23].Code) == "nb");
	CHECK(std::string(L[24].Code) == "ro");
	CHECK(std::string(L[25].Code) == "fi");
	// Unreal's cultures: the translation files' folders.
	CHECK(std::string(L[23].Culture) == "nb");
	CHECK(std::string(L[24].Culture) == "ro");
	CHECK(std::string(L[25].Culture) == "fi");
	CHECK(Pc::LocaleNativeName("nb") == "Norsk");
	CHECK(Pc::LocaleNativeName("ro") == "Rom\xC3\xA2n\xC4\x83");
	CHECK(Pc::LocaleNativeName("fi") == "Suomi");
	CHECK(Pc::LocalePickerLabel("fi") == "Suomi");
	// Listed only once loaded, after Danish.
	CHECK(Join(Pc::LocalesAvailable({ "fi", "nb", "da", "ro" })) == "en,da,nb,ro,fi");
	const std::vector<std::string> Every = All();
	CHECK(Pc::LocaleFromSystem("nb-NO", Every) == "nb");
	CHECK(Pc::LocaleFromSystem("nb", Every) == "nb");
	CHECK(Pc::LocaleFromSystem("no_NO", Every) == "nb"); // the macro language
	CHECK(Pc::LocaleFromSystem("nn-NO", Every) == "nb"); // Nynorsk reads Bokmal
	CHECK(Pc::LocaleFromSystem("nn-NO", Pc::LocalesAvailable({ "da" })) == "en");
	CHECK(Pc::LocaleFromSystem("ro-RO", Every) == "ro");
	CHECK(Pc::LocaleFromSystem("ro_MD", Every) == "ro");
	CHECK(Pc::LocaleFromSystem("fi-FI", Every) == "fi");
	CHECK(Pc::LocaleFromSystem("fi-FI", Pc::LocalesAvailable({ "sv" })) == "en");
	CHECK(Pc::LocaleFromSteam("norwegian", Every) == "nb");
	CHECK(Pc::LocaleFromSteam("romanian", Every) == "ro");
	CHECK(Pc::LocaleFromSteam("finnish", Every) == "fi");
	CHECK(Pc::LocaleFromSteam("finnish", Pc::LocalesAvailable({ "nb" })) == "en");
	// Vietnamese and Traditional Chinese ship no translation: never offered, and their players get English.
	const std::vector<std::string> Shipped = Pc::LocalesAvailable({ "zh_Hans", "ru", "es", "pt_BR", "de", "ja", "fr", "pl", "ko",
		"tr", "th", "es_MX", "uk", "it", "cs", "hu", "pt", "sv", "nl", "da", "nb", "ro", "fi" });
	CHECK(Shipped.size() == 24);
	CHECK(Pc::LocaleFromSystem("vi-VN", Shipped) == "en");
	CHECK(Pc::LocaleFromSteam("tchinese", Shipped) == "en");
	CHECK(Pc::LocaleFromSystem("zh-TW", Shipped) == "en");
}

TEST_CASE("Locales: apply_language's choice (settings_manager.gd)")
{
	const std::vector<std::string> Some = Pc::LocalesAvailable({ "de", "fr", "ja" });
	// The setting when it is available.
	CHECK(Pc::LocaleResolve("fr", Some, "de_DE", "") == "fr");
	CHECK(Pc::LocaleResolve("en", Some, "de_DE", "") == "en");
	// "system", or a language not available: the system's.
	CHECK(Pc::LocaleResolve("system", Some, "de_DE", "") == "de");
	CHECK(Pc::LocaleResolve("ru", Some, "ja-JP", "") == "ja");
	CHECK(Pc::LocaleResolve("system", Some, "ru_RU", "") == "en");
	// Under Steam, the language set for this game in Steam, over the OS.
	CHECK(Pc::LocaleResolve("system", Some, "de_DE", "french") == "fr");
	CHECK(Pc::LocaleResolve("system", Some, "de_DE", "russian") == "en");
	CHECK(Pc::LocaleResolve("ja", Some, "de_DE", "french") == "ja");
}

#endif
