#include "CivSim/Units.h"

#include "CivSim/Visibility.h"

namespace CivSim {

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

Player* GameState::FindPlayer(PlayerId Id)
{
    for (Player& P : Players)
    {
        if (P.Id == Id)
        {
            return &P;
        }
    }
    return nullptr;
}

const Player* GameState::FindPlayer(PlayerId Id) const
{
    return const_cast<GameState*>(this)->FindPlayer(Id);
}

City* GameState::FindCity(CityId Id)
{
    for (City& C : Cities)
    {
        if (C.Id == Id)
        {
            return &C;
        }
    }
    return nullptr;
}

const City* GameState::FindCity(CityId Id) const
{
    return const_cast<GameState*>(this)->FindCity(Id);
}

const City* CityAt(const GameState& State, HexCoord Coord)
{
    for (const City& C : State.Cities)
    {
        if (C.Position == Coord)
        {
            return &C;
        }
    }
    return nullptr;
}

bool IsWater(const RuleTables& Rules, const HexMap& Map, HexCoord Coord)
{
    const Tile* T = Map.TileAt(Coord);
    const TerrainRule* Terrain = T ? Rules.FindTerrain(T->Terrain) : nullptr;
    return Terrain && Terrain->Water != LandTerrain;
}

bool CanEnterTile(const RuleTables& Rules, const GameState& State, PlayerId Owner, HexCoord Coord)
{
    const Tile* T = State.Map.TileAt(Coord);
    const TerrainRule* Terrain = T ? Rules.FindTerrain(T->Terrain) : nullptr;
    const Player* P = State.FindPlayer(Owner);
    if (!Terrain || !Terrain->bPassable || !P)
    {
        return false;
    }
    if (!T->Feature.empty())
    {
        const FeatureRule* Feature = Rules.FindFeature(T->Feature);
        if (!Feature || !Feature->bPassable)
        {
            return false;
        }
    }
    if (Terrain->Water == ShallowWater)
    {
        return P->bCanEmbark;
    }
    if (Terrain->Water == DeepWater)
    {
        return P->bCanEmbark && P->bCanCrossOcean;
    }
    return true;
}

bool IsEnemyTile(const GameState& State, PlayerId Owner, HexCoord Coord)
{
    for (const Unit& U : State.Units)
    {
        if (U.Owner != Owner && U.Position == Coord)
        {
            return true;
        }
    }
    const City* C = CityAt(State, Coord);
    return C && C->Owner != Owner;
}

bool CanEndOn(const RuleTables& Rules, const GameState& State, PlayerId Owner, const std::string& Type,
    HexCoord Coord, UnitId IgnoreId)
{
    const UnitTypeRule* Rule = Rules.FindUnitType(Type);
    if (!Rule || IsEnemyTile(State, Owner, Coord))
    {
        return false;
    }
    for (const Unit& U : State.Units)
    {
        if (U.Id != IgnoreId && U.Position == Coord)
        {
            const UnitTypeRule* Other = Rules.FindUnitType(U.Type);
            if (!Other || Other->bCombat == Rule->bCombat)
            {
                return false;
            }
        }
    }
    return true;
}

int32_t FullMovement(const RuleTables& Rules, const HexMap& Map, const std::string& Type, HexCoord Position)
{
    const UnitTypeRule* Rule = Rules.FindUnitType(Type);
    if (!Rule)
    {
        return 0;
    }
    return (IsWater(Rules, Map, Position) ? Rules.Constants.EmbarkedMovement : Rule->MaxMovement) * MovePoint;
}

UnitId SpawnUnit(const RuleTables& Rules, GameState& State, PlayerId Owner, const std::string& Type, HexCoord Position)
{
    if (!CanEnterTile(Rules, State, Owner, Position) || !CanEndOn(Rules, State, Owner, Type, Position))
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
    NewUnit.MovementRemaining = FullMovement(Rules, State.Map, Type, Position);
    NewUnit.Health = Rules.FindUnitType(Type)->MaxHealth;
    State.Units.push_back(NewUnit);
    RevealFrom(State, Owner, Position, Rules.FindUnitType(Type)->Sight);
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
