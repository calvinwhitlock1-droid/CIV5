#pragma once

// Fog of war: what each player can see and has seen.
// Spec: Docs/specs/visibility.md
//
// Storage: GameState keeps two 64-bit words per tile (visible and explored), one bit per
// player in Players order. That is 16 bytes a tile for any number of players up to MaxPlayers.

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <vector>

namespace CivSim {

enum class Visibility : uint8_t
{
    Unseen,   // never in sight
    Explored, // in sight before, not now
    Visible,  // in sight now
};

struct CIVSIM_API SightCounts
{
    int32_t Visible = 0;
    int32_t Explored = 0; // includes the visible ones
};

// The sight rule: the map tiles a source on Center with this radius sees. Every visibility
// calculation goes through here.
CIVSIM_API std::vector<HexCoord> TilesInSight(const HexMap& Map, HexCoord Center, int32_t Radius);

// The player's bit in the per-tile words; 0 for an unknown player.
CIVSIM_API uint64_t PlayerBit(const GameState& State, PlayerId Id);

// Recalculates what the player sees from all their units and cities, and remembers it.
CIVSIM_API void UpdateVisibility(const RuleTables& Rules, GameState& State, PlayerId Id);

// Adds the sight of one new source to the player, without recalculating the rest.
CIVSIM_API void RevealFrom(GameState& State, PlayerId Id, HexCoord Center, int32_t Radius);

// Unseen for an unknown player or a tile off the map.
CIVSIM_API Visibility TileVisibility(const GameState& State, PlayerId Id, HexCoord Coord);

// How many tiles the player sees and has explored.
CIVSIM_API SightCounts CountSight(const GameState& State, PlayerId Id);

} // namespace CivSim
