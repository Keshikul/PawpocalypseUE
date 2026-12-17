// Where a frame's game-thread time goes (2026-12-14): named scopes summed per frame, read and cleared by `paw.Bench`.
// Compiled out of Shipping. PAW_PERF("name") at the top of a block; a name is a string literal (compared by pointer).
#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
namespace PawPerf
{
	struct FSlot
	{
		const TCHAR* Name = nullptr;
		double Ms = 0.0;
		int64 Calls = 0;
	};
	PAWPOCALYPSE_API TArray<FSlot>& Slots();
	PAWPOCALYPSE_API void Add(const TCHAR* Name, double Ms);
	struct FScope
	{
		const TCHAR* Name;
		double T0;
		explicit FScope(const TCHAR* InName) : Name(InName), T0(FPlatformTime::Seconds()) {}
		~FScope() { Add(Name, (FPlatformTime::Seconds() - T0) * 1000.0); }
	};
}
#define PAW_PERF(Name) PawPerf::FScope PREPROCESSOR_JOIN(PawPerfScope, __LINE__)(TEXT(Name))
#else
#define PAW_PERF(Name)
#endif
