#pragma once

// Hex grid coordinates in axial form. Engine-independent: no Unreal headers.
// Spec: Docs/specs/hex-coordinates.md

#include "CivSim/Export.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace CivSim {

struct CIVSIM_API HexCoord
{
    int32_t Q = 0; // axial column
    int32_t R = 0; // axial row

    bool operator==(const HexCoord& Other) const { return Q == Other.Q && R == Other.R; }
    bool operator!=(const HexCoord& Other) const { return !(*this == Other); }
    bool operator<(const HexCoord& Other) const { return Q != Other.Q ? Q < Other.Q : R < Other.R; }
};

// Number of hex steps between two coordinates.
CIVSIM_API int32_t HexDistance(HexCoord A, HexCoord B);

// The six neighbours of a coordinate, in the fixed order given in hex-coordinates.md.
CIVSIM_API std::array<HexCoord, 6> HexNeighbors(HexCoord Center);

} // namespace CivSim
