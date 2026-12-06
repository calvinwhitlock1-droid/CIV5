# Hex coordinates

**Source:** specification written for this project. Not derived from any game's code or behavior.
**Code:** `Source/CivSim/Public/CivSim/Hex.h`, `Source/CivSim/Private/Hex.cpp`
**Tests:** `Source/CivSim/Tests/HexTests.cpp`

## Scope

Tiles are addressed by axial coordinates `(Q, R)`. The grid is flat-topped: the
six neighbours of a tile are the six directions below.

## Rules

1. A coordinate is a pair of integers `(Q, R)`. Any integer pair is a valid coordinate; whether it is on the map is decided by the map (see [tile-and-map.md](tile-and-map.md)).
2. Distance between `A` and `B` is the number of neighbour steps on the shortest path. With `Dq = Bq - Aq`, `Dr = Br - Ar`, `Ds = -Dq - Dr`:
   `distance = (|Dq| + |Dr| + |Ds|) / 2` (integer division).
3. The neighbours of `(Q, R)` are returned in the fixed order below.
4. Distance to self is 0; distance is symmetric.

## Data table: neighbour offsets

Order matters: `HexNeighbors` returns these in this order.

| Index | dQ | dR | Direction |
| --- | --- | --- | --- |
| 0 | +1 | 0 | east |
| 1 | +1 | -1 | north-east |
| 2 | 0 | -1 | north-west |
| 3 | -1 | 0 | west |
| 4 | -1 | +1 | south-west |
| 5 | 0 | +1 | south-east |

## Worked examples

| A | B | Distance |
| --- | --- | --- |
| (0, 0) | (1, 0) | 1 |
| (0, 0) | (2, -1) | 2 |
| (0, 0) | (3, -3) | 3 |
| (-2, 1) | (2, -1) | 4 |
| (1, 1) | (-1, -1) | 4 |

## Tests

- `Hex_Distance_IsZeroToSelf`
- `Hex_Distance_IsSymmetric`
- `Hex_Distance_MatchesKnownPairs`
- `Hex_Neighbors_AreSixDistinctTilesAtDistanceOne`
- `Hex_Neighbors_UseDocumentedOrder`

## Open questions

- Evidence source: none yet. The values here are placeholders chosen for the slice, not observed or user-owned data. Replace them with evidence before treating the rule as final.
