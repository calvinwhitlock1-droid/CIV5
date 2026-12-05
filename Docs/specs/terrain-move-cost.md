# Terrain movement cost

**Source:** specification written for this project. Not derived from any game's code or behavior.
**Code:** `Source/CivSim/Public/CivSim/Movement.h` (`TileMoveCost`), `Source/CivSim/Public/CivSim/Tables.h`
**Data:** `Source/CivSim/Data/terrain_costs.csv`
**Tests:** `Source/CivSim/Tests/MovementTests.cpp` (`Movement_TileMoveCost_*`), `Source/CivSim/Tests/TableTests.cpp` (`Tables_*`)

## Scope

The cost, in movement points (MP), for a unit to enter a tile. Depends only on the tile's terrain. Units are handled in [reachable-tiles.md](reachable-tiles.md).

## Rules

1. Each terrain has `move_cost` (MP, integer, >= 0) and `passable` (1 or 0).
2. Entering a passable tile costs its terrain's `move_cost`.
3. An impassable terrain (`passable = 0`) can never be entered. Its `move_cost` is ignored.
4. A tile off the map, or whose terrain is not in the table, has no entry cost (cannot be entered).
5. The cost is charged when a unit enters the tile, not when it leaves.

## Data table: `terrain_costs.csv`

| name | move_cost | passable | Notes |
| --- | --- | --- | --- |
| Grassland | 1 | 1 | |
| Plains | 1 | 1 | |
| Hills | 2 | 1 | |
| Forest | 2 | 1 | |
| Mountain | 0 | 0 | impassable |
| Ocean | 0 | 0 | impassable |

## Table format

- Header must be exactly `name,move_cost,passable`.
- Lines starting with `#` and blank lines are ignored.
- Names must be unique. Costs must be integers >= 0. `passable` must be 0 or 1.
- Any violation fails the load with a line number.

## Worked examples (from the table above)

| Tile terrain | Entry cost |
| --- | --- |
| Grassland | 1 |
| Hills | 2 |
| Mountain | cannot enter |
| Unknown name | cannot enter |

## Tests

- `Movement_TileMoveCost_ReturnsTerrainCost`
- `Movement_TileMoveCost_ImpassableOffMapOrUnknownIsNullopt`
- `Tables_ParseTerrain_ReadsValues`
- `Tables_ParseTerrain_SkipsCommentsAndBlankLines`
- `Tables_ParseTerrain_RejectsWrongHeader`
- `Tables_ParseTerrain_RejectsDuplicateName`
- `Tables_ParseTerrain_RejectsBadNumbers`
- `Tables_LoadShippedData_ParsesAndContainsExpectedRows`

## Open questions

- Evidence source: none yet. The values here are placeholders chosen for the slice, not observed or user-owned data. Replace them with evidence before treating the rule as final.
