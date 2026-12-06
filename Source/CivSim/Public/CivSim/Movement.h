#pragma once

// Movement cost and reachable-tile queries on the hex grid.
// Specs: Docs/specs/terrain-move-cost.md, reachable-tiles.md, rivers-and-roads.md,
// zone-of-control.md, stacking.md and embarking.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <map>
#include <optional>
#include <vector>

namespace CivSim {

// Movement points to enter Coord from the terrain and feature tables (whole points).
// nullopt when Coord is off the map, its terrain or feature is unknown, or either is impassable.
// Does not consider units, rivers, roads or the mover's abilities.
CIVSIM_API std::optional<int32_t> TileMoveCost(const RuleTables& Rules, const HexMap& Map, HexCoord Coord);

// Fewest movement spent, in sixtieths of a point, to get from the mover's tile to every tile
// the mover can pass through this turn. The mover's own tile maps to 0. A mover with any
// movement left may enter an adjacent tile however much it costs, so a value never exceeds
// MovementRemaining. Terrain, features, rivers, roads, embarking and zones of control affect
// each step. Tiles with an enemy unit or city are never entered; friendly units can be passed
// through. Returns an empty map when MoverId is unknown.
CIVSIM_API std::map<HexCoord, int32_t> ComputeMovementCosts(const RuleTables& Rules, const GameState& State, UnitId MoverId);

// Tiles where the mover can end its movement: its own tile, and every tile in
// ComputeMovementCosts where CanEndOn holds. Sorted by HexCoord ordering.
CIVSIM_API std::vector<HexCoord> ReachableTiles(const RuleTables& Rules, const GameState& State, UnitId MoverId);

// Moves the unit to Destination along its cheapest path and spends that cost.
// Returns false and changes nothing when the unit is unknown, Destination equals its
// current tile, or Destination is not a reachable tile.
CIVSIM_API bool TryMoveUnit(const RuleTables& Rules, GameState& State, UnitId MoverId, HexCoord Destination);

} // namespace CivSim
