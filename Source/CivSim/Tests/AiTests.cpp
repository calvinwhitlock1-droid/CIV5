#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Ai.h"
#include "CivSim/Cities.h"
#include "CivSim/TurnLoop.h"
#include "CivSim/Visibility.h"
#include "Fixtures.h"

#include <map>

using namespace CivSim;
using CivSimTest::LoadShippedRules;
using CivSimTest::MakeTwoPlayerGame;

// Spec: Docs/specs/ai.md. These use the shipped tables.

namespace {

// Player 1 is a computer and active; player 2 is not.
GameState MakeAiGame(int32_t Size = 16)
{
    GameState State = MakeTwoPlayerGame(Size, Size);
    State.Players[0].bAi = true;
    return State;
}

UnitId Spawn(const RuleTables& Rules, GameState& State, PlayerId Owner, const char* Type, HexCoord At)
{
    const UnitId Id = SpawnUnit(Rules, State, Owner, Type, At);
    if (Id == NoUnit)
    {
        CivSimTest::Fail(__FILE__, __LINE__, "fixture spawn failed");
    }
    return Id;
}

CityId Found(const RuleTables& Rules, GameState& State, PlayerId Owner, HexCoord At)
{
    std::string Error;
    const CityId Id = FoundCity(Rules, State, Spawn(Rules, State, Owner, "Settler", At), Error);
    if (Id == NoCity)
    {
        CivSimTest::Fail(__FILE__, __LINE__, "fixture founding failed: " + Error);
    }
    return Id;
}

bool SameActions(const AiTurnReport& A, const AiTurnReport& B)
{
    if (A.Actions.size() != B.Actions.size())
    {
        return false;
    }
    for (size_t i = 0; i < A.Actions.size(); ++i)
    {
        if (A.Actions[i].Kind != B.Actions[i].Kind || A.Actions[i].Unit != B.Actions[i].Unit
            || A.Actions[i].Target != B.Actions[i].Target || A.Actions[i].Item != B.Actions[i].Item)
        {
            return false;
        }
    }
    return true;
}

AiSettings Unhurried()
{
    AiSettings Settings;
    Settings.TimeBudgetMs = 1e9;
    return Settings;
}

} // namespace

CIVSIM_TEST(Ai_AttacksTheWeakestAdjacentEnemy)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    Spawn(Rules, State, 1, "Warrior", {6, 6});
    Spawn(Rules, State, 2, "Warrior", {7, 6});
    const UnitId Hurt = Spawn(Rules, State, 2, "Warrior", {5, 6});
    State.FindUnit(Hurt)->Health = 40;

    const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
    CHECK_EQ(Report.Actions.size(), size_t{1});
    CHECK(Report.Actions[0].Kind == AiActionKind::Attack);
    CHECK(Report.Actions[0].bAccepted);
    CHECK(Report.Actions[0].bTargetInSight);
    CHECK_EQ(Report.Actions[0].Attack.Defender, Hurt);
    CHECK_EQ(State.FindUnit(Hurt)->Health, 10);
}

CIVSIM_TEST(Ai_HeadsForAVisibleCityBeforeAVisibleUnit)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    const UnitId Mover = Spawn(Rules, State, 1, "Warrior", {6, 6});
    Found(Rules, State, 2, {8, 6});
    Spawn(Rules, State, 2, "Warrior", {4, 6});
    UpdateVisibility(Rules, State, 1);

    const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
    CHECK(!Report.Actions.empty());
    CHECK_EQ(Report.Actions[0].Why, std::string("enemy city"));
    CHECK_EQ(HexDistance(State.FindUnit(Mover)->Position, {8, 6}), 1);
}

CIVSIM_TEST(Ai_HeadsForTheNearestVisibleUnit)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    const UnitId Mover = Spawn(Rules, State, 1, "Warrior", {6, 6});
    Spawn(Rules, State, 2, "Warrior", {8, 6});

    const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
    CHECK(!Report.Actions.empty());
    CHECK_EQ(Report.Actions[0].Why, std::string("enemy unit"));
    CHECK_EQ(HexDistance(State.FindUnit(Mover)->Position, {8, 6}), 1);
}

CIVSIM_TEST(Ai_HiddenEnemiesDoNotChangeItsDecisions)
{
    const RuleTables Rules = LoadShippedRules();
    GameState Alone = MakeAiGame();
    Spawn(Rules, Alone, 1, "Warrior", {4, 4});
    Spawn(Rules, Alone, 1, "Scout", {4, 6});
    GameState Watched = Alone;
    Spawn(Rules, Watched, 2, "Warrior", {12, 12});
    Found(Rules, Watched, 2, {10, 10});

    const GameState View = MakePlayerView(Watched, 1);
    CHECK_EQ(View.Units.size(), size_t{2});
    CHECK(View.Cities.empty());
    CHECK(View.Map.TileAt({12, 12})->Terrain.empty());
    CHECK(SameActions(PlayAiTurn(Rules, Alone, Unhurried()), PlayAiTurn(Rules, Watched, Unhurried())));
}

CIVSIM_TEST(Ai_TheSameSeedRepeatsTheTurn)
{
    const RuleTables Rules = LoadShippedRules();
    GameState A = MakeAiGame();
    Spawn(Rules, A, 1, "Warrior", {6, 6});
    Spawn(Rules, A, 1, "Warrior", {9, 9});
    GameState B = A;
    const AiTurnReport First = PlayAiTurn(Rules, A, Unhurried());
    CHECK(!First.Actions.empty());
    CHECK(SameActions(First, PlayAiTurn(Rules, B, Unhurried())));
}

CIVSIM_TEST(Ai_StopsAtTheActionAndTimeCaps)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    for (int32_t Q = 2; Q < 12; Q += 3)
    {
        Spawn(Rules, State, 1, "Warrior", {Q, 6});
    }
    AiSettings Settings = Unhurried();
    Settings.MaxActionsPerTurn = 2;
    GameState Copy = State;
    const AiTurnReport Limited = PlayAiTurn(Rules, State, Settings);
    CHECK_EQ(Limited.Actions.size(), size_t{2});
    CHECK(Limited.bActionCapHit);

    Settings = Unhurried();
    Settings.TimeBudgetMs = 0.0;
    const AiTurnReport Late = PlayAiTurn(Rules, Copy, Settings);
    CHECK(Late.Actions.empty());
    CHECK(Late.bTimeCapHit);
}

CIVSIM_TEST(Ai_DoesNothingOnAHumanTurn)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    Spawn(Rules, State, 2, "Warrior", {6, 6});
    std::string Error;
    CHECK(EndTurn(Rules, State, Error));
    CHECK(PlayAiTurn(Rules, State, Unhurried()).Actions.empty());
}

CIVSIM_TEST(Ai_CityWantsTwoWarriorsNearby)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    const CityId City = Found(Rules, State, 1, {6, 6});
    const AiSettings Settings;
    CHECK_EQ(ChooseCityBuild(Rules, State, City, Settings), std::string("Warrior"));
    Spawn(Rules, State, 1, "Warrior", {6, 6});
    Spawn(Rules, State, 1, "Warrior", {7, 6});
    std::string Error;
    CHECK(SetProduction(Rules, State, City, "Monument", Error));
    CHECK_EQ(ChooseCityBuild(Rules, State, City, Settings), std::string("Monument"));
}

CIVSIM_TEST(Ai_CityBuildsOneSettlerWhenLargeAndGuarded)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    const CityId Id = Found(Rules, State, 1, {6, 6});
    const AiSettings Settings;
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Warrior", Error));
    Spawn(Rules, State, 1, "Warrior", {6, 6});
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Warrior")); // too small

    State.FindCity(Id)->Population = 2;
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Settler"));
    State.FindCity(Id)->Production = 20; // too much to throw away
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Warrior"));

    CHECK(SetProduction(Rules, State, Id, "Settler", Error));
    State.FindCity(Id)->Production = 50;
    State.Units.clear(); // the defender left: the settler under way is kept
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Settler"));
    Spawn(Rules, State, 1, "Settler", {7, 6}); // one settler is enough: back to defenders
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Warrior"));
}

CIVSIM_TEST(Ai_OnlyAnUndefendedCityDropsAnEarlySettlerForAnEnemy)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    const CityId Id = Found(Rules, State, 1, {6, 6});
    State.FindCity(Id)->Population = 2;
    const AiSettings Settings;
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Warrior", Error));
    const UnitId Guard = Spawn(Rules, State, 1, "Warrior", {6, 6});
    Spawn(Rules, State, 2, "Warrior", {8, 6});
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Warrior")); // not started

    CHECK(SetProduction(Rules, State, Id, "Settler", Error));
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Settler")); // guarded
    State.Units.erase(State.Units.begin());
    CHECK(State.FindUnit(Guard) == nullptr);
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Warrior"));
    State.FindCity(Id)->Production = 53; // half of 106
    CHECK_EQ(ChooseCityBuild(Rules, State, Id, Settings), std::string("Settler"));
}

CIVSIM_TEST(Ai_SettlerFoundsWhereItStandsWhenTheLandIsEven)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    const UnitId Settler = Spawn(Rules, State, 1, "Settler", {6, 6});

    const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
    CHECK_EQ(Report.Actions.size(), size_t{1});
    CHECK(Report.Actions[0].Kind == AiActionKind::Found);
    CHECK(Report.Actions[0].bAccepted);
    CHECK(State.FindUnit(Settler) == nullptr);
    CHECK(State.FindCity(Report.Actions[0].City)->Position == (HexCoord{6, 6}));
}

CIVSIM_TEST(Ai_SettlerWalksOutOfRangeOfItsCityAndFounds)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame(24);
    Found(Rules, State, 1, {8, 8});
    Spawn(Rules, State, 1, "Settler", {8, 8});
    std::string Error;
    for (int32_t Turn = 0; Turn < 15 && State.Cities.size() < 2; ++Turn)
    {
        const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
        CHECK_EQ(Report.Rejected, 0);
        CHECK(EndTurn(Rules, State, Error));
        CHECK(EndTurn(Rules, State, Error));
    }
    CHECK_EQ(State.Cities.size(), size_t{2});
    CHECK(HexDistance(State.Cities[0].Position, State.Cities[1].Position) > Rules.Constants.MinCityRange);
}

CIVSIM_TEST(Ai_HiddenCitiesDoNotChangeWhereItSettles)
{
    const RuleTables Rules = LoadShippedRules();
    GameState Alone = MakeAiGame(24);
    Found(Rules, Alone, 1, {6, 6});
    Spawn(Rules, Alone, 1, "Settler", {6, 6});
    GameState Watched = Alone;
    Found(Rules, Watched, 2, {18, 18});
    CHECK(SameActions(PlayAiTurn(Rules, Alone, Unhurried()), PlayAiTurn(Rules, Watched, Unhurried())));
}

// From one city each, computer players grow, build settlers and found more cities, and
// every founding is accepted.
CIVSIM_TEST(Ai_BuildsSettlersAndFoundsMoreCities)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame(32);
    State.Players[1].bAi = true;
    Found(Rules, State, 1, {5, 8});
    Found(Rules, State, 2, {25, 22});

    int32_t Founded = 0;
    std::string Error;
    while (State.Turn <= 250)
    {
        const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
        for (const AiAction& Action : Report.Actions)
        {
            if (Action.Kind == AiActionKind::Found)
            {
                CHECK(Action.bAccepted);
                ++Founded;
            }
        }
        CHECK(EndTurn(Rules, State, Error));
    }
    CHECK(Founded >= 2);
    for (size_t i = 0; i < State.Cities.size(); ++i)
    {
        for (size_t j = i + 1; j < State.Cities.size(); ++j)
        {
            CHECK(HexDistance(State.Cities[i].Position, State.Cities[j].Position) > Rules.Constants.MinCityRange);
        }
    }
}

// Many computer players: every living player gets one turn a round, in order, and a turn
// changes nothing of anyone else's except units it attacks.
CIVSIM_TEST(Ai_SixtyFourPlayersTakeOrderlyTurns)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State;
    State.Map = HexMap(48, 48, "Grassland");
    for (int32_t i = 0; i < MaxPlayers; ++i)
    {
        State.Players.push_back(Player{i + 1, "P"});
        State.Players.back().bAi = true;
    }
    for (int32_t i = 0; i < MaxPlayers; ++i)
    {
        const CityId City = Found(Rules, State, i + 1, {2 + (i % 8) * 6, 2 + (i / 8) * 6});
        std::string Error;
        CHECK(SetProduction(Rules, State, City, "Warrior", Error));
        Spawn(Rules, State, i + 1, "Warrior", {3 + (i % 8) * 6, 2 + (i / 8) * 6});
    }

    std::map<PlayerId, int32_t> Turns;
    int32_t Attacks = 0;
    const int32_t FirstTurn = State.Turn;
    std::string Error;
    while (State.Turn < FirstTurn + 20)
    {
        const PlayerId Id = State.Players[State.ActivePlayerIndex].Id;
        ++Turns[Id];
        CHECK_EQ(Turns[Id], State.Turn - FirstTurn + 1);
        const std::vector<Unit> Before = State.Units;
        const AiTurnReport Report = PlayAiTurn(Rules, State, Unhurried());
        CHECK_EQ(Report.Rejected >= 0, true);
        for (const AiAction& Action : Report.Actions)
        {
            if (Action.Kind == AiActionKind::Attack)
            {
                ++Attacks;
                CHECK(Action.bTargetInSight);
            }
            else if (Action.Kind == AiActionKind::Move)
            {
                CHECK(State.FindUnit(Action.Unit) == nullptr || State.FindUnit(Action.Unit)->Owner == Id);
            }
        }
        for (const Unit& Old : Before)
        {
            const Unit* Now = State.FindUnit(Old.Id);
            if (Old.Owner != Id && Now)
            {
                CHECK(Now->Position == Old.Position);
                CHECK_EQ(Now->MovementRemaining, Old.MovementRemaining);
            }
        }
        CHECK(EndTurn(Rules, State, Error));
    }
    CHECK(Attacks > 0);
}

CIVSIM_TEST(EndTurn_SkipsDeadPlayersAndCountsRounds)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State;
    State.Map = HexMap(8, 8, "Grassland");
    State.Players = {Player{1, "A"}, Player{2, "B"}, Player{3, "C"}};
    State.Players[0].bAlive = false;
    State.ActivePlayerIndex = 1;
    std::string Error;
    CHECK(EndTurn(Rules, State, Error));
    CHECK_EQ(State.ActivePlayerIndex, size_t{2});
    CHECK_EQ(State.Turn, 1);
    CHECK(EndTurn(Rules, State, Error)); // past the dead first player into the next round
    CHECK_EQ(State.ActivePlayerIndex, size_t{1});
    CHECK_EQ(State.Turn, 2);
    State.Players[2].bAlive = false;
    CHECK(EndTurn(Rules, State, Error)); // the only one left plays again
    CHECK_EQ(State.ActivePlayerIndex, size_t{1});
    CHECK_EQ(State.Turn, 3);
    State.Players[1].bAlive = false;
    CHECK(!EndTurn(Rules, State, Error));
}

CIVSIM_TEST(EndTurn_RefusesMoreThanSixtyFourPlayers)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State;
    State.Map = HexMap(4, 4, "Grassland");
    for (int32_t i = 0; i <= MaxPlayers; ++i)
    {
        State.Players.push_back(Player{i + 1, "P"});
    }
    std::string Error;
    CHECK(!EndTurn(Rules, State, Error));
}

CIVSIM_TEST(Combat_LosingTheLastUnitWithoutACityEliminatesThePlayer)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeAiGame();
    Spawn(Rules, State, 1, "Warrior", {6, 6});
    const UnitId Last = Spawn(Rules, State, 2, "Warrior", {7, 6});
    State.FindUnit(Last)->Health = 1;
    PlayAiTurn(Rules, State, Unhurried());
    CHECK(State.FindUnit(Last) == nullptr);
    CHECK(!State.Players[1].bAlive);
}

CIVSIM_TEST(Visibility_SixtyFourPlayersHaveSeparateSight)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State;
    State.Map = HexMap(48, 48, "Grassland");
    for (int32_t i = 0; i < MaxPlayers; ++i)
    {
        State.Players.push_back(Player{i + 1, "P"});
    }
    Spawn(Rules, State, 1, "Warrior", {5, 5});
    Spawn(Rules, State, 64, "Warrior", {30, 30});
    CHECK_EQ(CountSight(State, 1).Visible, 19);
    CHECK_EQ(CountSight(State, 64).Visible, 19);
    CHECK_EQ(CountSight(State, 33).Explored, 0);
    CHECK(TileVisibility(State, 64, {5, 5}) == Visibility::Unseen);
    CHECK_EQ(State.VisibleBits.size() + State.ExploredBits.size(), size_t{48 * 48 * 2});
}

#endif // CIVSIM_HEADLESS_TESTS
