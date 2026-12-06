#pragma once

// Melee combat between units.
// Spec: Docs/specs/combat.md

#include "CivSim/Export.h"
#include "CivSim/Hex.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include <cstdint>
#include <string>

namespace CivSim {

struct CIVSIM_API AttackResult
{
    UnitId Attacker = NoUnit;
    UnitId Defender = NoUnit;
    int32_t Damage = 0;
    int32_t DefenderHealth = 0;     // after the attack; 0 when destroyed
    bool bDefenderDestroyed = false;
};

// Health an attack removes: max(minimum, round(base x attacker strength / defender strength)).
// 0 when either strength is not positive.
CIVSIM_API int32_t AttackDamage(const RuleTables& Rules, int32_t AttackerStrength, int32_t DefenderStrength);

// The unit of another player on Coord that an attack would hit: a military unit if there is
// one, otherwise any. nullptr when there is none.
CIVSIM_API const Unit* EnemyUnitAt(const RuleTables& Rules, const GameState& State, PlayerId Owner, HexCoord Coord);

// Why the unit cannot attack the tile now, or an empty string when it can.
CIVSIM_API std::string AttackRefusal(const RuleTables& Rules, const GameState& State, UnitId AttackerId, HexCoord Target);

// The unit attacks the enemy unit on Target: it spends movement, the defender loses health
// and is removed at 0. Neither unit changes tile. Returns false and changes nothing, with the
// reason in OutError, when AttackRefusal is not empty.
CIVSIM_API bool TryAttack(const RuleTables& Rules, GameState& State, UnitId AttackerId, HexCoord Target,
    AttackResult& OutResult, std::string& OutError);

} // namespace CivSim
