# Zone of control

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Private/Movement.cpp`
**Data:** `unit_types.csv` (`combat`)
**Tests:** `TerrainMovementTests.cpp` (`ZoneOfControl_*`, `Embarking_EmbarkedUnitsExertNoZoneOfControl`)

## Rules

1. A military unit controls the six tiles around it against other players.
2. A step from one tile controlled by an enemy unit to another tile controlled by the same unit uses all remaining movement.
3. Steps into or out of the zone cost the normal amount. A cheaper route that avoids the second controlled tile is used when one exists.
4. Civilian units and units on water exert no zone (water: *assumed*, since the manual calls embarked units unable to fight).

## Data

| Mover at (4,4), enemy Warrior at (5,3) | Result |
| --- | --- |
| step to (5,4) | uses everything |
| step to (3,4) | 1 point |

## Tests

- `ZoneOfControl_MovingBetweenTwoTilesNextToAnEnemyUsesAllMovement`
- `ZoneOfControl_CiviliansExertNone`

## Open questions (check by play)

- Whether moving between the zones of two different enemy units also stops a unit.
- Whether enemy cities exert a zone (this project: they do not).
