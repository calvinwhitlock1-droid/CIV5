// What the on-screen panel says about the selected unit or city, and its buttons.
// Numbers come from CivSim; this file only words them.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Cities.h"

#include "Input/Reply.h"
#include "Layout/Visibility.h"

namespace
{
	FString Points(int32 Sixtieths)
	{
		return FString::Printf(TEXT("%.1f"), static_cast<float>(Sixtieths) / CivSim::MovePoint);
	}
}

FText ACivViewBoardActor::SelectionText() const
{
	if (!Game)
	{
		return FText::GetEmpty();
	}
	const CivSim::RuleTables& Rules = Game->Rules;
	const CivSim::GameState& State = Game->State;

	if (const CivSim::Unit* Unit = State.FindUnit(Game->Selected))
	{
		const CivSim::UnitTypeRule* Type = Rules.FindUnitType(Unit->Type);
		if (Type)
		{
			return FText::FromString(FString::Printf(TEXT("%s of %s at (%d, %d)\nMoves left: %s of %s\nHealth: %d of %d\nStrength: %d"),
				UTF8_TO_TCHAR(Unit->Type.c_str()), *PlayerLabel(Unit->Owner), Unit->Position.Q, Unit->Position.R,
				*Points(Unit->MovementRemaining), *Points(CivSim::FullMovement(Rules, State.Map, Unit->Type, Unit->Position)),
				Unit->Health, Type->MaxHealth, Type->CombatStrength));
		}
	}

	const CivSim::City* City = State.FindCity(Game->SelectedCity);
	if (!City)
	{
		return FText::FromString(TEXT("Nothing selected: click one of your units or cities"));
	}
	const int32 PerTurn = CivSim::CityProductionPerTurn(Rules, CivSim::CityYields(Rules, State, City->Id));
	const CivSim::UnitTypeRule* Unit = Rules.FindUnitType(City->Producing);
	const CivSim::BuildingRule* Building = Unit ? nullptr : Rules.FindBuilding(City->Producing);
	FString Queue = TEXT("Build queue: empty");
	if (Unit || Building)
	{
		const int32 Cost = Unit ? Unit->Cost : Building->Cost;
		const FString Item = UTF8_TO_TCHAR(City->Producing.c_str());
		if (City->Production >= Cost)
		{
			Queue = FString::Printf(TEXT("Build queue: %s, finished and waiting for a free tile"), *Item);
		}
		else
		{
			const FString Left = PerTurn > 0
				? FString::Printf(TEXT("%d turns left"), FMath::DivideAndRoundUp(Cost - City->Production, PerTurn))
				: FString(TEXT("no progress"));
			Queue = FString::Printf(TEXT("Build queue: %s %d/%d, %s"), *Item, City->Production, Cost, *Left);
		}
	}
	return FText::FromString(FString::Printf(TEXT("City %d of %s at (%d, %d), size %d\n%s\nProduction: %d a turn"),
		City->Id, *PlayerLabel(City->Owner), City->Position.Q, City->Position.R, City->Population, *Queue, PerTurn));
}

EVisibility ACivViewBoardActor::BuildButtonVisibility() const
{
	return Game && Game->State.FindCity(Game->SelectedCity) ? EVisibility::Visible : EVisibility::Collapsed;
}

FReply ACivViewBoardActor::OnBuildClicked()
{
	CycleSelectedCityBuild();
	return FReply::Handled();
}

EVisibility ACivViewBoardActor::FoundButtonVisibility() const
{
	const CivSim::Unit* Unit = Game ? Game->State.FindUnit(Game->Selected) : nullptr;
	const CivSim::UnitTypeRule* Type = Unit ? Game->Rules.FindUnitType(Unit->Type) : nullptr;
	return Type && Type->bFoundsCities ? EVisibility::Visible : EVisibility::Collapsed;
}

FReply ACivViewBoardActor::OnFoundClicked()
{
	FoundWithSelectedUnit();
	return FReply::Handled();
}

void ACivViewBoardActor::LogPanel() const
{
	UE_LOG(LogCivView, Log, TEXT("Panel [build button %s, found button %s]: %s"),
		BuildButtonVisibility() == EVisibility::Visible ? TEXT("shown") : TEXT("hidden"),
		FoundButtonVisibility() == EVisibility::Visible ? TEXT("shown") : TEXT("hidden"),
		*SelectionText().ToString().Replace(TEXT("\n"), TEXT(" / ")));
}
