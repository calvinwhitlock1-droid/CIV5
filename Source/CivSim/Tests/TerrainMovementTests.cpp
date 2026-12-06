#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Movement.h"
#include "CivSim/TurnLoop.h"
#include "Fixtures.h"

using namespace CivSim;
using CivSimTest::MakeTestRules;
using CivSimTest::MakeTwoPlayerGame;
using CivSimTest::Points;

// Specs: Docs/specs/terrain-move-cost.md, rivers-and-roads.md, zone-of-control.md,
// stacking.md and embarking.md. Neighbours of (4,4) used below: east (5,4), north-east (5,3).

namespace {

UnitId Spawn(const RuleTables& Rules, GameState& State, PlayerId Owner, const char* Type, HexCoord Position)
{
    const UnitId Id = SpawnUnit(Rules, State, Owner, Type, Position);
    if (Id == NoUnit)
    {
        CivSimTest::Fail(__FILE__, __LINE__, "fixture spawn failed");
    }
    return Id;
}

// A road along row 4 from column 0 to 11.
void PaveRow(GameState& State)
{
    for (int32_t Q = 0; Q < 12; ++Q)
    {
        State.Map.SetRoad({Q, 4}, true);
    }
}

} // namespace

CIVSIM_TEST(Features_CostReplacesFlatTerrainAndAddsOnRoughTerrain)
{
    const RuleTables Rules = MakeTestRules();
    HexMap Map(4, 4, "Grassland");
    Map.SetFeature({0, 0}, "Woods");
    Map.SetTerrain({1, 0}, "Hills");
    Map.SetFeature({1, 0}, "Woods");
    Map.SetFeature({2, 0}, "Marsh");
    Map.SetFeature({3, 0}, "Ice");
    CHECK_EQ(*TileMoveCost(Rules, Map, {0, 0}), 2);
    CHECK_EQ(*TileMoveCost(Rules, Map, {1, 0}), 3);
    CHECK_EQ(*TileMoveCost(Rules, Map, {2, 0}), 3);
    CHECK(!TileMoveCost(Rules, Map, {3, 0}).has_value());
}

CIVSIM_TEST(Rivers_AreSharedByBothTiles)
{
    HexMap Map(8, 8, "Grassland");
    CHECK(Map.SetRiver({4, 4}, 0));
    CHECK(Map.HasRiverBetween({4, 4}, {5, 4}));
    CHECK(Map.HasRiverBetween({5, 4}, {4, 4}));
    CHECK(!Map.HasRiverBetween({4, 4}, {5, 3}));
    CHECK(Map.SetRiver({5, 4}, 3, false));
    CHECK(!Map.HasRiverBetween({4, 4}, {5, 4}));
    CHECK(!Map.SetRiver({4, 4}, 6));
}

CIVSIM_TEST(Rivers_CrossingUsesAllMovement)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetRiver({4, 4}, 0);
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {4, 4}); // MP 3

    CHECK_EQ(ComputeMovementCosts(Rules, State, Scout).at({5, 4}), Points(2)); // around, not across
    State.Map.SetRiver({5, 3}, 4); // close the way round as well: (5,3) to (5,4)
    State.Map.SetRiver({4, 5}, 1); // and (4,5) to (5,4)
    CHECK(TryMoveUnit(Rules, State, Scout, {5, 4}));
    CHECK_EQ(State.FindUnit(Scout)->MovementRemaining, 0);
}

CIVSIM_TEST(Roads_CostHalfAPointAndNeedRoadAtBothEnds)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(12, 8);
    PaveRow(State);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {2, 4}); // MP 2

    const auto Costs = ComputeMovementCosts(Rules, State, Warrior);
    CHECK_EQ(Costs.at({3, 4}), 30);
    CHECK_EQ(Costs.at({6, 4}), Points(2));
    CHECK(Costs.find({7, 4}) == Costs.end());
    CHECK_EQ(Costs.at({3, 3}), Points(1)); // leaving the road costs the terrain

    State.Players[0].bFasterRoads = true;
    CHECK_EQ(ComputeMovementCosts(Rules, State, Warrior).at({8, 4}), Points(2));
}

CIVSIM_TEST(Roads_NoDiscountInAnotherPlayersTerritory)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(12, 8);
    PaveRow(State);
    City Theirs;
    Theirs.Id = 1;
    Theirs.Owner = 2;
    Theirs.Position = {9, 1};
    State.Cities.push_back(Theirs);
    State.Map.TileAt({3, 4})->OwnerCity = 1;
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {2, 4});

    CHECK_EQ(ComputeMovementCosts(Rules, State, Warrior).at({3, 4}), Points(1));
}

CIVSIM_TEST(Roads_CarryOverRiversOnlyWithBridges)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(12, 8);
    PaveRow(State);
    State.Map.SetRiver({2, 4}, 0);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {2, 4});

    CHECK_EQ(ComputeMovementCosts(Rules, State, Warrior).at({3, 4}), Points(2));
    State.Players[0].bBridgesRivers = true;
    CHECK_EQ(ComputeMovementCosts(Rules, State, Warrior).at({3, 4}), 30);
}

CIVSIM_TEST(ZoneOfControl_MovingBetweenTwoTilesNextToAnEnemyUsesAllMovement)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {4, 4}); // MP 3
    Spawn(Rules, State, 2, "Warrior", {5, 3});

    // The way round through (4,5) leaves the zone, so it is cheaper than the direct step.
    CHECK_EQ(ComputeMovementCosts(Rules, State, Scout).at({5, 4}), Points(2));
    State.Map.SetTerrain({4, 5}, "Mountain");
    const auto Costs = ComputeMovementCosts(Rules, State, Scout);
    CHECK_EQ(Costs.at({5, 4}), Points(3)); // both ends next to the enemy
    CHECK_EQ(Costs.at({3, 4}), Points(1)); // moving away is normal
}

CIVSIM_TEST(ZoneOfControl_CiviliansExertNone)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {4, 4});
    Spawn(Rules, State, 2, "Settler", {5, 3});

    const auto Costs = ComputeMovementCosts(Rules, State, Scout);
    CHECK_EQ(Costs.at({5, 4}), Points(1));
    CHECK(Costs.find({5, 3}) == Costs.end()); // still an enemy tile
}

CIVSIM_TEST(Stacking_OneMilitaryAndOneCivilianShareATile)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4});
    const UnitId Settler = Spawn(Rules, State, 1, "Settler", {5, 4});

    CHECK(SpawnUnit(Rules, State, 1, "Settler", {5, 4}) == NoUnit);
    CHECK(TryMoveUnit(Rules, State, Warrior, {5, 4}));
    CHECK(State.FindUnit(Warrior)->Position == State.FindUnit(Settler)->Position);
    CHECK(SpawnUnit(Rules, State, 1, "Scout", {5, 4}) == NoUnit);
    CHECK(SpawnUnit(Rules, State, 2, "Settler", {5, 4}) == NoUnit);
}

CIVSIM_TEST(Embarking_NeedsTheAbilityAndUsesAllMovement)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetTerrain({5, 4}, "Coast");
    State.Map.SetTerrain({6, 4}, "Ocean");
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {4, 4});

    CHECK(ComputeMovementCosts(Rules, State, Scout).count({5, 4}) == 0);
    State.Players[0].bCanEmbark = true;
    CHECK(TryMoveUnit(Rules, State, Scout, {5, 4}));
    CHECK_EQ(State.FindUnit(Scout)->MovementRemaining, 0);

    std::string Error;
    CHECK(EndTurn(Rules, State, Error));
    CHECK(EndTurn(Rules, State, Error));
    CHECK_EQ(State.FindUnit(Scout)->MovementRemaining, Points(2)); // embarked allowance
    CHECK(ComputeMovementCosts(Rules, State, Scout).count({6, 4}) == 0);

    State.Players[0].bCanCrossOcean = true;
    CHECK_EQ(ComputeMovementCosts(Rules, State, Scout).at({6, 4}), Points(1));
    CHECK_EQ(ComputeMovementCosts(Rules, State, Scout).at({4, 4 + 1}), Points(2)); // landing ends the move
}

CIVSIM_TEST(Embarking_EmbarkedUnitsExertNoZoneOfControl)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetTerrain({5, 3}, "Coast");
    State.Players[1].bCanEmbark = true;
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {4, 4});
    Spawn(Rules, State, 2, "Warrior", {5, 3});

    CHECK_EQ(ComputeMovementCosts(Rules, State, Scout).at({5, 4}), Points(1));
}

#endif // CIVSIM_HEADLESS_TESTS
