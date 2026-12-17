#include "Realm/PawRealmSim.h"

#include "HAL/PlatformTime.h"
#include "PcData.h"
#include "PcProgress.h"
#include "PcRealm.h"

void FPawRealmSim::Begun(double T0)
{
	Snapshot();
	LastTravelMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	WorstTravelMs = FMath::Max(WorstTravelMs, LastTravelMs);
}

void FPawRealmSim::Start(const Pc::PcGameData& D, Pc::PcProgress& P)
{
	const double T0 = FPlatformTime::Seconds();
	Pc::RealmStart(*this, D, P);
	Begun(T0);
	Accumulator = 0.0;
}

bool FPawRealmSim::Travel(const Pc::PcGameData& D, Pc::PcProgress& P, int32 Index)
{
	const double T0 = FPlatformTime::Seconds();
	if (!Pc::RealmTravel(*this, D, P, Index))
	{
		return false;
	}
	Begun(T0);
	return true;
}

void FPawRealmSim::SetBounds(const Pc::PcRect& NewBounds)
{
	Pc::RealmSetBounds(*this, NewBounds);
}

void FPawRealmSim::EvaluateAchievements(const Pc::PcGameData& D, Pc::PcProgress& P)
{
	Pc::RealmEvaluateAchievements(*this, D, P);
}

void FPawRealmSim::OnReawakened(const Pc::PcGameData& D, Pc::PcProgress& P)
{
	Pc::RealmOnReawakened(*this, D, P);
}

void FPawRealmSim::EndReawaken(const Pc::PcGameData& D, Pc::PcProgress& P)
{
	const double T0 = FPlatformTime::Seconds();
	const int64 Before = Travels;
	Pc::RealmEndReawaken(*this, D, P);
	if (Travels != Before)
	{
		Begun(T0);
	}
}

int32 FPawRealmSim::Advance(const Pc::PcGameData& D, Pc::PcProgress& P, double RealDelta)
{
	FrameEvents.clear();
	StepsLastFrame = 0;
	LastStepsMs = 0.0;
	if (bPaused || Field.TierIndex < 0)
	{
		return 0;
	}
	const double T0 = FPlatformTime::Seconds();
	Accumulator += FMath::Max(RealDelta, 0.0) * GameSpeed;
	while (Accumulator >= Step && StepsLastFrame < MaxStepsPerFrame)
	{
		Snapshot();
		// The field, the play clock, the achievements and the step's events onto the frame's list, and a requested travel
		// (Pc::RealmStep). After a travel the new field's snapshot; its time includes the step's.
		const double StepT0 = FPlatformTime::Seconds();
		if (Pc::RealmStep(*this, D, P, FrameEvents))
		{
			Begun(StepT0);
		}
		Accumulator -= Step;
		++StepsLastFrame;
	}
	// Only when time was really dropped: a frame that needed exactly the cap keeps its fraction of a step.
	if (StepsLastFrame == MaxStepsPerFrame && Accumulator >= Step)
	{
		StepsDropped += static_cast<int64>(FMath::FloorToDouble(Accumulator / Step + 1e-9)); // 52.000 not 51.999
		Accumulator = 0.0;
	}
	LastStepsMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	return StepsLastFrame;
}

void FPawRealmSim::Snapshot()
{
	PrevX = Field.X;
	PrevY = Field.Y;
	PrevSerial = Field.Serial;
	PrevActive = Field.Active;
	PrevKX = Field.KX;
	PrevKY = Field.KY;
	PrevKActive = Field.KActive;
	PrevCatX = Field.CatX;
	PrevCatY = Field.CatY;
	PrevBossX = Field.BossX;
	PrevBossY = Field.BossY;
	bPrevBossUp = Field.bBossUp;
}

void FPawRealmSim::MousePos(int32 Slot, double& OutX, double& OutY) const
{
	const size_t I = static_cast<size_t>(Slot);
	OutX = Field.X[I];
	OutY = Field.Y[I];
	if (I < PrevX.size() && PrevActive[I] && PrevSerial[I] == Field.Serial[I])
	{
		const double A = Alpha();
		OutX = PrevX[I] + (OutX - PrevX[I]) * A;
		OutY = PrevY[I] + (OutY - PrevY[I]) * A;
	}
}

void FPawRealmSim::KittenPos(int32 K, double& OutX, double& OutY) const
{
	const size_t I = static_cast<size_t>(K);
	OutX = Field.KX[I];
	OutY = Field.KY[I];
	if (I < PrevKX.size() && PrevKActive[I])
	{
		const double A = Alpha();
		OutX = PrevKX[I] + (OutX - PrevKX[I]) * A;
		OutY = PrevKY[I] + (OutY - PrevKY[I]) * A;
	}
}

void FPawRealmSim::CatPos(double& OutX, double& OutY) const
{
	const double A = Alpha();
	OutX = PrevCatX + (Field.CatX - PrevCatX) * A;
	OutY = PrevCatY + (Field.CatY - PrevCatY) * A;
}

void FPawRealmSim::BossPos(double& OutX, double& OutY) const
{
	OutX = Field.BossX;
	OutY = Field.BossY;
	if (bPrevBossUp)
	{
		const double A = Alpha();
		OutX = PrevBossX + (OutX - PrevBossX) * A;
		OutY = PrevBossY + (OutY - PrevBossY) * A;
	}
}
