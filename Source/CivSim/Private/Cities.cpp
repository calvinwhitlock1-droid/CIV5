#include "CivSim/Cities.h"

#include "CivSim/Visibility.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

namespace CivSim {

namespace {

// Weights of this project's automatic citizen assignment (not a rule taken from the game).
constexpr int32_t FoodWeight = 3;
constexpr int32_t ProductionWeight = 2;
constexpr int32_t GoldWeight = 1;

// All coordinates within Radius steps of Center, in HexCoord order.
std::vector<HexCoord> TilesWithin(HexCoord Center, int32_t Radius)
{
    std::vector<HexCoord> Result;
    for (int32_t Q = -Radius; Q <= Radius; ++Q)
    {
        for (int32_t R = std::max(-Radius, -Q - Radius); R <= std::min(Radius, -Q + Radius); ++R)
        {
            Result.push_back({Center.Q + Q, Center.R + R});
        }
    }
    return Result;
}

// floor(Value ^ (Percent / 100)), tolerant of rounding just below a whole number.
int32_t FloorPower(int32_t Value, int32_t Percent)
{
    return Value <= 0 ? 0 : static_cast<int32_t>(std::floor(std::pow(static_cast<double>(Value), Percent / 100.0) + 1e-9));
}

int32_t RoundDown(int32_t Value, int32_t Step)
{
    return Step > 0 ? Value - Value % Step : Value;
}

bool OwnedBy(const GameState& State, const Tile& T, PlayerId Owner)
{
    const City* C = State.FindCity(T.OwnerCity);
    return C && C->Owner == Owner;
}

bool TouchesTerritory(const GameState& State, HexCoord Coord, CityId Id)
{
    for (const HexCoord Next : HexNeighbors(Coord))
    {
        const Tile* T = State.Map.TileAt(Next);
        if (T && T->OwnerCity == Id)
        {
            return true;
        }
    }
    return false;
}

bool IsWorkable(const RuleTables& Rules, const HexMap& Map, HexCoord Coord)
{
    const Tile* T = Map.TileAt(Coord);
    const TerrainRule* Terrain = T ? Rules.FindTerrain(T->Terrain) : nullptr;
    if (!Terrain || !Terrain->bPassable)
    {
        return false;
    }
    const FeatureRule* Feature = T->Feature.empty() ? nullptr : Rules.FindFeature(T->Feature);
    return T->Feature.empty() || (Feature && Feature->bPassable);
}

void Add(Yields& Total, const Yields& More)
{
    Total.Food += More.Food;
    Total.Production += More.Production;
    Total.Gold += More.Gold;
    Total.Culture += More.Culture;
}

// The city tile if the new unit may stand there, otherwise the first adjacent land tile
// where it may, in neighbour order. NoUnit when there is none.
UnitId SpawnFromCity(const RuleTables& Rules, GameState& State, PlayerId Owner, const std::string& Type, HexCoord Center)
{
    UnitId Id = SpawnUnit(Rules, State, Owner, Type, Center);
    for (const HexCoord Next : HexNeighbors(Center))
    {
        if (Id == NoUnit && !IsWater(Rules, State.Map, Next))
        {
            Id = SpawnUnit(Rules, State, Owner, Type, Next);
        }
    }
    return Id;
}

} // namespace

Yields TileYields(const RuleTables& Rules, const HexMap& Map, HexCoord Coord)
{
    Yields Result;
    const Tile* T = Map.TileAt(Coord);
    const TerrainRule* Terrain = T ? Rules.FindTerrain(T->Terrain) : nullptr;
    if (!Terrain)
    {
        return Result;
    }
    Result = {Terrain->Food, Terrain->Production, Terrain->Gold, 0};
    if (const FeatureRule* Feature = T->Feature.empty() ? nullptr : Rules.FindFeature(T->Feature))
    {
        const Yields Own = {Feature->Food, Feature->Production, Feature->Gold, 0};
        if (Feature->bReplacesYields)
        {
            Result = Own;
        }
        else
        {
            Add(Result, Own);
        }
    }
    if (T->RiverEdges != 0)
    {
        Result.Gold += Rules.Constants.RiverGold;
    }
    Result.Food = std::max(Result.Food, 0);
    Result.Production = std::max(Result.Production, 0);
    Result.Gold = std::max(Result.Gold, 0);
    return Result;
}

std::string CitySiteRefusal(const RuleTables& Rules, const GameState& State, PlayerId Owner, HexCoord Coord)
{
    const Tile* T = State.Map.TileAt(Coord);
    if (!T || IsWater(Rules, State.Map, Coord))
    {
        return "cities can only be founded on land";
    }
    for (const City& C : State.Cities)
    {
        if (C.Position == Coord)
        {
            return "there is already a city here";
        }
    }
    for (const City& C : State.Cities)
    {
        if (HexDistance(C.Position, Coord) <= Rules.Constants.MinCityRange)
        {
            return "too close to another city";
        }
    }
    if (T->OwnerCity != NoCity && !OwnedBy(State, *T, Owner))
    {
        return "inside another player's territory";
    }
    return "";
}

std::string FoundCityRefusal(const RuleTables& Rules, const GameState& State, UnitId SettlerId)
{
    const Unit* Settler = State.FindUnit(SettlerId);
    const UnitTypeRule* Type = Settler ? Rules.FindUnitType(Settler->Type) : nullptr;
    if (!Type || !Type->bFoundsCities)
    {
        return "this unit cannot found a city";
    }
    if (Settler->MovementRemaining <= 0)
    {
        return "no movement left";
    }
    return CitySiteRefusal(Rules, State, Settler->Owner, Settler->Position);
}

CityId TryFoundCity(const RuleTables& Rules, GameState& State, UnitId SettlerId, std::string& OutError)
{
    const Unit* Settler = State.FindUnit(SettlerId);
    if (Settler && (State.ActivePlayerIndex >= State.Players.size()
            || State.Players[State.ActivePlayerIndex].Id != Settler->Owner))
    {
        OutError = "it is not that unit's player's turn";
        return NoCity;
    }
    return FoundCity(Rules, State, SettlerId, OutError);
}

CityId FoundCity(const RuleTables& Rules, GameState& State, UnitId SettlerId, std::string& OutError)
{
    OutError = FoundCityRefusal(Rules, State, SettlerId);
    if (!OutError.empty())
    {
        return NoCity;
    }
    const Unit* Settler = State.FindUnit(SettlerId);
    const HexCoord At = Settler->Position;
    const PlayerId Owner = Settler->Owner;

    City NewCity;
    NewCity.Owner = Owner;
    NewCity.Position = At;
    NewCity.Population = Rules.Constants.InitialPopulation;
    NewCity.Id = 1;
    bool bFirst = true;
    for (const City& C : State.Cities)
    {
        NewCity.Id = std::max(NewCity.Id, C.Id + 1);
        bFirst = bFirst && C.Owner != Owner;
    }
    if (bFirst)
    {
        for (const auto& [Name, Building] : Rules.Buildings)
        {
            if (Building.bCapitalOnly)
            {
                NewCity.Buildings.push_back(Name);
            }
        }
    }

    State.Map.TileAt(At)->OwnerCity = NewCity.Id;
    for (const HexCoord Coord : TilesWithin(At, Rules.Constants.InitialCityRadius))
    {
        if (Tile* T = State.Map.TileAt(Coord); T && T->OwnerCity == NoCity)
        {
            T->OwnerCity = NewCity.Id;
        }
    }

    State.Units.erase(std::remove_if(State.Units.begin(), State.Units.end(),
                          [SettlerId](const Unit& U) { return U.Id == SettlerId; }),
        State.Units.end());
    State.Cities.push_back(NewCity);
    UpdateVisibility(Rules, State, Owner);
    return NewCity.Id;
}

std::vector<HexCoord> WorkedTiles(const RuleTables& Rules, const GameState& State, CityId Id)
{
    const City* Wanted = State.FindCity(Id);
    if (!Wanted)
    {
        return {};
    }

    // A tile is worked by one city only, so earlier cities of the same owner choose first.
    std::set<HexCoord> Taken;
    for (const City& C : State.Cities)
    {
        Taken.insert(C.Position);
    }
    for (const City& C : State.Cities)
    {
        if (C.Owner != Wanted->Owner)
        {
            continue;
        }
        std::vector<std::pair<int32_t, HexCoord>> Choices; // (negated score, tile)
        for (const HexCoord Coord : TilesWithin(C.Position, Rules.Constants.CityWorkRadius))
        {
            const Tile* T = State.Map.TileAt(Coord);
            if (!T || Taken.count(Coord) || !OwnedBy(State, *T, C.Owner) || !IsWorkable(Rules, State.Map, Coord)
                || IsEnemyTile(State, C.Owner, Coord))
            {
                continue;
            }
            const Yields Y = TileYields(Rules, State.Map, Coord);
            const int32_t Score = FoodWeight * Y.Food + ProductionWeight * Y.Production + GoldWeight * Y.Gold;
            // A citizen without a tile still produces, so a poorer tile is not worth working.
            if (Score > ProductionWeight * Rules.Constants.UnemployedProduction)
            {
                Choices.push_back({-Score, Coord});
            }
        }
        std::sort(Choices.begin(), Choices.end());
        std::vector<HexCoord> Result;
        for (size_t i = 0; i < Choices.size() && static_cast<int32_t>(Result.size()) < C.Population; ++i)
        {
            Result.push_back(Choices[i].second);
            Taken.insert(Choices[i].second);
        }
        if (C.Id == Id)
        {
            return Result;
        }
    }
    return {};
}

Yields CityYields(const RuleTables& Rules, const GameState& State, CityId Id)
{
    const City* C = State.FindCity(Id);
    if (!C)
    {
        return {};
    }
    Yields Total = TileYields(Rules, State.Map, C->Position);
    Total.Food = std::max(Total.Food, Rules.Constants.CenterMinFood) + Rules.Constants.CityFlatFood;
    Total.Production = std::max(Total.Production, Rules.Constants.CenterMinProduction);

    const std::vector<HexCoord> Worked = WorkedTiles(Rules, State, Id);
    for (const HexCoord Coord : Worked)
    {
        Add(Total, TileYields(Rules, State.Map, Coord));
    }
    const int32_t Unemployed = C->Population - static_cast<int32_t>(Worked.size());
    Total.Production += std::max(Unemployed, 0) * Rules.Constants.UnemployedProduction;

    for (const std::string& Name : C->Buildings)
    {
        if (const BuildingRule* B = Rules.FindBuilding(Name))
        {
            Add(Total, {B->Food, B->Production, B->Gold, B->Culture});
        }
    }
    return Total;
}

int32_t GrowthThreshold(const RuleTables& Rules, int32_t Population)
{
    const RuleConstants& K = Rules.Constants;
    const int32_t Extra = std::max(Population - 1, 0);
    return K.GrowthBase + K.GrowthMultiplier * Extra + FloorPower(Extra, K.GrowthExponentPercent);
}

int32_t CultureTileCost(const RuleTables& Rules, int32_t TilesFromCulture)
{
    const RuleConstants& K = Rules.Constants;
    return RoundDown(
        K.CultureFirstPlotCost + FloorPower(K.CulturePlotMultiplier * TilesFromCulture, K.CulturePlotExponentPercent),
        K.CulturePlotRounding);
}

int32_t BuyTileCost(const RuleTables& Rules, int32_t TilesBought)
{
    const RuleConstants& K = Rules.Constants;
    return RoundDown(K.BuyPlotBaseCost + K.BuyPlotCostPerPurchase * TilesBought, K.BuyPlotRounding);
}

std::optional<HexCoord> NextCultureTile(const RuleTables& Rules, const GameState& State, CityId Id)
{
    const City* C = State.FindCity(Id);
    if (!C)
    {
        return std::nullopt;
    }
    const RuleConstants& K = Rules.Constants;
    std::optional<HexCoord> Best;
    int32_t BestScore = 0;
    for (const HexCoord Coord : TilesWithin(C->Position, K.MaxAcquireDistance))
    {
        const Tile* T = State.Map.TileAt(Coord);
        if (!T || T->OwnerCity != NoCity || !TouchesTerritory(State, Coord, Id))
        {
            continue;
        }
        const TerrainRule* Terrain = Rules.FindTerrain(T->Terrain);
        if (!Terrain)
        {
            continue;
        }
        const FeatureRule* Feature = T->Feature.empty() ? nullptr : Rules.FindFeature(T->Feature);
        const Yields Y = TileYields(Rules, State.Map, Coord);
        const int32_t Score = (Terrain->InfluenceCost + (Feature ? Feature->InfluenceCost : 0)) * K.InfluenceTerrainWeight
            + HexDistance(C->Position, Coord) * K.InfluenceDistanceWeight
            + (Terrain->Water != LandTerrain ? K.InfluenceWaterCost : 0)
            - (Y.Food + Y.Production + Y.Gold) * K.InfluenceYieldBonus;
        if (!Best || Score < BestScore)
        {
            Best = Coord;
            BestScore = Score;
        }
    }
    return Best;
}

bool BuyTile(const RuleTables& Rules, GameState& State, CityId Id, HexCoord Coord, std::string& OutError)
{
    City* C = State.FindCity(Id);
    Player* P = C ? State.FindPlayer(C->Owner) : nullptr;
    Tile* T = State.Map.TileAt(Coord);
    if (!C || !P || !T)
    {
        OutError = "unknown city or tile";
        return false;
    }
    if (T->OwnerCity != NoCity)
    {
        OutError = "tile is already owned";
        return false;
    }
    if (HexDistance(C->Position, Coord) > Rules.Constants.MaxBuyDistance || !TouchesTerritory(State, Coord, Id))
    {
        OutError = "tile is out of the city's reach";
        return false;
    }
    const int32_t Cost = BuyTileCost(Rules, C->TilesBought);
    if (P->Gold < Cost)
    {
        OutError = "not enough gold";
        return false;
    }
    P->Gold -= Cost;
    T->OwnerCity = Id;
    ++C->TilesBought;
    return true;
}

bool SetProduction(const RuleTables& Rules, GameState& State, CityId Id, const std::string& Item, std::string& OutError)
{
    City* C = State.FindCity(Id);
    if (!C)
    {
        OutError = "unknown city";
        return false;
    }
    if (!Item.empty())
    {
        if (const UnitTypeRule* Unit = Rules.FindUnitType(Item))
        {
            if (C->Population < Unit->MinCitySize)
            {
                OutError = "city is too small";
                return false;
            }
        }
        else if (const BuildingRule* Building = Rules.FindBuilding(Item))
        {
            if (Building->bCapitalOnly || std::find(C->Buildings.begin(), C->Buildings.end(), Item) != C->Buildings.end())
            {
                OutError = "building cannot be built here";
                return false;
            }
        }
        else
        {
            OutError = "unknown item '" + Item + "'";
            return false;
        }
    }
    if (C->Producing != Item)
    {
        C->Producing = Item;
        C->Production = 0;
    }
    return true;
}

int32_t CityProductionPerTurn(const RuleTables& Rules, const Yields& Output, int32_t FoodAsProduction)
{
    const int32_t Flat = Rules.Constants.CityFlatProduction;
    return Flat > 0 ? Flat : Output.Production + FoodAsProduction;
}

CityTurnResult ProcessCityTurn(const RuleTables& Rules, GameState& State, CityId Id)
{
    CityTurnResult Result;
    City* C = State.FindCity(Id);
    if (!C)
    {
        return Result;
    }
    Result.City = Id;
    const Yields Y = CityYields(Rules, State, Id);

    if (Player* P = State.FindPlayer(C->Owner))
    {
        P->Gold += Y.Gold;
    }

    // Culture: at most one new tile per turn.
    C->Culture += Y.Culture;
    const int32_t TileCost = CultureTileCost(Rules, C->TilesFromCulture);
    if (C->Culture >= TileCost)
    {
        if (const std::optional<HexCoord> Next = NextCultureTile(Rules, State, Id))
        {
            State.Map.TileAt(*Next)->OwnerCity = Id;
            C->Culture -= TileCost;
            ++C->TilesFromCulture;
        }
    }

    const UnitTypeRule* Unit = Rules.FindUnitType(C->Producing);
    const bool bCanBuild = !C->Producing.empty() && (!Unit || C->Population >= Unit->MinCitySize);

    // A unit finished on an earlier turn and still waiting for a tile.
    const bool bHeld = bCanBuild && Unit && C->Production >= Unit->Cost;

    // Food.
    int32_t Surplus = Y.Food - Rules.Constants.FoodPerPopulation * C->Population;
    int32_t FoodAsProduction = 0;
    if (bCanBuild && !bHeld && Unit && Unit->bFoodBuilds && Rules.Constants.CityFlatProduction <= 0 && Surplus > 0)
    {
        FoodAsProduction = Surplus;
        Surplus = 0;
    }
    C->Food += Surplus;
    if (C->Food >= GrowthThreshold(Rules, C->Population))
    {
        ++C->Population;
        C->Food = 0;
        Result.bGrew = true;
    }
    else if (C->Food < 0)
    {
        C->Population = std::max(C->Population - 1, 1);
        C->Food = 0;
    }

    // Production.
    const BuildingRule* Building = Unit ? nullptr : Rules.FindBuilding(C->Producing);
    if (!bCanBuild || (!Unit && !Building))
    {
        return Result;
    }
    const int32_t Cost = Unit ? Unit->Cost : Building->Cost;
    if (!bHeld) // a held unit gains nothing more
    {
        C->Production += CityProductionPerTurn(Rules, Y, FoodAsProduction);
    }
    if (C->Production < Cost)
    {
        return Result;
    }
    if (Unit)
    {
        Result.Built = SpawnFromCity(Rules, State, C->Owner, C->Producing, C->Position);
        if (Result.Built == NoUnit)
        {
            Result.bBlocked = true;
            return Result;
        }
        C->Production -= Cost; // the city goes on building the same unit
    }
    else
    {
        C->Buildings.push_back(C->Producing);
        C->Production -= Cost;
        C->Producing.clear();
    }
    return Result;
}

} // namespace CivSim
