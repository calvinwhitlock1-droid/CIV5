#pragma once

// Rule data loaded from CSV tables in Source/CivSim/Data/. The rules read values
// from these tables; no balance numbers are hard-coded in the rule code.
// Spec: Docs/specs/terrain-move-cost.md and Docs/specs/unit-movement.md

#include "CivSim/Export.h"
#include <cstdint>
#include <map>
#include <string>

namespace CivSim {

// Movement is counted in sixtieths of a movement point, so road moves can cost a fraction.
inline constexpr int32_t MovePoint = 60;

// Values of TerrainRule::Water.
inline constexpr int32_t LandTerrain = 0;
inline constexpr int32_t ShallowWater = 1; // needs the embarking ability
inline constexpr int32_t DeepWater = 2;    // also needs the ocean ability

struct CIVSIM_API TerrainRule
{
    int32_t MoveCost = 0;   // movement points to enter the tile; ignored when !bPassable
    bool bPassable = false; // false: no unit may enter
    int32_t Water = LandTerrain;
    int32_t Food = 0;
    int32_t Production = 0;
    int32_t Gold = 0;
    int32_t InfluenceCost = 0; // makes culture acquire the tile later
};

struct CIVSIM_API FeatureRule
{
    int32_t MoveCost = 0;
    bool bPassable = false;
    int32_t Food = 0;
    int32_t Production = 0;
    int32_t Gold = 0;
    bool bReplacesYields = false; // true: these yields replace the terrain's instead of adding to them
    int32_t InfluenceCost = 0;
};

struct CIVSIM_API UnitTypeRule
{
    int32_t MaxMovement = 0; // movement points restored at the start of the owner's turn
    bool bIgnoresTerrainCost = false; // every tile the unit may enter costs 1
    bool bCombat = true;     // military units exert zones of control; a tile holds one military and one civilian
    int32_t Cost = 0;        // production needed to build it
    int32_t MinCitySize = 0; // population a city needs to build it
    bool bFoodBuilds = false; // surplus food counts as production while building it
    bool bFoundsCities = false;
    int32_t CombatStrength = 0; // 0: cannot attack or be attacked
    int32_t MaxHealth = 0;      // health a new unit has
    int32_t Sight = 0;          // tiles this far away are in sight
};

struct CIVSIM_API BuildingRule
{
    int32_t Cost = 0;
    int32_t Food = 0;
    int32_t Production = 0;
    int32_t Gold = 0;
    int32_t Culture = 0;
    bool bCapitalOnly = false; // given to a player's first city; cannot be built
};

// Single numbers from rules.csv. Every field must be present when that table is parsed.
struct CIVSIM_API RuleConstants
{
    int32_t RoadMoveCost = 0;               // sixtieths
    int32_t RoadMoveCostFast = 0;           // sixtieths, for owners with faster roads
    int32_t EmbarkedMovement = 0;           // movement points
    int32_t MinCityRange = 0;               // no city may be founded this close to another
    int32_t InitialCityRadius = 0;
    int32_t InitialPopulation = 0;
    int32_t CityWorkRadius = 0;
    int32_t FoodPerPopulation = 0;
    int32_t GrowthBase = 0;
    int32_t GrowthMultiplier = 0;
    int32_t GrowthExponentPercent = 0;
    int32_t CityFlatFood = 0;               // food a city adds to its tile yields
    int32_t CenterMinFood = 0;
    int32_t CenterMinProduction = 0;
    int32_t UnemployedProduction = 0;
    int32_t RiverGold = 0;
    int32_t CultureFirstPlotCost = 0;
    int32_t CulturePlotMultiplier = 0;
    int32_t CulturePlotExponentPercent = 0;
    int32_t CulturePlotRounding = 0;
    int32_t MaxAcquireDistance = 0;
    int32_t MaxBuyDistance = 0;
    int32_t BuyPlotBaseCost = 0;
    int32_t BuyPlotCostPerPurchase = 0;
    int32_t BuyPlotRounding = 0;
    int32_t InfluenceTerrainWeight = 0;
    int32_t InfluenceDistanceWeight = 0;
    int32_t InfluenceWaterCost = 0;
    int32_t InfluenceYieldBonus = 0;
    int32_t AttackMoveCost = 0;                // movement points an attack spends, or all that is left
    int32_t CombatBaseDamage = 0;              // damage between equal strengths
    int32_t CombatMinDamage = 0;
    int32_t CitySightRadius = 0;
    int32_t CityFlatProduction = 0;            // production a city adds each turn; 0 takes it from tile yields
};

struct CIVSIM_API RuleTables
{
    std::map<std::string, TerrainRule> Terrain;
    std::map<std::string, FeatureRule> Features;
    std::map<std::string, UnitTypeRule> UnitTypes;
    std::map<std::string, BuildingRule> Buildings;
    RuleConstants Constants;

    const TerrainRule* FindTerrain(const std::string& Name) const;
    const FeatureRule* FindFeature(const std::string& Name) const;
    const UnitTypeRule* FindUnitType(const std::string& Name) const;
    const BuildingRule* FindBuilding(const std::string& Name) const;
};

// Parse CSV text into Tables. The header must match the shipped file's header exactly.
// Blank lines and lines starting with '#' are ignored. Duplicate names are errors.
CIVSIM_API bool ParseTerrainTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);
CIVSIM_API bool ParseFeatureTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);
CIVSIM_API bool ParseUnitTypeTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);
CIVSIM_API bool ParseBuildingTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);
CIVSIM_API bool ParseConstantsTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);

// Loads terrain_costs.csv, features.csv, unit_types.csv, buildings.csv and rules.csv
// from DataDir into OutTables (replacing its contents).
CIVSIM_API bool LoadRuleTables(const std::string& DataDir, RuleTables& OutTables, std::string& OutError);

} // namespace CivSim
