#pragma once

// Cities: founding, tile yields, citizens, growth, production and territory.
// Specs: Docs/specs/city.md and Docs/specs/borders.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <optional>
#include <string>
#include <vector>

namespace CivSim {

struct CIVSIM_API Yields
{
    int32_t Food = 0;
    int32_t Production = 0;
    int32_t Gold = 0;
    int32_t Culture = 0;
};

// Yields of one tile from terrain, feature and river. All zero off the map or for unknown terrain.
CIVSIM_API Yields TileYields(const RuleTables& Rules, const HexMap& Map, HexCoord Coord);

// The settler founds a city on its tile and is removed. Returns NoCity (and changes nothing,
// with a reason in OutError) when the unit cannot found cities or has no movement left, the
// tile is water, too close to another city or inside another player's territory.
CIVSIM_API CityId FoundCity(const RuleTables& Rules, GameState& State, UnitId SettlerId, std::string& OutError);

// Tiles the city's citizens work this turn, not counting the city's own tile.
CIVSIM_API std::vector<HexCoord> WorkedTiles(const RuleTables& Rules, const GameState& State, CityId Id);

// Everything the city produces in a turn: its own tile, worked tiles, buildings and
// citizens without a tile. Food consumption is not subtracted.
CIVSIM_API Yields CityYields(const RuleTables& Rules, const GameState& State, CityId Id);

// Food needed for a city of this population to grow.
CIVSIM_API int32_t GrowthThreshold(const RuleTables& Rules, int32_t Population);

// Culture needed for the next tile, for a city that has already gained this many by culture.
CIVSIM_API int32_t CultureTileCost(const RuleTables& Rules, int32_t TilesFromCulture);

// Gold needed to buy the next tile, for a city that has already bought this many.
CIVSIM_API int32_t BuyTileCost(const RuleTables& Rules, int32_t TilesBought);

// The tile culture will claim next, or nothing when no tile is available.
CIVSIM_API std::optional<HexCoord> NextCultureTile(const RuleTables& Rules, const GameState& State, CityId Id);

// Spends the owner's gold to add Coord to the city's territory. Fails (changing nothing) when
// the tile is off the map, already owned, too far, not touching the territory, or unaffordable.
CIVSIM_API bool BuyTile(const RuleTables& Rules, GameState& State, CityId Id, HexCoord Coord, std::string& OutError);

// Chooses what the city builds: a unit type, a building, or "" for nothing. Changing to a
// different item discards stored production. Fails for unknown names, buildings already
// present or not buildable, and units the city is too small for.
CIVSIM_API bool SetProduction(const RuleTables& Rules, GameState& State, CityId Id, const std::string& Item, std::string& OutError);

// Production a city adds to its current item in one turn: city_flat_production when that is
// positive, otherwise the city's production yield plus any food counted as production.
CIVSIM_API int32_t CityProductionPerTurn(const RuleTables& Rules, const Yields& Output, int32_t FoodAsProduction = 0);

// What a city's turn did about a unit it is building.
struct CIVSIM_API CityTurnResult
{
    CityId City = NoCity;
    UnitId Built = NoUnit;  // the unit completed this turn
    bool bBlocked = false;  // a unit is finished but there is no tile for it
};

// One turn of gold, culture, food and production for the city. Called by EndTurn.
CIVSIM_API CityTurnResult ProcessCityTurn(const RuleTables& Rules, GameState& State, CityId Id);

} // namespace CivSim
