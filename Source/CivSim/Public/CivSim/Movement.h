#pragma once

// Movement cost and reachable-tile queries on the hex grid.
// Spec: Docs/specs/terrain-move-cost.md and Docs/specs/reachable-tiles.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <map>
#include <optional>
#include <vector>

namespace CivSim {

// Movement points to enter Coord, from the terrain table.
// nullopt when Coord is off the map, its terrain is unknown, or the terrain is impassable.
// Does not consider units.
CIVSIM_API std::optional<int32_t> TileMoveCost(const RuleTables& Rules, const HexMap& Map, HexCoord Coord);

// Fewest movement points spent to get from the mover's tile to every tile the mover can pass
// through this turn. The mover's own tile maps to 0. A mover with any points left may enter an
// adjacent tile however much it costs, so a value never exceeds MovementRemaining.
// Unit types that ignore terrain cost pay 1 for every tile they may enter.
// Enemy-occupied tiles are never entered. Friendly-occupied tiles can be passed through.
// Returns an empty map when MoverId is unknown.
CIVSIM_API std::map<HexCoord, int32_t> ComputeMovementCosts(const RuleTables& Rules, const GameState& State, UnitId MoverId);

// Tiles where the mover can end its movement: in ComputeMovementCosts and not occupied by any other unit.
// Sorted by HexCoord ordering.
CIVSIM_API std::vector<HexCoord> ReachableTiles(const RuleTables& Rules, const GameState& State, UnitId MoverId);

// Moves the unit to Destination along its cheapest path and spends that cost.
// Returns false and changes nothing when the unit is unknown, Destination equals its
// current tile, or Destination is not a reachable tile.
CIVSIM_API bool TryMoveUnit(const RuleTables& Rules, GameState& State, UnitId MoverId, HexCoord Destination);

} // namespace CivSim
