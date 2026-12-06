#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Movement.h"
#include "Fixtures.h"

using namespace CivSim;
using CivSimTest::MakeTestRules;
using CivSimTest::MakeTwoPlayerGame;
using CivSimTest::Points;

// Spec: Docs/specs/terrain-move-cost.md, Docs/specs/reachable-tiles.md, Docs/specs/tile-and-map.md

namespace {

// Spawns a unit for Owner with the given type at Position, failing the test if spawn fails.
UnitId Spawn(const RuleTables& Rules, GameState& State, PlayerId Owner, const char* Type, HexCoord Position)
{
    const UnitId Id = SpawnUnit(Rules, State, Owner, Type, Position);
    if (Id == NoUnit)
    {
        CivSimTest::Fail(__FILE__, __LINE__, "fixture spawn failed");
    }
    return Id;
}

} // namespace

CIVSIM_TEST(Map_Contains_CoversOnlyTheRectangle)
{
    const HexMap Map(3, 2, "Grassland");
    CHECK(Map.Contains({0, 0}));
    CHECK(Map.Contains({2, 1}));
    CHECK(!Map.Contains({3, 0}));
    CHECK(!Map.Contains({0, 2}));
    CHECK(!Map.Contains({-1, 0}));
}

CIVSIM_TEST(Map_SetTerrain_ChangesOnlyInBoundsTiles)
{
    HexMap Map(3, 2, "Grassland");
    CHECK(Map.SetTerrain({1, 1}, "Hills"));
    CHECK_EQ(Map.TileAt({1, 1})->Terrain, std::string("Hills"));
    CHECK_EQ(Map.TileAt({0, 0})->Terrain, std::string("Grassland"));
    CHECK(!Map.SetTerrain({5, 5}, "Hills"));
    CHECK(Map.TileAt({5, 5}) == nullptr);
}

CIVSIM_TEST(Movement_TileMoveCost_ReturnsTerrainCost)
{
    const RuleTables Rules = MakeTestRules();
    HexMap Map(3, 3, "Grassland");
    Map.SetTerrain({1, 1}, "Hills");
    CHECK_EQ(*TileMoveCost(Rules, Map, {0, 0}), 1);
    CHECK_EQ(*TileMoveCost(Rules, Map, {1, 1}), 2);
}

CIVSIM_TEST(Movement_TileMoveCost_ImpassableOffMapOrUnknownIsNullopt)
{
    const RuleTables Rules = MakeTestRules();
    HexMap Map(3, 3, "Grassland");
    Map.SetTerrain({1, 1}, "Mountain");
    Map.SetTerrain({2, 2}, "Lava"); // not in the table
    CHECK(!TileMoveCost(Rules, Map, {1, 1}).has_value());
    CHECK(!TileMoveCost(Rules, Map, {2, 2}).has_value());
    CHECK(!TileMoveCost(Rules, Map, {9, 9}).has_value());
}

CIVSIM_TEST(Movement_Costs_OpenGrassWithinBudgetCoversRadiusTwo)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4}); // MP 2

    const auto Costs = ComputeMovementCosts(Rules, State, Warrior);
    CHECK_EQ(Costs.size(), size_t{19}); // 1 + 6 at cost 1 + 12 at cost 2
    CHECK_EQ(Costs.at({4, 4}), 0);
    CHECK_EQ(Costs.at({5, 4}), Points(1));
    CHECK_EQ(Costs.at({6, 4}), Points(2));
    CHECK(Costs.find({7, 4}) == Costs.end());
}

CIVSIM_TEST(Movement_Costs_MountainBlocksTheWayAroundIt)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    // Origin is centred so every neighbour is on the map.
    State.Map.SetTerrain({5, 4}, "Mountain");
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4}); // MP 2

    const auto Costs = ComputeMovementCosts(Rules, State, Warrior);
    CHECK(Costs.find({5, 4}) == Costs.end());
    // (6,4) is only reachable around the mountain at cost 3, beyond MP 2.
    CHECK(Costs.find({6, 4}) == Costs.end());
    CHECK_EQ(Costs.at({5, 3}), Points(1));
}

CIVSIM_TEST(Movement_Costs_UseTerrainCostsAlongThePath)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetTerrain({5, 4}, "Hills"); // cost 2
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4}); // MP 2

    const auto Costs = ComputeMovementCosts(Rules, State, Warrior);
    CHECK_EQ(Costs.at({5, 4}), Points(2));
    CHECK_EQ(Costs.at({4, 3}), Points(1));
    CHECK(Costs.find({6, 4}) == Costs.end());
}

CIVSIM_TEST(Movement_Costs_AnyPointsLeftAllowOneMoreTile)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetTerrain({6, 3}, "Hills"); // cost 2, reached with 1 point left via (5,3)
    State.Map.SetTerrain({4, 5}, "Hills");
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4}); // MP 2

    CHECK_EQ(ComputeMovementCosts(Rules, State, Warrior).at({6, 3}), Points(2));

    State.FindUnit(Warrior)->MovementRemaining = Points(1);
    const auto Costs = ComputeMovementCosts(Rules, State, Warrior);
    CHECK_EQ(Costs.at({4, 5}), Points(1));              // spends only what was left
    CHECK(Costs.find({4, 6}) == Costs.end());   // and nothing beyond it
    CHECK(TryMoveUnit(Rules, State, Warrior, {4, 5}));
    CHECK_EQ(State.FindUnit(Warrior)->MovementRemaining, 0);
}

CIVSIM_TEST(Movement_Costs_UnitIgnoringTerrainPaysOnePerTile)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetTerrain({5, 4}, "Hills");
    State.Map.SetTerrain({6, 4}, "Forest");
    State.Map.SetTerrain({4, 3}, "Mountain");
    const UnitId Pathfinder = Spawn(Rules, State, 1, "Pathfinder", {4, 4}); // MP 2

    const auto Costs = ComputeMovementCosts(Rules, State, Pathfinder);
    CHECK_EQ(Costs.at({5, 4}), Points(1));
    CHECK_EQ(Costs.at({6, 4}), Points(2));
    CHECK(Costs.find({4, 3}) == Costs.end()); // impassable stays impassable
}

CIVSIM_TEST(Movement_Costs_EnemyUnitBlocksPassage)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {0, 0});  // MP 3
    Spawn(Rules, State, 2, "Settler", {1, 0}); // enemy civilian on the direct route (no zone of control)

    const auto Costs = ComputeMovementCosts(Rules, State, Scout);
    CHECK(Costs.find({1, 0}) == Costs.end());   // enemy tile is never entered
    CHECK_EQ(Costs.at({2, 0}), Points(3));              // reached around it: (1,-1), (2,-1), (2,0)
}

CIVSIM_TEST(Movement_Costs_FriendlyUnitIsPassableButCannotBeEndedOn)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {0, 0}); // MP 3
    Spawn(Rules, State, 1, "Warrior", {1, 0});                    // friend on the route

    const auto Costs = ComputeMovementCosts(Rules, State, Scout);
    CHECK_EQ(Costs.at({2, 0}), Points(2)); // straight through the friend

    const auto Reachable = ReachableTiles(Rules, State, Scout);
    bool bFriendInList = false;
    bool bFarTileInList = false;
    for (const HexCoord C : Reachable)
    {
        bFriendInList = bFriendInList || C == HexCoord{1, 0};
        bFarTileInList = bFarTileInList || C == HexCoord{2, 0};
    }
    CHECK(!bFriendInList);
    CHECK(bFarTileInList);
}

CIVSIM_TEST(Movement_ReachableTiles_IncludesStartAndExcludesOccupiedTiles)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4});
    Spawn(Rules, State, 2, "Settler", {5, 4});

    const auto Reachable = ReachableTiles(Rules, State, Warrior);
    bool bStart = false;
    bool bEnemyTile = false;
    for (const HexCoord C : Reachable)
    {
        bStart = bStart || C == HexCoord{4, 4};
        bEnemyTile = bEnemyTile || C == HexCoord{5, 4};
    }
    CHECK(bStart);
    CHECK(!bEnemyTile);
    // Ring 1 loses (5,4) to the enemy; ring 2 loses (6,4), whose only short route runs through it.
    CHECK_EQ(Reachable.size(), size_t{17});
}

CIVSIM_TEST(Movement_ReachableTiles_ZeroMovementOnlyStartTile)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4});
    State.FindUnit(Warrior)->MovementRemaining = 0;

    const auto Reachable = ReachableTiles(Rules, State, Warrior);
    CHECK_EQ(Reachable.size(), size_t{1});
    CHECK(Reachable[0] == (HexCoord{4, 4}));
}

CIVSIM_TEST(Movement_ReachableTiles_UnknownUnitIsEmpty)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    CHECK(ReachableTiles(Rules, State, 99).empty());
    CHECK(ComputeMovementCosts(Rules, State, 99).empty());
}

CIVSIM_TEST(Movement_TryMoveUnit_SpendsCostAndMoves)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4}); // MP 2

    CHECK(TryMoveUnit(Rules, State, Warrior, {6, 4}));                // distance 2 on grass = cost 2
    const Unit* U = State.FindUnit(Warrior);
    CHECK(U->Position == (HexCoord{6, 4}));
    CHECK_EQ(U->MovementRemaining, 0);
}

CIVSIM_TEST(Movement_TryMoveUnit_UsesCheapestPath)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    State.Map.SetTerrain({5, 4}, "Hills");
    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {4, 4}); // MP 3

    // (6,3) costs 2 via (5,3); the route via the hills would cost 3.
    CHECK(TryMoveUnit(Rules, State, Scout, {6, 3}));
    CHECK_EQ(State.FindUnit(Scout)->MovementRemaining, Points(1));
}

CIVSIM_TEST(Movement_TryMoveUnit_UnreachableLeavesStateUnchanged)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4}); // MP 2

    CHECK(!TryMoveUnit(Rules, State, Warrior, {7, 4})); // distance 3
    const Unit* U = State.FindUnit(Warrior);
    CHECK(U->Position == (HexCoord{4, 4}));
    CHECK_EQ(U->MovementRemaining, Points(2));
}

CIVSIM_TEST(Movement_TryMoveUnit_RejectsSelfEnemyTileAndUnknownUnit)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId Warrior = Spawn(Rules, State, 1, "Warrior", {4, 4});
    Spawn(Rules, State, 2, "Warrior", {5, 4});

    CHECK(!TryMoveUnit(Rules, State, Warrior, {4, 4}));
    CHECK(!TryMoveUnit(Rules, State, Warrior, {5, 4}));
    CHECK(!TryMoveUnit(Rules, State, 99, {4, 3}));
    CHECK(State.FindUnit(Warrior)->Position == (HexCoord{4, 4}));
}

#endif // CIVSIM_HEADLESS_TESTS
