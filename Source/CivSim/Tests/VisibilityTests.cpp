#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Cities.h"
#include "CivSim/Combat.h"
#include "CivSim/Movement.h"
#include "CivSim/TurnLoop.h"
#include "CivSim/Visibility.h"
#include "Fixtures.h"

using namespace CivSim;
using CivSimTest::LoadShippedRules;
using CivSimTest::MakeTwoPlayerGame;

// Spec: Docs/specs/visibility.md. These use the shipped tables: units see 2, cities 3.
// A hex area of radius 2 is 19 tiles, of radius 3 is 37.

namespace {

size_t Visible(const GameState& State, PlayerId Id)
{
    return static_cast<size_t>(CountSight(State, Id).Visible);
}

size_t Explored(const GameState& State, PlayerId Id)
{
    return static_cast<size_t>(CountSight(State, Id).Explored);
}

} // namespace

CIVSIM_TEST(Visibility_ANewUnitSeesItsRadiusForItsOwnerOnly)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    CHECK(TileVisibility(State, 1, {6, 6}) == Visibility::Unseen);
    CHECK(SpawnUnit(Rules, State, 1, "Warrior", {6, 6}) != NoUnit);
    CHECK_EQ(Visible(State, 1), size_t{19});
    CHECK_EQ(Explored(State, 1), size_t{19});
    CHECK_EQ(Visible(State, 2), size_t{0});
    CHECK(TileVisibility(State, 1, {8, 6}) == Visibility::Visible);
    CHECK(TileVisibility(State, 1, {9, 6}) == Visibility::Unseen);
    CHECK(TileVisibility(State, 2, {6, 6}) == Visibility::Unseen);
}

CIVSIM_TEST(Visibility_SightStopsAtTheMapEdge)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    CHECK(SpawnUnit(Rules, State, 1, "Warrior", {0, 0}) != NoUnit);
    CHECK_EQ(Visible(State, 1), size_t{6});
}

CIVSIM_TEST(Visibility_MovingLeavesOldTilesExplored)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const UnitId Id = SpawnUnit(Rules, State, 1, "Warrior", {6, 6});
    CHECK(TryMoveUnit(Rules, State, Id, {7, 6}));
    CHECK_EQ(Visible(State, 1), size_t{19});
    CHECK_EQ(Explored(State, 1), size_t{24}); // five new tiles on the far side
    CHECK(TileVisibility(State, 1, {4, 6}) == Visibility::Explored);
    CHECK(TileVisibility(State, 1, {9, 6}) == Visibility::Visible);
}

CIVSIM_TEST(Visibility_FoundingACitySeesThreeSteps)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const UnitId Settler = SpawnUnit(Rules, State, 1, "Settler", {6, 6});
    std::string Error;
    CHECK(FoundCity(Rules, State, Settler, Error) != NoCity);
    CHECK_EQ(Visible(State, 1), size_t{37});
}

CIVSIM_TEST(Visibility_IsRecalculatedWhenATurnStarts)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const UnitId Id = SpawnUnit(Rules, State, 1, "Warrior", {3, 3});
    State.FindUnit(Id)->Position = {12, 12}; // moved without the movement rules
    std::string Error;
    CHECK(EndTurn(Rules, State, Error));
    CHECK(TileVisibility(State, 1, {3, 3}) == Visibility::Visible); // not their turn yet
    CHECK(EndTurn(Rules, State, Error));
    CHECK(TileVisibility(State, 1, {3, 3}) == Visibility::Explored);
    CHECK(TileVisibility(State, 1, {12, 12}) == Visibility::Visible);
}

CIVSIM_TEST(Visibility_ADestroyedUnitStopsSeeing)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const UnitId A = SpawnUnit(Rules, State, 1, "Warrior", {6, 6});
    const UnitId B = SpawnUnit(Rules, State, 2, "Warrior", {7, 6});
    State.FindUnit(B)->Health = 1;
    AttackResult Result;
    std::string Error;
    CHECK(TryAttack(Rules, State, A, {7, 6}, Result, Error));
    CHECK_EQ(Visible(State, 2), size_t{0});
    CHECK_EQ(Explored(State, 2), size_t{19});
}

#endif // CIVSIM_HEADLESS_TESTS
