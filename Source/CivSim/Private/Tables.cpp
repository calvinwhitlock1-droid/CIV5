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

bool ParseNonNegativeInt(const std::string& Text, int32_t& Out)
{
    if (Text.empty())
    {
        return false;
    }
    char* End = nullptr;
    const long Value = std::strtol(Text.c_str(), &End, 10);
    if (*End != '\0' || Value < 0 || Value > 1000000)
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

bool ParseTerrainTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    std::vector<Row> Rows;
    if (!ReadRows(CsvText, {"name", "move_cost", "passable"}, Rows, OutError))
    {
        return false;
    }

    for (const Row& R : Rows)
    {
        TerrainRule Rule;
        int32_t Passable = 0;
        if (!ParseNonNegativeInt(R.Fields[1], Rule.MoveCost) || !ParseNonNegativeInt(R.Fields[2], Passable) || Passable > 1)
        {
            OutError = "line " + std::to_string(R.Line) + ": move_cost must be >= 0 and passable must be 0 or 1";
            return false;
        }
        Rule.bPassable = Passable == 1;

        if (!InOutTables.Terrain.emplace(R.Fields[0], Rule).second)
        {
            OutError = "line " + std::to_string(R.Line) + ": duplicate terrain '" + R.Fields[0] + "'";
            return false;
        }
    }
    return true;
}

bool ParseUnitTypeTable(const std::string& CsvText, RuleTables& InOutTables, std::string& OutError)
{
    std::vector<Row> Rows;
    if (!ReadRows(CsvText, {"name", "max_movement", "ignores_terrain_cost"}, Rows, OutError))
    {
        return false;
    }

    for (const Row& R : Rows)
    {
        UnitTypeRule Rule;
        int32_t Ignores = 0;
        if (!ParseNonNegativeInt(R.Fields[1], Rule.MaxMovement) || !ParseNonNegativeInt(R.Fields[2], Ignores) || Ignores > 1)
        {
            OutError = "line " + std::to_string(R.Line) + ": max_movement must be >= 0 and ignores_terrain_cost must be 0 or 1";
            return false;
        }
        Rule.bIgnoresTerrainCost = Ignores == 1;

        if (!InOutTables.UnitTypes.emplace(R.Fields[0], Rule).second)
        {
            OutError = "line " + std::to_string(R.Line) + ": duplicate unit type '" + R.Fields[0] + "'";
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

    std::string Text;
    if (!ReadFileText(Prefix + "terrain_costs.csv", Text))
    {
        OutError = "cannot read " + Prefix + "terrain_costs.csv";
        return false;
    }
    if (!ParseTerrainTable(Text, OutTables, OutError))
    {
        OutError = "terrain_costs.csv: " + OutError;
        return false;
    }

    if (!ReadFileText(Prefix + "unit_types.csv", Text))
    {
        OutError = "cannot read " + Prefix + "unit_types.csv";
        return false;
    }
    if (!ParseUnitTypeTable(Text, OutTables, OutError))
    {
        OutError = "unit_types.csv: " + OutError;
        return false;
    }
    return true;
}

} // namespace CivSim
