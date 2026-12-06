# Computer players

**Source:** this project's own design. Not taken from the original game.
**Code:** `Source/CivSim/Public/CivSim/Ai.h`, `Source/CivSim/Private/Ai.cpp`; running them in `Source/CivView/Private/CivViewBoardAi.cpp`
**Data:** every tuning value is a field of `AiSettings`
**Tests:** `Source/CivSim/Tests/AiTests.cpp`

## Rules

1. A computer acts only on its own turn, through the same move, attack, production and founding calls as a human. A refused action is skipped.
2. Every decision is made from `MakePlayerView`: own units and cities, others' only on tiles in sight, no terrain on unseen tiles.
3. Cities first, each choosing its build:
   1. a Settler, when [Settlers](#settlers) says so;
   2. else Warriors, when it has fewer than 2 within 3 steps, is idle, or was building a Settler;
   3. else it keeps its build.
4. Then settlers (see below), then each military unit, in order of id:
   1. attacks the weakest adjacent enemy (health, then strength, then id);
   2. else heads for the nearest visible enemy city it knows a land path to, and holds beside it;
   3. else heads for the nearest visible enemy unit;
   4. else heads for a random explored land tile it can reach.
5. The same seed, game and turn give the same decisions, unless the time cap cuts a turn short.
6. A turn stops after `MaxActionsPerTurn` (48) attempted actions or `TimeBudgetMs` (20), checked between decisions.

## Settlers

A city starts or goes on with a Settler when all of these hold:

- it has the size the Settler needs (2);
- no enemy military unit is in sight within 3 steps (once under way, this stops it only if no Warrior is nearby and less than `KeepSettlerPercent` (50) of its cost is stored);
- the player has fewer than `MaxSettlers` (1) settlers alive or being built elsewhere, and fewer than `WantedCities` (4) cities and such settlers together;
- it knows a site within `SettleSearchSteps` (8) of the city;
- to start one: at least `SettlerEscortUnits` (1) Warrior is nearby, and at most `MaxDiscardedProduction` (4) stored production would be lost. One under way is not dropped just because the Warriors leave.

A **known site** is explored land where founding would be allowed as far as the view shows, with no other player's territory within 1 step (`min_city_range - initial_city_radius`). A city too close but out of sight is given away by that territory.

A site's **value** adds, for each unowned known tile within `SiteScoreRadius` (2), 3 x food + 2 x production + gold. Its **score** is the value less `SiteStepPenalty` (6) per step to it.

Each settler takes the best-scoring site within 8 steps. It founds where it stands if that is the best, or is a known site worth at least `SettleNowPercent` (90) of the best one's value; otherwise it walks there. With no known site it walks to the edge of the explored land furthest from its own cities. The game state holds no settler plans: the choice is made again at every step.

## Tests

- `Ai_CityBuildsOneSettlerWhenLargeAndGuarded`
- `Ai_OnlyAnUndefendedCityDropsAnEarlySettlerForAnEnemy`
- `Ai_SettlerFoundsWhereItStandsWhenTheLandIsEven`
- `Ai_SettlerWalksOutOfRangeOfItsCityAndFounds`
- `Ai_HiddenCitiesDoNotChangeWhereItSettles`
- `Ai_BuildsSettlersAndFoundsMoreCities`

## On the board

`PlayerCount` (1 to 64) and `HumanPlayers` set who plays; `-CivPlayers=` and `-CivHumans=1,2` override them. In games with other than two players, computer cities start with no build and choose their own. `SimulateRounds` plays many rounds at once, with humans passing, and logs turn order, ownership and sight checks, timings and memory.

## Open questions

- Cities cannot be attacked or captured, so units that reach one wait there.
- Settlers are not escorted and do not flee. Units cannot yet attack civilians.
- Not modelled: workers, defence, retreating, remembering enemies out of sight.
