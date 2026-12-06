# Cities

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Public/CivSim/Cities.h`, `Source/CivSim/Private/Cities.cpp`
**Data:** `terrain_costs.csv`, `features.csv`, `unit_types.csv`, `buildings.csv`, `rules.csv`
**Tests:** `CityTests.cpp` (`Yields_*`, `Cities_*`)

## Founding

1. A settler with movement left founds a city on its tile and is consumed.
2. Not on water, not on a city, not inside another player's territory, and not within `min_city_range` (2) steps of any city, so two cities are at least 3 tiles apart. 2 is a project choice; the settings files say 3.
3. The city starts with `initial_population` (1) and owns its tile and the unowned tiles within `initial_city_radius` (1, *assumed*).
4. A player's first city receives the capital-only buildings.

Founding as a player's action (`TryFoundCity`, used by humans and computers) is also refused when it is not the settler's owner's turn. A refused founding changes nothing.

## Yields

5. A tile yields its terrain's food, production and gold. A feature either replaces them or adds to them (`replaces_yields`). A river adds gold. No yield is below 0.
6. The city tile yields at least `center_min_food` (2) and `center_min_production` (1). Every city also adds `city_flat_food` (1, a project choice) to its food.
7. Each citizen works one tile within `city_work_radius` (3) that the player owns; no tile is worked twice. A citizen without a tile gives `unemployed_production` (1).
8. Which tiles citizens pick is this project's own policy: highest 3 x food + 2 x production + gold, skipping tiles no better than staying unemployed. Earlier cities choose first.
9. Buildings add their yields.

## Turn

A city takes its turn when its owner's turn starts: gold, then culture ([borders.md](borders.md)), then food, then production. This order is *assumed*.

10. Each citizen eats `food_per_population` (2). The rest goes into the food store.
11. When the store reaches the threshold the city gains a citizen and the store empties. When it would go below 0 the city loses a citizen (never the last) and the store is 0.
12. Threshold for population p: `growth_base + growth_multiplier x (p-1) + (p-1) ^ 1.5`, rounded down. The three numbers come from the settings files; how they combine is *assumed*.
13. Each turn a city adds production to its chosen item: the flat `city_flat_production` (2, a project placeholder), or, when that is 0, its production yield. At the item's cost the item is made and the excess is kept.
    - A unit appears on the city tile, or else on the first free adjacent land tile (neighbour order). With no free tile the city holds the finished unit and adds nothing more until it can place it.
    - After a unit the city goes on building the same unit. After a building it builds nothing.
14. A building can be built once per city. Capital-only buildings cannot be built.
15. A settler needs a city of size 2 (a city grows to it by rules 10 to 12). With production from yields, surplus food counts as production while it is built and the city does not grow.
16. Changing the item discards stored production (*assumed*: the manual says it is kept for a while and decays).

## Data

| Item | Cost | Effect |
| --- | --- | --- |
| Warrior / Scout / Worker / Settler | 40 / 25 / 70 / 106 | units; the settler cost is from the manual |
| Palace | - | capital only: 3 production, 3 gold, 1 culture |
| Monument | 40 | 2 culture |

| Population | Growth threshold | A new city on grassland grows on its own turn |
| --- | --- | --- |
| 1 | 15 | 5 |
| 2 | 24 | 13 |
| 3 | 33 | 24 |

## Tests

- `Yields_FollowTerrainFeatureAndRiver`
- `Cities_FoundingConsumesTheSettlerAndClaimsSevenTiles`
- `Cities_FoundingRejectsBadPlacesAndUnits`
- `Cities_FoundingAsAnActionNeedsTheOwnersTurn`
- `Cities_GrowthThresholdRisesWithSize`
- `Cities_GrowWhenTheFoodStoreFillsAndEmptyIt`
- `Cities_ANewCityGrowsOnTheExpectedTurnsAndSaysSo`
- `Cities_StarveWithoutFood`
- `Cities_BuildAMonument`
- `Cities_SettlersUseSurplusFoodAndStopGrowth`
- `Cities_AddTheFlatAmountEachOwnTurnAndRepeatTheUnit`
- `Cities_CarryExtraProductionOver`
- `Cities_PlaceAUnitBesideAFullCityTile`
- `Cities_HoldAFinishedUnitWhileBlocked`
- `Cities_TwoCitiesNeverWorkTheSameTile`

## On the board

City labels show the population and the build. Each growth is logged with `[Growth]` and the player id.

A selected settler founds with **F** or the "Found city" button (`FoundCity`); the new city starts on the first of `BuildChoices`. **B** steps through `BuildChoices` (Warrior, Settler, nothing), skipping what the city cannot build. Clicking a tile again steps through the player's units on it.

## Open questions (check by play)

- With the flat production of 2 a settler takes 53 turns.
- A founding refused for a city out of sight tells the player something is near.
- Whether building or finishing a settler costs population (this project: no).

- Minimum distance between cities, starting territory, growth threshold and turn order, all marked above.
- Whether founding removes a forest or other feature (this project: it stays).
- Not modelled: improvements, resources, science, happiness, maintenance, specialists, wonders, buying units, production decay.
