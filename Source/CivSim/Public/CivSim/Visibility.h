#pragma once

// Fog of war: what each player can see and has seen.
// Spec: Docs/specs/visibility.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <set>
#include <vector>

namespace CivSim {

enum class Visibility : uint8_t
{
    Unseen,   // never in sight
    Explored, // in sight before, not now
    Visible,  // in sight now
};

// The sight rule: the map tiles a source on Center with this radius sees. Every visibility
// calculation goes through here.
CIVSIM_API std::vector<HexCoord> TilesInSight(const HexMap& Map, HexCoord Center, int32_t Radius);

// Recalculates what the player sees from all their units and cities, and remembers it.
CIVSIM_API void UpdateVisibility(const RuleTables& Rules, GameState& State, PlayerId Id);

// Adds the sight of one new source to the player, without recalculating the rest.
CIVSIM_API void RevealFrom(GameState& State, PlayerId Id, HexCoord Center, int32_t Radius);

// Unseen for an unknown player.
CIVSIM_API Visibility TileVisibility(const GameState& State, PlayerId Id, HexCoord Coord);

} // namespace CivSim
