#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Movement.h"
#include "CivSim/TurnLoop.h"
#include "Fixtures.h"

using namespace CivSim;
using CivSimTest::MakeTestRules;
using CivSimTest::MakeTwoPlayerGame;
using CivSimTest::Points;

// Spec: Docs/specs/end-turn.md and Docs/specs/unit-movement.md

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

} // namespace

CIVSIM_TEST(Units_SpawnUnit_GivesFullMovementAndRejectsBadInput)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(4, 4);

    const UnitId Scout = Spawn(Rules, State, 1, "Scout", {0, 0});
    CHECK_EQ(State.FindUnit(Scout)->MovementRemaining, Points(3));

    CHECK(SpawnUnit(Rules, State, 1, "Tank", {1, 1}) == NoUnit);   // unknown type
    CHECK(SpawnUnit(Rules, State, 9, "Warrior", {1, 1}) == NoUnit); // unknown owner
    CHECK(SpawnUnit(Rules, State, 1, "Warrior", {9, 9}) == NoUnit); // off map
    CHECK(SpawnUnit(Rules, State, 1, "Warrior", {0, 0}) == NoUnit); // occupied
    State.Map.SetTerrain({2, 2}, "Mountain");
    CHECK(SpawnUnit(Rules, State, 1, "Warrior", {2, 2}) == NoUnit); // impassable
    CHECK_EQ(State.Units.size(), size_t{1});
}

CIVSIM_TEST(EndTurn_AdvancesActivePlayerAndKeepsTurnUntilWrap)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(4, 4);
    std::string Error;

    CHECK_EQ(State.ActivePlayerIndex, size_t{0});
    CHECK(EndTurn(Rules, State, Error));
    CHECK_EQ(State.ActivePlayerIndex, size_t{1});
    CHECK_EQ(State.Turn, 1);
}

CIVSIM_TEST(EndTurn_WrapAroundIncrementsTurnCounter)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(4, 4);
    std::string Error;

    CHECK(EndTurn(Rules, State, Error)); // P1 -> P2
    CHECK(EndTurn(Rules, State, Error)); // P2 -> P1, new round
    CHECK_EQ(State.ActivePlayerIndex, size_t{0});
    CHECK_EQ(State.Turn, 2);
}

CIVSIM_TEST(EndTurn_ResetsMovementOnlyForNewlyActivePlayer)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    std::string Error;
    const UnitId Alice = Spawn(Rules, State, 1, "Warrior", {0, 0});
    const UnitId Bob = Spawn(Rules, State, 2, "Scout", {5, 5});
    State.FindUnit(Alice)->MovementRemaining = 0;
    State.FindUnit(Bob)->MovementRemaining = 0;

    CHECK(EndTurn(Rules, State, Error)); // Alice ends, Bob starts
    CHECK_EQ(State.FindUnit(Bob)->MovementRemaining, Points(3));
    CHECK_EQ(State.FindUnit(Alice)->MovementRemaining, 0);

    CHECK(EndTurn(Rules, State, Error)); // Bob ends, Alice starts
    CHECK_EQ(State.FindUnit(Alice)->MovementRemaining, Points(2));
}

CIVSIM_TEST(EndTurn_MoveThenFullRoundRestoresMovement)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    std::string Error;
    const UnitId Alice = Spawn(Rules, State, 1, "Warrior", {0, 0});

    CHECK(TryMoveUnit(Rules, State, Alice, {1, 0}));
    CHECK_EQ(State.FindUnit(Alice)->MovementRemaining, Points(1));

    CHECK(EndTurn(Rules, State, Error));
    CHECK(EndTurn(Rules, State, Error));
    CHECK_EQ(State.FindUnit(Alice)->MovementRemaining, Points(2));
    CHECK_EQ(State.Turn, 2);
}

CIVSIM_TEST(EndTurn_NoPlayersFailsWithoutChangingState)
{
    const RuleTables Rules = MakeTestRules();
    GameState State;
    State.Map = HexMap(2, 2, "Grassland");
    std::string Error;

    CHECK(!EndTurn(Rules, State, Error));
    CHECK(!Error.empty());
    CHECK_EQ(State.Turn, 1);
}

CIVSIM_TEST(EndTurn_UnknownUnitTypeOnNextPlayerFailsWithoutChangingState)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(4, 4);
    std::string Error;
    Spawn(Rules, State, 2, "Warrior", {0, 0});
    State.Units[0].Type = "Tank"; // corrupt the type after spawning

    CHECK(!EndTurn(Rules, State, Error));
    CHECK(!Error.empty());
    CHECK_EQ(State.ActivePlayerIndex, size_t{0});
    CHECK_EQ(State.Turn, 1);
}

#endif // CIVSIM_HEADLESS_TESTS
