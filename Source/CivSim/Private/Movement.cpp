#include "CivSim/Movement.h"

#include "CivSim/Visibility.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

namespace CivSim {

namespace {

// True when an enemy military unit that is on land stands next to both tiles.
bool CrossesZoneOfControl(const RuleTables& Rules, const GameState& State, PlayerId Owner, HexCoord From, HexCoord To)
{
    for (const Unit& U : State.Units)
    {
        if (U.Owner == Owner || HexDistance(U.Position, From) != 1 || HexDistance(U.Position, To) != 1)
        {
            continue;
        }
        const UnitTypeRule* Type = Rules.FindUnitType(U.Type);
        if (Type && Type->bCombat && !IsWater(Rules, State.Map, U.Position))
        {
            return true;
        }
    }
    return false;
}

// Movement, in sixtieths, for one step between neighbouring tiles the mover may enter.
// All is returned for steps that use everything the mover has left.
int32_t StepCost(const RuleTables& Rules, const GameState& State, const Unit& Mover, HexCoord From, HexCoord To, int32_t All)
{
    if (IsWater(Rules, State.Map, From) != IsWater(Rules, State.Map, To)       // embarking or disembarking
        || CrossesZoneOfControl(Rules, State, Mover.Owner, From, To))
    {
        return All;
    }

    const Player* Owner = State.FindPlayer(Mover.Owner);
    const Tile* Origin = State.Map.TileAt(From);
    const Tile* Target = State.Map.TileAt(To);
    const City* Territory = State.FindCity(Target->OwnerCity);
    const bool bRoad = Origin && Origin->bRoad && Target->bRoad && (!Territory || Territory->Owner == Mover.Owner);

    if (State.Map.HasRiverBetween(From, To) && !(bRoad && Owner && Owner->bBridgesRivers))
    {
        return All;
    }
    if (bRoad)
    {
        return Owner && Owner->bFasterRoads ? Rules.Constants.RoadMoveCostFast : Rules.Constants.RoadMoveCost;
    }
    const UnitTypeRule* Type = Rules.FindUnitType(Mover.Type);
    if (Type && Type->bIgnoresTerrainCost)
    {
        return MovePoint;
    }
    return *TileMoveCost(Rules, State.Map, To) * MovePoint;
}

} // namespace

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
    if (T->Feature.empty())
    {
        return Terrain->MoveCost;
    }
    const FeatureRule* Feature = Rules.FindFeature(T->Feature);
    if (!Feature || !Feature->bPassable)
    {
        return std::nullopt;
    }
    // The feature sets the cost; rough terrain under it still adds its extra points.
    return Feature->MoveCost + std::max(Terrain->MoveCost - 1, 0);
}

std::map<HexCoord, int32_t> ComputeMovementCosts(const RuleTables& Rules, const GameState& State, UnitId MoverId)
{
    std::map<HexCoord, int32_t> Best;
    const Unit* Mover = State.FindUnit(MoverId);
    if (!Mover)
    {
        return Best;
    }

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
            if (!CanEnterTile(Rules, State, Mover->Owner, Next) || IsEnemyTile(State, Mover->Owner, Next))
            {
                continue;
            }

            // Any movement left is enough to enter; the step then spends no more than what was left.
            const int32_t NewCost = std::min(CostSoFar + StepCost(Rules, State, *Mover, At, Next, Budget), Budget);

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
    const Unit* Mover = State.FindUnit(MoverId);
    for (const auto& [Coord, Cost] : ComputeMovementCosts(Rules, State, MoverId))
    {
        (void)Cost;
        if (Coord == Mover->Position || CanEndOn(Rules, State, Mover->Owner, Mover->Type, Coord, MoverId))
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
    if (It == Costs.end() || !CanEndOn(Rules, State, Mover->Owner, Mover->Type, Destination, MoverId))
    {
        return false;
    }

    Mover->MovementRemaining -= It->second;
    Mover->Position = Destination;
    UpdateVisibility(Rules, State, Mover->Owner);
    return true;
}

} // namespace CivSim
