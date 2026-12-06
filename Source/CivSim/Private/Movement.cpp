#include "CivSim/Movement.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

namespace CivSim {

std::optional<int32_t> TileMoveCost(const RuleTables& Rules, const HexMap& Map, HexCoord Coord)
{
    const Tile* T = Map.TileAt(Coord);
    if (!T)
    {
        return std::nullopt;
    }

    const TerrainRule* Terrain = Rules.FindTerrain(T->Terrain);
    if (!Terrain || !Terrain->bPassable)
    {
        return std::nullopt;
    }
    return Terrain->MoveCost;
}

std::map<HexCoord, int32_t> ComputeMovementCosts(const RuleTables& Rules, const GameState& State, UnitId MoverId)
{
    std::map<HexCoord, int32_t> Best;
    const Unit* Mover = State.FindUnit(MoverId);
    if (!Mover)
    {
        return Best;
    }

    const UnitTypeRule* Type = Rules.FindUnitType(Mover->Type);
    const bool bFlatCost = Type && Type->bIgnoresTerrainCost;
    const int32_t Budget = Mover->MovementRemaining;

    // Dijkstra over (points spent, tile). Costs are non-negative integers.
    using Entry = std::pair<int32_t, HexCoord>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> Open;

    Best[Mover->Position] = 0;
    Open.push({0, Mover->Position});

    while (!Open.empty())
    {
        const Entry Current = Open.top();
        Open.pop();
        const int32_t CostSoFar = Current.first;
        const HexCoord At = Current.second;
        if (CostSoFar != Best[At])
        {
            continue; // stale queue entry
        }
        if (CostSoFar >= Budget)
        {
            continue; // no points left to move on from here
        }

        for (const HexCoord Next : HexNeighbors(At))
        {
            const std::optional<int32_t> Step = TileMoveCost(Rules, State.Map, Next);
            if (!Step)
            {
                continue;
            }

            if (const Unit* Occupant = UnitAt(State, Next, MoverId); Occupant && Occupant->Owner != Mover->Owner)
            {
                continue; // enemy units block the tile
            }

            // Any points left are enough to enter; the move then spends no more than what was left.
            const int32_t NewCost = std::min(CostSoFar + (bFlatCost ? 1 : *Step), Budget);

            const auto It = Best.find(Next);
            if (It == Best.end() || NewCost < It->second)
            {
                Best[Next] = NewCost;
                Open.push({NewCost, Next});
            }
        }
    }
    return Best;
}

std::vector<HexCoord> ReachableTiles(const RuleTables& Rules, const GameState& State, UnitId MoverId)
{
    std::vector<HexCoord> Result;
    for (const auto& [Coord, Cost] : ComputeMovementCosts(Rules, State, MoverId))
    {
        (void)Cost;
        if (!UnitAt(State, Coord, MoverId))
        {
            Result.push_back(Coord);
        }
    }
    return Result;
}

bool TryMoveUnit(const RuleTables& Rules, GameState& State, UnitId MoverId, HexCoord Destination)
{
    Unit* Mover = State.FindUnit(MoverId);
    if (!Mover || Mover->Position == Destination)
    {
        return false;
    }

    const std::map<HexCoord, int32_t> Costs = ComputeMovementCosts(Rules, State, MoverId);
    const auto It = Costs.find(Destination);
    if (It == Costs.end() || UnitAt(State, Destination, MoverId))
    {
        return false;
    }

    Mover->MovementRemaining -= It->second;
    Mover->Position = Destination;
    return true;
}

} // namespace CivSim
