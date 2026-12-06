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

struct CIVSIM_API Player
{
    PlayerId Id = 0;
    std::string Name;
};

struct CIVSIM_API Unit
{
    UnitId Id = NoUnit;
    PlayerId Owner = 0;
    std::string Type;               // key into RuleTables::UnitTypes
    HexCoord Position;
    int32_t MovementRemaining = 0;  // movement points left this turn
};

struct CIVSIM_API GameState
{
    HexMap Map;
    std::vector<Player> Players;
    std::vector<Unit> Units;
    int32_t Turn = 1;               // 1-based turn counter
    size_t ActivePlayerIndex = 0;   // index into Players

    Unit* FindUnit(UnitId Id);
    const Unit* FindUnit(UnitId Id) const;
};

// Creates a unit with full movement for its type. Returns NoUnit (and changes nothing) when:
// the type is unknown, the owner is not a player, the tile is outside the map, its terrain is
// unknown or impassable, or the tile is occupied.
CIVSIM_API UnitId SpawnUnit(const RuleTables& Rules, GameState& State, PlayerId Owner, const std::string& Type, HexCoord Position);

// The unit standing on Coord, ignoring the unit IgnoreId. nullptr when the tile is empty.
CIVSIM_API const Unit* UnitAt(const GameState& State, HexCoord Coord, UnitId IgnoreId = NoUnit);

} // namespace CivSim
