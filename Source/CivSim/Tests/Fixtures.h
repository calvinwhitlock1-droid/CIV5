#pragma once

// Test-only helpers: rule tables built from inline CSV, and a two-player game.

#include "TestHarness.h"

#include "CivSim/Units.h"

namespace CivSimTest {

// Same shape as the shipped tables, with a small, fixed set of rows for focused tests.
inline CivSim::RuleTables MakeTestRules()
{
    CivSim::RuleTables Rules;
    std::string Error;
    if (!CivSim::ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\n"
                                   "Grassland,1,1,0,2,0,0,1\n"
                                   "Hills,2,1,0,0,2,0,0\n"
                                   "Forest,2,1,0,1,1,0,1\n"
                                   "Mountain,0,0,0,0,0,0,0\n"
                                   "Coast,1,1,1,1,0,1,2\n"
                                   "Ocean,1,1,2,1,0,1,3\n",
                                   Rules, Error))
    {
        Fail(__FILE__, __LINE__, "fixture terrain table: " + Error);
    }
    if (!CivSim::ParseFeatureTable("name,move_cost,passable,food,production,gold,replaces_yields,influence_cost\n"
                                   "Woods,2,1,1,1,0,1,1\n"
                                   "Marsh,3,1,-1,0,0,0,1\n"
                                   "Ice,0,0,0,0,0,0,3\n",
                                   Rules, Error))
    {
        Fail(__FILE__, __LINE__, "fixture feature table: " + Error);
    }
    if (!CivSim::ParseUnitTypeTable("name,max_movement,ignores_terrain_cost,combat,cost,min_city_size,food_builds,founds_city,combat_strength,max_health,sight\n"
                                    "Warrior,2,0,1,40,0,0,0,8,100,2\n"
                                    "Scout,3,0,1,25,0,0,0,5,100,2\n"
                                    "Pathfinder,2,1,1,25,0,0,0,5,100,2\n"
                                    "Settler,2,0,0,106,2,1,1,0,100,2\n",
                                    Rules, Error))
    {
        Fail(__FILE__, __LINE__, "fixture unit table: " + Error);
    }
    Rules.Constants.RoadMoveCost = 30;
    Rules.Constants.RoadMoveCostFast = 20;
    Rules.Constants.EmbarkedMovement = 2;
    Rules.Constants.AttackMoveCost = 2;
    Rules.Constants.CombatBaseDamage = 30;
    Rules.Constants.CombatMinDamage = 1;
    Rules.Constants.CityFlatProduction = 0;
    Rules.Constants.CitySightRadius = 3;
    return Rules;
}

// The tables shipped in Source/CivSim/Data.
inline CivSim::RuleTables LoadShippedRules()
{
    CivSim::RuleTables Rules;
    std::string Error;
    if (!CivSim::LoadRuleTables(DataDir(), Rules, Error))
    {
        Fail(__FILE__, __LINE__, "shipped tables: " + Error);
    }
    return Rules;
}

// Movement points expressed in the sixtieths the rules count in.
constexpr int32_t Points(int32_t Whole)
{
    return Whole * CivSim::MovePoint;
}

// Players 1 and 2, all-grassland map of the given size.
inline CivSim::GameState MakeTwoPlayerGame(int32_t Width = 8, int32_t Height = 8)
{
    CivSim::GameState State;
    State.Map = CivSim::HexMap(Width, Height, "Grassland");
    State.Players = {CivSim::Player{1, "Alice"}, CivSim::Player{2, "Bob"}};
    return State;
}

} // namespace CivSimTest
