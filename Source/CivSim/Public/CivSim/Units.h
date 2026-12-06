#pragma once

// Core game state: players, units, and the turn counter.
// Spec: Docs/specs/unit-movement.md and Docs/specs/end-turn.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Map.h"
#include "CivSim/Tables.h"

#include <cstdint>
#include <string>
#include <vector>

namespace CivSim {

using PlayerId = int32_t;
using UnitId = int32_t;

inline constexpr UnitId NoUnit = -1;

// Fog of war keeps one bit per player in a 64-bit word.
inline constexpr int32_t MaxPlayers = 64;

struct CIVSIM_API Player
{
    PlayerId Id = 0;
    std::string Name;
    bool bCanEmbark = false;     // land units may enter shallow water
    bool bCanCrossOcean = false; // embarked units may also enter deep water
    bool bBridgesRivers = false; // roads carry units over rivers without the penalty
    bool bFasterRoads = false;
    int32_t Gold = 0;
    bool bAi = false;    // played by the computer (CivSim/Ai.h)
    bool bAlive = true;  // dead players get no turns
};

struct CIVSIM_API Unit
{
    UnitId Id = NoUnit;
    PlayerId Owner = 0;
    std::string Type;               // key into RuleTables::UnitTypes
    HexCoord Position;
    int32_t MovementRemaining = 0;  // movement left this turn, in sixtieths of a point (MovePoint)
    int32_t Health = 0;             // the unit is removed when this reaches 0
};

using CityId = int32_t;

inline constexpr CityId NoCity = 0;

struct CIVSIM_API City
{
    CityId Id = NoCity;
    PlayerId Owner = 0;
    HexCoord Position;
    int32_t Population = 1;
    int32_t Food = 0;             // stored toward growth
    int32_t Production = 0;       // stored toward the item being built
    int32_t Culture = 0;          // stored toward the next tile
    int32_t TilesFromCulture = 0;
    int32_t TilesBought = 0;
    std::string Producing;        // unit type or building name; empty for nothing
    std::vector<std::string> Buildings;
};

struct CIVSIM_API GameState
{
    HexMap Map;
    std::vector<Player> Players;
    std::vector<Unit> Units;
    std::vector<City> Cities;
    int32_t Turn = 1;               // 1-based turn counter
    size_t ActivePlayerIndex = 0;   // index into Players
    std::vector<uint64_t> VisibleBits = {};  // per tile, one bit per player (CivSim/Visibility.h)
    std::vector<uint64_t> ExploredBits = {};

    Unit* FindUnit(UnitId Id);
    const Unit* FindUnit(UnitId Id) const;
    Player* FindPlayer(PlayerId Id);
    const Player* FindPlayer(PlayerId Id) const;
    City* FindCity(CityId Id);
    const City* FindCity(CityId Id) const;
};

// Creates a unit with full movement. Returns NoUnit (and changes nothing) when the type is
// unknown, the owner is not a player, the player's land units cannot be on the tile
// (CanEnterTile), or the unit could not end a move there (CanEndOn).
CIVSIM_API UnitId SpawnUnit(const RuleTables& Rules, GameState& State, PlayerId Owner, const std::string& Type, HexCoord Position);

// The unit standing on Coord, ignoring the unit IgnoreId. nullptr when the tile is empty.
CIVSIM_API const Unit* UnitAt(const GameState& State, HexCoord Coord, UnitId IgnoreId = NoUnit);

// The city centred on Coord, or nullptr.
CIVSIM_API const City* CityAt(const GameState& State, HexCoord Coord);

// True when Coord is a water tile.
CIVSIM_API bool IsWater(const RuleTables& Rules, const HexMap& Map, HexCoord Coord);

// True when Coord is on the map and a land unit of this player may be on it: terrain and
// feature are known and passable, and the player's abilities allow any water.
CIVSIM_API bool CanEnterTile(const RuleTables& Rules, const GameState& State, PlayerId Owner, HexCoord Coord);

// True when Coord holds a unit or city of a player other than Owner.
CIVSIM_API bool IsEnemyTile(const GameState& State, PlayerId Owner, HexCoord Coord);

// True when a unit of this type and owner may finish a move on Coord, terrain aside: no enemy
// there, and no other friendly unit of the same class (one military and one civilian per tile).
CIVSIM_API bool CanEndOn(const RuleTables& Rules, const GameState& State, PlayerId Owner, const std::string& Type,
    HexCoord Coord, UnitId IgnoreId = NoUnit);

// Full movement for a unit of this type standing on Position, in sixtieths. Units on water use
// the embarked allowance. 0 for an unknown type.
CIVSIM_API int32_t FullMovement(const RuleTables& Rules, const HexMap& Map, const std::string& Type, HexCoord Position);

} // namespace CivSim
