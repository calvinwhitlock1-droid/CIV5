#include "CivSim/Units.h"

namespace CivSim {

namespace {

bool IsPlayer(const GameState& State, PlayerId Id)
{
    for (const Player& P : State.Players)
    {
        if (P.Id == Id)
        {
            return true;
        }
    }
    return false;
}

} // namespace

Unit* GameState::FindUnit(UnitId Id)
{
    for (Unit& U : Units)
    {
        if (U.Id == Id)
        {
            return &U;
        }
    }
    return nullptr;
}

const Unit* GameState::FindUnit(UnitId Id) const
{
    for (const Unit& U : Units)
    {
        if (U.Id == Id)
        {
            return &U;
        }
    }
    return nullptr;
}

UnitId SpawnUnit(const RuleTables& Rules, GameState& State, PlayerId Owner, const std::string& Type, HexCoord Position)
{
    const UnitTypeRule* TypeRule = Rules.FindUnitType(Type);
    const Tile* Ground = State.Map.TileAt(Position);
    const TerrainRule* Terrain = Ground ? Rules.FindTerrain(Ground->Terrain) : nullptr;
    if (!TypeRule || !IsPlayer(State, Owner) || !Terrain || !Terrain->bPassable || UnitAt(State, Position) != nullptr)
    {
        return NoUnit;
    }

    // Next id is one above the largest existing id, so ids are never reused while units exist.
    UnitId NextId = 0;
    for (const Unit& U : State.Units)
    {
        if (U.Id >= NextId)
        {
            NextId = U.Id + 1;
        }
    }

    Unit NewUnit;
    NewUnit.Id = NextId;
    NewUnit.Owner = Owner;
    NewUnit.Type = Type;
    NewUnit.Position = Position;
    NewUnit.MovementRemaining = TypeRule->MaxMovement;
    State.Units.push_back(NewUnit);
    return NextId;
}

const Unit* UnitAt(const GameState& State, HexCoord Coord, UnitId IgnoreId)
{
    for (const Unit& U : State.Units)
    {
        if (U.Id != IgnoreId && U.Position == Coord)
        {
            return &U;
        }
    }
    return nullptr;
}

} // namespace CivSim
