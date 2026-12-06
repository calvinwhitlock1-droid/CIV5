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
    if (!CivSim::ParseTerrainTable("name,move_cost,passable\n"
                                   "Grassland,1,1\n"
                                   "Hills,2,1\n"
                                   "Forest,2,1\n"
                                   "Mountain,0,0\n",
                                   Rules, Error))
    {
        Fail(__FILE__, __LINE__, "fixture terrain table: " + Error);
    }
    if (!CivSim::ParseUnitTypeTable("name,max_movement,ignores_terrain_cost\n"
                                    "Warrior,2,0\n"
                                    "Scout,3,0\n"
                                    "Pathfinder,2,1\n",
                                    Rules, Error))
    {
        Fail(__FILE__, __LINE__, "fixture unit table: " + Error);
    }
    return Rules;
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
