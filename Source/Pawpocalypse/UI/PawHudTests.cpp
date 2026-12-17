// The HUD's engine half (docs/09 L3; docs/11 phase 3). PcHud's decisions are pinned in PawCore; these prove what the game
// builds around them: the string tables load and say Godot's English, the widgets show what the progress says, a press buys
// and tells the realm, the dock's real rect measures the field, nothing over the field takes a click, and the dock's
// navigation is written for every row.
//
// Pawpocalypse.UI.Strings        both tables registered; keys resolve to their English; a two-line value keeps its line.
// Pawpocalypse.UI.Hud.Readouts   currencies, rows (hidden, locked, priced, bulk), the multiplier, the zone and wave lines,
//                                the XP bar, all as the English a player reads.
// Pawpocalypse.UI.Hud.Press      a row press buys, answers on the frame, and a Kitten Count press wakes a kitten.
// Pawpocalypse.UI.Hud.Dock       the dock's rect, on either side, measures the field; a click over it is not a Pounce.
// Pawpocalypse.UI.Hud.HitTest    everything over the field is hit-test invisible.
// Pawpocalypse.UI.Hud.Navigation tabs and rows have explicit rules, the quick bar under them; the focus target is a shown row; badges.
// Pawpocalypse.UI.Hud.Boss       the boss panel during a fight, and its after-word when the boss dies.
// Pawpocalypse.UI.Hud.Realms     the stage line, the Bait button, every row as the player reads it, a press travels.
// Pawpocalypse.UI.Hud.Reawaken   the payout lines, the two-press confirm (focus to Cancel), Cancel, the box, the reset.
// Pawpocalypse.UI.Hud.Catches    every card as read (taken, or what stands in the way), the summary, the auto-pick box.
// Pawpocalypse.UI.Hud.Achievements  rows, marks, Claim and Claim all each pay once, the summary, the column.
// Pawpocalypse.UI.Hud.Jobs       locked by a boss, by Reawakens, closed by a rival, ready; owned and worn; the column.
//
// Negative tests: tools/sabotage_realm.py (`hud_*`).

#include "PcRainbow.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetNavigation.h"
#include "Components/PanelWidget.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBoxSlot.h"
#include "Core/PawGameSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/PawInputDeviceSubsystem.h"
#include "Misc/AutomationTest.h"
#include "UI/PawWidgets.h"
#include "PcAchievements.h"
#include "PcCards.h"
#include "PcCheats.h"
#include "PcData.h"
#include "PcEconomy.h"
#include "PcField.h"
#include "PcHud.h"
#include "UI/PawTooltip.h"
#include "PcJobs.h"
#include "PcProgress.h"
#include "PcStats.h"
#include "PcTree.h"
#include "Realm/PawRealmSim.h"
#include "Realm/PawRealmSubsystem.h"
#include "UI/PawButton.h"
#include "UI/PawUiConstants.h"
#include "UI/PawUiKit.h"
#include "UI/PawIcons.h"
#include "UI/PawHudScreen.h"
#include "UI/PawReawakenCeremony.h"
#include "UI/PawPounceClock.h"
#include "UI/PawText.h"
#include "UI/PawTokens.h"
#include "UI/PawTextTesting.h"
#include "UI/PawUiMemory.h"
#include "UI/PawSkillTreeScreen.h"
#include "UI/PawTutorialOverlay.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// A standalone game instance with its world and subsystems, a realm started on a fixed seed, and a HUD over it.
	struct FHudWorld
	{
		UGameInstance* GI = nullptr;
		UWorld* World = nullptr;
		UPawGameSubsystem* Game = nullptr;
		UPawRealmSubsystem* Realm = nullptr;
		UPawHudScreen* Hud = nullptr;

		bool Open(FAutomationTestBase& T)
		{
			GI = NewObject<UGameInstance>(GEngine);
			GI->InitializeStandalone();
			World = GI->GetWorld();
			Realm = World ? World->GetSubsystem<UPawRealmSubsystem>() : nullptr;
			Game = GI->GetSubsystem<UPawGameSubsystem>();
			if (!T.TestNotNull(TEXT("the realm subsystem"), Realm) || !T.TestNotNull(TEXT("the game subsystem"), Game)
				|| !T.TestTrue(TEXT("the game data is ready"), Game->IsDataReady()))
			{
				return false;
			}
			Game->NewGame();
			Realm->SetViewSize(1920.0, 1080.0);
			if (!T.TestTrue(TEXT("the realm starts"), Realm->StartRealm(77)))
			{
				return false;
			}
			Hud = CreateWidget<UPawHudScreen>(GI, PawUi::Resolve<UPawHudScreen>());
			if (!T.TestNotNull(TEXT("the HUD is built"), Hud))
			{
				return false;
			}
			Hud->SetDockOnLeft(true);
			Hud->SelectTab(Pc::PcDockTab::Upgrades);
			while (Hud->GetBuyMultiplier() != 1)
			{
				Hud->CycleMultiplier();
			}
			Hud->RefreshNow();
			return true;
		}

		void Close()
		{
			if (GI)
			{
				GI->Shutdown();
			}
			if (World)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
			}
		}

		Pc::PcProgress& P() { return Game->Progress(); }
		const Pc::PcGameData& D() { return Game->Data(); }
		int32 RowOf(const char* Id) const
		{
			const std::vector<std::string>& O = Pc::ShopRowOrder();
			for (int32 I = 0; I < static_cast<int32>(O.size()); ++I)
			{
				if (O[static_cast<size_t>(I)] == Id)
				{
					return I;
				}
			}
			return INDEX_NONE;
		}
	};

	FString S(const FText& T) { return T.ToString(); }

	bool Shown(const UWidget* W) { return W && W->GetVisibility() != ESlateVisibility::Collapsed && W->GetVisibility() != ESlateVisibility::Hidden; }

	// Every widget under Root (Root included) that would take a click.
	void ClickTakers(UWidget* Root, TArray<UWidget*>& Out)
	{
		if (!Root || !Shown(Root))
		{
			return;
		}
		const ESlateVisibility V = Root->GetVisibility();
		if (V == ESlateVisibility::Visible)
		{
			Out.Add(Root);
		}
		if (V == ESlateVisibility::HitTestInvisible)
		{
			return; // nothing under it can be hit
		}
		if (UPanelWidget* Panel = Cast<UPanelWidget>(Root))
		{
			for (int32 I = 0; I < Panel->GetChildrenCount(); ++I)
			{
				ClickTakers(Panel->GetChildAt(I), Out);
			}
		}
		if (UUserWidget* User = Cast<UUserWidget>(Root); User && User->WidgetTree)
		{
			ClickTakers(User->WidgetTree->RootWidget, Out);
		}
	}

	EUINavigationRule Rule(const UWidget* W, EUINavigation Dir, UWidget** OutTarget = nullptr)
	{
		const UWidgetNavigation* N = W ? W->Navigation.Get() : nullptr;
		if (!N)
		{
			return EUINavigationRule::Escape;
		}
		const FWidgetNavigationData& Data = Dir == EUINavigation::Up ? N->Up : Dir == EUINavigation::Down ? N->Down
			: Dir == EUINavigation::Left ? N->Left : N->Right;
		if (OutTarget)
		{
			*OutTarget = Data.Widget.Get();
		}
		return Data.Rule;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawUiStringsTest, "Pawpocalypse.UI.Strings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawUiStringsTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("ST_UI has its keys"), PawText::HasUi(TEXT("TAB_upgrades")));
	TestEqual(TEXT("a key says Godot's English"), S(PawText::Ui(TEXT("TAB_awards"))), FString(TEXT("Achievements")));
	TestEqual(TEXT("a data name by convention"), S(PawText::Data(TEXT("UPG"), "pounce_cooldown")), FString(TEXT("Pounce Recovery")));
	TestEqual(TEXT("a biome name"), S(PawText::Data(TEXT("TIER"), "tier_1")), FString(TEXT("Backyard")));
	const FString TwoLines = S(PawText::Ui(TEXT("SHOP_kitten_power_locked")));
	TestTrue(TEXT("a two-line value keeps its line break"), TwoLines.Contains(TEXT("\n")) && TwoLines.StartsWith(TEXT("Kitten Power")));
	TestFalse(TEXT("a missing key is missing"), PawText::HasUi(TEXT("NO_such_key")));
	FFormatNamedArguments Args;
	Args.Add(TEXT("name"), FText::AsCultureInvariant(TEXT("Shred")));
	Args.Add(TEXT("level"), PawText::Count(3));
	Args.Add(TEXT("price"), PawText::Amount(1234.0));
	TestEqual(TEXT("named arguments fill"), S(PawText::Ui(TEXT("SHOP_row_price"), Args)),
		FString::Printf(TEXT("Shred (Lv 3) — %s"), *S(PawText::Amount(1234.0))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudReadoutsTest, "Pawpocalypse.UI.Hud.Readouts", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudReadoutsTest::RunTest(const FString& Parameters)
{
	// Godot's English for this run (UI/PawTextTesting.h): it compares with Godot's words; the port's own English is
	// Pawpocalypse.UI.Text.PortWords' (Data/TextOverrides.csv).
	const PawTextTesting::FGodotWords GodotWords(*this);
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	Pc::PcProgress& P = W.P();
	P.Catnip = 300.0;
	W.Hud->RefreshNow();
	TestEqual(TEXT("Catnip"), S(W.Hud->GetCatnipText()), S(PawText::Amount(300.0)));
	TestEqual(TEXT("Stardust"), S(W.Hud->GetStardustText()), S(PawText::Amount(0.0)));

	// Rows, as a player reads them (Amounts.short prices). Sticker Box (D18, S4): the UI concept's row, the name, "Lv N" under
	// it, the price on its own plate (yellow when it can be paid), the upgrade's icon before them.
	const int32 Paw = W.RowOf("paw_damage");
	const double PawCost = Pc::UpgradeCostById(W.D(), P, "paw_damage");
	TestEqual(TEXT("a row's name"), S(W.Hud->GetRowButton(Paw)->GetLabel()), FString(TEXT("Paw Damage")));
	TestEqual(TEXT("its level under it"), S(W.Hud->GetRowButton(Paw)->GetDetail()), FString(TEXT("Lv 0")));
	TestEqual(TEXT("its price on the plate"), S(W.Hud->GetRowButton(Paw)->GetPriceTag()), S(PawText::Amount(PawCost)));
	TestTrue(TEXT("the plate yellow: it can be paid"), W.Hud->GetRowButton(Paw)->IsPriceTagPayable());
	TestEqual(TEXT("its icon"), W.Hud->GetRowButton(Paw)->GetIconName(), FString(TEXT("ui_icon_upgrade_paw_damage")));
	TestTrue(TEXT("drawn"), W.Hud->GetRowButton(Paw)->IsIconShown());
	// Missing Art v3 (2026-11-18, "Shred b, shield a"): Shield Pierce has its icon now (the shield split along a crack);
	// Shred's is the sheet ripped in two (tools/art/concept_icons.js, recorded like the cast).
	TestTrue(TEXT("Shield Pierce's icon drawn"), W.Hud->GetRowButton(W.RowOf("shield_pierce"))->IsIconShown());
	TestTrue(TEXT("Shred's icon drawn"), W.Hud->GetRowButton(W.RowOf("shred"))->IsIconShown());
	// "The other missing art is ok" (2026-11-18): every upgrade's row has its icon now.
	for (const Pc::PcUpgrade& U : W.D().Upgrades)
	{
		TestTrue(FString::Printf(TEXT("%hs: its icon drawn"), U.Id.c_str()), W.Hud->GetRowButton(W.RowOf(U.Id.c_str()))->IsIconShown());
	}
	TestFalse(TEXT("affordable: not locked"), W.Hud->GetRowButton(Paw)->IsLocked());
	const int32 Exec = W.RowOf("kitten_count"); // the dearest first level (D46: Execute's fell under this test's 300 Catnip)
	TestTrue(TEXT("unaffordable: locked"), Pc::UpgradeCostById(W.D(), P, "kitten_count") > P.Catnip && W.Hud->GetRowButton(Exec)->IsLocked());
	TestTrue(TEXT("its price on the off plate"), W.Hud->GetRowButton(Exec)->IsPriceTagShown() && !W.Hud->GetRowButton(Exec)->IsPriceTagPayable());
	TestTrue(TEXT("a locked row is still focusable (Slate-enabled)"), W.Hud->GetRowButton(Exec)->GetIsEnabled());
	// R4e: the board's rows: the words on the left, a little bigger, taller.
	TestTrue(TEXT("a shop row: words left, 18 px"), W.Hud->GetRowButton(Paw)->bAlignLeft
		&& FMath::IsNearlyEqual(W.Hud->GetRowButton(Paw)->LabelPx, static_cast<float>(PawUi::R4RowPx)));
	// Playtest 2026-11-26 (note 8): no wave line or bar on the HUD (the asset is what ships).
	for (const TCHAR* Gone : { TEXT("WavePlate"), TEXT("WaveBox"), TEXT("WaveLine"), TEXT("WaveBar") })
	{
		TestNull(FString::Printf(TEXT("no %s"), Gone), W.Hud->WidgetTree->FindWidget(Gone));
	}
	const int32 Power = W.RowOf("kitten_power");
	TestTrue(TEXT("Kitten Power waits for a kitten"), S(W.Hud->GetRowButton(Power)->GetLabel()).StartsWith(TEXT("Kitten Power — buy a Kitten first")));
	TestFalse(TEXT("with no price plate"), W.Hud->GetRowButton(Power)->IsPriceTagShown());
	TestTrue(TEXT("and is locked"), W.Hud->GetRowButton(Power)->IsLocked());
	for (int32 I = 0; I < static_cast<int32>(Pc::ShopRowOrder().size()); ++I)
	{
		const Pc::PcShopRow Row = Pc::ShopRow(W.D(), P, Pc::ShopRowOrder()[static_cast<size_t>(I)], 1);
		TestEqual(FString::Printf(TEXT("row %d shown as PcHud says"), I), Shown(W.Hud->GetRowButton(I)), Row.Kind != Pc::PcShopRowKind::Hidden);
	}

	// The buy amount (D18, S4): a switch of four, the amount in use yellow; Q steps through them, a press picks one.
	{
		FString Words;
		for (int32 I = 0; W.Hud->GetAmountButton(I); ++I)
		{
			Words += (I > 0 ? TEXT(" ") : TEXT("")) + S(W.Hud->GetAmountButton(I)->GetLabel());
		}
		TestEqual(TEXT("the switch says x1 x5 x10 Max"), Words, FString(TEXT("x1 x5 x10 Max")));
	}
	TestTrue(TEXT("x1 is the yellow one"), W.Hud->GetAmountButton(0)->HasActiveLook() && !W.Hud->GetAmountButton(1)->HasActiveLook());
	W.Hud->CycleMultiplier();
	TestTrue(TEXT("Q: x5 turns yellow, x1 not"), W.Hud->GetAmountButton(1)->HasActiveLook() && !W.Hud->GetAmountButton(0)->HasActiveLook());
	TestEqual(TEXT("the chosen button is x5's"), W.Hud->GetChosenAmountButton(), W.Hud->GetAmountButton(1));
	P.Catnip = 1e9;
	W.Hud->RefreshNow();
	const Pc::PcShopRow Bulk = Pc::ShopRow(W.D(), P, "paw_damage", 5);
	TestEqual(TEXT("a bulk row: the levels it buys"), S(W.Hud->GetRowButton(Paw)->GetDetail()), FString(TEXT("Lv 0  +5")));
	TestEqual(TEXT("and their price"), S(W.Hud->GetRowButton(Paw)->GetPriceTag()), S(PawText::Amount(Bulk.Price)));
	W.Hud->GetAmountButton(3)->OnClicked().Broadcast();
	TestEqual(TEXT("a press on Max picks Max"), W.Hud->GetBuyMultiplier(), int64(-1));
	TestTrue(TEXT("and Max is the yellow one"), W.Hud->GetAmountButton(3)->HasActiveLook() && !W.Hud->GetAmountButton(1)->HasActiveLook());
	W.Hud->CycleMultiplier();
	TestEqual(TEXT("and round to x1"), W.Hud->GetBuyMultiplier(), int64(1));

	// The zone plate and the wave line.
	P.Catnip = 300.0;
	W.Hud->RefreshNow();
	const Pc::PcZonePlate Zone = Pc::ZonePlate(W.Realm->GetSim().Field, W.D(), P);
	TestEqual(TEXT("the zone plate's kind"), Zone.Kind, Pc::PcZonePlateKind::Progress);
	TestEqual(TEXT("the zone plate"), S(W.Hud->GetZoneText()),
		FString::Printf(TEXT("Next biome  —  %s / %s"), *S(PawText::Amount(Zone.Have)), *S(PawText::Amount(Zone.Need))));
	// The bar keeps what Godot's Range keeps: the fraction snapped to 0.01.
	TestTrue(TEXT("its bar"), FMath::IsNearlyEqual(W.Hud->GetZoneFill(),
		static_cast<float>(Pc::GodotRangeValue(Zone.Fraction, 0.0, 1.0, Pc::GodotRangeStep)), 1e-6f));

	// The XP bar: within the level.
	P.CatchesLevel = 2;
	P.CatchesPoints = (Pc::TotalCatchesForLevel(W.D(), 2) + Pc::TotalCatchesForLevel(W.D(), 3)) * 0.5;
	W.Hud->RefreshNow();
	TestEqual(TEXT("XP: this level"), S(W.Hud->GetXpText(false)), FString(TEXT("Level 2")));
	TestEqual(TEXT("XP: the next"), S(W.Hud->GetXpText(true)), FString(TEXT("3")));
	TestTrue(TEXT("XP: half full"), FMath::IsNearlyEqual(W.Hud->GetXpFill(), 0.5f, 1e-4f));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudPressTest, "Pawpocalypse.UI.Hud.Press", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudPressTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	Pc::PcProgress& P = W.P();
	const int32 Paw = W.RowOf("paw_damage");
	const double Cost = Pc::UpgradeCostById(W.D(), P, "paw_damage");
	P.Catnip = Cost;
	W.Hud->RefreshNow();
	W.Hud->PressRow(Paw);
	TestEqual(TEXT("the press bought a level"), Pc::UpgradeLevel(P, "paw_damage"), int64_t(1));
	TestEqual(TEXT("and paid for it"), P.Catnip, 0.0);
	TestEqual(TEXT("the row answers on the frame"), S(W.Hud->GetRowButton(Paw)->GetDetail()), FString(TEXT("Lv 1")));
	TestEqual(TEXT("Catnip answers too"), S(W.Hud->GetCatnipText()), S(PawText::Amount(0.0)));
	// A press it cannot pay buys nothing, and still answers on the frame: Catnip changed behind the HUD's back (no tick
	// between), so only the press's own refresh shows the new amount (2026-11-10: this half was unasserted, and the
	// hud_press_waits_for_refresh sabotage, which drops that refresh, was MISSED in the nightly).
	P.Catnip = Cost * 0.5;
	W.Hud->PressRow(Paw);
	TestEqual(TEXT("a press it cannot pay buys nothing"), Pc::UpgradeLevel(P, "paw_damage"), int64_t(1));
	TestEqual(TEXT("a denied press answers on the frame too"), S(W.Hud->GetCatnipText()), S(PawText::Amount(Cost * 0.5)));

	// A Kitten Count press re-counts the realm's kittens (Godot's upgrade_purchased -> _sync_kitten_count).
	const int64_t Before = W.Realm->GetSim().Field.AwakeKittens();
	P.Catnip = 1e9;
	W.Hud->PressRow(W.RowOf("kitten_count"));
	TestEqual(TEXT("Kitten Count bought"), Pc::UpgradeLevel(P, "kitten_count"), int64_t(1));
	// Two a buy since D17 E4 (the line's step, from the data).
	TestEqual(TEXT("its kittens woke in the realm"), W.Realm->GetSim().Field.AwakeKittens(),
		Before + static_cast<int64_t>(W.D().FindUpgrade("kitten_count")->EffectPerLevel));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudDockTest, "Pawpocalypse.UI.Hud.Dock", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudDockTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcField& F = W.Realm->GetSim().Field;
	TestEqual(TEXT("without a dock the field is the view"), F.Bounds.X, 0.0);
	// A HUD 1920 x 1080 UI units (scale 1), dock on the left.
	W.Hud->ReportDockForSize(FVector2D(1920.0, 1080.0));
	TestEqual(TEXT("D-j (playtest 2026-11-26, note 24): the dock 480 wide, not hud.tscn's 568"), PawUi::DockWidth, 480.0);
	TestEqual(TEXT("left: the dock's rect"), W.Realm->GetDock().W, PawUi::DockWidth);
	TestTrue(TEXT("left: the field starts at the dock's edge"), FMath::IsNearlyEqual(F.Bounds.X, PawUi::DockWidth, 1e-9));
	TestTrue(TEXT("left: and runs to the right edge"), FMath::IsNearlyEqual(F.Bounds.X + F.Bounds.W, 1920.0, 1e-9));
	TestTrue(TEXT("a click over the dock is the dock's"), W.Realm->IsOverDock(100.0, 500.0));
	TestFalse(TEXT("a click on the field is a Pounce"), W.Realm->IsOverDock(1000.0, 500.0));
	// Flipped: the dock on the right.
	W.Hud->SetDockOnLeft(false);
	W.Hud->ReportDockForSize(FVector2D(1920.0, 1080.0));
	TestTrue(TEXT("right: the dock's rect"), FMath::IsNearlyEqual(W.Realm->GetDock().X, 1920.0 - PawUi::DockWidth, 1e-9));
	TestTrue(TEXT("right: the field starts at 0"), FMath::IsNearlyEqual(F.Bounds.X, 0.0, 1e-9));
	TestTrue(TEXT("right: and stops at the dock"), FMath::IsNearlyEqual(F.Bounds.W, 1920.0 - PawUi::DockWidth, 1e-9));
	TestTrue(TEXT("right: the dock takes its clicks"), W.Realm->IsOverDock(1800.0, 500.0));
	// A window of another size: the UI's units scale to the field's 1080.
	W.Hud->SetDockOnLeft(true);
	W.Hud->ReportDockForSize(FVector2D(1280.0, 800.0));
	TestTrue(TEXT("scaled: the dock in field units"), FMath::IsNearlyEqual(W.Realm->GetDock().W, PawUi::DockWidth * 1080.0 / 800.0, 1e-9));
	W.Hud->SetDockOnLeft(true);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudDockLookTest, "Pawpocalypse.UI.Hud.DockLook", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudDockLookTest::RunTest(const FString& Parameters)
{
	// D18 (S4, the UI concept's scrUpgrades): what the dock draws, read from the widgets it shows.
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	W.Hud->RefreshNow();
	UWidgetTree* Tree = W.Hud->WidgetTree;
	for (int32 I = 0; I < 6; ++I)
	{
		const UTextBlock* Title = Cast<UTextBlock>(Tree->FindWidget(PawUi::Numbered(TEXT("PageTitle"), I)));
		TestTrue(FString::Printf(TEXT("page %d's title is heavy"), I), Title && Title->GetFont().TypefaceFontName == FName(TEXT("Black")));
		TestEqual(FString::Printf(TEXT("page %d's title at the dock title's size"), I), Title ? Title->GetFont().Size : 0.0f,
			PawUi::FontPt(PawUi::DockTitlePx));
		const UVerticalBoxSlot* VS = Title ? Cast<UVerticalBoxSlot>(Title->Slot) : nullptr;
		if (I > 0)
		{
			TestTrue(FString::Printf(TEXT("page %d's title is not centred"), I), VS && VS->GetHorizontalAlignment() != HAlign_Center);
		}
	}
	const UTextBlock* Label = Cast<UTextBlock>(Tree->FindWidget(TEXT("AmountLabel")));
	TestTrue(TEXT("Buy amount before the switch"), Label && S(Label->GetText()) == TEXT("Buy amount"));
	TestTrue(TEXT("the switch sits on its plate"), W.Hud->GetAmountButton(0) && Tree->FindWidget(TEXT("AmountPlate"))
		&& W.Hud->GetAmountButton(0)->GetParent() && W.Hud->GetAmountButton(0)->GetParent()->GetParent() == Tree->FindWidget(TEXT("AmountPlate")));
	for (int32 I = 0; I < 4; ++I)
	{
		const UPawButton* Q = W.Hud->GetQuickButton(I);
		TestTrue(FString::Printf(TEXT("quick button %d on a plate, not bare"), I), Q && !Q->bBareLook && Q->IsIconShown());
		const UHorizontalBoxSlot* QS = Q ? Cast<UHorizontalBoxSlot>(Q->Slot) : nullptr;
		TestTrue(FString::Printf(TEXT("quick button %d shares the width"), I), QS && QS->GetSize().SizeRule == ESlateSizeRule::Fill);
	}
	const UWidget* Legend = Tree->FindWidget(TEXT("DockLegend"));
	const UWidget* Quick = Tree->FindWidget(TEXT("QuickBarBox"));
	const UPanelWidget* Body = Legend ? Legend->GetParent() : nullptr;
	TestTrue(TEXT("the legend sits above the quick bar"), Body && Quick && Quick->GetParent() == Body
		&& Body->GetChildIndex(Legend) < Body->GetChildIndex(Quick));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudStatusLookTest, "Pawpocalypse.UI.Hud.StatusLook", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudStatusLookTest::RunTest(const FString& Parameters)
{
	// D18 (S4, the UI concept's scrUpgrades): one status panel under the pills (the biome's name, the next biome's line, the
	// wave line, in that order), the concept's bar colours, the level on a plate as "Level n".
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	W.P().Catnip = 300.0;
	W.Hud->RefreshNow();
	UWidgetTree* Tree = W.Hud->WidgetTree;
	const UPanelWidget* Body = Cast<UPanelWidget>(Tree->FindWidget(TEXT("FieldBody")));
	const UWidget* Name = Tree->FindWidget(TEXT("BiomeName"));
	const UWidget* Zone = Tree->FindWidget(TEXT("ZonePlate"));
	TestTrue(TEXT("the panel holds the biome's name, then the next biome's line"), Body && Name && Zone
		&& Name->GetParent() == Body && Zone->GetParent() == Body && Body->GetChildIndex(Name) < Body->GetChildIndex(Zone));
	TestTrue(TEXT("the panel is the status row's, under the pills"), Body && Body->GetParent() == W.Hud->GetFieldPlate()
		&& W.Hud->GetFieldPlate()->GetParent() == W.Hud->GetStatusRow());
	const Pc::PcField& F = W.Realm->GetSim().Field;
	TestEqual(TEXT("the biome's name"), S(W.Hud->GetBiomeNameText()), S(PawText::Data(TEXT("TIER"), W.D().Tiers[static_cast<size_t>(F.TierIndex)].Id)));
	auto Fill = [&](const TCHAR* BarName)
	{
		const UProgressBar* B = Cast<UProgressBar>(Tree->FindWidget(BarName));
		return B ? B->GetWidgetStyle().FillImage.TintColor.GetSpecifiedColor() : FLinearColor::Transparent;
	};
	TestEqual(TEXT("the next biome's bar is the concept's green"), Fill(TEXT("ZoneBar")), PawTokens::UI_BAR_ZONE);
	TestEqual(TEXT("the level's bar is its purple"), Fill(TEXT("XpBar")), PawTokens::UI_BAR_XP);
	const UWidget* XpRow = Tree->FindWidget(TEXT("XpRow"));
	TestTrue(TEXT("the level's row on its plate"), XpRow && XpRow->GetParent() == Tree->FindWidget(TEXT("XpPlate")));
	TestTrue(TEXT("Level n before the bar"), S(W.Hud->GetXpText(false)).StartsWith(TEXT("Level ")));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudPounceLookTest, "Pawpocalypse.UI.Hud.PounceLook", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudPounceLookTest::RunTest(const FString& Parameters)
{
	// D18 (S4, the UI concept's scrUpgrades): "Pounce" and its key on a plate beside the clock, shown with the clock; a row
	// that cannot be bought yet shows the lock, the others their upgrade's icon.
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	UWidgetTree* Tree = W.Hud->WidgetTree;
	W.Hud->RefreshNow();
	TestFalse(TEXT("no Pounce skill: no plate"), Shown(W.Hud->GetPouncePlate()));
	W.P().BranchLevels["unlock_pounce"] = 1;
	W.Hud->RefreshNow();
	TestTrue(TEXT("with the skill, the clock"), Shown(W.Hud->GetPounceClock()));
	TestTrue(TEXT("and the plate beside it"), Shown(W.Hud->GetPouncePlate()));
	const UTextBlock* Label = Cast<UTextBlock>(Tree->FindWidget(TEXT("PounceLabel")));
	const UWidget* Prompt = Tree->FindWidget(TEXT("PouncePrompt"));
	const UWidget* Line = Tree->FindWidget(TEXT("PounceLine"));
	TestTrue(TEXT("the plate says Pounce"), Label && S(Label->GetText()) == TEXT("Pounce"));
	TestTrue(TEXT("then the key, on the same plate"), Line && Label && Prompt && Label->GetParent() == Line && Prompt->GetParent() == Line
		&& Line->GetParent() == Tree->FindWidget(TEXT("PouncePlate")));
	const int32 Power = W.RowOf("kitten_power");
	TestEqual(TEXT("a row that waits for a kitten shows the lock"), W.Hud->GetRowButton(Power)->GetIconName(), FString(TEXT("ui_lock")));
	TestTrue(TEXT("and the lock is drawn"), W.Hud->GetRowButton(Power)->IsIconShown());
	TestEqual(TEXT("a row that can be bought shows its upgrade"), W.Hud->GetRowButton(W.RowOf("paw_damage"))->GetIconName(),
		FString(TEXT("ui_icon_upgrade_paw_damage")));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudReawakenLookTest, "Pawpocalypse.UI.Hud.ReawakenLook", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudReawakenLookTest::RunTest(const FString& Parameters)
{
	// D18 (S4, the UI concept's scrReawaken): the payout in its own box, "+n" big and purple; the check box above the button;
	// the button yellow (with the Reawaken swirl) when it can be pressed, and the tab opening on it.
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	UWidgetTree* Tree = W.Hud->WidgetTree;
	W.Hud->SelectTab(Pc::PcDockTab::Reawaken);
	W.Hud->RefreshNow();
	const UPanelWidget* Body = Cast<UPanelWidget>(Tree->FindWidget(TEXT("PayoutBody")));
	TestTrue(TEXT("the payout's box holds the heading, the line, both multipliers"), Body && Body->GetParent() == Tree->FindWidget(TEXT("PayoutPanel"))
		&& Tree->FindWidget(TEXT("PayoutHead")) && Tree->FindWidget(TEXT("PayoutHead"))->GetParent() == Body
		&& Tree->FindWidget(TEXT("PayoutLine")) && Tree->FindWidget(TEXT("PayoutLine"))->GetParent() == Body
		&& Tree->FindWidget(TEXT("MultiplierText"))->GetParent() == Body && Tree->FindWidget(TEXT("CatnipMultiplierText"))->GetParent() == Body);
	const UTextBlock* Number = Cast<UTextBlock>(Tree->FindWidget(TEXT("PayoutText")));
	TestTrue(TEXT("+n big"), Number && FMath::IsNearlyEqual(Number->GetFont().Size, PawUi::FontPt(PawUi::PayoutNumberPx)));
	TestTrue(TEXT("+n purple"), Number && Number->GetColorAndOpacity().GetSpecifiedColor().Equals(PawTokens::UI_STARDUST_BRIGHT));
	const UPawButton* Ask = W.Hud->GetAskReawakenButton();
	const UPawButton* Go = W.Hud->GetReawakenButton();
	const UPanelWidget* Page = Go ? Go->GetParent() : nullptr;
	TestTrue(TEXT("the check box above the button"), Ask && Page && Ask->GetParent() == Page && Page->GetChildIndex(Ask) < Page->GetChildIndex(Go));
	TestTrue(TEXT("a plain check box, not a plate"), Ask && Ask->bFlatLook);
	// D18 (S4, 1.11, the UI concept's toggle()): yellow with the tick when on, cream with no tick when off.
	if (Ask)
	{
		UPawButton* Box = const_cast<UPawButton*>(Ask);
		Box->SetCheck(true, true);
		TestTrue(TEXT("ticked: yellow, the tick shown"), Box->GetCheckFill().Equals(PawTokens::UI_SELECTED) && Box->IsTickShown());
		Box->SetCheck(true, false);
		TestTrue(TEXT("unticked: cream, no tick"), Box->GetCheckFill().Equals(PawTokens::UI_PANEL) && !Box->IsTickShown());
	}
	TestEqual(TEXT("the button's icon is the Reawaken swirl"), Go ? Go->GetIconName() : FString(), PawUi::TabIconName(TEXT("reawaken")));
	TestFalse(TEXT("not ready: not yellow"), Go && Go->HasCallLook());
	Pc::PcProgress& P = W.P();
	P.LifetimeCatnipEver = 1e12;
	P.LifetimeCatnipThisCycle = 1e12;
	P.Catnip = 1e12;
	W.Hud->RefreshNow();
	TestTrue(TEXT("ready: yellow"), Go && Go->HasCallLook());
	TestTrue(TEXT("the tab opens on the button"), W.Hud->GetDesiredFocusTarget() == Go);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudDockConsumerTest, "Pawpocalypse.UI.Hud.DockConsumer", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudDockConsumerTest::RunTest(const FString& Parameters)
{
	// Review CR13 (2026-11-10): the dock takes its keys first through the device subsystem's consumer, which the HUD sets when
	// it activates and cleared, whoever had set it, when it was destructed. On a travel a new HUD can activate before the old
	// one's Slate goes: the old one's destruct then took the dock's keys from the new one, and pad A pressed a dock row twice
	// again (the bug fixed in HANDOFF-LOG (49)).
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	UPawInputDeviceSubsystem* D = W.GI->GetSubsystem<UPawInputDeviceSubsystem>();
	UPawHudScreen* Newer = CreateWidget<UPawHudScreen>(W.GI, PawUi::Resolve<UPawHudScreen>());
	if (!TestNotNull(TEXT("the device subsystem"), D) || !TestNotNull(TEXT("a second HUD"), Newer))
	{
		W.Close();
		return false;
	}
	TSharedPtr<SWidget> OldSlate = W.Hud->TakeWidget();
	TSharedPtr<SWidget> NewSlate = Newer->TakeWidget();
	W.Hud->ActivateWidget();
	Newer->ActivateWidget();
	TestTrue(TEXT("the newer HUD's dock takes its keys"), D->HasDockConsumer());
	OldSlate.Reset(); // the old HUD's Slate goes: its NativeDestruct
	TestTrue(TEXT("the old HUD's destruct leaves the newer HUD's consumer"), D->HasDockConsumer());
	Newer->DeactivateWidget();
	NewSlate.Reset();
	TestFalse(TEXT("the newer HUD's own destruct clears it"), D->HasDockConsumer());
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudHitTestTest, "Pawpocalypse.UI.Hud.HitTest", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudHitTestTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	// Over the field nothing may eat the click that Pounce needs (Godot's MOUSE_FILTER_STOP lesson, docs/05 §6.1).
	TestEqual(TEXT("the HUD's root lets clicks through"), W.Hud->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
	for (UWidget* Part : { W.Hud->GetStatusRow(), static_cast<UWidget*>(W.Hud->GetPounceClock()), W.Hud->GetBossPanel() })
	{
		TArray<UWidget*> Takers;
		ClickTakers(Part, Takers);
		TestEqual(FString::Printf(TEXT("%s takes no click"), Part ? *Part->GetName() : TEXT("(null)")), Takers.Num(), 0);
	}
	// The dock does take them (its buttons).
	TArray<UWidget*> DockTakers;
	ClickTakers(W.Hud->GetDock(), DockTakers);
	TestTrue(TEXT("the dock's buttons take clicks"), DockTakers.Num() > 10);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudNavigationTest, "Pawpocalypse.UI.Hud.Navigation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudNavigationTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	W.Hud->RefreshNow();
	TArray<UWidget*> Column = { W.Hud->GetChosenAmountButton() };
	for (int32 I = 0; I < static_cast<int32>(Pc::ShopRowOrder().size()); ++I)
	{
		if (Shown(W.Hud->GetRowButton(I)))
		{
			Column.Add(W.Hud->GetRowButton(I));
		}
	}
	TestTrue(TEXT("rows are shown"), Column.Num() > 5);
	UWidget* Tab = W.Hud->GetTabButton(Pc::PcDockTab::Upgrades);
	UWidget* Target = nullptr;
	TestEqual(TEXT("the open tab leads down to the page"), Rule(Tab, EUINavigation::Down, &Target), EUINavigationRule::Explicit);
	TestTrue(TEXT("to the buy amount's chosen button"), Target == Column[0]);
	for (int32 I = 0; I < Column.Num(); ++I)
	{
		Target = nullptr;
		TestEqual(FString::Printf(TEXT("item %d up is explicit"), I), Rule(Column[I], EUINavigation::Up, &Target), EUINavigationRule::Explicit);
		TestTrue(FString::Printf(TEXT("item %d up goes to the one above"), I), Target == (I == 0 ? Tab : Column[I - 1]));
		if (I + 1 < Column.Num())
		{
			Target = nullptr;
			TestEqual(FString::Printf(TEXT("item %d down is explicit"), I), Rule(Column[I], EUINavigation::Down, &Target), EUINavigationRule::Explicit);
			TestTrue(FString::Printf(TEXT("item %d down skips hidden rows"), I), Target == Column[I + 1]);
		}
		else
		{
			// Playtest 2026-12-13 (note 18): on down to the quick bar (it was the end of the pad's reach).
			Target = nullptr;
			TestTrue(TEXT("the last row leads down to the quick bar"), Rule(Column[I], EUINavigation::Down, &Target) == EUINavigationRule::Explicit
				&& Target == W.Hud->GetQuickButton(0));
		}
	}
	// The quick bar (Settings, Skills, Save, Quit): left and right along it, up to the column's last row, down stops.
	for (int32 I = 0; I < 4; ++I)
	{
		UWidget* Q = W.Hud->GetQuickButton(I);
		if (!TestNotNull(FString::Printf(TEXT("quick %d"), I), Q))
		{
			continue;
		}
		Target = nullptr;
		TestTrue(FString::Printf(TEXT("quick %d up to the last row"), I), Rule(Q, EUINavigation::Up, &Target) == EUINavigationRule::Explicit
			&& Target == Column.Last());
		TestEqual(FString::Printf(TEXT("quick %d down stops"), I), Rule(Q, EUINavigation::Down), EUINavigationRule::Stop);
		Target = nullptr;
		if (I < 3)
		{
			TestTrue(FString::Printf(TEXT("quick %d right to the next"), I), Rule(Q, EUINavigation::Right, &Target) == EUINavigationRule::Explicit
				&& Target == W.Hud->GetQuickButton(I + 1));
		}
		else
		{
			TestEqual(TEXT("Quit stops on the right"), Rule(Q, EUINavigation::Right), EUINavigationRule::Stop);
		}
		Target = nullptr;
		if (I > 0)
		{
			TestTrue(FString::Printf(TEXT("quick %d left to the one before"), I), Rule(Q, EUINavigation::Left, &Target) == EUINavigationRule::Explicit
				&& Target == W.Hud->GetQuickButton(I - 1));
		}
	}
	// The dock's own navigator (in play the dock takes up, down and press itself, TickRepeat, so the rules above are never
	// asked there; the pad tour walks it for real): the quick bar one stop under the last row, the column wrapping through
	// it; left and right along the bar, stopping at its ends; a row's left and right stay the tabs'.
	{
		UWidget* Q0 = W.Hud->GetQuickButton(0);
		UWidget* Q1 = W.Hud->GetQuickButton(1);
		UWidget* Q2 = W.Hud->GetQuickButton(2);
		UWidget* Q3 = W.Hud->GetQuickButton(3);
		TestEqual(TEXT("the four quick buttons are the bar"), W.Hud->QuickColumn().Num(), 4);
		TestTrue(TEXT("navigator: down from the last row to the quick bar"), W.Hud->DockStepTarget(Column.Last(), 1) == Q0);
		TestTrue(TEXT("navigator: up from Save to the last row"), W.Hud->DockStepTarget(Q2, -1) == Column.Last());
		TestTrue(TEXT("navigator: down from Quit wraps to the top"), W.Hud->DockStepTarget(Q3, 1) == Column[0]);
		TestTrue(TEXT("navigator: up from the top wraps to the quick bar"), W.Hud->DockStepTarget(Column[0], -1) == Q0);
		TestTrue(TEXT("navigator: rows still step one by one"), Column.Num() > 2 && W.Hud->DockStepTarget(Column[1], 1) == Column[2]);
		TestTrue(TEXT("along the bar: right"), W.Hud->QuickStepTarget(Q0, 1) == Q1);
		TestTrue(TEXT("along the bar: left"), W.Hud->QuickStepTarget(Q2, -1) == Q1);
		TestNull(TEXT("the bar's right end stops"), W.Hud->QuickStepTarget(Q3, 1));
		TestNull(TEXT("the bar's left end stops"), W.Hud->QuickStepTarget(Q0, -1));
		TestNull(TEXT("a row's right is not the bar's"), W.Hud->QuickStepTarget(Column[1], 1));
	}
	// D18 (S4): the buy amount's switch, left and right along it; each of the four up to the tab, down to the first row.
	for (int32 I = 0; W.Hud->GetAmountButton(I); ++I)
	{
		UWidget* B = W.Hud->GetAmountButton(I);
		Target = nullptr;
		TestTrue(FString::Printf(TEXT("amount %d up to the tab"), I), Rule(B, EUINavigation::Up, &Target) == EUINavigationRule::Explicit && Target == Tab);
		Target = nullptr;
		TestTrue(FString::Printf(TEXT("amount %d down to the first row"), I), Rule(B, EUINavigation::Down, &Target) == EUINavigationRule::Explicit
			&& Column.Num() > 1 && Target == Column[1]);
		Target = nullptr;
		if (W.Hud->GetAmountButton(I + 1))
		{
			TestTrue(FString::Printf(TEXT("amount %d right to the next"), I), Rule(B, EUINavigation::Right, &Target) == EUINavigationRule::Explicit
				&& Target == W.Hud->GetAmountButton(I + 1));
		}
		else
		{
			TestEqual(TEXT("the last amount stops on the right"), Rule(B, EUINavigation::Right), EUINavigationRule::Stop);
		}
	}
	// Tabs walk left and right among the shown ones.
	UWidget* Next = nullptr;
	TestEqual(TEXT("a tab's right is explicit"), Rule(Tab, EUINavigation::Right, &Next), EUINavigationRule::Explicit);
	TestTrue(TEXT("to the next tab"), Next == W.Hud->GetTabButton(Pc::PcDockTab::Reawaken));
	TestFalse(TEXT("Jobs is hidden with no job"), Shown(W.Hud->GetTabButton(Pc::PcDockTab::Jobs)));

	// The focus target is a shown row (never nothing: the pad would die).
	UWidget* Focus = W.Hud->GetDesiredFocusTarget();
	TestTrue(TEXT("a focus target exists and is shown"), Focus && Shown(Focus));

	// Badges: Upgrades, affordable, starred when another tab is open, never on itself.
	W.P().Catnip = 1e9;
	W.Hud->SelectTab(Pc::PcDockTab::Realms);
	TestTrue(TEXT("the Upgrades star while Realms is open"), W.Hud->GetTabButton(Pc::PcDockTab::Upgrades)->HasBadge());
	W.Hud->SelectTab(Pc::PcDockTab::Upgrades);
	TestFalse(TEXT("no star on the open tab"), W.Hud->GetTabButton(Pc::PcDockTab::Upgrades)->HasBadge());
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudBossTest, "Pawpocalypse.UI.Hud.Boss", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudBossTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcGameData& D = W.D();
	Pc::PcProgress& P = W.P();
	TestFalse(TEXT("no panel without a boss"), W.Hud->IsBossPanelVisible());
	const int32 BossIndex = static_cast<int32>(Pc::RealmIndex(D, D.Code.BossRealms.front()));
	const Pc::PcTier& Tier = D.Tiers[static_cast<size_t>(BossIndex)];
	const Pc::PcBoss* Boss = D.FindBoss(Tier.BossData);
	if (!TestNotNull(TEXT("the first boss"), Boss))
	{
		W.Close();
		return false;
	}
	Pc::CheatUnlockAllTiers(D, P);
	TestTrue(TEXT("travel to the boss biome"), W.Realm->Travel(BossIndex));
	P.BaitKillsByBiome[P.CurrentBiomeId] += Pc::BaitShortfall(D, P, *Boss) * Boss->KillsPerBait; // the Bait bank (D17 E2)
	P.Catnip = 1e15;
	TestTrue(TEXT("summoned"), W.Realm->SummonBoss());
	W.Realm->AdvanceFrame(FPawRealmSim::Step);
	W.Hud->Pump(1.0);
	TestTrue(TEXT("the panel during the fight"), W.Hud->IsBossPanelVisible());
	const FString Name = S(PawText::Data(TEXT("BOSS"), Tier.BossData));
	TestTrue(TEXT("names the boss and its phase"), S(W.Hud->GetBossText()).StartsWith(FString::Printf(TEXT("%s  —  Phase 1  —  "), *Name)));

	// D18 (S4, the UI concept's scrBoss): SHIELDED on its own red tag, not on the line.
	Pc::PcField& F = W.Realm->GetSim().Field;
	const bool bWasShielded = F.bBossShielded;
	F.bBossShielded = false;
	W.Hud->RefreshNow();
	TestFalse(TEXT("unshielded: no tag"), W.Hud->IsBossShieldTagShown());
	F.bBossShielded = true;
	W.Hud->RefreshNow();
	TestTrue(TEXT("shielded: the tag"), W.Hud->IsBossShieldTagShown());
	TestFalse(TEXT("and not on the line"), S(W.Hud->GetBossText()).Contains(TEXT("SHIELDED")));
	F.bBossShielded = bWasShielded;

	// Killed: the after-word stays, the bar empties.
	Pc::DamageFieldBoss(F, D, P, W.Realm->GetSim().Input, F.BossHp * 10.0, 1.0);
	F.bBossShielded = false;
	if (F.bBossUp)
	{
		F.BossInvulnTimer = 0.0;
		Pc::DamageFieldBoss(F, D, P, W.Realm->GetSim().Input, 1e30, 1.0);
	}
	W.Realm->AdvanceFrame(FPawRealmSim::Step);
	W.Hud->Pump(1.0);
	TestFalse(TEXT("the boss is down"), F.bBossUp);
	TestTrue(TEXT("the panel stays for its after-word"), W.Hud->IsBossPanelVisible());
	TestTrue(TEXT("it says the boss is defeated"), S(W.Hud->GetBossText()).StartsWith(FString::Printf(TEXT("%s DEFEATED"), *Name)));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudRealmsTest, "Pawpocalypse.UI.Hud.Realms", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudRealmsTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcGameData& D = W.D();
	Pc::PcProgress& P = W.P();
	W.Hud->SelectTab(Pc::PcDockTab::Realms);
	const FString Here = S(PawText::Data(TEXT("TIER"), D.Tiers[0].Id));
	const FString Next = S(PawText::Data(TEXT("TIER"), D.Tiers[1].Id));

	// The stage line names the boss in the way and where it lives.
	const FString FirstBossBiome = S(PawText::Data(TEXT("TIER"), D.Code.BossRealms.front()));
	const FString FirstBoss = S(PawText::Data(TEXT("BOSS"), D.Tiers[static_cast<size_t>(Pc::RealmIndex(D, D.Code.BossRealms.front()))].BossData));
	TestEqual(TEXT("the stage line"), S(W.Hud->GetStageText()),
		FString::Printf(TEXT("Evolution Stage 1 — next: defeat %s in %s"), *FirstBoss, *FirstBossBiome));
	// No boss here: the Summon button (D33 E2) points at the next one, with its portrait, and cannot be pressed.
	TestEqual(TEXT("the Summon button points elsewhere"), S(W.Hud->GetBaitButton()->GetLabel()),
		FString::Printf(TEXT("The next boss is in %s."), *FirstBossBiome));
	TestTrue(TEXT("and is locked"), W.Hud->GetBaitButton()->IsLocked());
	TestEqual(TEXT("the next boss's portrait"), W.Hud->GetBaitButton()->GetIconName(),
		PawUi::BossIconName(UTF8_TO_TCHAR(D.Tiers[static_cast<size_t>(Pc::RealmIndex(D, D.Code.BossRealms.front()))].BossData.c_str())));

	// The rows, as read.
	TestEqual(TEXT("here"), S(W.Hud->GetRealmButton(0)->GetLabel()), FString::Printf(TEXT("%s — you are here"), *Here));
	// D18 (S4, the UI concept's scrRealms): the cat's biome on the yellow plate with the paw (Godot: green words, locked);
	// a press there does nothing (PcHud's row is not enabled).
	TestTrue(TEXT("here is on the yellow plate"), W.Hud->GetRealmButton(0)->HasActiveLook() && !W.Hud->GetRealmButton(0)->IsLocked());
	TestEqual(TEXT("here wears the paw"), W.Hud->GetRealmButton(0)->GetIconName(), PawUi::TabIconName(TEXT("upgrades")));
	TestFalse(TEXT("here's row is not enabled in PcHud (a press is nothing)"), Pc::RealmRow(D, P, 0).bEnabled);
	TestTrue(TEXT("its words on the left"), W.Hud->GetRealmButton(0)->bAlignLeft);
	const double Owed = Pc::CatnipUntilUnlocked(D, P, D.Tiers[1]);
	TestEqual(TEXT("the next biome names the Catnip it still wants"), S(W.Hud->GetRealmButton(1)->GetLabel()),
		FString::Printf(TEXT("%s — earn %s more"), *Next, *S(PawText::Amount(Owed))));
	TestTrue(TEXT("and is locked"), W.Hud->GetRealmButton(1)->IsLocked());
	TestEqual(TEXT("and wears Catnip (what it is missing)"), W.Hud->GetRealmButton(1)->GetIconName(), PawUi::CurrencyIconName(TEXT("catnip")));
	TestEqual(TEXT("a biome further off wears the lock"), W.Hud->GetRealmButton(static_cast<int32>(D.Tiers.size()) - 1)->GetIconName(),
		FString(TEXT("ui_lock")));
	// D46: the goal counts the Catnip earned since the count began (the new game), not this run's.
	Pc::AdvanceOpenBiomes(D, P);
	P.LifetimeCatnipThisCycle += D.Tiers[1].CatnipToUnlock + 1.0;
	P.LifetimeCatnipEver += D.Tiers[1].CatnipToUnlock + 1.0;
	Pc::AdvanceOpenBiomes(D, P);
	W.Hud->RefreshNow();
	TestEqual(TEXT("open: travel"), S(W.Hud->GetRealmButton(1)->GetLabel()), FString::Printf(TEXT("Travel: %s"), *Next));
	TestFalse(TEXT("and pressable"), W.Hud->GetRealmButton(1)->IsLocked());
	TestEqual(TEXT("and wears the flag"), W.Hud->GetRealmButton(1)->GetIconName(), PawUi::TabIconName(TEXT("realms")));
	TestFalse(TEXT("a newly open biome leans but is not yellow (yellow is where the cat is)"), W.Hud->GetRealmButton(1)->HasCallLook()
		|| W.Hud->GetRealmButton(1)->HasActiveLook());
	int32 Gated = INDEX_NONE;
	for (int32 I = 0; I < static_cast<int32>(D.Tiers.size()) && Gated == INDEX_NONE; ++I)
	{
		if (!Pc::IsTierUnlocked(D, P, D.Tiers[static_cast<size_t>(I)].RequiredEvolutionStage))
		{
			Gated = I;
		}
	}
	if (TestTrue(TEXT("a stage-gated biome exists"), Gated != INDEX_NONE))
	{
		TestTrue(TEXT("a stage-gated row says locked"), S(W.Hud->GetRealmButton(Gated)->GetLabel()).EndsWith(TEXT(" — locked")));
	}

	// The press travels: the realm swaps its field, and the rows follow.
	W.Hud->PressRealm(1);
	TestEqual(TEXT("travelled"), W.Realm->GetSim().Field.TierIndex, int64_t(1));
	TestEqual(TEXT("the progress is there"), FString(UTF8_TO_TCHAR(P.CurrentBiomeId.c_str())), FString(UTF8_TO_TCHAR(D.Tiers[1].Id.c_str())));
	TestTrue(TEXT("the row now says here"), S(W.Hud->GetRealmButton(1)->GetLabel()).EndsWith(TEXT(" — you are here")));
	W.Hud->PressRealm(Gated);
	TestEqual(TEXT("a locked row does not travel"), W.Realm->GetSim().Field.TierIndex, int64_t(1));

	// The auto-travel box: hidden until the tree's Auto-Travel node is owned (hud.gd), then it writes the realm's setting.
	TestEqual(TEXT("no auto-travel box before the node"), W.Hud->GetAutoTravelButton()->GetVisibility(), ESlateVisibility::Collapsed);
	TestFalse(TEXT("and not in the column"), W.Hud->PageColumn().Contains(W.Hud->GetAutoTravelButton()));
	P.BranchLevels["auto_travel"] = 1;
	W.Hud->RefreshNow();
	TestEqual(TEXT("the box once the node is owned"), W.Hud->GetAutoTravelButton()->GetVisibility(), ESlateVisibility::Visible);
	TestTrue(TEXT("and in the column"), W.Hud->PageColumn().Contains(W.Hud->GetAutoTravelButton()));
	const bool bBefore = W.Realm->GetAutoTravel();
	W.Hud->ToggleAutoTravel();
	TestEqual(TEXT("auto-travel toggled into the realm"), W.Realm->GetAutoTravel(), !bBefore);
	TestEqual(TEXT("and the box shows it"), W.Hud->GetAutoTravelButton()->IsTicked(), !bBefore);
	// The running field gets it: the slot's value reaches the field's input on the next frame (the field reads only that).
	W.Realm->AdvanceFrame(FPawRealmSim::Step);
	TestEqual(TEXT("the field runs with the toggled value"), W.Realm->GetSim().Input.bAutoTravelSetting, !bBefore);
	W.Hud->ToggleAutoTravel();

	// Navigation walks the page's column, locked rows included (the player reads them).
	const TArray<UWidget*> Column = W.Hud->PageColumn();
	TestTrue(TEXT("the column holds every row, locked ones too"), Column.Contains(W.Hud->GetRealmButton(Gated)) && Column.Contains(W.Hud->GetRealmButton(1)));
	UWidget* Target = nullptr;
	const int32 At = Column.IndexOfByKey(W.Hud->GetRealmButton(Gated));
	if (At > 0)
	{
		TestEqual(TEXT("a locked row's up is explicit"), Rule(Column[At], EUINavigation::Up, &Target), EUINavigationRule::Explicit);
		TestTrue(TEXT("to the row above"), Target == Column[At - 1]);
	}
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudReawakenTest, "Pawpocalypse.UI.Hud.Reawaken", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudReawakenTest::RunTest(const FString& Parameters)
{
	// Godot's English for this run (UI/PawTextTesting.h): it compares with Godot's words; the port's own English is
	// Pawpocalypse.UI.Text.PortWords' (Data/TextOverrides.csv).
	const PawTextTesting::FGodotWords GodotWords(*this);
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcGameData& D = W.D();
	Pc::PcProgress& P = W.P();
	if (W.Hud->GetAskReawakenButton()->IsTicked() == false)
	{
		W.Hud->ToggleAskBeforeReawaken(); // the default: ask
	}
	W.Hud->SelectTab(Pc::PcDockTab::Reawaken);
	TestEqual(TEXT("a fresh game is not worth it"), S(W.Hud->GetReawakenButton()->GetLabel()),
		FString::Printf(TEXT("Not worth it yet — only +%s"), *S(PawText::Amount(Pc::PendingStardust(D, P)))));
	TestTrue(TEXT("and is locked"), W.Hud->GetReawakenButton()->IsLocked());
	TestTrue(TEXT("the progress line counts toward the first"), S(W.Hud->GetReawakenProgressText()).EndsWith(TEXT("earned toward your first Reawaken")));
	W.Hud->PressReawaken();
	TestEqual(TEXT("a locked press does nothing"), P.ReawakenCount, int64_t(0));

	// Worth it: the payout and the multiplier, then the button.
	P.LifetimeCatnipEver = 1e12;
	P.LifetimeCatnipThisCycle = 1e12;
	P.Catnip = 1e12;
	P.UpgradeLevels["paw_damage"] = 7;
	const double Pending = Pc::PendingStardust(D, P);
	P.Stardust = Pending; // as big as the payout, so the total reads twice it (a few Stardust would vanish in "1.0M")
	W.Hud->RefreshNow();
	TestEqual(TEXT("the payout"), S(W.Hud->GetPayoutText()), FString::Printf(TEXT("+%s"), *S(PawText::Amount(Pending))));
	TestEqual(TEXT("the total after it"), S(W.Hud->GetTotalText()), FString::Printf(TEXT("Total: %s"), *S(PawText::Amount(2.0 * Pending))));
	TestNotEqual(TEXT("which differs from the payout"), S(W.Hud->GetTotalText()), FString::Printf(TEXT("Total: %s"), *S(PawText::Amount(Pending))));
	TestTrue(TEXT("the multiplier now and after"), S(W.Hud->GetMultiplierText()).StartsWith(TEXT("Damage multiplier 1.00x  →  ")));
	// D17 E3: the Catnip line under it, the same curve's square root (x1.00 before any Reawaken, more after this one).
	TestTrue(TEXT("the Catnip multiplier now and after"), S(W.Hud->GetCatnipMultiplierText()).StartsWith(TEXT("Catnip multiplier x1.00  →  x")));
	TestFalse(TEXT("the Catnip multiplier rises with this Reawaken"), S(W.Hud->GetCatnipMultiplierText()).EndsWith(TEXT("x1.00")));
	TestEqual(TEXT("the button"), S(W.Hud->GetReawakenButton()->GetLabel()), FString(TEXT("Reawaken (Reawaken 0)")));
	TestFalse(TEXT("unlocked"), W.Hud->GetReawakenButton()->IsLocked());

	// The first press arms; the selection moves to Cancel; nothing has happened yet.
	W.Hud->PressReawaken();
	TestTrue(TEXT("armed"), W.Hud->IsReawakenArmed());
	TestEqual(TEXT("the button asks again"), S(W.Hud->GetReawakenButton()->GetLabel()), FString(TEXT("Confirm — this resets your life")));
	TestTrue(TEXT("Cancel appears"), Shown(W.Hud->GetCancelReawakenButton()));
	TestTrue(TEXT("the selection is on Cancel, not under the key"), W.Hud->GetDesiredFocusTarget() == W.Hud->GetCancelReawakenButton());
	TestEqual(TEXT("not reawakened yet"), P.ReawakenCount, int64_t(0));
	W.Hud->CancelReawaken();
	TestFalse(TEXT("Cancel disarms"), W.Hud->IsReawakenArmed());
	TestFalse(TEXT("and hides itself"), Shown(W.Hud->GetCancelReawakenButton()));
	// Looking away disarms too.
	W.Hud->PressReawaken();
	W.Hud->SelectTab(Pc::PcDockTab::Upgrades);
	W.Hud->SelectTab(Pc::PcDockTab::Reawaken);
	TestFalse(TEXT("a tab change disarms"), W.Hud->IsReawakenArmed());

	// Travelled away first, so the reset has somewhere to bring the cat back from.
	P.LifetimeCatnipThisCycle = 1e12;
	TestTrue(TEXT("travel to the second biome"), W.Realm->Travel(1));
	const double StardustBefore = P.Stardust;
	TestFalse(TEXT("Reawakened (reawaken_1) not earned before"), Pc::IsAchievementEarned(P, "reawaken_1"));
	// The ceremony plays first (Pawpocalypse.UI.Ceremony.*); this world has no Menu stack, so its end travels at once.
	auto PlayOutCeremony = [&W]()
	{
		for (int32 F = 0; F < 400 && W.Hud->GetCeremony()->IsPlaying(); ++F)
		{
			W.Hud->Pump(1.0 / 60.0);
		}
	};
	W.Hud->PressReawaken();
	W.Hud->PressReawaken();
	TestEqual(TEXT("the second press reawakens"), P.ReawakenCount, int64_t(1));
	TestEqual(TEXT("no travel while the ceremony plays"), W.Realm->GetSim().Field.TierIndex, int64_t(1));
	PlayOutCeremony();
	// The realm is told (TierController._on_reawakened, the `reawakened` signal): the travel that follows rebuilds the
	// field, so what only the signal does is earn the Reawaken's achievements, at once, before any step.
	TestTrue(TEXT("Reawakened (reawaken_1) earned by the Reawaken itself"), Pc::IsAchievementEarned(P, "reawaken_1"));
	TestTrue(TEXT("the Stardust landed"), P.Stardust > StardustBefore);
	TestEqual(TEXT("the base upgrades reset"), Pc::UpgradeLevel(P, "paw_damage"), Pc::StartingUpgradeLevel(D, P));
	TestEqual(TEXT("back in the first biome"), W.Realm->GetSim().Field.TierIndex, int64_t(0));
	TestFalse(TEXT("disarmed after"), W.Hud->IsReawakenArmed());

	// "Ask before Reawakening" off: one press does it.
	W.Hud->ToggleAskBeforeReawaken();
	TestFalse(TEXT("the box unticks"), W.Hud->GetAskReawakenButton()->IsTicked());
	P.LifetimeCatnipEver = 1e14;
	// Kittens bought this life follow the reset. (The reset clears the current biome, so the return to the first biome
	// always runs, as Godot's _travel_to_first_biome does from inside it too: that travel re-counts them.)
	P.UpgradeLevels["kitten_count"] = 5;
	W.Realm->OnProgressChanged(true);
	TestEqual(TEXT("five kittens out"), W.Realm->GetSim().Field.AwakeKittens(), static_cast<int64_t>(Pc::KittenCount(D, P)));
	W.Hud->RefreshNow();
	W.Hud->PressReawaken();
	TestEqual(TEXT("one press with the box off"), P.ReawakenCount, int64_t(2));
	TestEqual(TEXT("the kittens follow the reset"), W.Realm->GetSim().Field.AwakeKittens(), static_cast<int64_t>(Pc::KittenCount(D, P)));
	TestTrue(TEXT("fewer than before it"), Pc::KittenCount(D, P) < 5);

	// Territory wins (designer 2026-11-01): the next run opens in the starting biome, whether the Reawaken happened
	// deeper than it or shallower, and never in the first biome. (With no Menu stack there is no spend step, so the HUD
	// travels when the ceremony ends, as Godot's _travel_to_starting_biome does with no tree in the scene;
	// tools/check_godot_reawaken_travel.py.)
	// D46 as revised (2026-12-14): Legacy still names the starting biome (its free shop levels are gone).
	Pc::CheatUnlockAllTiers(D, P);
	P.BranchLevels["legacy"] = 10; // Legacy level 10: start in biome 6 (two levels a biome since 2026-12-14, round 5)
	const int64 Start = Pc::StartingBiomeIndex(D, P) - 1;
	TestEqual(TEXT("Territory asks for the sixth biome"), Start, int64(5));
	int64 Count = P.ReawakenCount;
	for (const int32 From : { 7, 1, 5 }) // deeper, shallower, already there
	{
		P.LifetimeCatnipThisCycle = 1e30;
		TestTrue(TEXT("travel before the Reawaken"), W.Realm->Travel(From));
		P.LifetimeCatnipEver *= 100.0;
		W.Hud->RefreshNow();
		W.Hud->PressReawaken();
		TestEqual(TEXT("reawakened with Territory"), P.ReawakenCount, ++Count);
		PlayOutCeremony();
		TestEqual(FString::Printf(TEXT("from biome %d: in the sixth biome at once"), From + 1),
			W.Realm->GetSim().Field.TierIndex, Start);
		TestTrue(TEXT("D46: the starting biome and those before it are open, the one after it locked again"),
			Pc::IsBiomeUnlocked(D, P, D.Tiers[1]) && Pc::IsBiomeUnlocked(D, P, D.Tiers[5]) && !Pc::IsBiomeUnlocked(D, P, D.Tiers[6]));
		TestEqual(TEXT("and the progress says so"), FString(UTF8_TO_TCHAR(P.CurrentBiomeId.c_str())),
			FString(UTF8_TO_TCHAR(D.Tiers[static_cast<size_t>(Start)].Id.c_str())));
		for (int32 F = 0; F < 200; ++F)
		{
			W.Realm->AdvanceFrame(FPawRealmSim::Step);
		}
		TestEqual(TEXT("and stays there (no late travel)"), W.Realm->GetSim().Field.TierIndex, Start);
	}
	W.Hud->ToggleAskBeforeReawaken(); // back to the default for the next test
	W.Close();
	return true;
}

namespace
{
	int32 CardIndex(const Pc::PcGameData& D, const char* Id)
	{
		for (int32 I = 0; I < static_cast<int32>(D.Cards.size()); ++I)
		{
			if (D.Cards[static_cast<size_t>(I)].Id == Id)
			{
				return I;
			}
		}
		return INDEX_NONE;
	}

	int32 JobIndex(const Pc::PcGameData& D, const char* Id)
	{
		const std::vector<const Pc::PcJob*> All = Pc::AllJobs(D);
		for (int32 I = 0; I < static_cast<int32>(All.size()); ++I)
		{
			if (All[static_cast<size_t>(I)]->Id == Id)
			{
				return I;
			}
		}
		return INDEX_NONE;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudCatchesTest, "Pawpocalypse.UI.Hud.Catches", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudCatchesTest::RunTest(const FString& Parameters)
{
	// P4.6 (playtest 2026-11-26, note 19: "remove the whole list from the catches menu ... only showed which cards you took
	// that run ... the total buff should be shown"): this run's cards only, each with its level and its effect's total.
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcGameData& D = W.D();
	Pc::PcProgress& P = W.P();
	W.Hud->SelectTab(Pc::PcDockTab::Catches);
	auto CardRow = [&W](const TCHAR* Id) -> UPawButton*
	{
		for (int32 I = 0; W.Hud->GetCardRow(I); ++I)
		{
			if (W.Hud->GetCardRowId(I) == Id && Shown(W.Hud->GetCardRow(I)))
			{
				return W.Hud->GetCardRow(I);
			}
		}
		return nullptr;
	};
	auto ShownRows = [&W]()
	{
		int32 N = 0;
		for (int32 I = 0; W.Hud->GetCardRow(I); ++I)
		{
			N += Shown(W.Hud->GetCardRow(I)) ? 1 : 0;
		}
		return N;
	};
	TestEqual(TEXT("nothing taken: the empty line"), S(W.Hud->GetCatchesSummaryText()), S(PawText::Ui(TEXT("CATCHES_none"))));
	TestEqual(TEXT("and no row"), ShownRows(), 0);
	TestNotNull(TEXT("a row is built for every card (hidden until taken)"), W.Hud->GetCardRow(static_cast<int32>(D.Cards.size()) - 1));

	// Taken: the heading carries the level (no last level, D33 E4), the body what it does IN TOTAL.
	P.BranchLevels["unlock_aura"] = 1;
	P.CardLevels["close_quarters"] = 1;
	W.Hud->RefreshNow();
	TestEqual(TEXT("the page's heading"), S(W.Hud->GetCatchesSummaryText()), S(PawText::Ui(TEXT("CATCHES_head"))));
	TestEqual(TEXT("one row"), ShownRows(), 1);
	if (!TestNotNull(TEXT("Close Quarters' row"), CardRow(TEXT("close_quarters"))))
	{
		W.Close();
		return false;
	}
	TestEqual(TEXT("its heading"), S(CardRow(TEXT("close_quarters"))->GetLabel()), FString(TEXT("Close Quarters  (Lv 1)")));
	TestTrue(TEXT("its body: 5s"), S(CardRow(TEXT("close_quarters"))->GetDetail()).Contains(TEXT("deals 5s")));
	// Thunderclap shares AURA_PULSE: both rows show the one total (5 + 2.5).
	P.CardLevels["thunderclap"] = 2;
	P.CardLevels["bounty"] = 5; // past its table (2, 3, 5, then +2 a take): 9
	P.BanishedCards.insert("spite");
	W.Hud->RefreshNow();
	TestEqual(TEXT("three rows"), ShownRows(), 3);
	TestTrue(TEXT("Close Quarters shows the total"), S(CardRow(TEXT("close_quarters"))->GetDetail()).Contains(TEXT("deals 7.5s")));
	TestTrue(TEXT("Thunderclap shows the same total"), S(CardRow(TEXT("thunderclap"))->GetDetail()).Contains(TEXT("7.5")));
	TestEqual(TEXT("a card past its table"), S(CardRow(TEXT("bounty"))->GetLabel()), FString(TEXT("Bounty  (Lv 5)")));
	TestTrue(TEXT("its value past the table"), S(CardRow(TEXT("bounty"))->GetDetail()).Contains(TEXT("9")));
	TestNull(TEXT("a banished card has no row"), CardRow(TEXT("spite")));
	TestNull(TEXT("a card not taken has no row"), CardRow(TEXT("bloodlust")));
	TestEqual(TEXT("a held card wears its picture"), CardRow(TEXT("bounty"))->GetIconName(), FString(TEXT("card_bounty")));
	// The pad reads the run's cards and nothing hidden.
	const TArray<UWidget*> Column = W.Hud->PageColumn();
	TestEqual(TEXT("the column: the three cards"), Column.Num(), 3);
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudAchievementsTest, "Pawpocalypse.UI.Hud.Achievements", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudAchievementsTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcGameData& D = W.D();
	Pc::PcProgress& P = W.P();
	W.Hud->SelectTab(Pc::PcDockTab::Achievements);
	const int32 Total = static_cast<int32>(D.Achievements.size());
	TestEqual(TEXT("nothing earned"), S(W.Hud->GetAchievementSummaryText()), FString::Printf(TEXT("0 / %d earned"), Total));
	TestFalse(TEXT("no Claim all"), Shown(W.Hud->GetClaimAllButton()));
	const Pc::PcAchievement& A = D.Achievements[0];
	const Pc::PcAchievement& B = D.Achievements[1];
	TestEqual(TEXT("an unearned row: its name"), S(W.Hud->GetAchievementText(0, false)), S(PawText::Data(TEXT("ACH"), A.Id)));
	TestEqual(TEXT("and its progress"), S(W.Hud->GetAchievementText(0, true)),
		FString::Printf(TEXT("%s / %s"), *S(PawText::Amount(Pc::AchievementProgress(D, P, A))), *S(PawText::Amount(A.Threshold))));
	TestFalse(TEXT("no Claim on it"), Shown(W.Hud->GetClaimButton(0)));
	TestTrue(TEXT("muted"), W.Hud->GetAchievementMark(0).Equals(PawTokens::UI_TEXT_MUTED));
	// D18 (S4, the UI concept's scrAwards): on its plate, its bar before the numbers, the trophy faded.
	TestTrue(TEXT("an unearned row on its plate"), W.Hud->GetAchievementPlate(0) && W.Hud->GetAchievementPlate(0)->Background.DrawAs != ESlateBrushDrawType::NoDrawType);
	TestTrue(TEXT("its bar shown"), W.Hud->GetAchievementBar(0) && Shown(W.Hud->GetAchievementBar(0)->GetParent()));
	TestTrue(TEXT("its trophy faded"), W.Hud->GetAchievementIcon(0) && W.Hud->GetAchievementIcon(0)->GetRenderOpacity() < 1.0f);
	TestEqual(TEXT("an empty column falls back to the tab"), W.Hud->GetDesiredFocusTarget(), static_cast<UWidget*>(W.Hud->GetTabButton(Pc::PcDockTab::Achievements)));

	// Earned: the description, the good colour, a Claim with its amount; the summary counts what waits.
	P.AchievementsEarned.insert(A.Id);
	P.AchievementsEarned.insert(B.Id);
	W.Hud->RefreshNow();
	const double Both = A.StardustReward + B.StardustReward;
	TestEqual(TEXT("two waiting"), S(W.Hud->GetAchievementSummaryText()),
		FString::Printf(TEXT("2 / %d earned — 2 rewards waiting, %s"), Total, *S(PawText::Amount(Both))));
	TestEqual(TEXT("Claim all with the sum"), S(W.Hud->GetClaimAllButton()->GetLabel()), FString::Printf(TEXT("Claim all   %s"), *S(PawText::Amount(Both))));
	TestTrue(TEXT("a Claim on the earned row"), Shown(W.Hud->GetClaimButton(0)));
	TestEqual(TEXT("with its amount"), S(W.Hud->GetClaimButton(0)->GetLabel()), FString::Printf(TEXT("Claim %s"), *S(PawText::Amount(A.StardustReward))));
	TestEqual(TEXT("the description"), S(W.Hud->GetAchievementText(0, true)), S(PawText::DataField(TEXT("ACH"), A.Id, TEXT("desc"))));
	TestTrue(TEXT("the good colour"), W.Hud->GetAchievementMark(0).Equals(PawTokens::UI_GOOD));
	// D18 (S4): earned: no bar, the trophy bright, Claim and Claim all yellow.
	TestFalse(TEXT("an earned row has no bar"), Shown(W.Hud->GetAchievementBar(0)->GetParent()));
	TestEqual(TEXT("its trophy bright"), W.Hud->GetAchievementIcon(0)->GetRenderOpacity(), 1.0f);
	TestTrue(TEXT("Claim yellow"), W.Hud->GetClaimButton(0)->HasCallLook());
	TestTrue(TEXT("Claim all yellow"), W.Hud->GetClaimAllButton()->HasCallLook());
	TArray<UWidget*> Column = W.Hud->PageColumn();
	TestEqual(TEXT("the column: Claim all and both Claims"), Column.Num(), 3);
	TestTrue(TEXT("Claim all first"), Column.Num() > 0 && Column[0] == W.Hud->GetClaimAllButton());

	// One Claim pays exactly once.
	const double Before = P.Stardust;
	// The reward raises the Stardust EVER granted, which the damage multiplier reads: the field fights with the new one at
	// once, not from the next purchase (review 2026-11-24: PressClaim left the field's stats as they were).
	const double MultBefore = W.Realm->GetSim().Field.Stats.ReawakenMultiplier;
	W.Hud->PressClaim(0);
	TestEqual(TEXT("the Stardust landed"), P.Stardust, Before + A.StardustReward);
	TestTrue(TEXT("the field's damage multiplier rose with the claim"),
		A.StardustReward <= 0.0 || W.Realm->GetSim().Field.Stats.ReawakenMultiplier > MultBefore);
	TestEqual(TEXT("and equals the rules' own for the new total"), W.Realm->GetSim().Field.Stats.ReawakenMultiplier,
		Pc::ReawakenMultiplier(D.Reawaken, P.StardustGrantedEver));
	W.Hud->PressClaim(0);
	TestEqual(TEXT("a second press pays nothing"), P.Stardust, Before + A.StardustReward);
	TestFalse(TEXT("its Claim is gone"), Shown(W.Hud->GetClaimButton(0)));
	TestTrue(TEXT("claimed: the Upgrades colour"), W.Hud->GetAchievementMark(0).Equals(PawTokens::UI_TAB_UPGRADES));
	TestEqual(TEXT("one waiting"), S(W.Hud->GetAchievementSummaryText()),
		FString::Printf(TEXT("2 / %d earned — 1 reward waiting, %s"), Total, *S(PawText::Amount(B.StardustReward))));
	TestEqual(TEXT("the Stardust readout follows"), S(W.Hud->GetStardustText()), S(PawText::Amount(P.Stardust)));

	// Claim all takes the rest, once; the page settles.
	const double MultBeforeAll = W.Realm->GetSim().Field.Stats.ReawakenMultiplier;
	W.Hud->PressClaimAll();
	TestEqual(TEXT("Claim all paid the rest"), P.Stardust, Before + Both);
	TestTrue(TEXT("Claim all raised the field's damage multiplier too"),
		B.StardustReward <= 0.0 || W.Realm->GetSim().Field.Stats.ReawakenMultiplier > MultBeforeAll);
	W.Hud->PressClaimAll();
	TestEqual(TEXT("and nothing more"), P.Stardust, Before + Both);
	TestFalse(TEXT("Claim all goes"), Shown(W.Hud->GetClaimAllButton()));
	TestEqual(TEXT("nothing waits"), S(W.Hud->GetAchievementSummaryText()), FString::Printf(TEXT("2 / %d earned"), Total));
	TestEqual(TEXT("the column is empty again"), W.Hud->PageColumn().Num(), 0);

	// Earned by the game, not only by the test: a counter past its threshold is earned by the realm's next step (Godot
	// re-scans on every kill and currency change), and by a progress change while the field is still (a purchase while
	// paused). Each lands once, in the realm's earn list.
	const Pc::PcAchievement* ByCatnip = nullptr;
	const Pc::PcAchievement* ByLevel = nullptr;
	for (const Pc::PcAchievement& X : D.Achievements)
	{
		if (!ByCatnip && X.Metric == Pc::AchievementMetric::LIFETIME_CATNIP && !Pc::IsAchievementEarned(P, X.Id))
		{
			ByCatnip = &X;
		}
		if (!ByLevel && X.Metric == Pc::AchievementMetric::UPGRADE_LEVEL && !Pc::IsAchievementEarned(P, X.Id))
		{
			ByLevel = &X;
		}
	}
	if (TestNotNull(TEXT("a Catnip achievement"), ByCatnip) && TestNotNull(TEXT("an upgrade-level achievement"), ByLevel))
	{
		const size_t EarnedBefore = W.Realm->GetSim().EarnedAchievements.size();
		P.LifetimeCatnipEver = std::max(P.LifetimeCatnipEver, ByCatnip->Threshold);
		TestFalse(TEXT("not before the game looks"), Pc::IsAchievementEarned(P, ByCatnip->Id));
		W.Realm->AdvanceFrame(FPawRealmSim::Step);
		TestTrue(TEXT("earned by the next step"), Pc::IsAchievementEarned(P, ByCatnip->Id));
		W.Realm->SetPaused(true);
		P.UpgradeLevels[ByLevel->UpgradeId] = static_cast<int64>(ByLevel->Threshold);
		W.Realm->AdvanceFrame(FPawRealmSim::Step);
		TestFalse(TEXT("a paused field does not step"), Pc::IsAchievementEarned(P, ByLevel->Id));
		W.Realm->OnProgressChanged(false);
		TestTrue(TEXT("a purchase while paused earns at once"), Pc::IsAchievementEarned(P, ByLevel->Id));
		W.Realm->SetPaused(false);
		W.Realm->AdvanceFrame(FPawRealmSim::Step);
		TestEqual(TEXT("each earned once"), W.Realm->GetSim().EarnedAchievements.size(), EarnedBefore + 2);
		W.Hud->RefreshNow();
		TestTrue(TEXT("and the page offers its Claim"), Shown(W.Hud->GetClaimAllButton()));
	}
	// P4.1 (playtest note 23): an achievement's tooltip says how it is earned, how far along, and what it pays.
	{
		int32 BossOne = INDEX_NONE;
		for (int32 I = 0; I < static_cast<int32>(D.Achievements.size()); ++I)
		{
			BossOne = D.Achievements[static_cast<size_t>(I)].Id == "boss_1" ? I : BossOne;
		}
		if (TestTrue(TEXT("boss_1 is an achievement"), BossOne != INDEX_NONE))
		{
			W.Hud->ShowAwardTip(BossOne);
			UPawTooltip* Tip = W.Hud->GetTooltip();
			TestTrue(TEXT("its tooltip shows"), Tip && Tip->IsShown());
			TestEqual(TEXT("for that row"), W.Hud->GetTipAward(), BossOne);
			const FString Park = PawText::Data(TEXT("BOSS"), "park_tyrant").ToString();
			TestEqual(TEXT("how it is earned"), Tip ? Tip->GetLine().ToString() : FString(), FString::Printf(TEXT("Defeat %s."), *Park));
			TestTrue(TEXT("the reward on its chip"), Tip && Tip->IsCostShown());
			W.Hud->HideTip();
			TestFalse(TEXT("hidden"), Tip && Tip->IsShown());
		}
	}
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudJobsTest, "Pawpocalypse.UI.Hud.Jobs", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudJobsTest::RunTest(const FString& Parameters)
{
	// Godot's English for this run (UI/PawTextTesting.h): it compares with Godot's words; the port's own English is
	// Pawpocalypse.UI.Text.PortWords' (Data/TextOverrides.csv).
	const PawTextTesting::FGodotWords GodotWords(*this);
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	const Pc::PcGameData& D = W.D();
	Pc::PcProgress& P = W.P();
	// The tab shows once a job is held (hud.gd _build_tabs): one the rows below do not read.
	P.JobsHeld.insert("town_crier");
	W.Hud->RefreshNow();
	W.Hud->SelectTab(Pc::PcDockTab::Jobs);
	TestTrue(TEXT("the Jobs page is open"), W.Hud->GetActiveTab() == Pc::PcDockTab::Jobs);
	const int32 Smith = JobIndex(D, "blacksmith");
	const int32 Magic = JobIndex(D, "magician");
	const int32 Idle = JobIndex(D, "unemployed");
	const int32 Dare = JobIndex(D, "daredevil");
	if (!TestTrue(TEXT("the jobs are in the data"), Smith >= 0 && Magic >= 0 && Idle >= 0 && Dare >= 0))
	{
		W.Close();
		return false;
	}
	TestEqual(TEXT("a job's name"), S(W.Hud->GetJobText(Smith, false)), FString(TEXT("Blacksmith")));
	TestEqual(TEXT("gated by a boss"), S(W.Hud->GetJobText(Smith, true)),
		FString::Printf(TEXT("Locked — beat the boss in %s, then buy it in the skill tree."), *S(PawText::Data(TEXT("TIER"), "tier_6"))));
	TestEqual(TEXT("gated by one Reawaken"), S(W.Hud->GetJobText(Magic, true)), FString(TEXT("Locked — Reawaken once, then buy it in the skill tree.")));
	TestEqual(TEXT("gated by three"), S(W.Hud->GetJobText(Idle, true)), FString(TEXT("Locked — Reawaken 3 times, then buy it in the skill tree.")));
	TestEqual(TEXT("the state says locked"), S(W.Hud->GetJobButton(Smith)->GetLabel()), FString(TEXT("Locked")));
	TestTrue(TEXT("a statement, never a control"), W.Hud->GetJobButton(Smith)->IsLocked());
	// D18 (S4, the UI concept's scrJobs): a locked job on the off plate, its hat faded.
	TestTrue(TEXT("a locked job on the off plate"), W.Hud->GetJobPlate(Smith)
		&& W.Hud->GetJobPlate(Smith)->Background.TintColor.GetSpecifiedColor().Equals(PawTokens::UI_BUTTON_DISABLED));
	TestTrue(TEXT("its hat faded"), W.Hud->GetJobIcon(Smith) && W.Hud->GetJobIcon(Smith)->GetRenderOpacity() < 1.0f);

	// The boss down: ready, at the node's price.
	P.BossesDefeated.insert("tier_6");
	W.Hud->RefreshNow();
	TestEqual(TEXT("ready at its price"), S(W.Hud->GetJobText(Smith, true)),
		FString::Printf(TEXT("Ready — buy it in the skill tree for %s Stardust."),
			*S(PawText::Count(static_cast<int64>(Pc::NextBranchCost(D, P, "job_blacksmith"))))));
	// The rival bought closes it.
	P.BranchLevels["job_daredevil"] = 1;
	W.Hud->RefreshNow();
	TestEqual(TEXT("closed by the rival"), S(W.Hud->GetJobText(Smith, true)),
		FString::Printf(TEXT("Closed — you took %s instead."), *S(PawText::Data(TEXT("SKILL"), "job_daredevil"))));

	// Held: the description; worn when it is the run's job.
	P.JobsHeld.insert("daredevil");
	P.CurrentJob = "daredevil";
	W.Hud->RefreshNow();
	TestEqual(TEXT("held: its description"), S(W.Hud->GetJobText(Dare, true)), S(PawText::DataField(TEXT("JOB"), "daredevil", TEXT("desc"))));
	TestEqual(TEXT("owned, not worn (only preferred)"), S(W.Hud->GetJobButton(Dare)->GetLabel()), FString(TEXT("Owned")));
	P.RunJob = "daredevil";
	W.Hud->RefreshNow();
	TestEqual(TEXT("worn: locked in for this run"), S(W.Hud->GetJobButton(Dare)->GetLabel()), FString(TEXT("Worn")));
	// D18 (S4): the worn job on the yellow plate, its hat bright.
	TestTrue(TEXT("the worn job on the yellow plate"), W.Hud->GetJobPlate(Dare)
		&& W.Hud->GetJobPlate(Dare)->Background.TintColor.GetSpecifiedColor().Equals(PawTokens::UI_SELECTED));
	TestEqual(TEXT("its hat bright"), W.Hud->GetJobIcon(Dare) ? W.Hud->GetJobIcon(Dare)->GetRenderOpacity() : 0.0f, 1.0f);
	TestTrue(TEXT("still a statement"), W.Hud->GetJobButton(Dare)->IsLocked());

	// The pad reads every row, locked ones included.
	const TArray<UWidget*> Column = W.Hud->PageColumn();
	TestEqual(TEXT("the column: every job"), Column.Num(), static_cast<int32>(Pc::AllJobs(D).size()));
	TestTrue(TEXT("a locked job is in it"), Column.Contains(W.Hud->GetJobButton(Magic)));
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudMemoryTest, "Pawpocalypse.UI.Hud.Memory", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Review CR14: what the dock and the tree remember from one screen to the next is the game instance's (UPawUiMemory), not a
// global, so another game instance (the next test, another PIE session) starts clean. The rules stay Godot's statics': the
// tab, the step and the tree's node are kept for the session, across games; the Jobs count seen starts again with every
// game (a new game or a load).
bool FPawHudMemoryTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	UPawUiMemory* Memory = UPawUiMemory::Of(W.GI);
	if (!TestNotNull(TEXT("the game instance's UI memory"), Memory))
	{
		W.Close();
		return false;
	}
	// One game: a HUD rebuilt (the title's Continue) opens on the tab and the step the last one was left on.
	W.Hud->SelectTab(Pc::PcDockTab::Realms);
	W.Hud->CycleMultiplier();
	const int64 Step = W.Hud->GetBuyMultiplier();
	TestTrue(TEXT("a step other than x1"), Step != 1);
	UPawHudScreen* Again = CreateWidget<UPawHudScreen>(W.GI, PawUi::Resolve<UPawHudScreen>());
	if (TestNotNull(TEXT("a second HUD"), Again))
	{
		TestTrue(TEXT("one game: the rebuilt HUD opens on that tab"), Again->GetActiveTab() == Pc::PcDockTab::Realms);
		TestEqual(TEXT("and that step"), Again->GetBuyMultiplier(), Step);
	}
	Memory->TreeLastSelected = TEXT("paw_damage");
	UPawSkillTreeScreen* Tree = CreateWidget<UPawSkillTreeScreen>(W.GI, PawUi::Resolve<UPawSkillTreeScreen>());
	if (TestNotNull(TEXT("a tree screen"), Tree))
	{
		TestEqual(TEXT("a tree opened in this game reads the node it was left on"), Tree->LastSelected(), FString(TEXT("paw_damage")));
	}

	// Another game in the session (a new game; a load does the same: both replace the progress): Godot's statics stay.
	W.Game->NewGame();
	TestTrue(TEXT("another game: the tab stays"), W.Hud->GetActiveTab() == Pc::PcDockTab::Realms);
	TestEqual(TEXT("and the tree's last node"), Memory->TreeLastSelected, FString(TEXT("paw_damage")));
	TestEqual(TEXT("and the step"), W.Hud->GetBuyMultiplier(), Step);

	// The jobs seen: a loaded game does not badge the jobs it already held (HUD._jobs_seen = -1 on every game).
	W.Hud->RefreshNow(); // this game's first refresh: no jobs seen
	const Pc::PcGameData& D = W.Game->Data();
	if (TestTrue(TEXT("two jobs in the data"), D.Jobs.size() >= 2))
	{
		W.Game->Progress().JobsHeld = { D.Jobs[0].Id, D.Jobs[1].Id };
		W.Game->MarkProgressReplaced(); // as a load does
		W.Hud->RefreshNow();
		UPawButton* Jobs = W.Hud->GetTabButton(Pc::PcDockTab::Jobs);
		TestTrue(TEXT("the loaded game's Jobs tab shows"), Jobs && Jobs->GetVisibility() != ESlateVisibility::Collapsed);
		TestFalse(TEXT("with no badge for jobs it already held"), Jobs && Jobs->HasBadge());
		// Within the game, a job earned now is new: badged.
		if (D.Jobs.size() >= 3)
		{
			W.Game->Progress().JobsHeld.insert(D.Jobs[2].Id);
			W.Hud->RefreshNow();
			TestTrue(TEXT("a job earned in play is badged"), Jobs && Jobs->HasBadge());
		}
	}

	// Another game instance shares none of it.
	W.Hud->SelectTab(Pc::PcDockTab::Realms);
	UGameInstance* GI2 = NewObject<UGameInstance>(GEngine);
	GI2->InitializeStandalone();
	UPawUiMemory* Other = UPawUiMemory::Of(GI2);
	if (TestNotNull(TEXT("the other instance's memory"), Other))
	{
		TestTrue(TEXT("its own"), Other != Memory);
		TestTrue(TEXT("on Upgrades, whatever this one shows"), Other->ActiveTab == Pc::PcDockTab::Upgrades);
		TestEqual(TEXT("at x1"), Other->BuyMultiplier, static_cast<int64>(1));
		TestTrue(TEXT("no tree node"), Other->TreeLastSelected.IsEmpty());
		TestEqual(TEXT("no jobs seen yet"), Other->JobsSeen(), static_cast<int64>(-1));
	}
	UWorld* World2 = GI2->GetWorld();
	GI2->Shutdown();
	if (World2)
	{
		GEngine->DestroyWorldContext(World2);
		World2->DestroyWorld(false);
	}
	W.Close();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudTooltipTest, "Pawpocalypse.UI.Hud.Tooltip", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// P4.1 (playtest 2026-11-26, notes 14 and 23): a shop row's tooltip says what Pc::UpgradeTip says, in the approved words.
bool FPawHudTooltipTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	Pc::PcProgress& P = W.P();
	UPawTooltip* Tip = W.Hud->GetTooltip();
	if (!TestNotNull(TEXT("the HUD has the tooltip"), Tip))
	{
		W.Close();
		return false;
	}
	TestFalse(TEXT("hidden until a row is pointed at"), Tip->IsShown());

	const int32 Paw = W.RowOf("paw_damage");
	const double Cost = Pc::UpgradeCostById(W.D(), P, "paw_damage");
	P.Catnip = Cost * 0.25;
	W.Hud->ShowRowTip(Paw);
	TestTrue(TEXT("shown for the row"), Tip->IsShown());
	TestEqual(TEXT("which row"), W.Hud->GetTipRow(), Paw);
	TestEqual(TEXT("the name"), S(Tip->GetName()), FString(TEXT("Paw Damage")));
	TestEqual(TEXT("the level"), S(Tip->GetLevel()), FString(TEXT("Lv 0")));
	TestEqual(TEXT("the approved line"), S(Tip->GetLine()), FString(TEXT("Your damage. The aura uses it too.")));
	TestTrue(TEXT("Now and Next"), Tip->IsNumbersShown() && Tip->IsNextShown());
	TestEqual(TEXT("Now"), S(Tip->GetNow()), FString(TEXT("x1.00")));
	TestEqual(TEXT("Next"), S(Tip->GetNext()), FString::Printf(TEXT("x%.2f"), W.D().FindUpgrade("paw_damage")->EffectPerLevel));
	TestTrue(TEXT("the price"), Tip->IsCostShown());
	TestEqual(TEXT("the price's words"), S(Tip->GetCost()), S(PawText::Amount(Cost)));
	TestFalse(TEXT("short: the off plate"), Tip->IsCostPayable());
	// Playtest 2026-12-13 (note 27): the price alone, no "Need X more" chip.
	TestFalse(TEXT("short: no 'Need X more' chip, the price alone"), Tip->IsBlockShown());

	P.Catnip = Cost;
	W.Hud->ShowRowTip(Paw);
	TestTrue(TEXT("affordable: the raised yellow"), Tip->IsCostPayable());
	TestFalse(TEXT("affordable: no red chip"), Tip->IsBlockShown());

	// A share reads as a percent; a count as a whole number.
	P.Catnip = 1e9;
	W.Hud->ShowRowTip(W.RowOf("crit_chance"));
	TestEqual(TEXT("Crit Chance now"), S(Tip->GetNow()), FString(TEXT("0%")));
	TestEqual(TEXT("Crit Chance next"), S(Tip->GetNext()),
		FString::Printf(TEXT("%.0f%%"), W.D().FindUpgrade("crit_chance")->EffectPerLevel * 100.0));
	W.Hud->ShowRowTip(W.RowOf("kitten_count"));
	TestEqual(TEXT("Kitten Count next"), S(Tip->GetNext()),
		S(PawText::Count(static_cast<int64>(W.D().FindUpgrade("kitten_count")->EffectPerLevel))));

	// D46: a share has no cap; fifty levels in it still sells the next one.
	P.UpgradeLevels["crit_chance"] = 50;
	W.Hud->ShowRowTip(W.RowOf("crit_chance"));
	TestTrue(TEXT("a share never maxes: Next shown"), Tip->IsNextShown());
	TestTrue(TEXT("and under 100%"), Pc::RebuildStats(W.D(), P).CritChance < 1.0);
	// Maxed (Kitten Count, one of the two capped lines): Now only, MAX on the chip, nothing red.
	P.UpgradeLevels["kitten_count"] = 60;
	W.Hud->ShowRowTip(W.RowOf("kitten_count"));
	TestFalse(TEXT("maxed: no Next"), Tip->IsNextShown());
	TestEqual(TEXT("maxed: the chip says MAX"), S(Tip->GetCost()), FString(TEXT("MAX")));
	TestFalse(TEXT("maxed: no red chip"), Tip->IsBlockShown());

	// Locked (Kitten Power before a kitten): the name and line, no numbers, no price.
	P.UpgradeLevels["kitten_count"] = 0;
	W.Hud->ShowRowTip(W.RowOf("kitten_power"));
	TestTrue(TEXT("locked: shown"), Tip->IsShown());
	TestFalse(TEXT("locked: no numbers"), Tip->IsNumbersShown());
	TestFalse(TEXT("locked: no price"), Tip->IsCostShown());

	// Nothing rings in a test (no pointer, no focus): the tick hides it.
	W.Hud->ShowRowTip(Paw);
	W.Hud->Pump(0.016);
	TestFalse(TEXT("the tick hides it when no row rings"), Tip->IsShown());
	TestEqual(TEXT("and forgets the row"), W.Hud->GetTipRow(), static_cast<int32>(INDEX_NONE));

	// Playtest 2026-12-13 (note 4): the mouse over a row out of reach shows its tooltip. The row is locked (its interaction
	// off, so Common UI never hovers it); Slate's enter reaches the widget all the same (its own SObjectWidget, as a pointer
	// over it sends).
	P.UpgradeLevels["kitten_count"] = 1;
	P.Catnip = 0.0;
	W.Hud->RefreshNow();
	UPawButton* PawRow = W.Hud->GetRowButton(Paw);
	if (TestNotNull(TEXT("the Paw Damage row"), PawRow))
	{
		TestTrue(TEXT("out of reach: the row is locked"), PawRow->IsLocked());
		// The whole HUD's Slate, held: the scan reads the dock's and the row's IsVisible, which asks the Slate widget (false
		// for every widget without one, as in a headless test: KB U/09 §3). The row's own is then the one inside it.
		const TSharedRef<SWidget> HudSlate = W.Hud->TakeWidget();
		const TSharedRef<SWidget> Slate = PawRow->TakeWidget();
		Slate->OnMouseEnter(FGeometry(), FPointerEvent());
		TestTrue(TEXT("the pointer is over it"), PawRow->IsPointerOver());
		W.Hud->Pump(0.016);
		TestTrue(TEXT("a locked row under the mouse shows its tooltip"), Tip->IsShown());
		TestEqual(TEXT("...its own"), W.Hud->GetTipRow(), Paw);
		Slate->OnMouseLeave(FPointerEvent());
		W.Hud->Pump(0.016);
		TestFalse(TEXT("the pointer gone: hidden"), Tip->IsShown());
	}
	W.Close();
	return true;
}

// P4.4 (playtest 2026-11-26, note 7): the tutorial reads the game's facts, the cue draws the paw and the line, the save keeps
// what is done. PawCore's PcTutorialTests hold the rules (grace, order, quiet, give-up, the setting, a veteran).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPawHudTutorialTest, "Pawpocalypse.UI.Tutorial.Cue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPawHudTutorialTest::RunTest(const FString& Parameters)
{
	FHudWorld W;
	if (!W.Open(*this))
	{
		W.Close();
		return false;
	}
	Pc::PcProgress& P = W.P();
	Pc::PcTutorialFacts F = W.Hud->TutorialFacts();
	TestEqual(TEXT("a new game: no kills"), F.LifetimeKills, static_cast<int64_t>(0));
	TestFalse(TEXT("no kitten"), F.bAnyKitten);
	TestFalse(TEXT("nothing bought"), F.bAnyUpgradeBought);
	P.UpgradeLevels["kitten_count"] = 1;
	P.LifetimeKills = 5;
	F = W.Hud->TutorialFacts();
	TestTrue(TEXT("a kitten"), F.bAnyKitten);
	TestTrue(TEXT("an upgrade bought"), F.bAnyUpgradeBought);
	TestEqual(TEXT("the kills"), F.LifetimeKills, static_cast<int64_t>(5));
	// The cue: built on the first think; it takes no input; the paw beside a target, the line on its plate.
	W.Hud->TickTutorial(1.0);
	UPawTutorialOverlay* Cue = W.Hud->GetTutorialOverlay();
	if (!TestNotNull(TEXT("the cue is built"), Cue))
	{
		W.Close();
		return false;
	}
	TestEqual(TEXT("it takes no input"), Cue->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestTrue(TEXT("a Widget Blueprint"), Cue->GetClass()->HasAnyClassFlags(CLASS_CompiledFromBlueprint));
	Cue->Show(FBox2D(FVector2D(900.0, 500.0), FVector2D(960.0, 540.0)), PawText::Ui(TEXT("TUTORIAL_hover")));
	TestTrue(TEXT("the cue shows"), Cue->IsCueShown());
	TestEqual(TEXT("its line"), S(Cue->GetLine()), FString(TEXT("Move over enemies to attack them.")));
	TestTrue(TEXT("the paw left of the target"), Cue->GetPawAt().X < 900.0);
	Cue->Hide();
	TestFalse(TEXT("hidden"), Cue->IsCueShown());
	// What is done goes into the slot (the save's tutorial_done): the kills retire the hover step.
	W.Hud->TickTutorial(1.0);
	TestTrue(TEXT("the slot remembers the hover step done"), W.Game->Slot().TutorialDone.count("hover") == 1);
	TestTrue(TEXT("and the kitten step"), W.Game->Slot().TutorialDone.count("kitten") == 1);
	W.Close();
	return true;
}

#endif
