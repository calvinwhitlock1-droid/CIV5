#include "CivSim/Visibility.h"

#include <algorithm>

namespace CivSim {

namespace {

size_t TileCount(const GameState& State)
{
    return static_cast<size_t>(State.Map.GetWidth()) * State.Map.GetHeight();
}

size_t TileIndex(const GameState& State, HexCoord Coord)
{
    return static_cast<size_t>(Coord.R) * State.Map.GetWidth() + Coord.Q;
}

// The words are created on first use, one per map tile.
void EnsureStorage(GameState& State)
{
    if (State.VisibleBits.size() != TileCount(State) || State.ExploredBits.size() != TileCount(State))
    {
        State.VisibleBits.assign(TileCount(State), 0);
        State.ExploredBits.assign(TileCount(State), 0);
    }
}

} // namespace

std::vector<HexCoord> TilesInSight(const HexMap& Map, HexCoord Center, int32_t Radius)
{
    std::vector<HexCoord> Result;
    for (int32_t Q = -Radius; Q <= Radius; ++Q)
    {
        for (int32_t R = std::max(-Radius, -Q - Radius); R <= std::min(Radius, -Q + Radius); ++R)
        {
            const HexCoord Coord{Center.Q + Q, Center.R + R};
            if (Map.Contains(Coord))
            {
                Result.push_back(Coord);
            }
        }
    }
    return Result;
}

uint64_t PlayerBit(const GameState& State, PlayerId Id)
{
    for (size_t i = 0; i < State.Players.size() && i < static_cast<size_t>(MaxPlayers); ++i)
    {
        if (State.Players[i].Id == Id)
        {
            return uint64_t{1} << i;
        }
    }
    return 0;
}

void RevealFrom(GameState& State, PlayerId Id, HexCoord Center, int32_t Radius)
{
    const uint64_t Bit = PlayerBit(State, Id);
    if (Bit == 0)
    {
        return;
    }
    EnsureStorage(State);
    for (const HexCoord Coord : TilesInSight(State.Map, Center, Radius))
    {
        State.VisibleBits[TileIndex(State, Coord)] |= Bit;
        State.ExploredBits[TileIndex(State, Coord)] |= Bit;
    }
}

void UpdateVisibility(const RuleTables& Rules, GameState& State, PlayerId Id)
{
    const uint64_t Bit = PlayerBit(State, Id);
    if (Bit == 0)
    {
        return;
    }
    EnsureStorage(State);
    for (uint64_t& Word : State.VisibleBits)
    {
        Word &= ~Bit;
    }
    for (const Unit& U : State.Units)
    {
        const UnitTypeRule* Type = U.Owner == Id ? Rules.FindUnitType(U.Type) : nullptr;
        if (Type)
        {
            RevealFrom(State, Id, U.Position, Type->Sight);
        }
    }
    for (const City& C : State.Cities)
    {
        if (C.Owner == Id)
        {
            RevealFrom(State, Id, C.Position, Rules.Constants.CitySightRadius);
        }
    }
}

Visibility TileVisibility(const GameState& State, PlayerId Id, HexCoord Coord)
{
    const uint64_t Bit = PlayerBit(State, Id);
    if (!State.Map.Contains(Coord) || State.ExploredBits.size() != TileCount(State)
        || (State.ExploredBits[TileIndex(State, Coord)] & Bit) == 0)
    {
        return Visibility::Unseen;
    }
    return (State.VisibleBits[TileIndex(State, Coord)] & Bit) != 0 ? Visibility::Visible : Visibility::Explored;
}

SightCounts CountSight(const GameState& State, PlayerId Id)
{
    SightCounts Result;
    const uint64_t Bit = PlayerBit(State, Id);
    for (size_t i = 0; i < State.ExploredBits.size(); ++i)
    {
        Result.Visible += (State.VisibleBits[i] & Bit) != 0 ? 1 : 0;
        Result.Explored += (State.ExploredBits[i] & Bit) != 0 ? 1 : 0;
    }
    return Result;
}

} // namespace CivSim
