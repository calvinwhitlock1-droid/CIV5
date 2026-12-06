#pragma once

// Rule data loaded from CSV tables in Source/CivSim/Data/. The rules read values
// from these tables; no balance numbers are hard-coded in the rule code.
// Spec: Docs/specs/terrain-move-cost.md and Docs/specs/unit-movement.md

#include "CivSim/Export.h"
#include <cstdint>
#include <map>
#include <string>

namespace CivSim {

struct CIVSIM_API TerrainRule
{
    int32_t MoveCost = 0;   // movement points to enter the tile; ignored when !bPassable
    bool bPassable = false; // false: no unit may enter
};

struct CIVSIM_API UnitTypeRule
{
    int32_t MaxMovement = 0; // movement points restored at the start of the owner's turn
    bool bIgnoresTerrainCost = false; // every tile the unit may enter costs 1
};

struct CIVSIM_API RuleTables
{
    std::map<std::string, TerrainRule> Terrain;
    std::map<std::string, UnitTypeRule> UnitTypes;

    const TerrainRule* FindTerrain(const std::string& Name) const;
    const UnitTypeRule* FindUnitType(const std::string& Name) const;
};

// Parse CSV text into Tables. Header must match exactly:
//   terrain:    name,move_cost,passable
//   unit types: name,max_movement,ignores_terrain_cost
// Blank lines and lines starting with '#' are ignored. Duplicate names are errors.
CIVSIM_API bool ParseTerrainTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);
CIVSIM_API bool ParseUnitTypeTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError);

// Loads terrain_costs.csv and unit_types.csv from DataDir into OutTables (replacing its contents).
CIVSIM_API bool LoadRuleTables(const std::string& DataDir, RuleTables& OutTables, std::string& OutError);

} // namespace CivSim
