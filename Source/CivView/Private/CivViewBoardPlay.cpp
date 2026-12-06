// Playing the board: units selected and moved with the mouse. Every rule
// decision is made by CivSim; this file only turns input into CivSim calls and logs them.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Combat.h"
#include "CivSim/Movement.h"

#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include <string>

using CivView::Report;

void CivView::Report(const FString& Message, bool bRejected)
{
	if (bRejected)
	{
		UE_LOG(LogCivView, Warning, TEXT("%s"), *Message);
	}
	else
	{
		UE_LOG(LogCivView, Log, TEXT("%s"), *Message);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 6.0f, bRejected ? FColor::Orange : FColor::White, Message);
	}
}

namespace
{
	FString Describe(const CivSim::Unit& Unit)
	{
		return FString::Printf(TEXT("%s %d at (%d, %d), %.1f movement left, %d health"), UTF8_TO_TCHAR(Unit.Type.c_str()), Unit.Id,
			Unit.Position.Q, Unit.Position.R, static_cast<float>(Unit.MovementRemaining) / CivSim::MovePoint, Unit.Health);
	}

	// Why the unit cannot move to the tile this turn, or an empty string when it can.
	FString MoveRefusal(const FCivViewGame& Game, const CivSim::Unit& Unit, CivSim::HexCoord To)
	{
		if (!Game.State.Map.TileAt(To))
		{
			return TEXT("off the map");
		}
		if (!CivSim::CanEnterTile(Game.Rules, Game.State, Unit.Owner, To))
		{
			return CivSim::IsWater(Game.Rules, Game.State.Map, To) ? TEXT("water, and this player cannot embark") : TEXT("impassable terrain");
		}
		if (CivSim::IsEnemyTile(Game.State, Unit.Owner, To))
		{
			return TEXT("occupied by another player (moving there is not possible; attack it instead)");
		}
		if (!CivSim::CanEndOn(Game.Rules, Game.State, Unit.Owner, Unit.Type, To, Unit.Id))
		{
			return TEXT("occupied by a unit of the same class");
		}
		if (Unit.MovementRemaining <= 0)
		{
			return TEXT("no movement left (press Enter to end the turn)");
		}
		if (CivSim::ComputeMovementCosts(Game.Rules, Game.State, Unit.Id).count(To) == 0)
		{
			return TEXT("too far to reach this turn");
		}
		return FString();
	}
}

void ACivViewBoardActor::BeginPlay()
{
	Super::BeginPlay();
	ReadCommandLine();
	if (!LoadGame(false))
	{
		return;
	}
	SpawnStartUnits();
	StartCityBuilds();
	DrawGame();
	SetUpControls();
	ShowTurnPanel();
	BeginTurn();
}

void ACivViewBoardActor::ReadCommandLine()
{
	FParse::Value(FCommandLine::Get(), TEXT("CivPlayers="), PlayerCount);
	FParse::Value(FCommandLine::Get(), TEXT("CivAiActions="), AiActionLimit);
	FString Humans;
	if (FParse::Value(FCommandLine::Get(), TEXT("CivHumans="), Humans, false))
	{
		TArray<FString> Ids;
		Humans.ParseIntoArray(Ids, TEXT(","));
		HumanPlayers.Reset();
		for (const FString& Id : Ids)
		{
			HumanPlayers.Add(FCString::Atoi(*Id));
		}
	}
}

void ACivViewBoardActor::SpawnStartUnits()
{
	if (Game->State.Players.size() == 2)
	{
		for (const FCivViewStartUnit& Start : StartUnits)
		{
			SpawnStartUnit(Start);
		}
		return;
	}
	// A warrior and a scout beside each city.
	const std::vector<CivSim::City> Cities = Game->State.Cities;
	for (const CivSim::City& City : Cities)
	{
		FCivViewStartUnit Start;
		Start.Player = City.Owner;
		Start.Type = TEXT("Warrior");
		Start.Tile = FIntPoint(City.Position.Q + 1, City.Position.R);
		SpawnStartUnit(Start);
		Start.Type = TEXT("Scout");
		Start.Tile = FIntPoint(City.Position.Q - 1, City.Position.R);
		SpawnStartUnit(Start);
	}
}

void ACivViewBoardActor::SpawnStartUnit(const FCivViewStartUnit& Start)
{
	CivSim::GameState& State = Game->State;
	const std::string Type = TCHAR_TO_UTF8(*Start.Type);
	const CivSim::HexCoord Wanted{Start.Tile.X, Start.Tile.Y};

	// The wanted tile if the rules allow it, otherwise the nearest dry tile that they do.
	CivSim::UnitId Id = CivSim::NoUnit;
	const int32 Furthest = State.Map.GetWidth() + State.Map.GetHeight() + FMath::Abs(Wanted.Q) + FMath::Abs(Wanted.R);
	for (int32 Distance = 0; Distance <= Furthest && Id == CivSim::NoUnit; ++Distance)
	{
		for (int32 R = 0; R < State.Map.GetHeight() && Id == CivSim::NoUnit; ++R)
		{
			for (int32 Q = 0; Q < State.Map.GetWidth() && Id == CivSim::NoUnit; ++Q)
			{
				const CivSim::HexCoord Coord{Q, R};
				if (CivSim::HexDistance(Coord, Wanted) == Distance && !CivSim::IsWater(Game->Rules, State.Map, Coord))
				{
					Id = CivSim::SpawnUnit(Game->Rules, State, Start.Player, Type, Coord);
				}
			}
		}
	}

	if (const CivSim::Unit* Unit = State.FindUnit(Id))
	{
		ReportAbout(Unit->Owner, Unit->Position.Q, Unit->Position.R,
			FString::Printf(TEXT("Spawned %s for %s"), *Describe(*Unit), *PlayerLabel(Unit->Owner)));
	}
	else
	{
		Report(FString::Printf(TEXT("Could not spawn a '%s' for player %d"), *Start.Type, Start.Player), true);
	}
}

void ACivViewBoardActor::DebugSpawnUnit(int32 Player, const FString& Type, int32 Q, int32 R)
{
	if (!Game)
	{
		return;
	}
	FCivViewStartUnit Start;
	Start.Player = Player;
	Start.Type = Type;
	Start.Tile = FIntPoint(Q, R);
	SpawnStartUnit(Start);
	DrawGame();
}

void ACivViewBoardActor::SetUpControls()
{
	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller)
	{
		Report(TEXT("No player controller: the board cannot take input"), true);
		return;
	}

	// Look straight down at the middle of the board, far enough to see all of it.
	const FVector First = HexToLocal(0, 0);
	const FVector Last = HexToLocal(Game->State.Map.GetWidth() - 1, Game->State.Map.GetHeight() - 1);
	const float SpanX = Last.X - First.X + 2.0f * HexSize;
	const float SpanY = Last.Y - First.Y + 2.0f * HexSize;
	const float Height = 1.1f * FMath::Max(SpanX / 2.0f, SpanY / 1.1f); // 90 degree field of view, wide screen
	PlayCamera->SetRelativeLocationAndRotation((First + Last) / 2.0f + FVector(0.0f, 0.0f, Height), FRotator(-90.0f, -90.0f, 0.0f));
	Controller->SetViewTarget(this);
	if (APawn* Pawn = Controller->GetPawn())
	{
		Pawn->SetActorHiddenInGame(true);
	}

	Controller->bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Controller->SetInputMode(Mode);
	EnableInput(Controller);
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ACivViewBoardActor::HandleClick);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ACivViewBoardActor::EndTurn);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ACivViewBoardActor::CycleSelectedCityBuild);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ACivViewBoardActor::FoundWithSelectedUnit);
}

void ACivViewBoardActor::HandleClick()
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	FVector Origin;
	FVector Direction;
	if (!Controller || !Controller->DeprojectMousePositionToWorld(Origin, Direction))
	{
		return;
	}
	// Intersect the mouse ray with the top of the tiles, in the actor's own space.
	const FVector LocalOrigin = GetActorTransform().InverseTransformPosition(Origin);
	const FVector LocalDirection = GetActorTransform().InverseTransformVector(Direction);
	if (FMath::IsNearlyZero(LocalDirection.Z))
	{
		return;
	}
	const double Distance = (TileTop - LocalOrigin.Z) / LocalDirection.Z;
	if (Distance > 0.0)
	{
		const FIntPoint Tile = LocalToHex(LocalOrigin + LocalDirection * Distance);
		ClickTile(Tile.X, Tile.Y);
	}
}

void ACivViewBoardActor::ClickTile(int32 Q, int32 R)
{
	if (!Game)
	{
		return;
	}
	if (IsAiTurn())
	{
		Report(FString::Printf(TEXT("Not your turn: %s is playing"), *PlayerLabel(Game->State.Players[Game->State.ActivePlayerIndex].Id)), true);
		return;
	}
	CivSim::GameState& State = Game->State;
	const CivSim::HexCoord Coord{Q, R};
	const CivSim::PlayerId Active = State.Players[State.ActivePlayerIndex].Id;

	const CivSim::City* Here = CivSim::CityAt(State, Coord);
	const CivSim::CityId OwnCity = Here && Here->Owner == Active ? Here->Id : CivSim::NoCity;

	// Clicking a tile with the active player's units selects one. Clicking it again moves on
	// to the next unit there, then to their city under them, or deselects.
	TArray<const CivSim::Unit*> Own;
	for (const CivSim::Unit& Unit : State.Units)
	{
		if (Unit.Position == Coord && Unit.Owner == Active)
		{
			Own.Add(&Unit);
		}
	}
	if (Own.Num() > 0)
	{
		const int32 Current = Own.IndexOfByPredicate([this](const CivSim::Unit* U) { return U->Id == Game->Selected; });
		const bool bPastLast = Current == Own.Num() - 1;
		if (bPastLast && OwnCity != CivSim::NoCity)
		{
			SelectCity(OwnCity);
			return;
		}
		const CivSim::Unit& Unit = *Own[bPastLast ? Current : Current + 1];
		Game->SelectedCity = CivSim::NoCity;
		Game->Selected = bPastLast ? CivSim::NoUnit : Unit.Id;
		Report(FString::Printf(TEXT("%s %s"), bPastLast ? TEXT("Deselected") : TEXT("Selected"), *Describe(Unit)));
		DrawGame();
		return;
	}

	// An empty city of the active player: the selected unit moves in if it can, otherwise
	// the city is selected.
	if (OwnCity != CivSim::NoCity
		&& !(State.FindUnit(Game->Selected) && CivSim::ComputeMovementCosts(Game->Rules, State, Game->Selected).count(Coord)))
	{
		SelectCity(OwnCity);
		return;
	}

	if (State.FindUnit(Game->Selected))
	{
		if (CanView(Q, R) && CivSim::EnemyUnitAt(Game->Rules, State, Active, Coord))
		{
			AttackUnit(Game->Selected, Q, R);
			return;
		}
		MoveUnit(Game->Selected, Q, R);
		return;
	}
	if (Game->SelectedCity != CivSim::NoCity)
	{
		Game->SelectedCity = CivSim::NoCity;
		DrawGame();
	}
	const CivSim::Unit* Other = CivSim::UnitAt(State, Coord);
	if (Other && CanView(Q, R))
	{
		Report(FString::Printf(TEXT("Cannot select that unit: it belongs to %s and it is %s's turn"),
			*PlayerLabel(Other->Owner), *PlayerLabel(Active)), true);
		return;
	}
	Report(FString::Printf(TEXT("Clicked (%d, %d): no unit there, and none selected"), Q, R));
}

bool ACivViewBoardActor::MoveUnit(int32 UnitId, int32 Q, int32 R)
{
	if (!Game)
	{
		return false;
	}
	CivSim::GameState& State = Game->State;
	const CivSim::Unit* Unit = State.FindUnit(UnitId);
	if (!Unit)
	{
		Report(FString::Printf(TEXT("Cannot move: there is no unit %d"), UnitId), true);
		return false;
	}
	const CivSim::PlayerId Active = State.Players[State.ActivePlayerIndex].Id;
	if (Unit->Owner != Active)
	{
		Report(FString::Printf(TEXT("Cannot move unit %d: it belongs to %s and it is %s's turn"),
			UnitId, *PlayerLabel(Unit->Owner), *PlayerLabel(Active)), true);
		return false;
	}
	const CivSim::HexCoord To{Q, R};
	FString Refusal = Unit->Position == To ? FString(TEXT("it is already there")) : MoveRefusal(*Game, *Unit, To);
	// A reason must not give away what is on a tile the player cannot see.
	if (!Refusal.IsEmpty() && State.Map.TileAt(To) && Unit->MovementRemaining > 0 && !CanView(Q, R))
	{
		Refusal = TEXT("it is out of sight and cannot be reached");
	}
	if (!Refusal.IsEmpty() || !CivSim::TryMoveUnit(Game->Rules, State, UnitId, To))
	{
		Report(FString::Printf(TEXT("Cannot move unit %d to (%d, %d): %s"), UnitId, Q, R,
			Refusal.IsEmpty() ? TEXT("not allowed") : *Refusal), true);
		return false;
	}
	ReportAbout(Active, Q, R, FString::Printf(TEXT("Moved %s"), *Describe(*State.FindUnit(UnitId))));
	DrawGame();
	return true;
}

void ACivViewBoardActor::LogState() const
{
	if (!Game)
	{
		return;
	}
	FString Line = TurnText().ToString();
	for (const CivSim::Unit& Unit : Game->State.Units)
	{
		Line += FString::Printf(TEXT(" | %s owner %d"), *Describe(Unit), Unit.Owner);
	}
	for (const CivSim::City& City : Game->State.Cities)
	{
		Line += FString::Printf(TEXT(" | City %d at (%d, %d) owner %d: %s"), City.Id, City.Position.Q, City.Position.R,
			City.Owner, *CivView::CityBuildText(Game->Rules, City));
	}
	UE_LOG(LogCivView, Log, TEXT("%s"), *Line);
}
