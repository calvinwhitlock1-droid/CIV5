// Attacking. Every combat decision is made by CivSim.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Combat.h"
#include "CivSim/Visibility.h"

using CivView::Report;

bool ACivViewBoardActor::AttackUnit(int32 UnitId, int32 Q, int32 R)
{
	if (!Game)
	{
		return false;
	}
	CivSim::GameState& State = Game->State;
	const CivSim::HexCoord Target{Q, R};

	// Names are taken before the attack: a destroyed defender is gone afterwards.
	const auto Name = [this, &State](CivSim::UnitId Id)
	{
		const CivSim::Unit* Unit = State.FindUnit(Id);
		return Unit ? FString::Printf(TEXT("%s %d of %s"), UTF8_TO_TCHAR(Unit->Type.c_str()), Unit->Id, *PlayerLabel(Unit->Owner))
			: FString::Printf(TEXT("unit %d"), Id);
	};
	const CivSim::Unit* Attacker = State.FindUnit(UnitId);
	// Nothing can be aimed at a tile the attacking player cannot see.
	if (Attacker && State.Map.TileAt(Target)
		&& CivSim::TileVisibility(State, Attacker->Owner, Target) != CivSim::Visibility::Visible)
	{
		Report(FString::Printf(TEXT("Cannot attack (%d, %d) with %s: that tile is out of sight"), Q, R, *Name(UnitId)), true);
		return false;
	}
	const CivSim::Unit* Defender = Attacker ? CivSim::EnemyUnitAt(Game->Rules, State, Attacker->Owner, Target) : nullptr;
	const FString AttackerName = Name(UnitId);
	const FString DefenderName = Defender ? Name(Defender->Id) : FString();

	CivSim::AttackResult Result;
	std::string Error;
	if (!CivSim::TryAttack(Game->Rules, State, UnitId, Target, Result, Error))
	{
		Report(FString::Printf(TEXT("Cannot attack (%d, %d) with %s: %s"), Q, R, *AttackerName, UTF8_TO_TCHAR(Error.c_str())), true);
		return false;
	}
	Report(FString::Printf(TEXT("%s attacks %s at (%d, %d): %d damage, %d health left%s"), *AttackerName, *DefenderName, Q, R,
		Result.Damage, Result.DefenderHealth, Result.bDefenderDestroyed ? TEXT(" - destroyed and removed") : TEXT("")));
	DrawGame();
	return true;
}
