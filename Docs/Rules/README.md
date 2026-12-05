# CivSim Rules (vertical slice)

Engine-independent rules for the hex map, unit movement, and the turn loop.
Code lives in `Source/CivSim/`. Each spec below states the rule, its data
table, and the tests that check it.

## Source of these rules

Every rule here is a specification written for this project. Nothing is copied
from any game's code, data files, or observed behavior. Balance numbers are
placeholder values chosen for the slice and live only in the CSV tables under
`Source/CivSim/Data/`.

## Specs

| Spec | Covers | Data table |
| --- | --- | --- |
| [hex-coordinates.md](hex-coordinates.md) | Axial coordinates, distance, neighbours | none (fixed geometry) |
| [tile-and-map.md](tile-and-map.md) | Tile, rectangular map, bounds | map size is a constructor argument |
| [terrain-move-cost.md](terrain-move-cost.md) | Cost to enter a tile | `terrain_costs.csv` |
| [reachable-tiles.md](reachable-tiles.md) | Cheapest-cost search, blocking, reachable set | uses terrain and unit tables |
| [unit-movement.md](unit-movement.md) | Unit type table, spawning, moving a unit | `unit_types.csv` |
| [end-turn.md](end-turn.md) | Turn counter, active player, movement reset | uses unit table |

## Running the tests

The tests are plain C++17 with no Unreal headers and do not need the editor.
Requires CMake 3.20+ (for `ctest --test-dir`) and a C++17 compiler.

```powershell
cmake -S Source/CivSim -B Saved/CivSimTests
cmake --build Saved/CivSimTests --config Release
ctest --test-dir Saved/CivSimTests -C Release --output-on-failure
```

`Saved/` is git-ignored, so build output stays out of commits.
