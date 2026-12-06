# Terrain movement cost

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Public/CivSim/Movement.h` (`TileMoveCost`)
**Data:** `Source/CivSim/Data/terrain_costs.csv`, `features.csv`
**Tests:** `MovementTests.cpp` (`Movement_TileMoveCost_*`), `TerrainMovementTests.cpp` (`Features_*`), `TableTests.cpp`

## Rules

1. A tile has a terrain and may have one feature.
2. With no feature, entering costs the terrain's `move_cost`.
3. With a feature, entering costs the feature's `move_cost`, plus whatever the terrain costs above 1 (*assumed*: the settings files list the extra cost of hills separately, which suggests it adds).
4. A tile is impassable when its terrain or its feature is impassable, when either name is unknown, or when it is off the map.
5. Rivers, roads, embarking and zones of control change the cost of a particular step: see [rivers-and-roads.md](rivers-and-roads.md), [embarking.md](embarking.md), [zone-of-control.md](zone-of-control.md).

## Data

| Terrain | Cost | Passable | | Feature | Cost | Passable |
| --- | --- | --- | --- | --- | --- | --- |
| Grassland, Plains, Desert, Tundra, Snow | 1 | yes | | Forest | 2 | yes |
| Hills | 2 | yes | | Jungle | 2 | yes |
| Mountain | - | no | | Marsh | 3 | yes |
| Coast, Ocean | 1 | embarked only | | Ice | - | no |

## Tests

- `Movement_TileMoveCost_ReturnsTerrainCost`
- `Movement_TileMoveCost_ImpassableOffMapOrUnknownIsNullopt`
- `Features_CostReplacesFlatTerrainAndAddsOnRoughTerrain`
- `Tables_ParseTerrain_*`
- `Tables_LoadShippedData_ParsesAndContainsExpectedRows`

## Open questions (check by play)

- The cost of a forested or jungled hill (this project: 3).
- Not modelled: fallout, natural wonders, lakes, improvements.
