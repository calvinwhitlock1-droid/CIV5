# Melee combat

**Source:** this project's own first combat loop. The damage formula is a deliberately simple placeholder chosen by the project owner, not the original game's. Unit strengths and the health scale of 100 come from the gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns.
**Code:** `Source/CivSim/Public/CivSim/Combat.h`, `Source/CivSim/Private/Combat.cpp`
**Data:** `unit_types.csv` (`combat_strength`, `max_health`), `rules.csv` (`attack_move_cost`, `combat_base_damage`, `combat_min_damage`)
**Tests:** `Source/CivSim/Tests/CombatTests.cpp`

## Rules

1. A military unit with positive strength may attack an enemy unit on an adjacent tile during its own player's turn, if it has any movement left.
2. An attack spends `attack_move_cost` movement points, or all that is left. With the shipped numbers that is one attack a turn.
3. The defender loses `max(combat_min_damage, round(combat_base_damage x attacker strength / defender strength))` health. There is no randomness.
4. The attacker takes no damage and does not change tile.
5. A unit at 0 health is removed.
6. On a tile with a military and a civilian unit, the military unit is attacked.
7. Moving onto an enemy tile is never allowed; only an attack acts on it.
8. Refused, changing nothing: another player's turn; a unit that cannot fight or is on water; a target that is off the map, empty, friendly, not adjacent, civilian or on water; no movement left.
9. A player who loses their last unit while holding no city is out of the game and gets no more turns.

## Data

| Unit | Strength | Health |
| --- | --- | --- |
| Warrior | 8 | 100 |
| Scout | 5 | 100 |
| Settler, Worker | 0 | 100 |

| Attack | Damage | Hits to destroy |
| --- | --- | --- |
| Warrior on Warrior | 30 | 4 |
| Warrior on Scout | 48 | 3 |
| Scout on Warrior | 19 | 6 |

## Tests

- `Combat_DamageFollowsTheStrengthRatio`
- `Combat_AttackDamagesTheDefenderAndSpendsMovement`
- `Combat_UnitAtZeroHealthIsRemoved`
- `Combat_RefusesIllegalAttacksWithoutChanges`
- `Combat_HitsTheMilitaryUnitOfAStack`

## Open questions

- Not modelled: damage to the attacker, terrain, river and hill modifiers, advancing into the tile, capturing civilians, attacking cities, ranged combat, healing, promotions.
- The original game's damage formula and what an attack costs are to be checked by play.
