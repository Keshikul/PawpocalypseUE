#include "Core/PawGameInstance.h"

#include "Core/PawLog.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/PawInputDeviceSubsystem.h"
#include "Input/PawInputMap.h"
#include "Input/PawNavigationConfig.h"
#include "PcCore.h"

void UPawGameInstance::Init()
{
	Super::Init();

	UE_LOG(LogPaw, Log, TEXT("Pawpocalypse started; rules library: %hs"), Pc::LibraryName());
	// Godot's GUI navigation (its ui_* actions) for the menus: never in the editor, whose own UI it would change.
	if (!GIsEditor && FSlateApplication::IsInitialized())
	{
		const TWeakObjectPtr<UPawGameInstance> Weak(this);
		auto Install = [Weak]()
		{
			// Both sticks move a menu's selection; while the field is in play the steer stick is the cat's alone.
			const TSharedRef<FPawNavigationConfig> Nav = MakeShared<FPawNavigationConfig>([Weak]()
			{
				const UPawInputDeviceSubsystem* D = Weak.IsValid() ? Weak->GetSubsystem<UPawInputDeviceSubsystem>() : nullptr;
				return D && D->IsFieldSteered();
			});
			FSlateApplication::Get().SetNavigationConfig(Nav);
			UE_LOG(LogPaw, Log, TEXT("Input: the menus navigate on Godot's ui_* keys (%d keys, %d accept / back)"), Nav->KeyEventRules.Num(),
				Nav->KeyActionRules.Num());
		};
		Install();
		// A remap moves the ui_* keys with their rows ("Up" is menu_up AND ui_up): the menus follow.
		PawInput::OnBindingsChanged().AddWeakLambda(this, [Install]()
		{
			if (FSlateApplication::IsInitialized())
			{
				Install();
			}
		});
	}
}
