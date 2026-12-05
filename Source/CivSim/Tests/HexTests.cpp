#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Hex.h"

using namespace CivSim;

// Spec: Docs/specs/hex-coordinates.md

CIVSIM_TEST(Hex_Distance_IsZeroToSelf)
{
    const HexCoord Points[] = {{0, 0}, {3, -5}, {-7, 2}};
    for (const HexCoord P : Points)
    {
        CHECK_EQ(HexDistance(P, P), 0);
    }
}

CIVSIM_TEST(Hex_Distance_IsSymmetric)
{
    const HexCoord A{2, -4};
    const HexCoord B{-3, 5};
    CHECK_EQ(HexDistance(A, B), HexDistance(B, A));
}

CIVSIM_TEST(Hex_Distance_MatchesKnownPairs)
{
    const HexCoord Origin{0, 0};
    CHECK_EQ(HexDistance(Origin, {1, 0}), 1);
    CHECK_EQ(HexDistance(Origin, {1, -1}), 1);
    CHECK_EQ(HexDistance(Origin, {2, -1}), 2);
    CHECK_EQ(HexDistance(Origin, {2, -2}), 2);
    CHECK_EQ(HexDistance(Origin, {3, -3}), 3);
    CHECK_EQ(HexDistance({-2, 1}, {2, -1}), 4);
    CHECK_EQ(HexDistance({1, 1}, {-1, -1}), 4);
}

CIVSIM_TEST(Hex_Neighbors_AreSixDistinctTilesAtDistanceOne)
{
    const HexCoord Center{4, -2};
    const auto Neighbors = HexNeighbors(Center);
    for (size_t i = 0; i < Neighbors.size(); ++i)
    {
        CHECK_EQ(HexDistance(Center, Neighbors[i]), 1);
        for (size_t j = i + 1; j < Neighbors.size(); ++j)
        {
            CHECK(Neighbors[i] != Neighbors[j]);
        }
    }
}

CIVSIM_TEST(Hex_Neighbors_UseDocumentedOrder)
{
    const auto N = HexNeighbors({0, 0});
    CHECK(N[0] == (HexCoord{1, 0}));
    CHECK(N[1] == (HexCoord{1, -1}));
    CHECK(N[2] == (HexCoord{0, -1}));
    CHECK(N[3] == (HexCoord{-1, 0}));
    CHECK(N[4] == (HexCoord{-1, 1}));
    CHECK(N[5] == (HexCoord{0, 1}));
}

#endif // CIVSIM_HEADLESS_TESTS
