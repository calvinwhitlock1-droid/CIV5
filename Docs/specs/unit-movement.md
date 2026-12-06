# Unit movement

**Source:** data the contributor owns: the manual and the gameplay configuration files (latest expansion ruleset) of an installed copy. Described here in our own words.
**Code:** `Source/CivSim/Public/CivSim/Units.h`, `Source/CivSim/Private/Units.cpp`, `Source/CivSim/Public/CivSim/Movement.h` (`TryMoveUnit`)
**Data:** `Source/CivSim/Data/unit_types.csv`
**Tests:** `Source/CivSim/Tests/TurnLoopTests.cpp` (`Units_*`), `Source/CivSim/Tests/MovementTests.cpp` (`Movement_TryMoveUnit_*`), `Source/CivSim/Tests/TableTests.cpp` (`Tables_ParseUnitTypes_*`)

## Scope

Unit types and their movement allowance; spawning a unit; moving a unit along its cheapest path.

## Rules

1. A unit has an `Id`, an `Owner` (player id), a `Type` (key into the unit table), a `Position`, and `MovementRemaining` (MP left this turn).
2. A newly spawned unit has full movement: its type's `max_movement`, or the embarked allowance on water ([embarking.md](embarking.md)). Movement is stored in sixtieths of a point.
3. **Spawning fails** (no unit is created) when: the type is unknown; the owner is not a player; the player's units cannot be on the tile; or the unit could not stop there ([stacking.md](stacking.md)).
4. **Moving** a unit to a destination:
   - succeeds only if the destination is a reachable tile for that unit ([reachable-tiles.md](reachable-tiles.md));
   - moves the unit to the destination;
   - reduces `MovementRemaining` by the cost of the cheapest path.
5. Moving fails (state unchanged) when: the unit is unknown; the destination equals the unit's current tile; or the destination is not reachable.
6. A unit with `MovementRemaining` 0 can only "move" to its own tile, which is rejected by rule 5, so it cannot move.
7. A unit type may ignore terrain cost: it pays 1 for every tile it may enter. Impassable tiles stay impassable.

## Data table: `unit_types.csv`

| name | max_movement | ignores_terrain_cost | combat | cost | min_city_size | food_builds | founds_city |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Warrior | 2 | 0 | 1 | 40 | 0 | 0 | 0 |
| Scout | 2 | 1 | 1 | 25 | 0 | 0 | 0 |
| Settler | 2 | 0 | 0 | 106 | 2 | 1 | 1 |
| Worker | 2 | 0 | 0 | 70 | 0 | 0 | 0 |

The `combat_strength` and `max_health` columns are described in [combat.md](combat.md).

The `sight` column is described in [visibility.md](visibility.md).

## Table format

- The header must match the columns above.
- Lines starting with `#` and blank lines are ignored. Names must be unique.
- Flags must be 0 or 1; other numbers must not be negative. Any violation fails the load with a line number.

## Worked example

Warrior at `(4, 4)` on open grassland (budget 2):

| Destination | Cost | Result | MovementRemaining after |
| --- | --- | --- | --- |
| (6, 4) | 2 | moves | 0 |
| (7, 4) | 3 (distance 3) | fails, unchanged | 2 |
| (4, 4) | 0 | fails (own tile) | 2 |

Test unit with budget 3 at `(4, 4)` with `Hills` at `(5,4)`, moving to `(6, 3)`: the cheapest path costs 2 via `(5,3)`, so the move succeeds and leaves 1 MP.

## Tests

- `Units_SpawnUnit_GivesFullMovementAndRejectsBadInput`
- `Movement_TryMoveUnit_SpendsCostAndMoves`
- `Movement_TryMoveUnit_UsesCheapestPath`
- `Movement_TryMoveUnit_UnreachableLeavesStateUnchanged`
- `Movement_TryMoveUnit_RejectsSelfEnemyTileAndUnknownUnit`
- `Tables_ParseUnitTypes_ReadsMaxMovement`

## Open questions

- Evidence: manual unit entries and movement section, and the unit and promotion settings files.
- Not modelled: all other unit types and promotions.
