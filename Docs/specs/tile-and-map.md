# Tile and map

**Source:** specification written for this project. Not derived from any game's code or behavior.
**Code:** `Source/CivSim/Public/CivSim/Map.h`, `Source/CivSim/Private/Map.cpp`
**Tests:** `Source/CivSim/Tests/MovementTests.cpp` (`Map_*`)

## Scope

A tile holds its terrain name, an optional feature name, which of its six sides carry a river, whether it has a road, and which city owns it. Names are keys into the tables in [terrain-move-cost.md](terrain-move-cost.md). The map is a rectangle of tiles.

## Rules

1. A map has a width `W` and height `H`, both at least 0. Every tile starts with the same default terrain.
2. A coordinate `(Q, R)` is on the map when `0 <= Q < W` and `0 <= R < H`.
3. Looking up a tile off the map returns nothing. Setting the terrain of a tile off the map changes nothing and returns false.
4. Tiles are independent: changing one tile's terrain changes no other tile.

## Data table: map dimensions

Map size is supplied when the map is created (not a rule constant). The slice uses the sizes below for its test maps.

| Use | Width | Height |
| --- | --- | --- |
| Movement tests | 8 | 8 |
| Bounds test | 3 | 2 |

## Tests

- `Map_Contains_CoversOnlyTheRectangle`
- `Map_SetTerrain_ChangesOnlyInBoundsTiles`

## Open questions

- Evidence source: none yet. The values here are placeholders chosen for the slice, not observed or user-owned data. Replace them with evidence before treating the rule as final.
