# End turn

**Source:** movement refresh per turn follows the manual of an installed copy the contributor owns. The turn order structure is this project's own simplification.
**Code:** `Source/CivSim/Public/CivSim/TurnLoop.h`, `Source/CivSim/Private/TurnLoop.cpp`
**Data:** uses `unit_types.csv` ([unit-movement.md](unit-movement.md))
**Tests:** `Source/CivSim/Tests/TurnLoopTests.cpp` (`EndTurn_*`)

## Players

Up to 64 players. A player is human or computer, and alive or dead. Dead players get no turns, and the turn number rises each time the order passes the end of the list. A player dies on losing their last unit while holding no city.

## Scope

Ending the active player's turn: rotating the active player, advancing the turn counter when a round completes, and restoring movement for the player who starts next.

## Rules

1. `Turn` starts at 1. The active player starts at `Players[0]`.
2. Ending a turn makes the next living player in `Players` order active.
3. When the order passes the end of `Players`, a round has completed and `Turn` increases by 1.
4. Units owned by the newly active player get full movement (the embarked allowance on water). Then each of that player's cities takes its turn ([city.md](city.md)).
5. Units of the player whose turn just ended keep their current `MovementRemaining`. They are restored when their own turn next starts.
6. **Fails and changes nothing** when: there are no living players or more than 64 players; the active index is out of range; a unit of the newly active player has a type not in the unit table; or one of their cities is building an unknown item.

## Data table: worked example (two players, Alice = 1, Bob = 2)

Starting state: Alice's Warrior MP 0, Bob's Scout MP 0, `Turn` 1, active Alice.

| Action | Active | Turn | Alice's Warrior MP | Bob's Scout MP |
| --- | --- | --- | --- | --- |
| Start | Alice | 1 | 0 | 0 |
| EndTurn | Bob | 1 | 0 | 3 (restored) |
| EndTurn | Alice | 2 | 2 (restored) | 3 |

## Tests

- `EndTurn_AdvancesActivePlayerAndKeepsTurnUntilWrap`
- `EndTurn_WrapAroundIncrementsTurnCounter`
- `EndTurn_ResetsMovementOnlyForNewlyActivePlayer`
- `EndTurn_MoveThenFullRoundRestoresMovement`
- `EndTurn_NoPlayersFailsWithoutChangingState`
- `EndTurn_UnknownUnitTypeOnNextPlayerFailsWithoutChangingState`

## Open questions

- The order in which players act, and when exactly movement is restored, have not been checked by play.
