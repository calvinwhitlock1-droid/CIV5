#include "CivSim/Tables.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace CivSim {

namespace {

struct Row
{
    size_t Line = 0;
    std::vector<std::string> Fields;
};

std::string Trim(const std::string& Text)
{
    const char* Whitespace = " \t\r\n";
    const size_t Begin = Text.find_first_not_of(Whitespace);
    if (Begin == std::string::npos)
    {
        return "";
    }
    const size_t End = Text.find_last_not_of(Whitespace);
    return Text.substr(Begin, End - Begin + 1);
}

std::vector<std::string> SplitCsv(const std::string& Line)
{
    std::vector<std::string> Fields;
    std::stringstream Stream(Line);
    std::string Field;
    while (std::getline(Stream, Field, ','))
    {
        Fields.push_back(Trim(Field));
    }
    return Fields;
}

bool ParseInt(const std::string& Text, int32_t& Out)
{
    if (Text.empty())
    {
        return false;
    }
    char* End = nullptr;
    const long Value = std::strtol(Text.c_str(), &End, 10);
    if (*End != '\0' || Value < -1000000 || Value > 1000000)
    {
        return false;
    }
    Out = static_cast<int32_t>(Value);
    return true;
}

// Reads all data rows after checking the header. Skips blank and '#' lines.
bool ReadRows(const std::string& Text, const std::vector<std::string>& Header, std::vector<Row>& OutRows, std::string& OutError)
{
    std::istringstream Stream(Text);
    std::string Line;
    bool bHaveHeader = false;
    size_t LineNo = 0;

    while (std::getline(Stream, Line))
    {
        ++LineNo;
        const std::string Trimmed = Trim(Line);
        if (Trimmed.empty() || Trimmed[0] == '#')
        {
            continue;
        }

        std::vector<std::string> Fields = SplitCsv(Trimmed);
        if (!bHaveHeader)
        {
            if (Fields != Header)
            {
                OutError = "line " + std::to_string(LineNo) + ": header does not match expected columns";
                return false;
            }
            bHaveHeader = true;
            continue;
        }

        if (Fields.size() != Header.size())
        {
            OutError = "line " + std::to_string(LineNo) + ": expected " + std::to_string(Header.size()) + " fields";
            return false;
        }
        OutRows.push_back(Row{LineNo, std::move(Fields)});
    }

    if (!bHaveHeader)
    {
        OutError = "table has no header row";
        return false;
    }
    return true;
}

bool ReadFileText(const std::string& Path, std::string& OutText)
{
    std::ifstream File(Path, std::ios::binary);
    if (!File)
    {
        return false;
    }
    std::stringstream Buffer;
    Buffer << File.rdbuf();
    OutText = Buffer.str();
    return true;
}

// Reads a table whose first column is a name and whose other columns are integers.
// Fill returns false when a value is out of range for its column.
template <typename Rule, typename FillFn>
bool ParseNamedTable(const std::string& CsvText, const std::vector<std::string>& Header, std::map<std::string, Rule>& Out,
    FillFn Fill, std::string& OutError)
{
    std::vector<Row> Rows;
    if (!ReadRows(CsvText, Header, Rows, OutError))
    {
        return false;
    }

    for (const Row& R : Rows)
    {
        std::vector<int32_t> V;
        for (size_t i = 1; i < R.Fields.size(); ++i)
        {
            int32_t Value = 0;
            if (!ParseInt(R.Fields[i], Value))
            {
                OutError = "line " + std::to_string(R.Line) + ": '" + Header[i] + "' is not a number";
                return false;
            }
            V.push_back(Value);
        }
        Rule NewRule{};
        if (!Fill(V, NewRule))
        {
            OutError = "line " + std::to_string(R.Line) + ": a value is out of range";
            return false;
        }
        if (!Out.emplace(R.Fields[0], NewRule).second)
        {
            OutError = "line " + std::to_string(R.Line) + ": duplicate name '" + R.Fields[0] + "'";
            return false;
        }
    }
    return true;
}

bool IsFlag(int32_t V)
{
    return V == 0 || V == 1;
}

} // namespace

const TerrainRule* RuleTables::FindTerrain(const std::string& Name) const
{
    const auto It = Terrain.find(Name);
    return It == Terrain.end() ? nullptr : &It->second;
}

const UnitTypeRule* RuleTables::FindUnitType(const std::string& Name) const
{
    const auto It = UnitTypes.find(Name);
    return It == UnitTypes.end() ? nullptr : &It->second;
}

const FeatureRule* RuleTables::FindFeature(const std::string& Name) const
{
    const auto It = Features.find(Name);
    return It == Features.end() ? nullptr : &It->second;
}

const BuildingRule* RuleTables::FindBuilding(const std::string& Name) const
{
    const auto It = Buildings.find(Name);
    return It == Buildings.end() ? nullptr : &It->second;
}

bool ParseTerrainTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    return ParseNamedTable(CsvText,
        {"name", "move_cost", "passable", "water", "food", "production", "gold", "influence_cost"},
        InOutTables.Terrain,
        [](const std::vector<int32_t>& V, TerrainRule& R)
        {
            R = TerrainRule{V[0], V[1] == 1, V[2], V[3], V[4], V[5], V[6]};
            return V[0] >= 0 && IsFlag(V[1]) && V[2] >= LandTerrain && V[2] <= DeepWater;
        },
        OutError);
}

bool ParseFeatureTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    return ParseNamedTable(CsvText,
        {"name", "move_cost", "passable", "food", "production", "gold", "replaces_yields", "influence_cost"},
        InOutTables.Features,
        [](const std::vector<int32_t>& V, FeatureRule& R)
        {
            R = FeatureRule{V[0], V[1] == 1, V[2], V[3], V[4], V[5] == 1, V[6]};
            return V[0] >= 0 && IsFlag(V[1]) && IsFlag(V[5]);
        },
        OutError);
}

bool ParseUnitTypeTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    return ParseNamedTable(CsvText,
        {"name", "max_movement", "ignores_terrain_cost", "combat", "cost", "min_city_size", "food_builds", "founds_city",
            "combat_strength", "max_health", "sight"},
        InOutTables.UnitTypes,
        [](const std::vector<int32_t>& V, UnitTypeRule& R)
        {
            R = UnitTypeRule{V[0], V[1] == 1, V[2] == 1, V[3], V[4], V[5] == 1, V[6] == 1, V[7], V[8], V[9]};
            return V[0] >= 0 && IsFlag(V[1]) && IsFlag(V[2]) && V[3] >= 0 && V[4] >= 0 && IsFlag(V[5]) && IsFlag(V[6])
                && V[7] >= 0 && V[8] > 0 && V[9] >= 0;
        },
        OutError);
}

bool ParseBuildingTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    return ParseNamedTable(CsvText,
        {"name", "cost", "food", "production", "gold", "culture", "capital_only"},
        InOutTables.Buildings,
        [](const std::vector<int32_t>& V, BuildingRule& R)
        {
            R = BuildingRule{V[0], V[1], V[2], V[3], V[4], V[5] == 1};
            return V[0] >= 0 && IsFlag(V[5]);
        },
        OutError);
}

bool ParseConstantsTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    RuleConstants& C = InOutTables.Constants;
    const std::map<std::string, int32_t*> Fields = {
        {"road_move_cost", &C.RoadMoveCost},
        {"road_move_cost_fast", &C.RoadMoveCostFast},
        {"embarked_movement", &C.EmbarkedMovement},
        {"min_city_range", &C.MinCityRange},
        {"initial_city_radius", &C.InitialCityRadius},
        {"initial_population", &C.InitialPopulation},
        {"city_work_radius", &C.CityWorkRadius},
        {"food_per_population", &C.FoodPerPopulation},
        {"growth_base", &C.GrowthBase},
        {"growth_multiplier", &C.GrowthMultiplier},
        {"growth_exponent_percent", &C.GrowthExponentPercent},
        {"city_flat_food", &C.CityFlatFood},
        {"center_min_food", &C.CenterMinFood},
        {"center_min_production", &C.CenterMinProduction},
        {"unemployed_production", &C.UnemployedProduction},
        {"river_gold", &C.RiverGold},
        {"culture_first_plot_cost", &C.CultureFirstPlotCost},
        {"culture_plot_multiplier", &C.CulturePlotMultiplier},
        {"culture_plot_exponent_percent", &C.CulturePlotExponentPercent},
        {"culture_plot_rounding", &C.CulturePlotRounding},
        {"max_acquire_distance", &C.MaxAcquireDistance},
        {"max_buy_distance", &C.MaxBuyDistance},
        {"buy_plot_base_cost", &C.BuyPlotBaseCost},
        {"buy_plot_cost_per_purchase", &C.BuyPlotCostPerPurchase},
        {"buy_plot_rounding", &C.BuyPlotRounding},
        {"influence_terrain_weight", &C.InfluenceTerrainWeight},
        {"influence_distance_weight", &C.InfluenceDistanceWeight},
        {"influence_water_cost", &C.InfluenceWaterCost},
        {"influence_yield_bonus", &C.InfluenceYieldBonus},
        {"attack_move_cost", &C.AttackMoveCost},
        {"combat_base_damage", &C.CombatBaseDamage},
        {"combat_min_damage", &C.CombatMinDamage},
        {"city_flat_production", &C.CityFlatProduction},
        {"city_sight_radius", &C.CitySightRadius},
    };

    std::map<std::string, int32_t> Values;
    if (!ParseNamedTable(CsvText, {"name", "value"}, Values,
            [](const std::vector<int32_t>& V, int32_t& R)
            {
                R = V[0];
                return V[0] >= 0;
            },
            OutError))
    {
        return false;
    }
    for (const auto& [Name, Value] : Values)
    {
        const auto It = Fields.find(Name);
        if (It == Fields.end())
        {
            OutError = "unknown rule '" + Name + "'";
            return false;
        }
        *It->second = Value;
    }
    for (const auto& Field : Fields)
    {
        if (Values.find(Field.first) == Values.end())
        {
            OutError = "missing rule '" + Field.first + "'";
            return false;
        }
    }
    return true;
}

bool LoadRuleTables(const std::string& DataDir, RuleTables& OutTables, std::string& OutError)
{
    OutTables = RuleTables{};
    const bool bHasSeparator = !DataDir.empty() && (DataDir.back() == '/' || DataDir.back() == '\\');
    const std::string Prefix = bHasSeparator ? DataDir : DataDir + "/";

    using ParseFn = bool (*)(const std::string&, RuleTables&, std::string&);
    const std::pair<const char*, ParseFn> Files[] = {
        {"terrain_costs.csv", &ParseTerrainTable},
        {"features.csv", &ParseFeatureTable},
        {"unit_types.csv", &ParseUnitTypeTable},
        {"buildings.csv", &ParseBuildingTable},
        {"rules.csv", &ParseConstantsTable},
    };
    for (const auto& [File, Parse] : Files)
    {
        std::string Text;
        if (!ReadFileText(Prefix + File, Text))
        {
            OutError = "cannot read " + Prefix + File;
            return false;
        }
        if (!Parse(Text, OutTables, OutError))
        {
            OutError = std::string(File) + ": " + OutError;
            return false;
        }
    }
    return true;
}

} // namespace CivSim
