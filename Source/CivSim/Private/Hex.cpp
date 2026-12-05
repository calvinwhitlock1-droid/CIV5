#include "CivSim/Hex.h"

#include <cstdlib>

namespace CivSim {

int32_t HexDistance(HexCoord A, HexCoord B)
{
    const int32_t Dq = B.Q - A.Q;
    const int32_t Dr = B.R - A.R;
    const int32_t Ds = -Dq - Dr; // third cube axis
    return (std::abs(Dq) + std::abs(Dr) + std::abs(Ds)) / 2;
}

std::array<HexCoord, 6> HexNeighbors(HexCoord Center)
{
    static constexpr int32_t Directions[6][2] = {
        {+1, 0}, {+1, -1}, {0, -1}, {-1, 0}, {-1, +1}, {0, +1},
    };

    std::array<HexCoord, 6> Result{};
    for (size_t i = 0; i < 6; ++i)
    {
        Result[i] = HexCoord{Center.Q + Directions[i][0], Center.R + Directions[i][1]};
    }
    return Result;
}

} // namespace CivSim
