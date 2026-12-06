#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Cities.h"
#include "CivSim/TurnLoop.h"
#include "Fixtures.h"

using namespace CivSim;
using CivSimTest::LoadShippedRules;
using CivSimTest::MakeTwoPlayerGame;

// Specs: Docs/specs/city.md and Docs/specs/borders.md. These use the shipped tables.

namespace {

CityId Found(const RuleTables& Rules, GameState& State, PlayerId Owner, HexCoord At)
{
    std::string Error;
    const UnitId Settler = SpawnUnit(Rules, State, Owner, "Settler", At);
    const CityId Id = Settler == NoUnit ? NoCity : FoundCity(Rules, State, Settler, Error);
    if (Id == NoCity)
    {
        CivSimTest::Fail(__FILE__, __LINE__, "fixture founding failed: " + Error);
    }
    return Id;
}

// Runs whole rounds, so that player 1's cities take Count turns.
void Rounds(const RuleTables& Rules, GameState& State, int32_t Count)
{
    std::string Error;
    for (int32_t i = 0; i < Count * 2; ++i)
    {
        if (!EndTurn(Rules, State, Error))
        {
            CivSimTest::Fail(__FILE__, __LINE__, Error);
        }
    }
}

int32_t Territory(const GameState& State, CityId Id)
{
    int32_t Count = 0;
    for (int32_t R = 0; R < State.Map.GetHeight(); ++R)
    {
        for (int32_t Q = 0; Q < State.Map.GetWidth(); ++Q)
        {
            Count += State.Map.TileAt({Q, R})->OwnerCity == Id ? 1 : 0;
        }
    }
    return Count;
}

// The shipped tables with production taken from tile yields instead of the flat amount.
RuleTables YieldProductionRules()
{
    RuleTables Rules = LoadShippedRules();
    Rules.Constants.CityFlatProduction = 0;
    return Rules;
}

} // namespace

CIVSIM_TEST(Yields_FollowTerrainFeatureAndRiver)
{
    const RuleTables Rules = LoadShippedRules();
    HexMap Map(4, 4, "Grassland");
    Map.SetTerrain({1, 0}, "Hills");
    Map.SetFeature({1, 0}, "Forest");
    Map.SetTerrain({2, 0}, "Plains");
    Map.SetFeature({2, 0}, "Jungle");
    Map.SetRiver({0, 2}, 0);

    CHECK_EQ(TileYields(Rules, Map, {0, 0}).Food, 2);
    CHECK_EQ(TileYields(Rules, Map, {1, 0}).Food, 1);       // forest replaces
    CHECK_EQ(TileYields(Rules, Map, {1, 0}).Production, 1);
    CHECK_EQ(TileYields(Rules, Map, {2, 0}).Food, 2);       // jungle adds
    CHECK_EQ(TileYields(Rules, Map, {2, 0}).Production, 0);
    CHECK_EQ(TileYields(Rules, Map, {0, 2}).Gold, 1);
    CHECK_EQ(TileYields(Rules, Map, {1, 2}).Gold, 1);       // the other bank
}

CIVSIM_TEST(Cities_FoundingConsumesTheSettlerAndClaimsSevenTiles)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});

    CHECK(State.Units.empty());
    CHECK_EQ(State.FindCity(Id)->Population, 1);
    CHECK_EQ(Territory(State, Id), 7);
    CHECK_EQ(State.FindCity(Id)->Buildings.size(), size_t{1}); // palace in the first city
    const Yields Y = CityYields(Rules, State, Id);
    CHECK_EQ(Y.Food, 5); // with the flat city food
    CHECK_EQ(Y.Production, 4);
    CHECK_EQ(Y.Gold, 3);
    CHECK_EQ(Y.Culture, 1);
}

CIVSIM_TEST(Cities_FoundingRejectsBadPlacesAndUnits)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    Found(Rules, State, 1, {6, 6});
    std::string Error;

    const UnitId Near = SpawnUnit(Rules, State, 1, "Settler", {8, 6}); // 2 away
    CHECK(FoundCity(Rules, State, Near, Error) == NoCity);
    CHECK_EQ(Error, std::string("too close to another city"));
    State.FindUnit(Near)->Position = {9, 6}; // 3 away
    State.FindUnit(Near)->MovementRemaining = 0;
    CHECK(FoundCity(Rules, State, Near, Error) == NoCity);
    State.FindUnit(Near)->MovementRemaining = 1;
    const CityId Second = FoundCity(Rules, State, Near, Error);
    CHECK(Second != NoCity);
    CHECK(State.FindCity(Second)->Buildings.empty());

    const UnitId Warrior = SpawnUnit(Rules, State, 1, "Warrior", {1, 1});
    CHECK(FoundCity(Rules, State, Warrior, Error) == NoCity);
    CHECK(!Error.empty());
}

CIVSIM_TEST(Cities_FoundingAsAnActionNeedsTheOwnersTurn)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const UnitId Settler = SpawnUnit(Rules, State, 2, "Settler", {6, 6});
    std::string Error;

    CHECK(FoundCityRefusal(Rules, State, Settler).empty());
    CHECK_EQ(TryFoundCity(Rules, State, Settler, Error), NoCity); // player 1 is active
    CHECK_EQ(Error, std::string("it is not that unit's player's turn"));
    CHECK(State.FindUnit(Settler) != nullptr);

    CHECK(EndTurn(Rules, State, Error));
    CHECK(TryFoundCity(Rules, State, Settler, Error) != NoCity);
    CHECK_EQ(CitySiteRefusal(Rules, State, 2, {6, 6}), std::string("there is already a city here"));
    CHECK_EQ(CitySiteRefusal(Rules, State, 2, {8, 6}), std::string("too close to another city"));
    CHECK(CitySiteRefusal(Rules, State, 2, {9, 6}).empty());
    State.Map.SetTerrain({12, 12}, "Ocean");
    CHECK_EQ(CitySiteRefusal(Rules, State, 2, {12, 12}), std::string("cities can only be founded on land"));
}

CIVSIM_TEST(Cities_GrowthThresholdRisesWithSize)
{
    const RuleTables Rules = LoadShippedRules();
    CHECK_EQ(GrowthThreshold(Rules, 1), 15);
    CHECK_EQ(GrowthThreshold(Rules, 2), 24);
    CHECK_EQ(GrowthThreshold(Rules, 3), 33);
}

CIVSIM_TEST(Cities_GrowWhenTheFoodStoreFillsAndEmptyIt)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6}); // surplus 3 a turn

    Rounds(Rules, State, 4);
    CHECK_EQ(State.FindCity(Id)->Population, 1);
    CHECK_EQ(State.FindCity(Id)->Food, 12);
    Rounds(Rules, State, 1);
    CHECK_EQ(State.FindCity(Id)->Population, 2);
    CHECK_EQ(State.FindCity(Id)->Food, 0);
    CHECK_EQ(State.Players[0].Gold, 15);
}

CIVSIM_TEST(Cities_ANewCityGrowsOnTheExpectedTurnsAndSaysSo)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});

    std::vector<int32_t> GrewOn; // the city's own turns, counted from founding
    for (int32_t Turn = 1; Turn <= 24; ++Turn)
    {
        const CityTurnResult Result = ProcessCityTurn(Rules, State, Id);
        if (Result.bGrew)
        {
            GrewOn.push_back(Turn);
        }
    }
    CHECK_EQ(GrewOn.size(), size_t{3});
    CHECK(GrewOn == (std::vector<int32_t>{5, 13, 24}));
    CHECK_EQ(State.FindCity(Id)->Population, 4);
}

CIVSIM_TEST(Cities_StarveWithoutFood)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    State.Map = HexMap(16, 16, "Desert");
    const CityId Id = Found(Rules, State, 1, {6, 6});
    State.FindCity(Id)->Population = 2;

    CHECK(WorkedTiles(Rules, State, Id).empty());
    CHECK_EQ(CityYields(Rules, State, Id).Production, 6); // centre 1, palace 3, two idle citizens
    Rounds(Rules, State, 1);
    CHECK_EQ(State.FindCity(Id)->Population, 1);
}

CIVSIM_TEST(Cities_BuildAMonument)
{
    const RuleTables Rules = YieldProductionRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Monument", Error));
    CHECK(!SetProduction(Rules, State, Id, "Palace", Error));
    CHECK(!SetProduction(Rules, State, Id, "Settler", Error)); // too small

    Rounds(Rules, State, 9);
    CHECK_EQ(State.FindCity(Id)->Buildings.size(), size_t{1});
    Rounds(Rules, State, 2);
    CHECK_EQ(State.FindCity(Id)->Buildings.size(), size_t{2});
    CHECK(State.FindCity(Id)->Producing.empty());
    CHECK_EQ(CityYields(Rules, State, Id).Culture, 3);
}

CIVSIM_TEST(Cities_SettlersUseSurplusFoodAndStopGrowth)
{
    const RuleTables Rules = YieldProductionRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    State.FindCity(Id)->Population = 2;
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Settler", Error));

    Rounds(Rules, State, 1);
    CHECK_EQ(State.FindCity(Id)->Production, 7); // 4 production and 3 surplus food
    CHECK_EQ(State.FindCity(Id)->Food, 0);
    Rounds(Rules, State, 17);
    CHECK_EQ(State.Units.size(), size_t{1});
    CHECK_EQ(State.Units[0].Type, std::string("Settler"));
    CHECK_EQ(State.FindCity(Id)->Population, 2);
}

CIVSIM_TEST(Cities_AddTheFlatAmountEachOwnTurnAndRepeatTheUnit)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Warrior", Error));

    CHECK(EndTurn(Rules, State, Error)); // the other player's turn: nothing for this city
    CHECK_EQ(State.FindCity(Id)->Production, 0);
    CHECK(EndTurn(Rules, State, Error));
    CHECK_EQ(State.FindCity(Id)->Production, 2);

    Rounds(Rules, State, 18);
    CHECK_EQ(State.Units.size(), size_t{0});
    CHECK_EQ(State.FindCity(Id)->Production, 38);
    Rounds(Rules, State, 1);
    CHECK_EQ(State.Units.size(), size_t{1});
    CHECK_EQ(State.Units[0].Owner, 1);
    CHECK(State.Units[0].Position == (HexCoord{6, 6}));
    CHECK_EQ(State.FindCity(Id)->Production, 0);
    CHECK_EQ(State.FindCity(Id)->Producing, std::string("Warrior"));
}

CIVSIM_TEST(Cities_CarryExtraProductionOver)
{
    RuleTables Rules = LoadShippedRules();
    Rules.Constants.CityFlatProduction = 15;
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Warrior", Error));

    Rounds(Rules, State, 3); // 45 of 40
    CHECK_EQ(State.Units.size(), size_t{1});
    CHECK_EQ(State.FindCity(Id)->Production, 5);
}

CIVSIM_TEST(Cities_PlaceAUnitBesideAFullCityTile)
{
    RuleTables Rules = LoadShippedRules();
    Rules.Constants.CityFlatProduction = 40;
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    State.Map.SetTerrain({7, 6}, "Coast"); // the first neighbour is water
    CHECK(SpawnUnit(Rules, State, 1, "Warrior", {6, 6}) != NoUnit);
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Warrior", Error));

    Rounds(Rules, State, 1);
    CHECK_EQ(State.Units.size(), size_t{2});
    CHECK(State.Units[1].Position == HexNeighbors({6, 6})[1]);
}

CIVSIM_TEST(Cities_HoldAFinishedUnitWhileBlocked)
{
    RuleTables Rules = LoadShippedRules();
    Rules.Constants.CityFlatProduction = 25;
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    const UnitId Guard = SpawnUnit(Rules, State, 1, "Warrior", {6, 6});
    for (const HexCoord Next : HexNeighbors({6, 6}))
    {
        CHECK(SpawnUnit(Rules, State, 1, "Warrior", Next) != NoUnit);
    }
    std::string Error;
    CHECK(SetProduction(Rules, State, Id, "Warrior", Error));

    Rounds(Rules, State, 6);
    CHECK_EQ(State.Units.size(), size_t{7});
    CHECK_EQ(State.FindCity(Id)->Production, 50); // finished on the second turn, then nothing more
    const CityTurnResult Held = ProcessCityTurn(Rules, State, Id);
    CHECK(Held.bBlocked);
    CHECK_EQ(Held.Built, NoUnit);

    State.FindUnit(Guard)->Position = {1, 1};
    const CityTurnResult Freed = ProcessCityTurn(Rules, State, Id);
    CHECK(!Freed.bBlocked);
    CHECK(State.FindUnit(Freed.Built) != nullptr);
    CHECK(State.FindUnit(Freed.Built)->Position == (HexCoord{6, 6}));
    CHECK_EQ(State.FindCity(Id)->Production, 10);
}

CIVSIM_TEST(Cities_TwoCitiesNeverWorkTheSameTile)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId First = Found(Rules, State, 1, {4, 6});
    const CityId Second = Found(Rules, State, 1, {8, 6});
    for (int32_t R = 0; R < 16; ++R)
    {
        for (int32_t Q = 0; Q < 16; ++Q)
        {
            if (State.Map.TileAt({Q, R})->OwnerCity == NoCity)
            {
                State.Map.TileAt({Q, R})->OwnerCity = First;
            }
        }
    }
    State.FindCity(First)->Population = 12;
    State.FindCity(Second)->Population = 12;

    const auto A = WorkedTiles(Rules, State, First);
    const auto B = WorkedTiles(Rules, State, Second);
    CHECK_EQ(A.size(), size_t{12});
    for (const HexCoord C : B)
    {
        for (const HexCoord Other : A)
        {
            CHECK(C != Other);
        }
        CHECK(HexDistance(C, {8, 6}) <= 3);
    }
}

CIVSIM_TEST(Borders_CostsRise)
{
    const RuleTables Rules = LoadShippedRules();
    CHECK_EQ(CultureTileCost(Rules, 0), 15);
    CHECK_EQ(CultureTileCost(Rules, 1), 25);
    CHECK_EQ(CultureTileCost(Rules, 2), 40);
    CHECK_EQ(BuyTileCost(Rules, 0), 50);
    CHECK_EQ(BuyTileCost(Rules, 1), 55);
}

CIVSIM_TEST(Borders_CultureClaimsATile)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6}); // culture 1 a turn

    Rounds(Rules, State, 14);
    CHECK_EQ(Territory(State, Id), 7);
    const auto Next = NextCultureTile(Rules, State, Id);
    CHECK(Next.has_value());
    CHECK_EQ(HexDistance(*Next, {6, 6}), 2);
    Rounds(Rules, State, 1);
    CHECK_EQ(Territory(State, Id), 8);
    CHECK_EQ(State.Map.TileAt(*Next)->OwnerCity, Id);
    CHECK_EQ(State.FindCity(Id)->Culture, 0);
}

CIVSIM_TEST(Borders_BuyingATileSpendsGold)
{
    const RuleTables Rules = LoadShippedRules();
    GameState State = MakeTwoPlayerGame(16, 16);
    const CityId Id = Found(Rules, State, 1, {6, 6});
    std::string Error;

    CHECK(!BuyTile(Rules, State, Id, {8, 6}, Error)); // no gold
    State.Players[0].Gold = 200;
    CHECK(!BuyTile(Rules, State, Id, {7, 6}, Error));  // already owned
    CHECK(!BuyTile(Rules, State, Id, {9, 6}, Error));  // not touching yet
    CHECK(BuyTile(Rules, State, Id, {8, 6}, Error));
    CHECK(BuyTile(Rules, State, Id, {9, 6}, Error));
    CHECK(!BuyTile(Rules, State, Id, {10, 6}, Error)); // beyond buying distance
    CHECK_EQ(State.Players[0].Gold, 200 - 50 - 55);
    CHECK_EQ(Territory(State, Id), 9);
}

#endif // CIVSIM_HEADLESS_TESTS
