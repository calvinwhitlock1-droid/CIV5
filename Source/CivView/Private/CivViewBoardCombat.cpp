// Attacking and health labels. Every combat decision is made by CivSim.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Combat.h"

#include "Components/TextRenderComponent.h"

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

void ACivViewBoardActor::DrawHealthLabels(const TArray<FVector>& Spots)
{
	// Flat on the board, facing up, with the top of the text towards the top of the screen.
	const FRotator Facing = FRotationMatrix::MakeFromXZ(FVector::UpVector, FVector(0.0f, -1.0f, 0.0f)).Rotator();

	while (HealthLabels.Num() < Spots.Num())
	{
		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		Label->SetupAttachment(GetRootComponent());
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetTextRenderColor(FColor::White);
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->RegisterComponent();
		HealthLabels.Add(Label);
	}
	for (int32 i = 0; i < HealthLabels.Num(); ++i)
	{
		UTextRenderComponent* Label = HealthLabels[i];
		Label->SetVisibility(i < Spots.Num());
		if (i < Spots.Num())
		{
			// Spots follow the order of the game's unit list.
			Label->SetText(FText::AsNumber(Game->State.Units[i].Health));
			Label->SetWorldSize(HexSize * 0.45f);
			Label->SetRelativeLocationAndRotation(Spots[i], Facing);
		}
	}
}
