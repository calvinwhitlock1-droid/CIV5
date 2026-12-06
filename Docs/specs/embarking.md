# Embarking

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Private/Movement.cpp`, `Units.cpp` (`CanEnterTile`, `FullMovement`)
**Data:** `terrain_costs.csv` (`water`), `rules.csv` (`embarked_movement`)
**Tests:** `TerrainMovementTests.cpp` (`Embarking_*`)

## Rules

1. Land units cannot enter water until their player can embark; that opens shallow water.
2. A second ability opens deep water.
3. A unit standing on water is embarked. Its allowance at the start of a turn is `embarked_movement`.
4. A step from land to water or from water to land uses all remaining movement (*assumed*).
5. Abilities are flags on the player; the technology tree is not modelled.

## Data

| Rule | Value |
| --- | --- |
| embarked_movement | 2 |

## Tests

- `Embarking_NeedsTheAbilityAndUsesAllMovement`
- `Embarking_EmbarkedUnitsExertNoZoneOfControl`

## Open questions (check by play)

- The real cost of embarking and disembarking.
- Naval units, and attacks on embarked units, are not modelled.
