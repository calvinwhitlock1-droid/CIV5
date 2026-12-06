# Fog of war

**Source:** this project's own first version. The radii were chosen by the project owner; they are not checked against the original game.
**Code:** `Source/CivSim/Public/CivSim/Visibility.h`, `Source/CivSim/Private/Visibility.cpp`; drawing in `Source/CivView/`
**Data:** `unit_types.csv` (`sight`), `rules.csv` (`city_sight_radius`)
**Tests:** `Source/CivSim/Tests/VisibilityTests.cpp`

## Rules

1. For each player a tile is unseen (never in sight), explored (in sight before) or visible (in sight now).
2. A unit sees the tiles within its `sight` steps (2), a city within `city_sight_radius` (3). Nothing blocks sight. The rule is `TilesInSight`.
3. A player's sight is recalculated when their turn starts, after their unit moves, when they found a city and when they lose a unit. A new unit adds its sight at once.
4. A move reveals what is seen from where it ends, not from the tiles passed through.

## On the board

5. The screen shows the view of the player whose turn it is; during the AI's turn it keeps the human's.
6. Unseen tiles are black, explored tiles dimmed, visible tiles normal.
7. Other players' units are drawn only on visible tiles, and cannot be selected or attacked elsewhere. Messages do not say what is on a tile out of sight.
8. Explored tiles show cities, roads and borders as they are now, not as last seen.

## Tests

- `Visibility_ANewUnitSeesItsRadiusForItsOwnerOnly`
- `Visibility_SightStopsAtTheMapEdge`
- `Visibility_MovingLeavesOldTilesExplored`
- `Visibility_FoundingACitySeesThreeSteps`
- `Visibility_IsRecalculatedWhenATurnStarts`
- `Visibility_ADestroyedUnitStopsSeeing`

## Open questions

- Line of sight (hills, mountains, forests), sight along a path, remembering what explored tiles looked like.
- The movement rules know about units out of sight: they still block movement and exert zones of control, and move markers can show this.
