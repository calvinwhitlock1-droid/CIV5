# Territory: culture and buying tiles

**Source:** the manual and gameplay configuration files (latest expansion ruleset) of an installed copy the contributor owns, described in our own words. Rows marked *assumed* are not stated by either and are this project's guess.
**Code:** `Source/CivSim/Private/Cities.cpp` (`NextCultureTile`, `CultureTileCost`, `BuyTile`)
**Data:** `rules.csv`
**Tests:** `CityTests.cpp` (`Borders_*`)

## Rules

1. Every owned tile belongs to one city.
2. Culture accumulates in the city. When it reaches the next tile's cost the city claims one tile and keeps the excess. At most one tile a turn.
3. Cost after n tiles gained by culture: `15 + (10 x n) ^ 1.1`, rounded down to a multiple of 5. The numbers are from the settings files; how they combine is *assumed*.
4. Candidates are unowned tiles touching the city's territory within `max_acquire_distance` (5).
5. The lowest score is claimed: terrain and feature influence cost x 100, plus distance x 100, plus 25 for water, minus the tile's yields. The weights are from the settings files; the formula is *assumed* and simpler than the real one.
6. A tile touching the territory within `max_buy_distance` (3) can be bought with gold. Cost: 50, plus 5 for each tile this city already bought (*assumed* combination; the real price probably also depends on distance).

## Data

| Tiles already gained | Culture cost | Tiles already bought | Gold cost |
| --- | --- | --- | --- |
| 0 | 15 | 0 | 50 |
| 1 | 25 | 1 | 55 |
| 2 | 40 | | |

## Tests

- `Borders_CostsRise`
- `Borders_CultureClaimsATile`
- `Borders_BuyingATileSpendsGold`

## Open questions (check by play)

- Both price formulas and the tile choice: compare with the prices and highlighted tiles shown on the city screen.
- Resources and natural wonders, which should pull tiles in earlier, are not modelled.
