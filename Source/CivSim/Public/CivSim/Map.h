#pragma once

// Rectangular hex map of tiles addressed by axial coordinates.
// Spec: Docs/specs/tile-and-map.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"

#include <cstdint>
#include <string>
#include <vector>

namespace CivSim {

struct CIVSIM_API Tile
{
    std::string Terrain;      // key into RuleTables::Terrain
    std::string Feature = {}; // key into RuleTables::Features; empty for none
    uint8_t RiverEdges = 0;   // bit i: a river runs along the side shared with neighbour i
    bool bRoad = false;
    int32_t OwnerCity = 0;    // id of the city whose territory this is; 0 for none
};

class CIVSIM_API HexMap
{
public:
    HexMap() = default;
    HexMap(int32_t Width, int32_t Height, const std::string& DefaultTerrain);

    int32_t GetWidth() const { return Width; }
    int32_t GetHeight() const { return Height; }

    // True when 0 <= Q < Width and 0 <= R < Height.
    bool Contains(HexCoord Coord) const;

    // nullptr when Coord is outside the map.
    Tile* TileAt(HexCoord Coord);
    const Tile* TileAt(HexCoord Coord) const;

    // Returns false (and changes nothing) when Coord is outside the map.
    bool SetTerrain(HexCoord Coord, const std::string& Terrain);
    bool SetFeature(HexCoord Coord, const std::string& Feature);
    bool SetRoad(HexCoord Coord, bool bRoad);

    // Adds or removes a river on the side of Coord facing neighbour Direction (0-5, the
    // HexNeighbors order), and records it on the neighbour too when that tile is on the map.
    // Returns false when Coord is outside the map or Direction is invalid.
    bool SetRiver(HexCoord Coord, int32_t Direction, bool bRiver = true);

    // True when A and B are neighbours with a river along their shared side.
    bool HasRiverBetween(HexCoord A, HexCoord B) const;

private:
    int32_t Width = 0;
    int32_t Height = 0;
    std::vector<Tile> Tiles; // row-major: index = R * Width + Q
};

} // namespace CivSim
