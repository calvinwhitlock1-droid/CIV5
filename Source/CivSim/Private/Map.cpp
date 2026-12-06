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

bool HexMap::SetFeature(HexCoord Coord, const std::string& Feature)
{
    Tile* T = TileAt(Coord);
    if (!T)
    {
        return false;
    }
    T->Feature = Feature;
    return true;
}

bool HexMap::SetRoad(HexCoord Coord, bool bRoad)
{
    Tile* T = TileAt(Coord);
    if (!T)
    {
        return false;
    }
    T->bRoad = bRoad;
    return true;
}

bool HexMap::SetRiver(HexCoord Coord, int32_t Direction, bool bRiver)
{
    Tile* T = TileAt(Coord);
    if (!T || Direction < 0 || Direction >= 6)
    {
        return false;
    }
    const auto Apply = [bRiver](Tile& Target, int32_t Side)
    {
        const uint8_t Bit = static_cast<uint8_t>(1u << Side);
        Target.RiverEdges = static_cast<uint8_t>(bRiver ? (Target.RiverEdges | Bit) : (Target.RiverEdges & ~Bit));
    };
    Apply(*T, Direction);
    if (Tile* Other = TileAt(HexNeighbors(Coord)[Direction]))
    {
        Apply(*Other, (Direction + 3) % 6); // the opposite side
    }
    return true;
}

bool HexMap::HasRiverBetween(HexCoord A, HexCoord B) const
{
    const Tile* T = TileAt(A);
    if (!T)
    {
        return false;
    }
    const auto Neighbors = HexNeighbors(A);
    for (int32_t Side = 0; Side < 6; ++Side)
    {
        if (Neighbors[Side] == B)
        {
            return (T->RiverEdges & (1u << Side)) != 0;
        }
    }
    return false;
}

} // namespace CivSim
