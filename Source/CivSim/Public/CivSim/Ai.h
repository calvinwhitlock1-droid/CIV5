#pragma once

// The computer player. It decides from what its own player can see, and acts through the
// same functions a human's actions go through.
// Spec: Docs/specs/ai.md

#include "CivSim/Combat.h"
#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <cstdint>
#include <string>
#include <vector>

namespace CivSim {

// Every AI tuning value.
struct CIVSIM_API AiSettings
{
    uint32_t Seed = 1;                  // same seed and game: same decisions
    int32_t MaxActionsPerTurn = 48;     // attempted actions in one player's turn
    double TimeBudgetMs = 20.0;         // wall-clock time for one player's turn
    std::string BuildUnit = "Warrior";  // what a city builds when it wants defenders
    int32_t WantedNearbyUnits = 2;      // a city wants this many of BuildUnit nearby
    int32_t NearbyRadius = 3;           // "nearby" means within this many steps
    int32_t MaxStepsPerUnit = 4;        // actions one unit may try in a turn

    // Founding cities.
    std::string SettlerUnit = "Settler"; // what a city builds to get another city
    int32_t WantedCities = 4;           // cities plus settlers (alive or being built) a player wants
    int32_t MaxSettlers = 1;            // settlers alive or being built at once
    int32_t SettlerEscortUnits = 1;     // BuildUnit nearby before a city starts a settler
    int32_t MaxDiscardedProduction = 4; // stored production a city may lose to start a settler
    int32_t KeepSettlerPercent = 50;    // share of its cost after which a settler is never dropped
    int32_t SettleSearchSteps = 8;      // how far along known land a site may be
    int32_t SiteScoreRadius = 2;        // tiles around a site that count towards its value
    int32_t SiteFoodWeight = 3;
    int32_t SiteProductionWeight = 2;
    int32_t SiteGoldWeight = 1;
    int32_t SiteStepPenalty = 6;        // value a site loses per step away
    int32_t SettleNowPercent = 90;      // found here if worth this share of the best site
};

enum class AiActionKind : uint8_t
{
    Attack,
    Move,
    Build,
    Found,
};

struct CIVSIM_API AiAction
{
    AiActionKind Kind = AiActionKind::Move;
    UnitId Unit = NoUnit;
    CityId City = NoCity;        // city whose build changes, or the city founded
    HexCoord Target;             // tile attacked, moved to or founded on
    HexCoord Goal;               // what a move is heading for
    std::string Item;            // new build
    std::string Why;             // what the move is heading for, in words
    bool bAccepted = false;
    std::string Refusal;         // why the rules rejected it
    bool bTargetInSight = false; // attacks and foundings: the player could see the tile
    AttackResult Attack;
};

struct CIVSIM_API AiTurnReport
{
    PlayerId Player = 0;
    std::vector<AiAction> Actions;
    int32_t Rejected = 0;
    bool bActionCapHit = false;
    bool bTimeCapHit = false;
    double Milliseconds = 0.0;
};

// What the player knows: their own units and cities, other players' units and cities only on
// tiles in sight, and no terrain on tiles never seen. Every AI decision is made from this.
CIVSIM_API GameState MakePlayerView(const GameState& State, PlayerId Id);

// What the city should build, decided from the player's view. The current build when it
// should not change.
CIVSIM_API std::string ChooseCityBuild(const RuleTables& Rules, const GameState& View, CityId Id,
    const AiSettings& Settings);

// Plays the active player's turn if that player is a living AI; otherwise does nothing.
// It does not end the turn: the caller calls EndTurn.
CIVSIM_API AiTurnReport PlayAiTurn(const RuleTables& Rules, GameState& State, const AiSettings& Settings);

} // namespace CivSim
