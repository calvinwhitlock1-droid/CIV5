#include "CivSim/Map.h"

namespace CivSim {

HexMap::HexMap(int32_t InWidth, int32_t InHeight, const std::string& DefaultTerrain)
    : Width(InWidth > 0 ? InWidth : 0)
    , Height(InHeight > 0 ? InHeight : 0)
    , Tiles(static_cast<size_t>(Width) * static_cast<size_t>(Height), Tile{DefaultTerrain})
{
}

bool HexMap::Contains(HexCoord Coord) const
{
    return Coord.Q >= 0 && Coord.Q < Width && Coord.R >= 0 && Coord.R < Height;
}

Tile* HexMap::TileAt(HexCoord Coord)
{
    return Contains(Coord) ? &Tiles[static_cast<size_t>(Coord.R) * Width + Coord.Q] : nullptr;
}

const Tile* HexMap::TileAt(HexCoord Coord) const
{
    return Contains(Coord) ? &Tiles[static_cast<size_t>(Coord.R) * Width + Coord.Q] : nullptr;
}

bool HexMap::SetTerrain(HexCoord Coord, const std::string& Terrain)
{
    Tile* T = TileAt(Coord);
    if (!T)
    {
        return false;
    }
    T->Terrain = Terrain;
    return true;
}

} // namespace CivSim
