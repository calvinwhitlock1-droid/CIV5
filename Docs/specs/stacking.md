# Stacking and passing through

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Public/CivSim/Units.h` (`CanEndOn`, `IsEnemyTile`)
**Data:** `unit_types.csv` (`combat`)
**Tests:** `TerrainMovementTests.cpp` (`Stacking_*`), `MovementTests.cpp`

## Rules

1. One military and one civilian unit of the same player may share a tile.
2. A unit may pass through friendly units but may not end a move on a friendly unit of its own class.
3. A tile with another player's unit or city is never entered. Attacking and capturing are not modelled.

## Data

| Occupant | Mover | May pass | May stop |
| --- | --- | --- | --- |
| friendly military | military | yes | no |
| friendly military | civilian | yes | yes |
| any enemy | any | no | no |

## Tests

- `Stacking_OneMilitaryAndOneCivilianShareATile`
- `Movement_Costs_FriendlyUnitIsPassableButCannotBeEndedOn`
- `Movement_Costs_EnemyUnitBlocksPassage`

## Open questions (check by play)

- Whether passing through a friendly unit needs movement left beyond the occupied tile.
