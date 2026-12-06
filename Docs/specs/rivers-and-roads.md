# Rivers and roads

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Public/CivSim/Map.h` (`SetRiver`, `HasRiverBetween`, `SetRoad`), `Source/CivSim/Private/Movement.cpp`
**Data:** `rules.csv` (`road_move_cost`, `road_move_cost_fast`, `river_gold`)
**Tests:** `TerrainMovementTests.cpp` (`Rivers_*`, `Roads_*`)

## Rules

1. A river runs along the side between two tiles, not through a tile. Both tiles record it.
2. A step across a river uses all the mover's remaining movement.
3. A road is a property of a tile. A step from a road tile to a road tile costs `road_move_cost` (30 sixtieths, half a point), whatever the terrain.
4. The road price does not apply when the destination is in another player's territory (*assumed*: war and open borders are not modelled, so every other player's land counts as unfriendly).
5. A player with bridge building crosses a river along a road at the road price. Without it the river rule applies even on a road.
6. A player with faster roads pays `road_move_cost_fast` (20 sixtieths).
7. A tile with a river on any side gets `river_gold` extra gold ([city.md](city.md)).

Movement is counted in sixtieths of a point so that road steps stay whole numbers.

## Data

| Rule | Value |
| --- | --- |
| road_move_cost | 30 |
| road_move_cost_fast | 20 |
| river_gold | 1 |

## Tests

- `Rivers_AreSharedByBothTiles`
- `Rivers_CrossingUsesAllMovement`
- `Roads_CostHalfAPointAndNeedRoadAtBothEnds`
- `Roads_NoDiscountInAnotherPlayersTerritory`
- `Roads_CarryOverRiversOnlyWithBridges`

## Open questions (check by play)

- Whether units that ignore terrain cost also ignore rivers (this project: they do not).
- The settings files give a second road figure used for fast units; only the per-step cost is modelled.
- Railroads, road building and road upkeep are not modelled.
