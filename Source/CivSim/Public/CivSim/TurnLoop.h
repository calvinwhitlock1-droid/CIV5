#pragma once

// Turn loop: ending the active player's turn.
// Spec: Docs/specs/end-turn.md

#include "CivSim/Export.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <string>

namespace CivSim {

// Ends the active player's turn:
//  1. The next player in Players order becomes active.
//  2. If that wraps back to Players[0], Turn increases by 1.
//  3. Every unit owned by the newly active player has MovementRemaining set to its type's MaxMovement.
// Units of the player whose turn ended keep their current movement until their own turn starts.
// Fails and changes nothing when there are no players, the active index is invalid,
// or a unit of the newly active player has an unknown type.
CIVSIM_API bool EndTurn(const RuleTables& Rules, GameState& State, std::string& OutError);

} // namespace CivSim
