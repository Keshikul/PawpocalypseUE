#include "Realm/PawRealmView.h"
#include "Dev/PawPerf.h"

#include "Camera/CameraComponent.h"
#include "Core/PawGameSubsystem.h"
#include "Core/PawLog.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "PcField.h"
#include "HAL/IConsoleManager.h"

namespace
{
	// The rig (R5): 1 draws a rigged drawing as its moving layers, 0 as its one still sprite (the frame gate's A/B, and a
	// fallback). Presentation only.
	TAutoConsoleVariable<int32> CVarPawAmbient(TEXT("paw.Ambient"), 1,
		TEXT("1: each realm's moving parts (Realm/PawAmbient: its concept's animation), 0: its still picture alone (an A/B for the bench)."));
	TAutoConsoleVariable<int32> CVarPawRig(TEXT("paw.Rig"), 1,
		TEXT("1: rigged enemies are drawn as their moving layers (wings, legs); 0: as one still sprite."));
	// The store's capture tool (2026-12-01): the field drawn as one flat colour and nothing else, so the widgets over it can
	// be keyed out onto a clear background (the card hand GIF). Empty: the field as it is.
	TAutoConsoleVariable<FString> CVarPawSolid(TEXT("paw.Solid"), TEXT(""),
		TEXT("A hex colour (FF00FF): the field drawn as that flat colour alone (a key for clear-background captures); empty: off."));
}
#include "PcFieldRules.h"
#include "Realm/PawRealmSubsystem.h"
#include "Render/PawSpriteRenderer.h"
#include "Save/PawSettingsSubsystem.h"
#include "Input/PawInputDeviceSubsystem.h"
#include "CommonInputSubsystem.h"
#include "EnhancedPlayerInput.h"
#include "Input/PawInputMap.h"
#include "InputAction.h"
#include "Engine/GameInstance.h"
#include "PcJobs.h"
#include "PcProgress.h"
#include "Realm/PawFieldLook.h"
#include "Realm/PawEnemyEyes.h"
#include "Render/PawSpriteAtlas.h"
#include "PcBackdropTones.h"
#include "Engine/Texture2D.h"
#include "UI/PawTokens.h"

namespace
{
	// Placeholder colours until phase 6's art (sRGB hex from the Godot palette where one exists).
	FLinearColor Hex(const TCHAR* Code, float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor::FromHex(Code));
		C.A = Alpha;
		return C;
	}

	// The floor and the effects' colours stay placeholders until phase 6's backdrop and VFX slices.
	const FLinearColor Paper = Hex(TEXT("FFF9E3"));

	FLinearColor TintOf(const std::array<double, 4>& T)
	{
		return FLinearColor(static_cast<float>(T[0]), static_cast<float>(T[1]), static_cast<float>(T[2]), static_cast<float>(T[3]));
	}

}

APawRealmView::APawRealmView()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Renderer = CreateDefaultSubobject<UPawSpriteRenderer>(TEXT("Renderer"));
	Renderer->SetupAttachment(RootComponent);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocationAndRotation(FVector(0.0, 0.0, 1000.0), FRotator(-90.0, 0.0, 0.0));
	Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
	// OrthoWidth is the visible HEIGHT under MaintainYFOV: the width follows the window (docs/04 §6, spike S1).
	Camera->bOverrideAspectRatioAxisConstraint = true;
	Camera->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV);
	Camera->SetOrthoWidth(LogicalHeight);
	Camera->SetConstraintAspectRatio(false);
	// The automatic ortho planes stay (spike S1). Measured 2026-11-05: with them, geometry at world Z 300 draws and at Z 400 is
	// clipped; explicit planes (near 0, far 2000) clipped everything above about Z 100. Every band therefore lies in Z 0..300
	// (UPawSpriteRenderer: floor 0, props 3-5, shadows 20, effects 15 / 25, bodies 30-290, top effects 300).
	// Exact colours (docs/04 §3, spike S1): exposure pinned at 0 EV, no tone curve, no gamut or blue correction, no
	// vignette.
	FPostProcessSettings& S = Camera->PostProcessSettings;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	S.bOverride_AutoExposureBias = true;
	S.AutoExposureBias = 0.0f;
	S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	S.AutoExposureApplyPhysicalCameraExposure = 0;
	S.bOverride_ToneCurveAmount = true;
	S.ToneCurveAmount = 0.0f;
	S.bOverride_BlueCorrection = true;
	S.BlueCorrection = 0.0f;
	S.bOverride_ExpandGamut = true;
	S.ExpandGamut = 0.0f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.0f;
	Camera->PostProcessBlendWeight = 1.0f;
}

UPawRealmSubsystem* APawRealmView::Realm() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UPawRealmSubsystem>() : nullptr;
}

void APawRealmView::BeginPlay()
{
	Super::BeginPlay();
	InitView();
	if (bStartRealmOnBeginPlay)
	{
		if (UPawRealmSubsystem* R = Realm())
		{
			R->StartRealm();
		}
	}
}

void APawRealmView::InitView()
{
	SetActorLocation(FVector::ZeroVector);
	if (!QuadMesh || !FlatMaterial || !SoftMaterial || !DiscMaterial || !RingMaterial)
	{
		UE_LOG(LogPaw, Error, TEXT("Realm view: a mesh or material is not set (py tools/create_maps.py places a configured view)"));
	}
	Renderer->Setup(QuadMesh, FlatMaterial, SoftMaterial, DiscMaterial, RingMaterial);
	if (!FieldAtlas || !SpriteMaterial || !SpriteSoftMaterial)
	{
		UE_LOG(LogPaw, Error, TEXT("Realm view: the field atlas or a sprite material is not set (py tools/create_maps.py)"));
	}
	Renderer->SetupSprites(FieldAtlas, SpriteMaterial, SpriteSoftMaterial);
	UpdateViewSize();
}

double APawRealmView::LogicalWidthFor(double ViewportW, double ViewportH)
{
	return ViewportH > 0.0 ? LogicalHeight * ViewportW / ViewportH : LogicalHeight * 16.0 / 9.0;
}

FVector2D APawRealmView::FieldFromViewport(const FVector2D& Pixel, double ViewportH)
{
	// Orthographic and 1080 logical pixels high: a field pixel is a viewport pixel scaled (docs/04 §6). Both the mouse and
	// phase 5's virtual cursor go through here.
	const double Scale = ViewportH > 0.0 ? LogicalHeight / ViewportH : 1.0;
	return Pixel * Scale;
}

void APawRealmView::UpdateViewSize()
{
	FIntPoint Size(1920, 1080);
	if (const UGameViewportClient* VC = GetWorld() ? GetWorld()->GetGameViewport() : nullptr; VC && VC->Viewport)
	{
		Size = VC->Viewport->GetSizeXY();
	}
	if (Size.X <= 0 || Size.Y <= 0 || Size == LastViewport)
	{
		return;
	}
	LastViewport = Size;
	LogicalWidth = LogicalWidthFor(Size.X, Size.Y);
	if (UPawRealmSubsystem* R = Realm())
	{
		// The subsystem measures the field from this and the dock's rect, which the HUD reports (docs/05 §6.1).
		R->SetViewSize(LogicalWidth, LogicalHeight);
	}
}

void APawRealmView::SampleInput()
{
	UPawRealmSubsystem* R = Realm();
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!R || !PC)
	{
		return;
	}
	if (PC->GetViewTarget() != this)
	{
		// With no pawn the controller resets its view target after BeginPlay (spike S1): claim it back.
		PC->SetViewTarget(this);
	}
	UPawInputDeviceSubsystem* Device = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
	const Pc::PcField& F = R->GetSim().Field;
	const float Dt = GetWorld()->GetDeltaSeconds();
	// The steer stick (player.gd _process): get_vector over the steer actions' axes, as the input map binds them (the keys
	// kept with the bindings, the map's storage reused: review CR17).
	SteerAxes.Reset();
	for (const FKey& Key : PawInput::SteerKeys())
	{
		SteerAxes.Add(Key, PawInput::AxisAsSent(Key, PC->GetInputAnalogKeyState(Key))); // the viewport flips the right stick's Y
	}
	const UPawSettingsSubsystem* Settings = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
	const FVector2f Steer = PawInput::SteerVector(SteerAxes);
	const bool bInvertX = Settings && Settings->Get().bInvertX;
	const bool bInvertY = Settings && Settings->Get().bInvertY;
	const FVector2f MoveInput(bInvertX ? -Steer.X : Steer.X, bInvertY ? -Steer.Y : Steer.Y);
	const FVector2f Velocity = PawInput::StickVelocity(MoveInput, static_cast<float>(F.Bounds.W))
		* static_cast<float>(Settings ? Settings->Get().CursorSpeed : 1.0);
	StickVelX = Velocity.X; // the cat faces by the stick alone (player.gd: SpriteLiveliness.face(_visual, velocity.x))
	// recentre: R3's press (its rising edge, Input.is_action_just_pressed).
	if (!RecentreAction)
	{
		RecentreAction = PawInput::LoadAction(TEXT("recentre"));
	}
	const UEnhancedPlayerInput* Input = Cast<UEnhancedPlayerInput>(PC->PlayerInput);
	const bool bRecentreDown = Input && RecentreAction && Input->GetActionValue(RecentreAction).IsNonZero();
	const bool bRecentre = bRecentreDown && !bRecentreWasDown;
	bRecentreWasDown = bRecentreDown;
	float MX = 0.0f, MY = 0.0f;
	const bool bMouse = PC->GetMousePosition(MX, MY) && LastViewport.Y > 0;
	const FVector2D Pointer = bMouse ? FieldFromViewport(FVector2D(MX, MY), LastViewport.Y) : FVector2D::ZeroVector;
	bool bOverDock = bMouse && R->IsOverDock(Pointer.X, Pointer.Y);
	// The Cone of Shame roots the cat after a Pounce: every path freezes (the field ignores the input while it lasts).
	const bool bRooted = F.PounceLockLeft > 0.0;
	const bool bStick = Device && Device->IsStickSteering();
	switch (SteerBy(R->IsPaused(), bRooted, bRecentre, bStick, bMouse))
	{
	case ESteer::Recentre:
		// recentre(): the stick takes the cursor, the cat to the middle of the field, the pointer onto it.
		if (Device)
		{
			Device->ClaimStick();
		}
		MoveCat(PC, Device, F.Bounds.X + F.Bounds.W * 0.5, F.Bounds.Y + F.Bounds.H * 0.5);
		break;
	case ESteer::Stick:
		// The stick path: move by velocity, stay put when released, clamped to the playfield; the pointer follows so
		// reaching for the mouse finds it under the cat.
		if (!Velocity.IsZero())
		{
			const FVector2D To = StickStep(FVector2D(F.CatX, F.CatY), Velocity, Dt, F.Bounds);
			MoveCat(PC, Device, To.X, To.Y);
		}
		break;
	case ESteer::Pointer:
	{
		const FVector2D To = PointerStep(Pointer, F.Bounds); // never under the dock (note 35)
		R->SetCat(To.X, To.Y);
		break;
	}
	default:
		break;
	}
	if (bStick && !bRooted && !bRecentre)
	{
		bOverDock = false; // the stick's cat is never under the dock
	}
	// pointer_over_field(): inside the playfield, not over the dock, the field running (a paused game shows the pointer).
	if (Device)
	{
		Device->SetPointerOverField(bMouse && !R->IsPaused() && PointerOverField(Pointer, F.Bounds, bOverDock));
	}
	// Godot's `pounce` action, through the input map (IA_Pounce: the left mouse button, the right trigger past its dead zone).
	// A click on the dock is the dock's: the last input decides whether a press is the pointer's (Common UI's input type).
	if (!PounceAction)
	{
		PounceAction = PawInput::LoadAction(TEXT("pounce"));
	}
	const bool bAction = Input && PounceAction && Input->GetActionValue(PounceAction).IsNonZero();
	const UCommonInputSubsystem* Common = UCommonInputSubsystem::Get(PC->GetLocalPlayer());
	const bool bPointer = !Common || Common->GetCurrentInputType() == ECommonInputType::MouseAndKeyboard;
	R->SetPounceDown(PounceHeld(bAction, bPointer, bOverDock));
}

void APawRealmView::MoveCat(APlayerController* PC, UPawInputDeviceSubsystem* Device, double X, double Y)
{
	if (UPawRealmSubsystem* R = Realm())
	{
		R->SetCat(X, Y);
	}
	// _warp_pointer_here(): the OS pointer onto the cat, and the motion that warp reports is ignored (the warp echo).
	if (PC && LastViewport.Y > 0)
	{
		const double Scale = static_cast<double>(LastViewport.Y) / LogicalHeight;
		if (Device)
		{
			Device->NoteWarp();
		}
		PC->SetMouseLocation(FMath::RoundToInt(X * Scale), FMath::RoundToInt(Y * Scale));
	}
}

void APawRealmView::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateViewSize();
	if (bSampleInput)
	{
		SampleInput();
	}
	RunFrame(DeltaSeconds);
}

void APawRealmView::RunFrame(double RealDelta)
{
	UPawRealmSubsystem* R = Realm();
	if (!R || !R->IsRunning())
	{
		return;
	}
	R->AdvanceFrame(RealDelta);
	{
		PAW_PERF("view.spawn_effects");
		for (const Pc::PcFieldEvent& E : R->GetSim().FrameEvents)
		{
			SpawnEffects(E);
		}
	}
	if (FPawVfx::FContext C; MakeVfxContext(C, R->IsPaused() ? 0.0 : RealDelta))
	{
		{
			PAW_PERF("vfx.events");
			Vfx.OnFrameEvents(C);
		}
		PAW_PERF("vfx.tick");
		Vfx.Tick(C);
	}
	{
		PAW_PERF("view.look");
		TickLook(RealDelta, R->IsPaused());
	}
	Draw();
}

bool APawRealmView::MakeVfxContext(FPawVfx::FContext& C, double Dt) const
{
	UPawRealmSubsystem* R = Realm();
	const UPawGameSubsystem* Game = R ? R->GetGame() : nullptr;
	if (!R || !Game)
	{
		return false;
	}
	C.D = &Game->Data();
	C.P = &Game->Progress();
	C.Sim = &R->GetSim();
	double X = 0.0, Y = 0.0;
	R->GetSim().CatPos(X, Y);
	C.Cat = FVector2D(X, Y);
	const UGameInstance* GI = GetGameInstance();
	const UPawSettingsSubsystem* S = GI ? GI->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
	C.Budget = S ? S->EffectBudget() : 1.0;
	C.Dt = Dt;
	C.bCatFlip = bCatFlip;
	return true;
}

void APawRealmView::SpawnEffects(const Pc::PcFieldEvent& E)
{
	using K = Pc::PcFieldEventKind;
	switch (E.Kind)
	{
	case K::Pounce:
		HopLeft = PawLook::HopSec; // Player.mark_pounced(): every Pounce hops, automatic or manual
		break;
	case K::BossDefeated:
		// Boss._play_death_sequence(): the body stays where it died, shudders, then collapses.
		if (const UPawRealmSubsystem* R = Realm(); R && R->GetGame())
		{
			const Pc::PcField& F = R->GetSim().Field;
			const Pc::PcGameData& D = R->GetGame()->Data();
			if (F.TierIndex >= 0 && static_cast<size_t>(F.TierIndex) < D.Tiers.size())
			{
				if (const Pc::PcBoss* B = D.FindBoss(D.Tiers[static_cast<size_t>(F.TierIndex)].BossData))
				{
					BossDeath.Cell = CellFor(UTF8_TO_TCHAR(B->TexturePath.c_str()));
				}
			}
			if (BossDeath.Cell != INDEX_NONE)
			{
				BossDeath.X = E.X;
				BossDeath.Y = E.Y;
				BossDeath.Size = Renderer->GetAtlas()->Cell(BossDeath.Cell).NativeWidth * PawLook::BossScale;
				BossDeath.Age = 0.0;
				DeathStart = Twitch;
				for (FVector2D& S : BossDeath.Shake)
				{
					S = FVector2D(LookRandom.FRandRange(-14.0, 14.0), LookRandom.FRandRange(-10.0, 10.0));
				}
			}
		}
		break;
	case K::BossHealed:
		Anger = 1.0; // Boss.heal(): visibly furious
		break;
	case K::Strike:
		// The cat's swing (2026-12-01): a strike starts it, or starts it again once most of the last one has passed (a fast
		// paw swats on and on rather than twitching back to the start every frame).
		if (StrikeAge < 0.0 || StrikeAge >= PawLook::StrikeAnimSec * PawLook::PawRetrigger)
		{
			StrikeAge = 0.0;
		}
		break;
	case K::Killed:
		AddCorpse(E);
		break;
	default:
		break;
	}
}

void APawRealmView::AddCorpse(const Pc::PcFieldEvent& E)
{
	// Designer, 2026-12-01: "when an enemy dies it very quickly flips on it's back and the eyes become X X and it vanishes
	// quickly after that". An effect: the effects setting off shows none, and it scales how many may lie at once.
	const UPawRealmSubsystem* R = Realm();
	const UPawGameSubsystem* Game = R ? R->GetGame() : nullptr;
	const UGameInstance* GI = GetGameInstance();
	const UPawSettingsSubsystem* Settings = GI ? GI->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
	const double Budget = Settings ? Settings->EffectBudget() : 1.0;
	if (!Game || E.Slot < 0 || Budget <= 0.0 || Corpses.Num() >= FMath::Max(1, FMath::RoundToInt(PawLook::MaxCorpses * Budget)))
	{
		return;
	}
	const Pc::PcField& F = R->GetSim().Field;
	const Pc::PcGameData& D = Game->Data();
	// The enemy as it was last drawn (by the frame's end its slot may hold a new one); one killed before it was ever drawn
	// takes what the slot holds.
	int32 Kind = INDEX_NONE;
	bool bFlip = false;
	if (Mice.IsValidIndex(E.Slot) && Mice[E.Slot].bSeen && Mice[E.Slot].Kind != INDEX_NONE && FMath::Abs(Mice[E.Slot].LastX - E.X) < 80.0)
	{
		Kind = Mice[E.Slot].Kind;
		bFlip = Mice[E.Slot].bFlip;
	}
	else if (static_cast<size_t>(E.Slot) < F.Kind.size())
	{
		Kind = F.Kind[static_cast<size_t>(E.Slot)];
	}
	if (Kind < 0 || static_cast<size_t>(Kind) >= D.Enemies.size() || !EnemyCells.IsValidIndex(Kind) || EnemyCells[Kind] == INDEX_NONE)
	{
		return;
	}
	const Pc::PcEnemy& Enemy = D.Enemies[static_cast<size_t>(Kind)];
	FCorpse& C = Corpses.AddDefaulted_GetRef();
	++CorpseCount;
	C.Cell = EnemyCells[Kind];
	C.Kind = Kind;
	C.X = E.X;
	C.Y = E.Y;
	C.Size = Enemy.SpriteTargetPx;
	C.bFlip = bFlip;
	C.Mod = TintOf(Enemy.Tint);
}

double APawRealmView::CorpseOrder(int32 Index)
{
	// Under every living mouse (their places start at 1), each in its own place.
	return PawLook::Order(PawLook::ZMice, 0.05 + 0.9 * FMath::Clamp(Index, 0, PawLook::MaxCorpses) / PawLook::MaxCorpses);
}

void APawRealmView::DrawCorpseEyes(FPawFxCanvas& Out) const
{
	// Each eye of a corpse on its back: its white over the pupil, an ink X on it, where the eye lies on the turned drawing.
	const UPawSpriteAtlas* Atlas = Renderer ? Renderer->GetAtlas() : nullptr;
	if (!Atlas)
	{
		return;
	}
	const FLinearColor Ink(Pc::Ink.R / 255.0f, Pc::Ink.G / 255.0f, Pc::Ink.B / 255.0f, 1.0f);
	for (int32 I = 0; I < Corpses.Num(); ++I)
	{
		const FCorpse& C = Corpses[I];
		const PawLook::FCorpsePose Pose = PawLook::CorpsePose(C.Age);
		if (!Pose.bEyesX || Pose.bGone || Pose.Scale <= 0.0 || !Atlas->Cells.IsValidIndex(C.Cell))
		{
			continue;
		}
		const TConstArrayView<PawEnemyEyes::FEye> Eyes = PawEnemyEyes::Of(Atlas->Cell(C.Cell).Id);
		const double Side = C.Size * Pose.Scale;
		const double Mirror = C.bFlip ? -1.0 : 1.0;
		const double Tilt = FMath::DegreesToRadians(Pose.TiltDeg) * Mirror;
		const FVector2D Centre(C.X, C.Y - Pose.Lift);
		const FLinearColor White(FMath::Min(1.0f, C.Mod.R), FMath::Min(1.0f, C.Mod.G), FMath::Min(1.0f, C.Mod.B), 1.0f);
		Out.SetZ(UPawSpriteRenderer::BodyZ(CorpseOrder(I) + 0.3 * 0.9 / PawLook::MaxCorpses));
		for (const PawEnemyEyes::FEye& Eye : Eyes)
		{
			const FVector2D Local((Eye.U - 0.5) * Side * Mirror, (Eye.V - 0.5) * Side * Pose.Flip);
			const FVector2D At = PawLook::TurnAbout(Centre + Local, Centre, Tilt);
			const double R = Eye.R * Side;
			const double K = R * 0.78;
			const double W = FMath::Max(1.8, R * 0.48);
			Out.Circle(At, R * 0.86, White);
			Out.Line(At + FVector2D(-K, -K), At + FVector2D(K, K), Ink, W);
			Out.Line(At + FVector2D(-K, K), At + FVector2D(K, -K), Ink, W);
		}
	}
}

void APawRealmView::Draw()
{
	UPawRealmSubsystem* R = Realm();
	const UPawGameSubsystem* Game = R ? R->GetGame() : nullptr;
	if (!R || !Game || !Renderer->IsSetUp())
	{
		return;
	}
	const double T0 = FPlatformTime::Seconds();
	const FPawRealmSim& Sim = R->GetSim();
	const Pc::PcField& F = Sim.Field;
	const Pc::PcGameData& D = Game->Data();
	const Pc::PcProgress& P = Game->Progress();
	UPawSpriteRenderer& Out = *Renderer;
	Out.BeginFrame(LogicalWidth, LogicalHeight);

	if (const FString Solid = CVarPawSolid.GetValueOnGameThread(); !Solid.IsEmpty())
	{
		// In the backdrop's effects band, whose colours are exact (a floor quad's colour is read as the picture's UVs
		// once a picture is set: it came out the grass's green).
		const FColor Key = FColor::FromHex(Solid);
		FxBackdrop.Reset();
		FxBackdrop.SetZ(UPawSpriteRenderer::BackdropFxZ);
		const FVector2D Corners[4] = { FVector2D(0.0, 0.0), FVector2D(LogicalWidth, 0.0), FVector2D(LogicalWidth, LogicalHeight),
			FVector2D(0.0, LogicalHeight) };
		FxBackdrop.Polygon(Corners, FLinearColor(Key.R / 255.0f, Key.G / 255.0f, Key.B / 255.0f, 1.0f));
		Out.SetFx(EPawFxBand::Backdrop, FxBackdrop, BackdropFillMaterial);
		const FPawFxCanvas Empty{};
		for (const EPawFxBand B : { EPawFxBand::Ground, EPawFxBand::Under, EPawFxBand::Over })
		{
			Out.SetFx(B, Empty, BackdropFillMaterial);
		}
		Out.EndFrame();
		return;
	}

	{
		PAW_PERF("draw.backdrop");
		DrawBackdrop();
	}
	{
		PAW_PERF("draw.creatures");
		DrawCreatures();
	}

	// The effects (FPawVfx): three translucent bands in Godot's order among the sprites.
	if (FPawVfx::FContext C; MakeVfxContext(C, 0.0))
	{
		{
			PAW_PERF("draw.vfx");
			Vfx.Draw(C, FxGround, FxUnder, FxOver);
		}
		PAW_PERF("draw.corpse_eyes");
		DrawCorpseEyes(FxOver); // the dead enemies' X eyes, each just over its corpse (2026-12-01)
	}
	else
	{
		FxGround.Reset();
		FxUnder.Reset();
		FxOver.Reset();
	}
	// The realm's moving parts (2026-11-27, FPawAmbient: the realm concept's animation): on the picture under every sprite
	// (the Backdrop band), its drawings as props, what floats in the Ground band after the effects there. On the look clock,
	// so they stop with the game; the effects setting thins them (off: nothing moves).
	FxBackdrop.Reset();
	FxBackdrop.SetZ(UPawSpriteRenderer::BackdropFxZ);
	if (AmbientRealmNow > 0 && CVarPawAmbient.GetValueOnGameThread() != 0)
	{
		const UPawSettingsSubsystem* Settings = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
		FxGround.SetZ(UPawSpriteRenderer::GroundFxZ);
		Ambient.Draw(AmbientRealmNow, LookClock, Settings ? Settings->EffectBudget() : 1.0, AmbientAt, FxBackdrop, FxGround, Out);
	}
	{
		PAW_PERF("draw.set_fx");
		Out.SetFx(EPawFxBand::Backdrop, FxBackdrop, BackdropFillMaterial);
		Out.SetFx(EPawFxBand::Ground, FxGround, BackdropFillMaterial);
		Out.SetFx(EPawFxBand::Under, FxUnder, BackdropFillMaterial);
		Out.SetFx(EPawFxBand::Over, FxOver, BackdropFillMaterial);
	}
	{
		PAW_PERF("draw.end_frame");
		Out.EndFrame();
	}
	DrawMs = (FPlatformTime::Seconds() - T0) * 1000.0;
}

UTexture2D* APawRealmView::FloorTextureFor(const std::string& Stem) const
{
	const FString Want = FString(TEXT("T_")) + UTF8_TO_TCHAR(Stem.c_str());
	for (const TObjectPtr<UTexture2D>& T : FloorTextures)
	{
		if (T && T->GetName() == Want)
		{
			return T;
		}
	}
	return nullptr;
}

void APawRealmView::DrawBackdrop()
{
	UPawRealmSubsystem* R = Realm();
	const UPawGameSubsystem* Game = R ? R->GetGame() : nullptr;
	UPawSpriteRenderer& Out = *Renderer;
	const Pc::PcField& F = R->GetSim().Field;
	const bool bBiome = Game && F.TierIndex >= 0 && static_cast<size_t>(F.TierIndex) < Game->Data().Tiers.size();
	const int32 Tier = bBiome ? static_cast<int32>(F.TierIndex) : INDEX_NONE;
	const int64 MilliW = FMath::RoundToInt64(LogicalWidth * 1000.0);
	const int64 MilliH = FMath::RoundToInt64(LogicalHeight * 1000.0);
	if (!bBackdropLaid || Tier != BackdropTier || MilliW != BackdropW || MilliH != BackdropH)
	{
		bBackdropLaid = true;
		BackdropTier = Tier;
		BackdropW = MilliW;
		BackdropH = MilliH;
		++BackdropBuildCount;
		// The realm's picture (2026-11-27, the designer's realm concepts): T_backdrop_<tier>, its floor and its props drawn
		// by tools/art/realms; what moves on it is FPawAmbient's. The first try's patches and puddles are no longer drawn.
		const std::string Id = bBiome ? Game->Data().Tiers[static_cast<size_t>(Tier)].Id : std::string();
		AmbientRealmNow = FPawAmbient::RealmOf(Id);
		UTexture2D* FloorTex = Id.empty() ? nullptr : FloorTextureFor("backdrop_" + Id);
		UE_CLOG(!Id.empty() && !FloorTex, LogPaw, Error, TEXT("Realm view: no floor picture T_backdrop_%hs (py tools/create_maps.py)"),
			Id.c_str());
		Out.SetFloorTexture(FloorTex, FloorMaterial);
		Out.SetBackdropFill(TArray<FVector2D>(), TArray<FColor>(), TArray<int32>(), BackdropFillMaterial);
	}
	if (Out.GetFloorTexture())
	{
		// Fitted to cover the view (the picture is 16:9: a 16:10 view shows less of its sides); the moving parts follow it.
		const FVector3d Fit = Out.AddFloorPicture(LogicalWidth, LogicalHeight, FPawAmbient::PictureW, FPawAmbient::PictureH);
		AmbientAt.Scale = Fit.X * (FPawAmbient::PictureW / FPawAmbient::ConceptW);
		AmbientAt.X = Fit.Y;
		AmbientAt.Y = Fit.Z;
	}
	else
	{
		Out.Add(EPawLayer::Floor, LogicalWidth * 0.5, LogicalHeight * 0.5, LogicalWidth, LogicalHeight, Paper);
	}
}

int32 APawRealmView::CellFor(const FString& Path) const
{
	const UPawSpriteAtlas* A = Renderer ? Renderer->GetAtlas() : nullptr;
	return A && !Path.IsEmpty() ? A->Find(Path) : INDEX_NONE;
}

void APawRealmView::Face(FMover& M, uint64 Serial, double X, double Dt)
{
	// SpriteLiveliness.face from the distance actually travelled this frame (Godot: direction x pace, the same sign and
	// speed). A slot re-used by a new mouse has no last position yet; its sprite keeps the pooled one's facing, as Godot's.
	if (M.bSeen && M.Serial == Serial && Dt > 0.0)
	{
		M.bFlip = PawLook::Face(M.bFlip, (X - M.LastX) / Dt);
	}
	M.Serial = Serial;
	M.LastX = X;
	M.bSeen = true;
}

void APawRealmView::TickLook(double RealDelta, bool bPaused)
{
	// A paused Godot tree runs no _process: nothing breathes, hops or twitches while the pause menu, a card pick or the tree
	// is up.
	LookDt = bPaused ? 0.0 : RealDelta;
	if (bPaused)
	{
		return;
	}
	LookClock += RealDelta;
	// The cat's strike swing and the dead enemies (2026-12-01) age with the play.
	if (StrikeAge >= 0.0)
	{
		StrikeAge += RealDelta;
		if (StrikeAge >= PawLook::StrikeAnimSec)
		{
			StrikeAge = -1.0;
		}
	}
	for (FCorpse& C : Corpses)
	{
		C.Age += RealDelta;
	}
	Corpses.RemoveAll([](const FCorpse& C) { return PawLook::CorpsePose(C.Age).bGone; });
	// Player._apply_hop: time left is spent first, then the frame is drawn from what remains.
	bHopNow = HopLeft > 0.0;
	if (bHopNow)
	{
		HopLeft -= RealDelta;
	}
	// Boss._tick_movement / _tick_twitch: the anger cools, the sprite jumps to a new offset every TWITCH_INTERVAL.
	const UPawRealmSubsystem* R = Realm();
	if (R && R->GetSim().Field.bBossUp)
	{
		Anger = FMath::Max(0.0, Anger - RealDelta * PawLook::AngerDecayPerSec);
		TwitchTimer -= RealDelta;
		if (TwitchTimer <= 0.0)
		{
			TwitchTimer = PawLook::TwitchInterval;
			const double Amount = FMath::Lerp(PawLook::TwitchIdlePx, PawLook::TwitchAngryPx, Anger);
			Twitch = FVector2D(LookRandom.FRandRange(-Amount, Amount), LookRandom.FRandRange(-Amount, Amount));
		}
	}
	if (BossDeath.Cell != INDEX_NONE)
	{
		BossDeath.Age += RealDelta;
		if (BossDeath.Age >= PawLook::DeathShakeSec + PawLook::DeathReturnSec + PawLook::DeathCollapseSec)
		{
			BossDeath.Cell = INDEX_NONE; // Boss._finish_death(): hidden
			Twitch = FVector2D::ZeroVector;
		}
	}
}

void APawRealmView::DrawCreatures()
{
	UPawRealmSubsystem* R = Realm();
	const UPawGameSubsystem* Game = R ? R->GetGame() : nullptr;
	const UPawSpriteAtlas* Atlas = Renderer->GetAtlas();
	if (!Game || !Atlas)
	{
		return;
	}
	using namespace PawLook;
	const FPawRealmSim& Sim = R->GetSim();
	const Pc::PcField& F = Sim.Field;
	const Pc::PcGameData& D = Game->Data();
	const Pc::PcProgress& P = Game->Progress();
	UPawSpriteRenderer& Out = *Renderer;

	if (EnemyCells.Num() != static_cast<int32>(D.Enemies.size()))
	{
		EnemyCells.Reset();
		for (const Pc::PcEnemy& E : D.Enemies)
		{
			const int32 Cell = CellFor(UTF8_TO_TCHAR(E.TexturePath.c_str()));
			UE_CLOG(Cell == INDEX_NONE, LogPaw, Error, TEXT("Realm view: no atlas art for enemy %hs (%hs)"), E.Id.c_str(),
				E.TexturePath.c_str());
			EnemyCells.Add(Cell);
		}
	}
	if (Cells.Atlas != Atlas || Cells.Data != &D)
	{
		Cells = FCells();
		Cells.Atlas = Atlas;
		Cells.Data = &D;
		Cells.Shadow = Atlas->Find(TEXT("ground_shadow"));
		Cells.Kitten = Atlas->Find(TEXT("kitten_basic"));
		Cells.Add = Atlas->Find(TEXT("boss_add"));
		Cells.Paw = Atlas->Find(TEXT("player_paw"));
	}
	const int32 ShadowCell = Cells.Shadow;
	const double ShadowAspect = ShadowCell != INDEX_NONE && Atlas->Cell(ShadowCell).NativeWidth > 0.0f
		? Atlas->Cell(ShadowCell).NativeHeight / Atlas->Cell(ShadowCell).NativeWidth : 0.375;
	auto AddShadow = [&](double X, double Y, double CreaturePx, bool bFlier)
	{
		const FShadow S = Shadow(CreaturePx, bFlier, ShadowAspect);
		FPawSprite Sp;
		Sp.Cell = ShadowCell;
		Sp.X = X;
		Sp.Y = Y + S.OffsetY;
		Sp.Width = S.Width;
		Sp.Height = S.Height;
		Sp.Tint = FLinearColor(1.0f, 1.0f, 1.0f, static_cast<float>(S.Alpha));
		Out.AddSprite(EPawLayer::Shadows, Sp);
	};

	// The mice (Enemy: a Sprite2D fitted to sprite_target_px, z 0, in pool order).
	if (Mice.Num() < static_cast<int32>(F.Kind.size()))
	{
		Mice.SetNum(static_cast<int32>(F.Kind.size()));
	}
	for (const int32 S : F.Live)
	{
		const size_t I = static_cast<size_t>(S);
		const int32 KindIndex = F.Kind[I];
		const Pc::PcEnemy& E = D.Enemies[static_cast<size_t>(KindIndex)];
		double X = 0.0, Y = 0.0;
		Sim.MousePos(S, X, Y);
		FMover& M = Mice[S];
		Face(M, F.Serial[I], X, LookDt);
		M.Kind = KindIndex;
		const double Size = E.SpriteTargetPx;
		const bool bFlier = E.Movement == Pc::EnemyMovementKind::FLIER;
		AddShadow(X, Y, Size, bFlier);
		// Enemy._apply_tint: data.tint x the shield's x the snare's, multiplied.
		FLinearColor Mod = TintOf(E.Tint);
		if (F.Shielded[I])
		{
			Mod = Mod * ShieldTint;
		}
		if (F.SlowMult[I] < 1.0)
		{
			Mod = Mod * SnareTint;
		}
		const double Phase = PhaseFor(F.Serial[I]);
		const double Height = Size * PulseY(LookClock, Phase);
		const double Order = PawLook::Order(ZMice, 1.0 + S);
		// A rigged drawing (R5) is drawn as its layers, back to front, each turned about its pivot; any other as one sprite.
		const int32 Drawing = EnemyCells[KindIndex];
		const TArray<FPawRigLayer>* Rig = CVarPawRig.GetValueOnGameThread() != 0 ? Atlas->Rig(Drawing) : nullptr;
		const int32 RigLayers = Rig ? Rig->Num() : 1;
		for (int32 Pass = E.bIsSignature ? 0 : 1; Pass < 2; ++Pass)
		{
			// Pass 0, the glow: a white silhouette (its shader ignores the modulate's colour, keeps its alpha) 1.24x, right
			// behind (each layer of it turned with its layer). Pass 1, the creature.
			const bool bGlow = Pass == 0;
			const double K = bGlow ? GlowScale : 1.0;
			for (int32 L = 0; L < RigLayers; ++L)
			{
				const FPawRigLayer* Layer = Rig ? &(*Rig)[L] : nullptr;
				FPawSprite B;
				B.Cell = Layer ? Layer->Cell : Drawing;
				B.X = X;
				B.Y = Y;
				B.Width = Size * K;
				B.Height = Height * K;
				B.bFlipX = M.bFlip;
				if (Layer && !Layer->IsBody())
				{
					const double Deg = RigAngleDeg(Layer->bLift, Layer->AmplitudeDeg, Layer->Hz, Layer->Phase, Phase, LookClock);
					const FRigPose Pose = RigPose(X, Y, B.Width, B.Height, M.bFlip, Layer->PivotU, Layer->PivotV, Deg);
					B.X = Pose.X;
					B.Y = Pose.Y;
					B.Angle = Pose.Angle;
				}
				// Inside one creature the layers keep their order, 0.12 of a place apart (BodyZ: 0.048 world units, well apart
				// in depth: UPawSpriteRenderer::BodyZ). At most three back and three front
				// layers (Look.Atlas) stay inside +-0.36; the glow's layers lie between -0.58 and -0.46, behind them all and in
				// front of the creature before (its front layers end at -0.64).
				const double Within = Layer ? 0.12 * Layer->Order : 0.0;
				if (bGlow)
				{
					B.Whiten = 1.0f;
					B.Tint = PawTokens::GOLD.CopyWithNewOpacity(Mod.A * static_cast<float>(GlowAlpha(LookClock, Phase))); // D31: gold
					B.Order = Order - 0.52 + (Layer ? 0.02 * Layer->Order : 0.0);
					Out.AddSprite(EPawLayer::Overlays, B);
				}
				else
				{
					B.Tint = Modulate(Mod);
					B.Order = Order + Within;
					Out.AddSprite(EPawLayer::Bodies, B);
				}
			}
		}
	}

	// The dead (2026-12-01): each hops and turns over onto its back (its drawing mirrored top to bottom through a squash),
	// lies there with X eyes (DrawCorpseEyes), then pops away. Under every living mouse; opaque throughout (it shrinks rather
	// than fades: translucent sprites do not sort among themselves).
	for (int32 C = 0; C < Corpses.Num(); ++C)
	{
		const FCorpse& Dead = Corpses[C];
		const FCorpsePose Pose = CorpsePose(Dead.Age);
		if (Pose.bGone || Pose.Scale <= 0.0)
		{
			continue;
		}
		const bool bOnBack = Pose.Flip < 0.0;
		const double Tilt = FMath::DegreesToRadians(Pose.TiltDeg) * (Dead.bFlip ? -1.0 : 1.0);
		FPawSprite B;
		B.Cell = Dead.Cell;
		B.X = Dead.X;
		B.Y = Dead.Y - Pose.Lift;
		B.Width = Dead.Size * Pose.Scale;
		B.Height = Dead.Size * Pose.Scale * FMath::Max(FMath::Abs(Pose.Flip), 0.04);
		// On its back: turned half a turn and mirrored side to side, which is its drawing mirrored top to bottom.
		B.bFlipX = bOnBack ? !Dead.bFlip : Dead.bFlip;
		B.Angle = (bOnBack ? UE_DOUBLE_PI : 0.0) + Tilt;
		B.Tint = Modulate(Dead.Mod);
		B.Order = CorpseOrder(C);
		Out.AddSprite(EPawLayer::Bodies, B);
	}

	// The kittens (Kitten: the kitten drawing at 96 px, z 1, gold and illusory tints multiplied, the Lone Hunter halo).
	const int32 KittenCell = Cells.Kitten;
	if (Kittens.Num() < static_cast<int32>(F.KActive.size()))
	{
		Kittens.SetNum(static_cast<int32>(F.KActive.size()));
	}
	for (size_t K = 0; K < F.KActive.size(); ++K)
	{
		if (!F.KActive[K])
		{
			Kittens[static_cast<int32>(K)].bSeen = false;
			continue;
		}
		double X = 0.0, Y = 0.0;
		Sim.KittenPos(static_cast<int32>(K), X, Y);
		FMover& M = Kittens[static_cast<int32>(K)];
		Face(M, 0, X, LookDt);
		AddShadow(X, Y, KittenPx, false);
		// The Lone Hunter's halo is an effect (FPawVfx::Draw): behind this kitten, over the mice.
		FLinearColor Mod = FLinearColor::White;
		if (F.KGolden[K])
		{
			Mod = Mod * GoldenKittenTint;
		}
		if (F.KIllusory[K])
		{
			Mod = Mod * IllusionTint;
		}
		FPawSprite B;
		B.Cell = KittenCell;
		B.X = X;
		B.Y = Y;
		B.Width = KittenPx;
		B.Height = KittenPx * PulseY(LookClock, PhaseFor(1000 + K));
		B.bFlipX = M.bFlip;
		B.Tint = Modulate(Mod);
		B.Order = PawLook::Order(ZKitten, static_cast<double>(K));
		Out.AddSprite(EPawLayer::Bodies, B);
	}

	// The boss (Boss: its drawing at its own size x BossScale (1.4, D25), z 0 after the pool, the twitch on the sprite, the shield tint).
	if (F.bBossUp && F.TierIndex >= 0 && static_cast<size_t>(F.TierIndex) < D.Tiers.size())
	{
		if (const Pc::PcBoss* Boss = D.FindBoss(D.Tiers[static_cast<size_t>(F.TierIndex)].BossData))
		{
			if (Boss != Cells.Boss)
			{
				Cells.Boss = Boss;
				Cells.BossCell = CellFor(UTF8_TO_TCHAR(Boss->TexturePath.c_str()));
			}
			const int32 Cell = Cells.BossCell;
			if (Cell != INDEX_NONE)
			{
				double X = 0.0, Y = 0.0;
				Sim.BossPos(X, Y);
				const double Size = Atlas->Cell(Cell).NativeWidth * BossScale;
				FPawSprite B;
				B.Cell = Cell;
				B.X = X + Twitch.X;
				B.Y = Y + Twitch.Y;
				B.Width = Size;
				B.Height = Size;
				B.Tint = Modulate(F.bBossShielded ? ShieldTint : FLinearColor::White);
				B.Order = PawLook::Order(ZMice, TreeSpan - 1.0);
				Out.AddSprite(EPawLayer::Bodies, B);
			}
		}
	}
	else if (BossDeath.Cell != INDEX_NONE)
	{
		// _play_death_sequence: six shudders (each tweened from the last offset), back to the centre, then the collapse.
		const double Step = DeathShakeSec / 6.0;
		const double Age = BossDeath.Age;
		FVector2D Offset = FVector2D::ZeroVector;
		double Scale = 1.0, Alpha = 1.0;
		if (Age < DeathShakeSec)
		{
			const int32 I = FMath::Min(5, static_cast<int32>(Age / Step));
			const FVector2D From = I == 0 ? DeathStart : BossDeath.Shake[I - 1];
			Offset = FMath::Lerp(From, BossDeath.Shake[I], (Age - I * Step) / Step);
		}
		else if (Age < DeathShakeSec + DeathReturnSec)
		{
			Offset = FMath::Lerp(BossDeath.Shake[5], FVector2D::ZeroVector, (Age - DeathShakeSec) / DeathReturnSec);
		}
		else
		{
			const double T = FMath::Clamp((Age - DeathShakeSec - DeathReturnSec) / DeathCollapseSec, 0.0, 1.0);
			Scale = 1.0 + (0.05 - 1.0) * BackEaseIn(T);
			Alpha = 1.0 - T;
		}
		FPawSprite B;
		B.Cell = BossDeath.Cell;
		B.X = BossDeath.X + Offset.X;
		B.Y = BossDeath.Y + Offset.Y;
		B.Width = BossDeath.Size * Scale;
		B.Height = BossDeath.Size * Scale;
		B.Tint = FLinearColor(1.0f, 1.0f, 1.0f, static_cast<float>(Alpha));
		B.Order = PawLook::Order(ZMice, TreeSpan - 1.0);
		Out.AddSprite(EPawLayer::Bodies, B);
	}

	// The adds (BossAdd: boss_add drawn RADIUS x 1.5 x pulse from the centre, z 3, in launch order).
	const int32 AddCell = Cells.Add;
	AddsNow.Reset();
	for (int32 A = 0; A < static_cast<int32>(F.Adds.size()); ++A)
	{
		const Pc::PcBossAdd& Add = F.Adds[static_cast<size_t>(A)];
		AddsNow.Add(Add.Serial);
		const double Born = AddBorn.FindOrAdd(Add.Serial, LookClock);
		const double Diameter = AddRadius * 1.5 * (0.85 + 0.15 * FMath::Sin((LookClock - Born) * 6.0)) * 2.0;
		FPawSprite B;
		B.Cell = AddCell;
		B.X = Add.X;
		B.Y = Add.Y;
		B.Width = Diameter;
		B.Height = Diameter;
		B.Order = PawLook::Order(ZAdd, 1.0 + A);
		Out.AddSprite(EPawLayer::Bodies, B);
	}
	for (auto It = AddBorn.CreateIterator(); It; ++It)
	{
		if (!AddsNow.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	// The cat (Player: its visual stage's drawing at 175 px, z 2; the weapon at +1 and the hat at +2, children of the sprite:
	// they scale with it, and here mirror with it too (F38 fixed: D16). The hop lifts and squashes the sprite; the shadow
	// stays on the floor).
	double CatX = 0.0, CatY = 0.0;
	Sim.CatPos(CatX, CatY);
	bCatFlip = PawLook::Face(bCatFlip, LookDt > 0.0 ? StickVelX : 0.0);
	AddShadow(CatX, CatY, CatPx, false);
	const int64 Stage = Pc::VisualStage(D, P);
	if (Stage != Cells.Stage)
	{
		Cells.Stage = Stage;
		Cells.Evo = nullptr;
		for (const Pc::PcEvolution& E : D.Evolutions)
		{
			if (E.Stage == Stage)
			{
				Cells.Evo = &E;
			}
		}
		Cells.Cat = Cells.Evo ? CellFor(UTF8_TO_TCHAR(Cells.Evo->TexturePath.c_str())) : INDEX_NONE;
		// The same drawing less its front foot (player_cat_stage_<n>_strike): that foot is the strike paw (2026-12-01).
		Cells.CatStrike = Cells.Cat != INDEX_NONE ? CellFor(Renderer->GetAtlas()->Cell(Cells.Cat).Id + TEXT("_strike")) : INDEX_NONE;
		// The weapon: player_weapon_stage_<visual stage> (none for the bare paw).
		Cells.Weapon = CellFor(FString::Printf(TEXT("player_weapon_stage_%lld"), Stage));
	}
	const Pc::PcEvolution* Evo = Cells.Evo;
	const int32 CatCell = Cells.Cat;
	const FHop H = Hop(HopLeft, bHopNow);
	// The strike (2026-12-01): the cat leans into it about its feet, squashing a little at the blow (not with the effects
	// setting off), and its forepaw swats out from the chest (PawLook::StrikePose).
	const UPawSettingsSubsystem* LookSettings = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPawSettingsSubsystem>() : nullptr;
	const bool bLean = !LookSettings || LookSettings->EffectBudget() > 0.0;
	const FStrikePose Swing = StrikePose(StrikeAge);
	const double RelX = H.ScaleX * (bLean ? Swing.ScaleX : 1.0);
	const double RelY = PulseY(LookClock, PhaseFor(0)) * H.ScaleY * (bLean ? Swing.ScaleY : 1.0);
	const double BodyY = CatY - H.Lift;
	const double Facing = bCatFlip ? -1.0 : 1.0; // the art faces left; facing right mirrors every turn
	const double LeanRad = bLean ? -FMath::DegreesToRadians(Swing.LeanDeg) * Facing : 0.0; // forward: the way it faces
	const FVector2D Feet(CatX, BodyY + CatPx * RelY * FeetShare);
	auto Leaned = [&](double X, double Y) { return TurnAbout(FVector2D(X, Y), Feet, LeanRad); };
	// While the strike paw is out, the cat stands on its other front foot (designer, 2026-12-01: "the cat still has 2 front
	// paws. One of the paws should be missing").
	const bool bPawOut = Cells.Paw != INDEX_NONE && Cells.CatStrike != INDEX_NONE && Swing.PawScale > 0.0;
	FPawSprite Cat;
	Cat.Cell = bPawOut ? Cells.CatStrike : CatCell;
	const FVector2D CatAt = Leaned(CatX, BodyY);
	Cat.X = CatAt.X;
	Cat.Y = CatAt.Y;
	Cat.Angle = LeanRad;
	Cat.Width = CatPx * RelX;
	Cat.Height = CatPx * RelY;
	Cat.bFlipX = bCatFlip;
	Cat.Tint = Modulate(Evo ? TintOf(Evo->Tint) : FLinearColor::White);
	Cat.Order = PawLook::Order(ZCat, 0.0);
	Out.AddSprite(EPawLayer::Bodies, Cat);
	const bool bMounted = Stage >= MountedFromStage;
	// The weapon: player_weapon_stage_<visual stage> (none for the bare paw), always mirrored (it is drawn leaning right).
	const int32 WeaponCell = Cells.Weapon;
	if (WeaponCell != INDEX_NONE)
	{
		const FOverlay O = FacingOverlay(CatOverlay(false, bMounted, RelX, RelY), bCatFlip);
		FPawSprite W;
		W.Cell = WeaponCell;
		const FVector2D At = Leaned(CatX + O.X, BodyY + O.Y);
		W.X = At.X;
		W.Y = At.Y;
		W.Angle = LeanRad;
		W.Width = O.Width;
		W.Height = O.Height;
		W.bFlipX = WeaponFlipX(bCatFlip);
		W.Tint = Cat.Tint;
		W.Order = PawLook::Order(ZCat + 1, 0.0);
		Out.AddSprite(EPawLayer::Overlays, W);
	}
	// The strike paw: its square turned about the shoulder and drawn toward it as it pops out and pulls back, over the weapon,
	// under the hat.
	if (bPawOut)
	{
		const FOverlay O = FacingOverlay(PawOverlay(bMounted, RelX, RelY), bCatFlip);
		const FVector2D Square(CatX + O.X, BodyY + O.Y);
		const FVector2D Shoulder = Square + FVector2D((PawPivotU - 0.5) * O.Width * Facing, (PawPivotV - 0.5) * O.Height);
		const double PawRad = FMath::DegreesToRadians(Swing.PawDeg) * Facing;
		const FVector2D Turned = TurnAbout(Shoulder + (Square - Shoulder) * Swing.PawScale, Shoulder, PawRad);
		const FVector2D At = Leaned(Turned.X, Turned.Y);
		FPawSprite Paw;
		Paw.Cell = Cells.Paw;
		Paw.X = At.X;
		Paw.Y = At.Y;
		Paw.Angle = PawRad + LeanRad;
		Paw.Width = O.Width * Swing.PawScale;
		Paw.Height = O.Height * Swing.PawScale;
		Paw.bFlipX = WeaponFlipX(bCatFlip);
		Paw.Tint = Cat.Tint;
		Paw.Order = PawLook::Order(ZCat + 1, 0.5);
		Out.AddSprite(EPawLayer::Overlays, Paw);
	}
	const Pc::PcJob* Job = Pc::EquippedJob(D, P);
	if (Job != Cells.Job)
	{
		Cells.Job = Job;
		Cells.Hat = Job ? CellFor(UTF8_TO_TCHAR(Job->HatPath.c_str())) : INDEX_NONE;
	}
	const int32 HatCell = Cells.Hat;
	if (HatCell != INDEX_NONE)
	{
		const FOverlay O = FacingOverlay(CatOverlay(true, bMounted, RelX, RelY), bCatFlip);
		FPawSprite Hat;
		Hat.Cell = HatCell;
		const FVector2D At = Leaned(CatX + O.X, BodyY + O.Y);
		Hat.X = At.X;
		Hat.Y = At.Y;
		Hat.Angle = LeanRad;
		Hat.Width = O.Width;
		Hat.Height = O.Height;
		Hat.bFlipX = HatFlipX(bCatFlip);
		Hat.Tint = Cat.Tint;
		Hat.Order = PawLook::Order(ZCat + 2, 0.0);
		Out.AddSprite(EPawLayer::Overlays, Hat);
	}
}
