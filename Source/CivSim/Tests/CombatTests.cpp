#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Combat.h"
#include "CivSim/Movement.h"
#include "CivSim/TurnLoop.h"
#include "Fixtures.h"

using namespace CivSim;
using CivSimTest::MakeTestRules;
using CivSimTest::MakeTwoPlayerGame;
using CivSimTest::Points;

// Spec: Docs/specs/combat.md. Player 1 is active at the start; (5,4) is next to (4,4).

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

// Attacks must be refused without touching either unit or the unit list.
void CheckRefused(const RuleTables& Rules, GameState& State, UnitId Attacker, HexCoord Target)
{
    const std::vector<Unit> Before = State.Units;
    AttackResult Result;
    std::string Error;
    CHECK(!TryAttack(Rules, State, Attacker, Target, Result, Error));
    CHECK(!Error.empty());
    CHECK_EQ(State.Units.size(), Before.size());
    for (size_t i = 0; i < Before.size(); ++i)
    {
        CHECK_EQ(State.Units[i].Health, Before[i].Health);
        CHECK_EQ(State.Units[i].MovementRemaining, Before[i].MovementRemaining);
        CHECK(State.Units[i].Position == Before[i].Position);
    }
}

} // namespace

CIVSIM_TEST(Combat_DamageFollowsTheStrengthRatio)
{
    const RuleTables Rules = MakeTestRules();
    CHECK_EQ(AttackDamage(Rules, 8, 8), 30);
    CHECK_EQ(AttackDamage(Rules, 8, 5), 48);
    CHECK_EQ(AttackDamage(Rules, 5, 8), 19); // 18.75 rounds up
    CHECK_EQ(AttackDamage(Rules, 1, 1000), 1);
    CHECK_EQ(AttackDamage(Rules, 0, 8), 0);
}

CIVSIM_TEST(Combat_AttackDamagesTheDefenderAndSpendsMovement)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId A = Spawn(Rules, State, 1, "Warrior", {4, 4});
    const UnitId B = Spawn(Rules, State, 2, "Warrior", {5, 4});
    CHECK_EQ(State.FindUnit(B)->Health, 100);

    AttackResult Result;
    std::string Error;
    CHECK(TryAttack(Rules, State, A, {5, 4}, Result, Error));
    CHECK_EQ(Result.Damage, 30);
    CHECK_EQ(State.FindUnit(B)->Health, 70);
    CHECK_EQ(State.FindUnit(A)->Health, 100);
    CHECK_EQ(State.FindUnit(A)->MovementRemaining, 0);
    CHECK(State.FindUnit(A)->Position == (HexCoord{4, 4}));
    CheckRefused(Rules, State, A, {5, 4}); // nothing left this turn
}

CIVSIM_TEST(Combat_UnitAtZeroHealthIsRemoved)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId A = Spawn(Rules, State, 1, "Warrior", {4, 4});
    const UnitId B = Spawn(Rules, State, 2, "Warrior", {5, 4});
    AttackResult Result;
    std::string Error;

    for (int32_t i = 0; i < 4; ++i)
    {
        CHECK(TryAttack(Rules, State, A, {5, 4}, Result, Error));
        CHECK(EndTurn(Rules, State, Error));
        CHECK(EndTurn(Rules, State, Error));
    }
    CHECK(Result.bDefenderDestroyed);
    CHECK_EQ(Result.DefenderHealth, 0);
    CHECK(State.FindUnit(B) == nullptr);
    CHECK_EQ(State.Units.size(), size_t{1});
    CHECK(TryMoveUnit(Rules, State, A, {5, 4})); // the tile is free now
}

CIVSIM_TEST(Combat_RefusesIllegalAttacksWithoutChanges)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId A = Spawn(Rules, State, 1, "Warrior", {4, 4});
    Spawn(Rules, State, 1, "Warrior", {4, 3});
    const UnitId Civilian = Spawn(Rules, State, 1, "Settler", {3, 4});
    const UnitId Near = Spawn(Rules, State, 2, "Warrior", {5, 4});
    Spawn(Rules, State, 2, "Warrior", {6, 4});
    Spawn(Rules, State, 2, "Settler", {4, 5});

    CheckRefused(Rules, State, A, {6, 4});         // not adjacent
    CheckRefused(Rules, State, A, {4, 3});         // own unit
    CheckRefused(Rules, State, A, {5, 3});         // nobody there
    CheckRefused(Rules, State, A, {4, 5});         // civilian target
    CheckRefused(Rules, State, A, {-1, 4});        // off the map
    CheckRefused(Rules, State, Civilian, {5, 4});  // cannot fight
    CheckRefused(Rules, State, Near, {4, 4});      // not its turn
    CheckRefused(Rules, State, 99, {5, 4});        // no such unit
    State.FindUnit(A)->MovementRemaining = 0;
    CheckRefused(Rules, State, A, {5, 4});         // no movement
}

CIVSIM_TEST(Combat_HitsTheMilitaryUnitOfAStack)
{
    const RuleTables Rules = MakeTestRules();
    GameState State = MakeTwoPlayerGame(8, 8);
    const UnitId A = Spawn(Rules, State, 1, "Warrior", {4, 4});
    Spawn(Rules, State, 2, "Settler", {5, 4});
    const UnitId Guard = Spawn(Rules, State, 2, "Scout", {5, 4});

    AttackResult Result;
    std::string Error;
    CHECK(TryAttack(Rules, State, A, {5, 4}, Result, Error));
    CHECK_EQ(Result.Defender, Guard);
    CHECK_EQ(Result.Damage, 48);
}

#endif // CIVSIM_HEADLESS_TESTS
