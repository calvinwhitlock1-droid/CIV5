#include "CivSim/Combat.h"

#include "CivSim/Visibility.h"

#include <algorithm>
#include <cmath>

namespace CivSim {

int32_t AttackDamage(const RuleTables& Rules, int32_t AttackerStrength, int32_t DefenderStrength)
{
    if (AttackerStrength <= 0 || DefenderStrength <= 0)
    {
        return 0;
    }
    const double Scaled = static_cast<double>(Rules.Constants.CombatBaseDamage) * AttackerStrength / DefenderStrength;
    return std::max(Rules.Constants.CombatMinDamage, static_cast<int32_t>(std::lround(Scaled)));
}

const Unit* EnemyUnitAt(const RuleTables& Rules, const GameState& State, PlayerId Owner, HexCoord Coord)
{
    const Unit* Found = nullptr;
    for (const Unit& U : State.Units)
    {
        if (U.Owner == Owner || U.Position != Coord)
        {
            continue;
        }
        const UnitTypeRule* Type = Rules.FindUnitType(U.Type);
        if (Type && Type->bCombat)
        {
            return &U;
        }
        Found = &U;
    }
    return Found;
}

std::string AttackRefusal(const RuleTables& Rules, const GameState& State, UnitId AttackerId, HexCoord Target)
{
    const Unit* Attacker = State.FindUnit(AttackerId);
    const UnitTypeRule* Type = Attacker ? Rules.FindUnitType(Attacker->Type) : nullptr;
    if (!Type)
    {
        return "there is no such unit";
    }
    if (State.ActivePlayerIndex >= State.Players.size() || State.Players[State.ActivePlayerIndex].Id != Attacker->Owner)
    {
        return "it is not that unit's player's turn";
    }
    if (!Type->bCombat || Type->CombatStrength <= 0)
    {
        return "this unit cannot fight";
    }
    if (IsWater(Rules, State.Map, Attacker->Position))
    {
        return "embarked units cannot fight";
    }
    if (!State.Map.TileAt(Target))
    {
        return "off the map";
    }
    const Unit* Defender = EnemyUnitAt(Rules, State, Attacker->Owner, Target);
    if (!Defender)
    {
        return UnitAt(State, Target) ? "that is your own unit" : "there is no enemy unit there";
    }
    if (HexDistance(Attacker->Position, Target) != 1)
    {
        return "the target is not adjacent";
    }
    const UnitTypeRule* DefenderType = Rules.FindUnitType(Defender->Type);
    if (!DefenderType || DefenderType->CombatStrength <= 0)
    {
        return "attacking civilian units is not supported yet";
    }
    if (IsWater(Rules, State.Map, Target))
    {
        return "land units cannot attack onto water";
    }
    if (Attacker->MovementRemaining <= 0)
    {
        return "no movement left";
    }
    return "";
}

bool TryAttack(const RuleTables& Rules, GameState& State, UnitId AttackerId, HexCoord Target,
    AttackResult& OutResult, std::string& OutError)
{
    OutError = AttackRefusal(Rules, State, AttackerId, Target);
    if (!OutError.empty())
    {
        return false;
    }
    Unit* Attacker = State.FindUnit(AttackerId);
    const UnitId DefenderId = EnemyUnitAt(Rules, State, Attacker->Owner, Target)->Id;
    Unit* Defender = State.FindUnit(DefenderId);

    OutResult = AttackResult{};
    OutResult.Attacker = AttackerId;
    OutResult.Defender = DefenderId;
    OutResult.Damage = AttackDamage(Rules, Rules.FindUnitType(Attacker->Type)->CombatStrength,
        Rules.FindUnitType(Defender->Type)->CombatStrength);

    Attacker->MovementRemaining -= std::min(Attacker->MovementRemaining, Rules.Constants.AttackMoveCost * MovePoint);
    Defender->Health = std::max(Defender->Health - OutResult.Damage, 0);
    OutResult.DefenderHealth = Defender->Health;
    OutResult.bDefenderDestroyed = Defender->Health == 0;
    if (OutResult.bDefenderDestroyed)
    {
        const PlayerId Loser = Defender->Owner;
        State.Units.erase(std::remove_if(State.Units.begin(), State.Units.end(),
                              [DefenderId](const Unit& U) { return U.Id == DefenderId; }),
            State.Units.end());
        UpdateVisibility(Rules, State, Loser);
        // A player with no units and no cities left is out of the game.
        const bool bHasUnit = std::any_of(State.Units.begin(), State.Units.end(), [Loser](const Unit& U) { return U.Owner == Loser; });
        const bool bHasCity = std::any_of(State.Cities.begin(), State.Cities.end(), [Loser](const City& C) { return C.Owner == Loser; });
        if (Player* P = State.FindPlayer(Loser); P && !bHasUnit && !bHasCity)
        {
            P->bAlive = false;
        }
    }
    return true;
}

} // namespace CivSim
