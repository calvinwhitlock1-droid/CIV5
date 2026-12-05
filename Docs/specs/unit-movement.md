# Unit movement

**Source:** specification written for this project. Not derived from any game's code or behavior.
**Code:** `Source/CivSim/Public/CivSim/Units.h`, `Source/CivSim/Private/Units.cpp`, `Source/CivSim/Public/CivSim/Movement.h` (`TryMoveUnit`)
**Data:** `Source/CivSim/Data/unit_types.csv`
**Tests:** `Source/CivSim/Tests/TurnLoopTests.cpp` (`Units_*`), `Source/CivSim/Tests/MovementTests.cpp` (`Movement_TryMoveUnit_*`), `Source/CivSim/Tests/TableTests.cpp` (`Tables_ParseUnitTypes_*`)

## Scope

Unit types and their movement allowance; spawning a unit; moving a unit along its cheapest path.

## Rules

1. A unit has an `Id`, an `Owner` (player id), a `Type` (key into the unit table), a `Position`, and `MovementRemaining` (MP left this turn).
2. A newly spawned unit has `MovementRemaining` equal to its type's `max_movement`.
3. **Spawning fails** (no unit is created) when: the type is unknown; the owner is not a player; the tile is off the map; or the tile is occupied.
4. **Moving** a unit to a destination:
   - succeeds only if the destination is a reachable tile for that unit ([reachable-tiles.md](reachable-tiles.md));
   - moves the unit to the destination;
   - reduces `MovementRemaining` by the cost of the cheapest path.
5. Moving fails (state unchanged) when: the unit is unknown; the destination equals the unit's current tile; or the destination is not reachable.
6. A unit with `MovementRemaining` 0 can only "move" to its own tile, which is rejected by rule 5, so it cannot move.

## Data table: `unit_types.csv`

| name | max_movement | Notes |
| --- | --- | --- |
| Warrior | 2 | |
| Scout | 3 | |
| Settler | 2 | |

## Table format

- Header must be exactly `name,max_movement`.
- Lines starting with `#` and blank lines are ignored.
- Names must be unique. `max_movement` must be an integer >= 0.
- Any violation fails the load with a line number.

## Worked example

Warrior at `(4, 4)` on open grassland (budget 2):

| Destination | Cost | Result | MovementRemaining after |
| --- | --- | --- | --- |
| (6, 4) | 2 | moves | 0 |
| (7, 4) | 3 (distance 3) | fails, unchanged | 2 |
| (4, 4) | 0 | fails (own tile) | 2 |

Scout at `(0, 0)` with `Hills` at `(1,0)` (budget 3), moving to `(2, -1)`: cheapest path costs 2 via `(1,-1)`, so the move succeeds and leaves 1 MP.

## Tests

- `Units_SpawnUnit_GivesFullMovementAndRejectsBadInput`
- `Movement_TryMoveUnit_SpendsCostAndMoves`
- `Movement_TryMoveUnit_UsesCheapestPath`
- `Movement_TryMoveUnit_UnreachableLeavesStateUnchanged`
- `Movement_TryMoveUnit_RejectsSelfEnemyTileAndUnknownUnit`
- `Tables_ParseUnitTypes_ReadsMaxMovement`

## Open questions

- Evidence source: none yet. The values here are placeholders chosen for the slice, not observed or user-owned data. Replace them with evidence before treating the rule as final.
