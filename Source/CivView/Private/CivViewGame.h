#pragma once

// What the board actor holds while it is drawn or played. Private to CivView so the
// actor's reflected header stays free of rule types.

#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include "Containers/UnrealString.h"
#include "Logging/LogMacros.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCivView, Log, All);

namespace CivView
{
	// Writes to the log and to the top of the game view. Rejections are warnings.
	void Report(const FString& Message, bool bRejected = false);
}

namespace CivView
{
	// "Warrior 12/40", "Warrior blocked" or "Idle" (CivViewBoardCities.cpp).
	FString CityBuildText(const CivSim::RuleTables& Rules, const CivSim::City& City);
}

struct FCivViewGame
{
	CivSim::RuleTables Rules;
	CivSim::GameState State;
	CivSim::UnitId Selected = CivSim::NoUnit;
	CivSim::CityId SelectedCity = CivSim::NoCity; // never set together with Selected
};
