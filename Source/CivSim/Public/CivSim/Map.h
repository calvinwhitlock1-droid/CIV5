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
    std::string Terrain; // key into RuleTables::Terrain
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

private:
    int32_t Width = 0;
    int32_t Height = 0;
    std::vector<Tile> Tiles; // row-major: index = R * Width + Q
};

} // namespace CivSim
