#include "CivSim/TurnLoop.h"

#include "CivSim/Cities.h"
#include "CivSim/Visibility.h"

namespace CivSim {

bool EndTurn(const RuleTables& Rules, GameState& State, std::string& OutError,
    std::vector<CityTurnResult>* OutCities)
{
    if (State.Players.empty())
    {
        OutError = "no players";
        return false;
    }
    if (State.ActivePlayerIndex >= State.Players.size())
    {
        OutError = "active player index out of range";
        return false;
    }

    // Validate before mutating so a failure leaves the state unchanged.
    const size_t NextIndex = (State.ActivePlayerIndex + 1) % State.Players.size();
    const PlayerId NextOwner = State.Players[NextIndex].Id;
    for (const Unit& U : State.Units)
    {
        if (U.Owner == NextOwner && !Rules.FindUnitType(U.Type))
        {
            OutError = "unit " + std::to_string(U.Id) + " has unknown type '" + U.Type + "'";
            return false;
        }
    }

    for (const City& C : State.Cities)
    {
        if (C.Owner == NextOwner && !C.Producing.empty() && !Rules.FindUnitType(C.Producing) && !Rules.FindBuilding(C.Producing))
        {
            OutError = "city " + std::to_string(C.Id) + " is building unknown item '" + C.Producing + "'";
            return false;
        }
    }

    State.ActivePlayerIndex = NextIndex;
    if (NextIndex == 0)
    {
        ++State.Turn;
    }

    for (Unit& U : State.Units)
    {
        if (U.Owner == NextOwner)
        {
            U.MovementRemaining = FullMovement(Rules, State.Map, U.Type, U.Position);
        }
    }

    // Cities act after movement is restored, so a unit completed now starts with full movement.
    for (const City& C : State.Cities)
    {
        if (C.Owner == NextOwner)
        {
            const CityTurnResult Result = ProcessCityTurn(Rules, State, C.Id);
            if (OutCities)
            {
                OutCities->push_back(Result);
            }
        }
    }
    UpdateVisibility(Rules, State, NextOwner);
    return true;
}

} // namespace CivSim
