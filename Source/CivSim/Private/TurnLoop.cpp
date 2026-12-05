#include "CivSim/TurnLoop.h"

namespace CivSim {

bool EndTurn(const RuleTables& Rules, GameState& State, std::string& OutError)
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

    State.ActivePlayerIndex = NextIndex;
    if (NextIndex == 0)
    {
        ++State.Turn;
    }

    for (Unit& U : State.Units)
    {
        if (U.Owner == NextOwner)
        {
            U.MovementRemaining = Rules.FindUnitType(U.Type)->MaxMovement;
        }
    }
    return true;
}

} // namespace CivSim
