#include "Dev/PawPerf.h"

#if !UE_BUILD_SHIPPING
namespace PawPerf
{
	TArray<FSlot>& Slots()
	{
		static TArray<FSlot> S;
		return S;
	}

	void Add(const TCHAR* Name, double Ms)
	{
		if (!IsInGameThread())
		{
			return;
		}
		for (FSlot& S : Slots())
		{
			if (S.Name == Name || FCString::Strcmp(S.Name, Name) == 0)
			{
				S.Ms += Ms;
				++S.Calls;
				return;
			}
		}
		Slots().Add({ Name, Ms, 1 });
	}
}
#endif
