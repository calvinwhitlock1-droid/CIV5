#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include "CivSim/Tables.h"

using namespace CivSim;

// Spec: Docs/specs/terrain-move-cost.md and Docs/specs/unit-movement.md

CIVSIM_TEST(Tables_ParseTerrain_ReadsValues)
{
    RuleTables Rules;
    std::string Error;
    CHECK(ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\nHills,2,1,0,0,0,0,0\nMountain,0,0,0,0,0,0,0\n", Rules, Error));
    const TerrainRule* Hills = Rules.FindTerrain("Hills");
    const TerrainRule* Mountain = Rules.FindTerrain("Mountain");
    CHECK(Hills != nullptr);
    CHECK(Mountain != nullptr);
    CHECK_EQ(Hills->MoveCost, 2);
    CHECK(Hills->bPassable);
    CHECK(!Mountain->bPassable);
}

CIVSIM_TEST(Tables_ParseTerrain_SkipsCommentsAndBlankLines)
{
    RuleTables Rules;
    std::string Error;
    CHECK(ParseTerrainTable("# comment\n\nname,move_cost,passable,water,food,production,gold,influence_cost\n# another\nPlains,1,1,0,0,0,0,0\n", Rules, Error));
    CHECK(Rules.FindTerrain("Plains") != nullptr);
}

CIVSIM_TEST(Tables_ParseTerrain_RejectsWrongHeader)
{
    RuleTables Rules;
    std::string Error;
    CHECK(!ParseTerrainTable("name,cost,passable,water,food,production,gold,influence_cost\nPlains,1,1,0,0,0,0,0\n", Rules, Error));
    CHECK(!Error.empty());
}

CIVSIM_TEST(Tables_ParseTerrain_RejectsDuplicateName)
{
    RuleTables Rules;
    std::string Error;
    CHECK(!ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\nPlains,1,1,0,0,0,0,0\nPlains,2,1,0,0,0,0,0\n", Rules, Error));
}

CIVSIM_TEST(Tables_ParseTerrain_RejectsBadNumbers)
{
    RuleTables Rules;
    std::string Error;
    CHECK(!ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\nPlains,one,1,0,0,0,0,0\n", Rules, Error));
    CHECK(!ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\nPlains,-1,1,0,0,0,0,0\n", Rules, Error));
    CHECK(!ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\nPlains,1,2,0,0,0,0,0\n", Rules, Error));
    CHECK(!ParseTerrainTable("name,move_cost,passable,water,food,production,gold,influence_cost\nPlains,1\n", Rules, Error));
}

CIVSIM_TEST(Tables_ParseUnitTypes_ReadsMaxMovement)
{
    RuleTables Rules;
    std::string Error;
    CHECK(ParseUnitTypeTable("name,max_movement,ignores_terrain_cost,combat,cost,min_city_size,food_builds,founds_city,combat_strength,max_health,sight\nScout,3,1,1,25,0,0,0,5,100,2\n", Rules, Error));
    const UnitTypeRule* Scout = Rules.FindUnitType("Scout");
    CHECK(Scout != nullptr);
    CHECK_EQ(Scout->MaxMovement, 3);
    CHECK(Scout->bIgnoresTerrainCost);
    CHECK(Rules.FindUnitType("Tank") == nullptr);
    CHECK(!ParseUnitTypeTable("name,max_movement,ignores_terrain_cost,combat,cost,min_city_size,food_builds,founds_city,combat_strength,max_health,sight\nTank,3,2,1,25,0,0,0,5,100,2\n", Rules, Error));
}

CIVSIM_TEST(Tables_LoadShippedData_ParsesAndContainsExpectedRows)
{
    RuleTables Rules;
    std::string Error;
    CHECK(LoadRuleTables(CivSimTest::DataDir(), Rules, Error));

    const TerrainRule* Grass = Rules.FindTerrain("Grassland");
    CHECK(Grass != nullptr);
    CHECK_EQ(Grass->MoveCost, 1);
    const TerrainRule* Mountain = Rules.FindTerrain("Mountain");
    CHECK(Mountain != nullptr);
    CHECK(!Mountain->bPassable);

    const UnitTypeRule* Warrior = Rules.FindUnitType("Warrior");
    CHECK(Warrior != nullptr);
    CHECK_EQ(Warrior->MaxMovement, 2);
    CHECK(!Warrior->bIgnoresTerrainCost);

    const UnitTypeRule* Scout = Rules.FindUnitType("Scout");
    CHECK(Scout != nullptr);
    CHECK_EQ(Scout->MaxMovement, 2);
    CHECK(Scout->bIgnoresTerrainCost);

    const FeatureRule* Marsh = Rules.FindFeature("Marsh");
    CHECK(Marsh != nullptr);
    CHECK_EQ(Marsh->MoveCost, 3);
}

CIVSIM_TEST(Tables_ParseConstants_RequiresEveryKnownRule)
{
    RuleTables Rules;
    std::string Error;
    CHECK(!ParseConstantsTable("name,value\nroad_move_cost,30\n", Rules, Error)); // others missing
    CHECK(!ParseConstantsTable("name,value\nno_such_rule,1\n", Rules, Error));
    CHECK(!Error.empty());
}

CIVSIM_TEST(Tables_LoadMissingDirectory_Fails)
{
    RuleTables Rules;
    std::string Error;
    CHECK(!LoadRuleTables("does/not/exist", Rules, Error));
    CHECK(!Error.empty());
}

#endif // CIVSIM_HEADLESS_TESTS
