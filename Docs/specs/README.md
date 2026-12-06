# CivSim Rules (vertical slice)

Engine-independent rules for the hex map, unit movement, cities, territory and the turn loop.
Code lives in `Source/CivSim/`. Each spec below states the rule, its data
table, and the tests that check it.

## Source of these rules

Movement, city and border rules and numbers are described in our own words from data the
contributor owns: the manual and gameplay configuration files of an installed
copy (see [the clean-room policy](../README.md)). No original files, text or
identifiers are copied, and nothing comes from disassembly or decompilation.
Each spec states its source. Hex geometry and the map layout are this
project's own. Numbers live only in the CSV tables under `Source/CivSim/Data/`.

## Specs

| Spec | Covers | Data table |
| --- | --- | --- |
| [hex-coordinates.md](hex-coordinates.md) | Axial coordinates, distance, neighbours | none (fixed geometry) |
| [tile-and-map.md](tile-and-map.md) | Tile, rectangular map, bounds | map size is a constructor argument |
| [terrain-move-cost.md](terrain-move-cost.md) | Cost to enter a tile, features | `terrain_costs.csv`, `features.csv` |
| [reachable-tiles.md](reachable-tiles.md) | Cheapest-cost search, reachable set | uses terrain and unit tables |
| [rivers-and-roads.md](rivers-and-roads.md) | River crossing, road discount, bridges | `rules.csv` |
| [zone-of-control.md](zone-of-control.md) | Moving next to enemy military units | `unit_types.csv` |
| [stacking.md](stacking.md) | Sharing and passing through tiles | `unit_types.csv` |
| [embarking.md](embarking.md) | Land units on water | `terrain_costs.csv`, `rules.csv` |
| [unit-movement.md](unit-movement.md) | Unit type table, spawning, moving a unit | `unit_types.csv` |
| [combat.md](combat.md) | Melee attacks and health | `unit_types.csv`, `rules.csv` |
| [visibility.md](visibility.md) | Fog of war | `unit_types.csv`, `rules.csv` |
| [ai.md](ai.md) | Computer players | `AiSettings` in `Ai.h` |
| [city.md](city.md) | Founding, yields, citizens, growth, production | `buildings.csv`, `rules.csv` and others |
| [borders.md](borders.md) | Culture expansion and buying tiles | `rules.csv` |
| [end-turn.md](end-turn.md) | Turn counter, active player, turn start | uses unit table |

## Running the tests

The tests are plain C++17 with no Unreal headers and do not need the editor.
Requires CMake 3.20+ (for `ctest --test-dir`) and a C++17 compiler.

```powershell
cmake -S Source/CivSim -B Saved/CivSimTests
cmake --build Saved/CivSimTests --config Release
ctest --test-dir Saved/CivSimTests -C Release --output-on-failure
```

`Saved/` is git-ignored, so build output stays out of commits.
