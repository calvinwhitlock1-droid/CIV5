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

struct FCivViewGame
{
	CivSim::RuleTables Rules;
	CivSim::GameState State;
	CivSim::UnitId Selected = CivSim::NoUnit;
};
