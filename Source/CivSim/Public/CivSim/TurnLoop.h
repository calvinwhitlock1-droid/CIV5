#pragma once

// Turn loop: ending the active player's turn.
// Spec: Docs/specs/end-turn.md

#include "CivSim/Cities.h"
#include "CivSim/Export.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <string>
#include <vector>

namespace CivSim {

// Ends the active player's turn:
//  1. The next living player in Players order becomes active.
//  2. If that passes the end of the list, Turn increases by 1.
//  3. Every unit owned by the newly active player gets full movement (FullMovement).
//  4. Each of that player's cities takes its turn (ProcessCityTurn).
// Units of the player whose turn ended keep their current movement until their own turn starts.
// Fails and changes nothing when there are no living players or more than MaxPlayers, the
// active index is invalid,
// a unit of the newly active player has an unknown type, or one of their cities is building
// an unknown item. OutCities, when given, receives what each of those cities' turns did.
CIVSIM_API bool EndTurn(const RuleTables& Rules, GameState& State, std::string& OutError,
    std::vector<CityTurnResult>* OutCities = nullptr);

} // namespace CivSim
