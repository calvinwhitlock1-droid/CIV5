#include "CivSim/Ai.h"

#include "CivSim/Cities.h"
#include "CivSim/Movement.h"
#include "CivSim/Visibility.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <optional>
#include <random>
#include <tuple>

namespace CivSim {

// FOG RULE: the functions that decide (everything taking `View`) are given only
// MakePlayerView's result, never the real game. Hidden enemies are not in it, so they cannot
// be read. The real state is used only to carry out an action, which the rules may refuse.

namespace {

// Steps from Start to every tile connected to it over land the player knows they can enter.
// Units are ignored: they move.
std::map<HexCoord, int32_t> KnownPaths(const RuleTables& Rules, const GameState& View, PlayerId Id, HexCoord Start)
{
    std::map<HexCoord, int32_t> Steps{{Start, 0}};
    std::vector<HexCoord> Frontier{Start};
    for (int32_t Distance = 1; !Frontier.empty(); ++Distance)
    {
        std::vector<HexCoord> Next;
        for (const HexCoord At : Frontier)
        {
            for (const HexCoord To : HexNeighbors(At))
            {
                if (!Steps.count(To) && CanEnterTile(Rules, View, Id, To) && !IsWater(Rules, View.Map, To))
                {
                    Steps[To] = Distance;
                    Next.push_back(To);
                }
            }
        }
        Frontier = std::move(Next);
    }
    return Steps;
}

// Attack the weakest adjacent enemy: least health, then least strength, then lowest id.
std::optional<AiAction> ChooseAttack(const RuleTables& Rules, const GameState& View, const Unit& Mover)
{
    std::optional<AiAction> Best;
    std::tuple<int32_t, int32_t, UnitId> BestRank;
    for (const HexCoord Next : HexNeighbors(Mover.Position))
    {
        if (!AttackRefusal(Rules, View, Mover.Id, Next).empty())
        {
            continue;
        }
        const Unit* Enemy = EnemyUnitAt(Rules, View, Mover.Owner, Next);
        const UnitTypeRule* Type = Rules.FindUnitType(Enemy->Type);
        const std::tuple<int32_t, int32_t, UnitId> Rank{Enemy->Health, Type ? Type->CombatStrength : 0, Enemy->Id};
        if (!Best || Rank < BestRank)
        {
            AiAction Action;
            Action.Kind = AiActionKind::Attack;
            Action.Unit = Mover.Id;
            Action.Target = Next;
            Best = Action;
            BestRank = Rank;
        }
    }
    return Best;
}

// The move that brings the unit closest to Goal along known land, if any gets closer.
std::optional<AiAction> MoveTowards(const RuleTables& Rules, const GameState& View, const Unit& Mover, HexCoord Goal,
    const char* Why)
{
    const std::map<HexCoord, int32_t> ToGoal = KnownPaths(Rules, View, Mover.Owner, Goal);
    const auto Here = ToGoal.find(Mover.Position);
    if (Here == ToGoal.end())
    {
        return std::nullopt;
    }
    const std::map<HexCoord, int32_t> Costs = ComputeMovementCosts(Rules, View, Mover.Id);
    std::optional<std::tuple<int32_t, int32_t, HexCoord>> Best; // steps left, cost, tile
    for (const auto& [Coord, Cost] : Costs)
    {
        const auto Left = ToGoal.find(Coord);
        if (Coord == Mover.Position || Left == ToGoal.end() || Left->second >= Here->second
            || !CanEndOn(Rules, View, Mover.Owner, Mover.Type, Coord, Mover.Id))
        {
            continue;
        }
        const std::tuple<int32_t, int32_t, HexCoord> Rank{Left->second, Cost, Coord};
        if (!Best || Rank < *Best)
        {
            Best = Rank;
        }
    }
    if (!Best)
    {
        return std::nullopt;
    }
    AiAction Action;
    Action.Kind = AiActionKind::Move;
    Action.Unit = Mover.Id;
    Action.Target = std::get<2>(*Best);
    Action.Goal = Goal;
    Action.Why = Why;
    return Action;
}

// Unit priorities: attack; else head for the nearest visible enemy city that can be reached;
// else for the nearest visible enemy unit; else for a random explored land tile.
std::optional<AiAction> ChooseUnitAction(const RuleTables& Rules, const GameState& View, const Unit& Mover,
    std::mt19937& Random)
{
    if (const std::optional<AiAction> Attack = ChooseAttack(Rules, View, Mover))
    {
        return Attack;
    }
    if (Mover.MovementRemaining <= 0)
    {
        return std::nullopt;
    }
    const std::map<HexCoord, int32_t> FromHere = KnownPaths(Rules, View, Mover.Owner, Mover.Position);

    // The view holds other players' cities and units only where they are in sight.
    const auto Nearest = [&FromHere](const std::vector<HexCoord>& Places) -> std::optional<HexCoord>
    {
        std::optional<std::pair<int32_t, HexCoord>> Best;
        for (const HexCoord Place : Places)
        {
            const auto It = FromHere.find(Place);
            if (It != FromHere.end() && (!Best || std::make_pair(It->second, Place) < *Best))
            {
                Best = std::make_pair(It->second, Place);
            }
        }
        return Best ? std::optional<HexCoord>(Best->second) : std::nullopt;
    };

    std::vector<HexCoord> Cities;
    for (const City& C : View.Cities)
    {
        if (C.Owner != Mover.Owner)
        {
            Cities.push_back(C.Position);
        }
    }
    if (const std::optional<HexCoord> Goal = Nearest(Cities))
    {
        // Already beside it: hold there, cities cannot be attacked yet.
        return HexDistance(Mover.Position, *Goal) <= 1 ? std::nullopt : MoveTowards(Rules, View, Mover, *Goal, "enemy city");
    }

    std::vector<HexCoord> Enemies;
    for (const Unit& U : View.Units)
    {
        if (U.Owner != Mover.Owner)
        {
            Enemies.push_back(U.Position);
        }
    }
    if (const std::optional<HexCoord> Goal = Nearest(Enemies))
    {
        return MoveTowards(Rules, View, Mover, *Goal, "enemy unit");
    }

    std::vector<HexCoord> Known;
    for (const auto& [Coord, Steps] : FromHere)
    {
        if (Steps > 0)
        {
            Known.push_back(Coord);
        }
    }
    if (Known.empty())
    {
        return std::nullopt;
    }
    return MoveTowards(Rules, View, Mover, Known[Random() % Known.size()], "explored tile");
}

// What the known tiles around a site are worth. Tiles some city already owns add nothing.
int32_t SiteValue(const RuleTables& Rules, const GameState& View, HexCoord Site, const AiSettings& Settings)
{
    int32_t Value = 0;
    for (const HexCoord Coord : TilesInSight(View.Map, Site, Settings.SiteScoreRadius))
    {
        if (View.Map.TileAt(Coord)->OwnerCity == NoCity)
        {
            const Yields Y = TileYields(Rules, View.Map, Coord);
            Value += Settings.SiteFoodWeight * Y.Food + Settings.SiteProductionWeight * Y.Production
                + Settings.SiteGoldWeight * Y.Gold;
        }
    }
    return Value;
}

// True when, as far as the player knows, a city of theirs could be founded on Site.
bool IsKnownSite(const RuleTables& Rules, const GameState& View, PlayerId Id, HexCoord Site)
{
    if (!CitySiteRefusal(Rules, View, Id, Site).empty())
    {
        return false;
    }
    // A city too close may be out of sight while its starting territory is not, so keep away
    // from other players' borders.
    const int32_t Gap = Rules.Constants.MinCityRange - Rules.Constants.InitialCityRadius;
    for (const HexCoord Coord : TilesInSight(View.Map, Site, Gap))
    {
        const CityId Owner = View.Map.TileAt(Coord)->OwnerCity;
        const City* C = Owner == NoCity ? nullptr : View.FindCity(Owner);
        if (Owner != NoCity && (!C || C->Owner != Id)) // own cities are always in the view
        {
            return false;
        }
    }
    return true;
}

struct SiteChoice
{
    HexCoord Position;
    int32_t Value = 0;
    int32_t Score = 0; // value less the walk
};

// The best known site along the paths, if any. Mover, when given, must be able to end a
// move there.
std::optional<SiteChoice> BestSite(const RuleTables& Rules, const GameState& View, PlayerId Id,
    const std::map<HexCoord, int32_t>& Paths, const Unit* Mover, const AiSettings& Settings)
{
    std::optional<SiteChoice> Best;
    for (const auto& [Coord, Steps] : Paths) // in HexCoord order, so ties go to the first
    {
        if (Steps > Settings.SettleSearchSteps || !IsKnownSite(Rules, View, Id, Coord)
            || (Mover && Coord != Mover->Position
                && !CanEndOn(Rules, View, Id, Mover->Type, Coord, Mover->Id)))
        {
            continue;
        }
        const int32_t Value = SiteValue(Rules, View, Coord, Settings);
        const int32_t Score = Value - Steps * Settings.SiteStepPenalty;
        if (!Best || Score > Best->Score)
        {
            Best = SiteChoice{Coord, Value, Score};
        }
    }
    return Best;
}

// A settler founds where it stands if that is nearly as good as the best site it knows,
// else walks to the best. With no site known it walks to the edge of the explored land
// furthest from its own cities.
std::optional<AiAction> ChooseSettlerAction(const RuleTables& Rules, const GameState& View, const Unit& Mover,
    const AiSettings& Settings)
{
    if (Mover.MovementRemaining <= 0)
    {
        return std::nullopt;
    }
    const PlayerId Id = Mover.Owner;
    const std::map<HexCoord, int32_t> FromHere = KnownPaths(Rules, View, Id, Mover.Position);
    if (const std::optional<SiteChoice> Best = BestSite(Rules, View, Id, FromHere, &Mover, Settings))
    {
        if (Best->Position == Mover.Position
            || (IsKnownSite(Rules, View, Id, Mover.Position)
                && SiteValue(Rules, View, Mover.Position, Settings) * 100 >= Best->Value * Settings.SettleNowPercent))
        {
            AiAction Action;
            Action.Kind = AiActionKind::Found;
            Action.Unit = Mover.Id;
            Action.Target = Mover.Position;
            return Action;
        }
        return MoveTowards(Rules, View, Mover, Best->Position, "city site");
    }

    std::optional<std::tuple<int32_t, int32_t, HexCoord>> Edge; // (negated distance from home, steps, tile)
    for (const auto& [Coord, Steps] : FromHere)
    {
        bool bEdge = false;
        for (const HexCoord Next : HexNeighbors(Coord))
        {
            bEdge = bEdge || (View.Map.TileAt(Next) && TileVisibility(View, Id, Next) == Visibility::Unseen);
        }
        if (Steps == 0 || !bEdge)
        {
            continue;
        }
        int32_t Home = View.Map.GetWidth() + View.Map.GetHeight();
        for (const City& C : View.Cities)
        {
            if (C.Owner == Id)
            {
                Home = std::min(Home, HexDistance(C.Position, Coord));
            }
        }
        const std::tuple<int32_t, int32_t, HexCoord> Rank{-Home, Steps, Coord};
        if (!Edge || Rank < *Edge)
        {
            Edge = Rank;
        }
    }
    if (!Edge)
    {
        return std::nullopt;
    }
    return MoveTowards(Rules, View, Mover, std::get<2>(*Edge), "unexplored land");
}

// Whether the city should start a settler, or go on building one.
bool WantsSettler(const RuleTables& Rules, const GameState& View, const City& Own, int32_t Defenders,
    const AiSettings& Settings)
{
    const UnitTypeRule* Type = Rules.FindUnitType(Settings.SettlerUnit);
    if (!Type || !Type->bFoundsCities || Own.Population < Type->MinCitySize)
    {
        return false;
    }
    const bool bUnderWay = Own.Producing == Settings.SettlerUnit;
    if (!bUnderWay
        && (Defenders < Settings.SettlerEscortUnits || Own.Production > Settings.MaxDiscardedProduction))
    {
        return false;
    }
    int32_t Cities = 0;
    int32_t Settlers = 0; // alive, or being built by another city
    bool bThreatened = false; // an enemy in sight near the city
    for (const City& C : View.Cities)
    {
        if (C.Owner == Own.Owner)
        {
            ++Cities;
            Settlers += C.Id != Own.Id && C.Producing == Settings.SettlerUnit ? 1 : 0;
        }
    }
    for (const Unit& U : View.Units)
    {
        if (U.Owner == Own.Owner)
        {
            Settlers += U.Type == Settings.SettlerUnit ? 1 : 0;
            continue;
        }
        const UnitTypeRule* Enemy = Rules.FindUnitType(U.Type);
        bThreatened = bThreatened
            || (Enemy && Enemy->bCombat && HexDistance(U.Position, Own.Position) <= Settings.NearbyRadius);
    }
    // Dropping a settler loses what was put in, and defenders and enemies come and go: only
    // an undefended city gives up on one, and only while little is invested.
    if (bThreatened
        && (!bUnderWay || (Defenders == 0 && Own.Production * 100 < Type->Cost * Settings.KeepSettlerPercent)))
    {
        return false;
    }
    if (Settlers >= Settings.MaxSettlers || Cities + Settlers >= Settings.WantedCities)
    {
        return false;
    }
    const std::map<HexCoord, int32_t> FromCity = KnownPaths(Rules, View, Own.Owner, Own.Position);
    return BestSite(Rules, View, Own.Owner, FromCity, nullptr, Settings).has_value();
}

// Carries out one decision on the real game through the same calls a human's input uses.
void Apply(const RuleTables& Rules, GameState& State, PlayerId Id, AiAction& Action)
{
    switch (Action.Kind)
    {
    case AiActionKind::Attack:
        Action.bTargetInSight = TileVisibility(State, Id, Action.Target) == Visibility::Visible;
        Action.bAccepted = TryAttack(Rules, State, Action.Unit, Action.Target, Action.Attack, Action.Refusal);
        break;
    case AiActionKind::Move:
        Action.bAccepted = TryMoveUnit(Rules, State, Action.Unit, Action.Target);
        if (!Action.bAccepted)
        {
            Action.Refusal = "the tile cannot be reached";
        }
        break;
    case AiActionKind::Build:
        Action.bAccepted = SetProduction(Rules, State, Action.City, Action.Item, Action.Refusal);
        break;
    case AiActionKind::Found:
        Action.bTargetInSight = TileVisibility(State, Id, Action.Target) == Visibility::Visible;
        Action.City = TryFoundCity(Rules, State, Action.Unit, Action.Refusal);
        Action.bAccepted = Action.City != NoCity;
        break;
    }
}

} // namespace

GameState MakePlayerView(const GameState& State, PlayerId Id)
{
    GameState View;
    View.Map = State.Map;
    View.Players = State.Players;
    View.Turn = State.Turn;
    View.ActivePlayerIndex = State.ActivePlayerIndex;
    View.VisibleBits.assign(State.VisibleBits.size(), 0);
    View.ExploredBits.assign(State.ExploredBits.size(), 0);
    const uint64_t Mine = PlayerBit(State, Id);
    for (int32_t R = 0; R < State.Map.GetHeight(); ++R)
    {
        for (int32_t Q = 0; Q < State.Map.GetWidth(); ++Q)
        {
            const size_t Index = static_cast<size_t>(R) * State.Map.GetWidth() + Q;
            if (Index < State.ExploredBits.size())
            {
                View.VisibleBits[Index] = State.VisibleBits[Index] & Mine;
                View.ExploredBits[Index] = State.ExploredBits[Index] & Mine;
            }
            if (TileVisibility(State, Id, {Q, R}) == Visibility::Unseen)
            {
                *View.Map.TileAt({Q, R}) = Tile{};
            }
        }
    }
    for (const Unit& U : State.Units)
    {
        if (U.Owner == Id || TileVisibility(State, Id, U.Position) == Visibility::Visible)
        {
            View.Units.push_back(U);
        }
    }
    for (const City& C : State.Cities)
    {
        if (C.Owner == Id)
        {
            View.Cities.push_back(C);
        }
        else if (TileVisibility(State, Id, C.Position) == Visibility::Visible)
        {
            City Seen; // what is on the map, not what the city is doing
            Seen.Id = C.Id;
            Seen.Owner = C.Owner;
            Seen.Position = C.Position;
            View.Cities.push_back(Seen);
        }
    }
    return View;
}

std::string ChooseCityBuild(const RuleTables& Rules, const GameState& View, CityId Id, const AiSettings& Settings)
{
    const City* Own = View.FindCity(Id);
    if (!Own)
    {
        return "";
    }
    int32_t Nearby = 0;
    for (const Unit& U : View.Units)
    {
        if (U.Owner == Own->Owner && U.Type == Settings.BuildUnit
            && HexDistance(U.Position, Own->Position) <= Settings.NearbyRadius)
        {
            ++Nearby;
        }
    }
    if (WantsSettler(Rules, View, *Own, Nearby, Settings))
    {
        return Settings.SettlerUnit;
    }
    // A city never stays idle, and never repeats a settler that is no longer wanted.
    if (Nearby < Settings.WantedNearbyUnits || Own->Producing.empty() || Own->Producing == Settings.SettlerUnit)
    {
        return Settings.BuildUnit;
    }
    return Own->Producing;
}

AiTurnReport PlayAiTurn(const RuleTables& Rules, GameState& State, const AiSettings& Settings)
{
    AiTurnReport Report;
    if (State.ActivePlayerIndex >= State.Players.size())
    {
        return Report;
    }
    const Player& Active = State.Players[State.ActivePlayerIndex];
    if (!Active.bAi || !Active.bAlive)
    {
        return Report;
    }
    const PlayerId Id = Active.Id;
    Report.Player = Id;

    const auto Start = std::chrono::steady_clock::now();
    const auto Elapsed = [Start]
    {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Start).count();
    };
    // True when the turn must stop.
    const auto Capped = [&]
    {
        Report.bActionCapHit = static_cast<int32_t>(Report.Actions.size()) >= Settings.MaxActionsPerTurn;
        Report.bTimeCapHit = Elapsed() >= Settings.TimeBudgetMs;
        return Report.bActionCapHit || Report.bTimeCapHit;
    };
    const auto Do = [&](AiAction Action)
    {
        Apply(Rules, State, Id, Action);
        Report.Rejected += Action.bAccepted ? 0 : 1;
        Report.Actions.push_back(Action);
        return Action.bAccepted;
    };

    // Seeded by game seed, turn and player, so a run can be repeated.
    std::seed_seq Seeds{Settings.Seed, static_cast<uint32_t>(State.Turn), static_cast<uint32_t>(Id)};
    std::mt19937 Random(Seeds);

    std::vector<CityId> Cities;
    for (const City& C : State.Cities)
    {
        if (C.Owner == Id)
        {
            Cities.push_back(C.Id);
        }
    }
    std::vector<UnitId> Units;
    for (const Unit& U : State.Units)
    {
        if (U.Owner == Id)
        {
            Units.push_back(U.Id);
        }
    }

    // Settlers act first, so the action cap does not hold back founding.
    std::stable_partition(Units.begin(), Units.end(), [&](UnitId U)
    {
        const UnitTypeRule* Type = Rules.FindUnitType(State.FindUnit(U)->Type);
        return Type && Type->bFoundsCities;
    });

    GameState View = MakePlayerView(State, Id);
    bool bStale = false; // the view must be rebuilt after an action

    for (const CityId C : Cities)
    {
        if (Capped())
        {
            break;
        }
        if (bStale) // an earlier city may just have started the settler this one would
        {
            View = MakePlayerView(State, Id);
            bStale = false;
        }
        const std::string Wanted = ChooseCityBuild(Rules, View, C, Settings);
        if (Wanted != View.FindCity(C)->Producing)
        {
            AiAction Action;
            Action.Kind = AiActionKind::Build;
            Action.City = C;
            Action.Item = Wanted;
            Do(Action);
            bStale = true;
        }
    }

    for (const UnitId U : Units)
    {
        for (int32_t Step = 0; Step < Settings.MaxStepsPerUnit && !Report.bActionCapHit && !Report.bTimeCapHit; ++Step)
        {
            if (Capped())
            {
                break;
            }
            if (bStale)
            {
                View = MakePlayerView(State, Id);
                bStale = false;
            }
            const Unit* Mover = View.FindUnit(U);
            const UnitTypeRule* Type = Mover ? Rules.FindUnitType(Mover->Type) : nullptr;
            if (!Type || !(Type->bCombat || Type->bFoundsCities) || Mover->MovementRemaining <= 0)
            {
                break;
            }
            const std::optional<AiAction> Choice = Type->bFoundsCities
                ? ChooseSettlerAction(Rules, View, *Mover, Settings)
                : ChooseUnitAction(Rules, View, *Mover, Random);
            if (!Choice)
            {
                break;
            }
            bStale = true;
            if (!Do(*Choice))
            {
                break; // rejected: leave this unit and go on with the others
            }
        }
    }
    Report.Milliseconds = Elapsed();
    return Report;
}

} // namespace CivSim
