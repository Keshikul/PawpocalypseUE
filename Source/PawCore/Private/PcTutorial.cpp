#include "PcTutorial.h"

namespace Pc
{
	namespace
	{
		bool IsModal(PcTutorialStep Step)
		{
			return Step == PcTutorialStep::Card || Step == PcTutorialStep::Tree;
		}

		double GiveUpAfter(PcTutorialStep Step)
		{
			return Step == PcTutorialStep::Boss ? Tutorial::BossGiveUpSec : Tutorial::GiveUpSec;
		}

		bool IsDone(const PcTutorialState& S, PcTutorialStep Step)
		{
			return S.Done.count(TutorialStepId(Step)) > 0;
		}
	}

	const char* TutorialStepId(PcTutorialStep Step)
	{
		switch (Step)
		{
		case PcTutorialStep::Card: return "card";
		case PcTutorialStep::Tree: return "tree";
		case PcTutorialStep::Boss: return "boss";
		case PcTutorialStep::Reawaken: return "reawaken";
		case PcTutorialStep::Summon: return "summon";
		case PcTutorialStep::Travel: return "travel";
		case PcTutorialStep::Kitten: return "kitten";
		case PcTutorialStep::Buy: return "buy";
		case PcTutorialStep::Claim: return "claim";
		case PcTutorialStep::Pounce: return "pounce";
		case PcTutorialStep::Hover: return "hover";
		default: return "";
		}
	}

	const char* TutorialLineKey(PcTutorialStep Step)
	{
		switch (Step)
		{
		case PcTutorialStep::Card: return "TUTORIAL_card";
		case PcTutorialStep::Tree: return "TUTORIAL_tree";
		case PcTutorialStep::Boss: return "TUTORIAL_boss";
		case PcTutorialStep::Reawaken: return "TUTORIAL_reawaken";
		case PcTutorialStep::Summon: return "TUTORIAL_summon";
		case PcTutorialStep::Travel: return "TUTORIAL_travel";
		case PcTutorialStep::Kitten: return "TUTORIAL_kitten";
		case PcTutorialStep::Buy: return "TUTORIAL_buy";
		case PcTutorialStep::Claim: return "TUTORIAL_claim";
		case PcTutorialStep::Pounce: return "TUTORIAL_pounce";
		case PcTutorialStep::Hover: return "TUTORIAL_hover";
		default: return "";
		}
	}

	const std::vector<PcTutorialStep>& TutorialOrder()
	{
		static const std::vector<PcTutorialStep> Order = { PcTutorialStep::Card, PcTutorialStep::Tree, PcTutorialStep::Boss,
			PcTutorialStep::Reawaken, PcTutorialStep::Summon, PcTutorialStep::Travel, PcTutorialStep::Kitten, PcTutorialStep::Buy,
			PcTutorialStep::Claim, PcTutorialStep::Pounce, PcTutorialStep::Hover };
		return Order;
	}

	bool TutorialStepDone(PcTutorialStep Step, const PcTutorialFacts& F)
	{
		switch (Step)
		{
		case PcTutorialStep::Card: return F.bAnyCardTaken;
		// Two Reawakens and the tree was met: a veteran who never bought a skill still needs no pointing.
		case PcTutorialStep::Tree: return F.bAnySkillBought || F.ReawakenCount >= 2;
		case PcTutorialStep::Boss: return F.bAnyBossBeaten;
		case PcTutorialStep::Reawaken: return F.ReawakenCount >= 1;
		case PcTutorialStep::Summon: return F.bAnyBossBeaten || F.bBossUp;
		case PcTutorialStep::Travel: return F.bDeeperThanFirst;
		case PcTutorialStep::Kitten: return F.bAnyKitten;
		case PcTutorialStep::Buy: return F.bAnyUpgradeBought;
		case PcTutorialStep::Claim: return F.bAnyClaimed;
		case PcTutorialStep::Pounce: return F.bPounceUsed;
		case PcTutorialStep::Hover: return F.LifetimeKills >= 3;
		default: return true;
		}
	}

	bool TutorialStepEligible(PcTutorialStep Step, const PcTutorialFacts& F)
	{
		// The field's steps wait for the field to be free (no menu over it); the modal ones are their own screen.
		switch (Step)
		{
		case PcTutorialStep::Card: return F.bCardOpen;
		case PcTutorialStep::Tree: return F.bTreeSpend;
		case PcTutorialStep::Boss: return F.bFieldFree && F.bBossUp;
		case PcTutorialStep::Reawaken: return F.bFieldFree && F.bReawakenReady;
		case PcTutorialStep::Summon: return F.bFieldFree && F.bSummonReady && !F.bBossUp;
		case PcTutorialStep::Travel: return F.bFieldFree && F.bNewBiomeOpen;
		case PcTutorialStep::Kitten: return F.bFieldFree && F.bKittenAffordable;
		case PcTutorialStep::Buy: return F.bFieldFree && F.bUpgradeAffordable;
		case PcTutorialStep::Claim: return F.bFieldFree && F.bClaimable;
		case PcTutorialStep::Pounce: return F.bFieldFree && F.bPounceReady;
		case PcTutorialStep::Hover: return F.bFieldFree && F.bEnemiesOnField;
		default: return false;
		}
	}

	PcTutorialStep ThinkTutorial(PcTutorialState& S, const PcTutorialFacts& F, double Dt, bool bEnabled)
	{
		// Done is a fact, whether the cue showed or not (and whether the tips are on).
		for (const PcTutorialStep Step : TutorialOrder())
		{
			if (!IsDone(S, Step) && TutorialStepDone(Step, F))
			{
				S.Done.insert(TutorialStepId(Step));
			}
		}
		if (!bEnabled)
		{
			// Off, mid-cue too: hide, mark nothing, forget the wait.
			S.Shown = PcTutorialStep::None;
			S.Pending = PcTutorialStep::None;
			S.HeldFor = 0.0;
			S.ShownFor = 0.0;
			return S.Shown;
		}
		// The shown step ends when it is done or no longer applies; it gives up after its time (and counts as done).
		if (S.Shown != PcTutorialStep::None)
		{
			const bool bDone = IsDone(S, S.Shown);
			S.ShownFor += Dt;
			if (!bDone && S.ShownFor >= GiveUpAfter(S.Shown))
			{
				S.Done.insert(TutorialStepId(S.Shown));
			}
			if (IsDone(S, S.Shown) || !TutorialStepEligible(S.Shown, F))
			{
				S.Quiet = Tutorial::QuietSec;
				S.Shown = PcTutorialStep::None;
				S.ShownFor = 0.0;
			}
			else
			{
				// A higher step that now applies takes over at once (a card hand over the field's hint).
				for (const PcTutorialStep Step : TutorialOrder())
				{
					if (Step == S.Shown)
					{
						return S.Shown;
					}
					if (!IsDone(S, Step) && TutorialStepEligible(Step, F) && IsModal(Step))
					{
						S.Shown = PcTutorialStep::None;
						S.ShownFor = 0.0;
						break;
					}
				}
				if (S.Shown != PcTutorialStep::None)
				{
					return S.Shown;
				}
			}
		}
		// The candidate: the first step in order that is not done and applies now.
		PcTutorialStep Candidate = PcTutorialStep::None;
		for (const PcTutorialStep Step : TutorialOrder())
		{
			if (!IsDone(S, Step) && TutorialStepEligible(Step, F))
			{
				Candidate = Step;
				break;
			}
		}
		if (S.Quiet > 0.0 && !IsModal(Candidate))
		{
			S.Quiet -= Dt;
			S.Pending = PcTutorialStep::None;
			S.HeldFor = 0.0;
			return PcTutorialStep::None;
		}
		if (Candidate == PcTutorialStep::None)
		{
			S.Pending = PcTutorialStep::None;
			S.HeldFor = 0.0;
			return PcTutorialStep::None;
		}
		if (Candidate != S.Pending)
		{
			S.Pending = Candidate;
			S.HeldFor = 0.0;
			return PcTutorialStep::None;
		}
		S.HeldFor += Dt;
		if (S.HeldFor + 1e-9 >= Tutorial::GraceSec)
		{
			S.Shown = Candidate;
			S.ShownFor = 0.0;
			S.Pending = PcTutorialStep::None;
			S.HeldFor = 0.0;
			S.Quiet = 0.0;
		}
		return S.Shown;
	}
}
