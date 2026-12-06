#include "CivSim/Visibility.h"

#include <algorithm>

namespace CivSim {

std::vector<HexCoord> TilesInSight(const HexMap& Map, HexCoord Center, int32_t Radius)
{
    std::vector<HexCoord> Result;
    for (int32_t Q = -Radius; Q <= Radius; ++Q)
    {
        for (int32_t R = std::max(-Radius, -Q - Radius); R <= std::min(Radius, -Q + Radius); ++R)
        {
            const HexCoord Coord{Center.Q + Q, Center.R + R};
            if (Map.Contains(Coord))
            {
                Result.push_back(Coord);
            }
        }
    }
    return Result;
}

void RevealFrom(GameState& State, PlayerId Id, HexCoord Center, int32_t Radius)
{
    Player* P = State.FindPlayer(Id);
    if (!P)
    {
        return;
    }
    for (const HexCoord Coord : TilesInSight(State.Map, Center, Radius))
    {
        P->Visible.insert(Coord);
        P->Explored.insert(Coord);
    }
}

void UpdateVisibility(const RuleTables& Rules, GameState& State, PlayerId Id)
{
    Player* P = State.FindPlayer(Id);
    if (!P)
    {
        return;
    }
    P->Visible.clear();
    for (const Unit& U : State.Units)
    {
        const UnitTypeRule* Type = U.Owner == Id ? Rules.FindUnitType(U.Type) : nullptr;
        if (Type)
        {
            RevealFrom(State, Id, U.Position, Type->Sight);
        }
    }
    for (const City& C : State.Cities)
    {
        if (C.Owner == Id)
        {
            RevealFrom(State, Id, C.Position, Rules.Constants.CitySightRadius);
        }
    }
}

Visibility TileVisibility(const GameState& State, PlayerId Id, HexCoord Coord)
{
    const Player* P = State.FindPlayer(Id);
    if (!P || !P->Explored.count(Coord))
    {
        return Visibility::Unseen;
    }
    return P->Visible.count(Coord) ? Visibility::Visible : Visibility::Explored;
}

} // namespace CivSim
