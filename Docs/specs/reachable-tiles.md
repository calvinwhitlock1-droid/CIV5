# Reachable tiles and movement cost search

**Source:** movement rules from the manual of an installed copy the contributor owns (data the user owns), described in our own words. The search method is this project's own.
**Code:** `Source/CivSim/Public/CivSim/Movement.h`, `Source/CivSim/Private/Movement.cpp` (`ComputeMovementCosts`, `ReachableTiles`)
**Tests:** `Source/CivSim/Tests/MovementTests.cpp` (`Movement_Costs_*`, `Movement_ReachableTiles_*`)

## Scope

Given a unit and the current game state, find the cheapest total movement cost to every tile the unit can pass through, and the subset it can stop on.

## Rules

1. The unit's budget is its `MovementRemaining`.
2. Moving along a path spends each step's cost: the tile's entry cost ([terrain-move-cost.md](terrain-move-cost.md)) unless [rivers-and-roads.md](rivers-and-roads.md), [embarking.md](embarking.md) or [zone-of-control.md](zone-of-control.md) say otherwise. Costs are kept in sixtieths of a point; the tables below are in points. A unit with at least 1 movement left may enter the next tile whatever it costs; it then spends no more than it had. A unit with 0 left cannot go further. The cost to reach a tile is the least spent over all paths.
3. The unit's own starting tile has cost 0.
4. A tile is in the cost map when some path reaches it under rule 2. No cost exceeds the budget.
5. **Blocking:** a tile with another player's unit or city is never entered, so no path passes through it.
6. **Passing through:** friendly units can be passed through.
7. **Stopping:** a tile is reachable when it is in the cost map and the unit may end a move there ([stacking.md](stacking.md)).
8. The mover's own tile is never blocked by itself.
9. An unknown mover id yields no costs and no tiles.

## Data table: worked examples

Open grassland (every tile costs 1). Budget and expected result, origin at `(4, 4)`:

| Mover | Budget | Tiles in cost map | Notes |
| --- | --- | --- | --- |
| Warrior | 2 | 19 | origin + 6 at cost 1 + 12 at cost 2 |
| Warrior | 0 | 1 | origin only |

Budget 2, with the enemy Settler on `(5, 4)` (east neighbour):

| Tiles in cost map | Reachable tiles | Why |
| --- | --- | --- |
| 17 | 17 | enemy tile (5,4) not entered; (6,4) is only 2 steps away via (5,4), so lost |

Single-obstacle cases (origin `(4, 4)`, centred so all neighbours are on the map):

| Terrain / unit at | Mover | Result |
| --- | --- | --- |
| Mountain at (5,4) | Warrior, budget 2 | (5,4) absent; (6,4) absent (three steps around); (5,3) cost 1 |
| Hills at (5,4) | Warrior, budget 2 | (5,4) cost 2; (6,4) absent |
| Hills at (6,3) | Warrior, budget 2 | (6,3) cost 2: entered with 1 left |
| Hills at (4,5) | Warrior, budget 1 | (4,5) cost 1; (4,6) absent |
| Hills (5,4), Forest (6,4) | unit ignoring terrain cost, budget 2 | (5,4) cost 1; (6,4) cost 2 |
| Enemy Warrior at (5,4) | Warrior, budget 2 | (5,4) absent; (5,3) cost 1 |
| Friend Warrior at (5,4) | Scout, budget 3 | (6,4) cost 2 through friend; (5,4) not reachable |

Note: the map is `0 <= Q < W`, `0 <= R < H`, so an origin near `(0, 0)` has off-map neighbours. Tests use a centred origin.

## Tests

- `Movement_Costs_OpenGrassWithinBudgetCoversRadiusTwo`
- `Movement_Costs_MountainBlocksTheWayAroundIt`
- `Movement_Costs_UseTerrainCostsAlongThePath`
- `Movement_Costs_AnyPointsLeftAllowOneMoreTile`
- `Movement_Costs_UnitIgnoringTerrainPaysOnePerTile`
- `Movement_Costs_EnemyUnitBlocksPassage`
- `Movement_Costs_FriendlyUnitIsPassableButCannotBeEndedOn`
- `Movement_ReachableTiles_IncludesStartAndExcludesOccupiedTiles`
- `Movement_ReachableTiles_ZeroMovementOnlyStartTile`
- `Movement_ReachableTiles_UnknownUnitIsEmpty`

## Open questions

- See the open questions in the movement specs linked above. Attacking is not modelled.
