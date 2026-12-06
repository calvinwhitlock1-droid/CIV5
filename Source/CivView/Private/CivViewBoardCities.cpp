// City production on the board: what each city builds, and what its turn produced.
// Every production decision is made by CivSim.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Cities.h"

#include <string>

using CivView::Report;

FString CivView::CityBuildText(const CivSim::RuleTables& Rules, const CivSim::City& City)
{
	if (City.Producing.empty())
	{
		return TEXT("Idle");
	}
	const CivSim::UnitTypeRule* Unit = Rules.FindUnitType(City.Producing);
	const CivSim::BuildingRule* Building = Unit ? nullptr : Rules.FindBuilding(City.Producing);
	const int32 Cost = Unit ? Unit->Cost : (Building ? Building->Cost : 0);
	const FString Item = UTF8_TO_TCHAR(City.Producing.c_str());
	// Production at or above the cost means the unit is finished and waiting for a tile.
	return City.Production >= Cost ? Item + TEXT(" blocked")
		: FString::Printf(TEXT("%s %d/%d"), *Item, City.Production, Cost);
}

void ACivViewBoardActor::StartCityBuilds()
{
	if (BuildChoices.Num() == 0)
	{
		return;
	}
	for (const CivSim::City& City : Game->State.Cities)
	{
		std::string Error;
		if (!CivSim::SetProduction(Game->Rules, Game->State, City.Id, TCHAR_TO_UTF8(*BuildChoices[0]), Error))
		{
			Report(FString::Printf(TEXT("City %d cannot build '%s': %s"), City.Id, *BuildChoices[0], UTF8_TO_TCHAR(Error.c_str())), true);
			continue;
		}
		ReportAbout(City.Owner, City.Position.Q, City.Position.R, FString::Printf(TEXT("City %d of %s at (%d, %d): %s"),
			City.Id, *PlayerLabel(City.Owner), City.Position.Q, City.Position.R, *CivView::CityBuildText(Game->Rules, City)));
	}
	DrawGame();
}

bool ACivViewBoardActor::CycleCityBuild(int32 CityId)
{
	if (!Game)
	{
		return false;
	}
	CivSim::GameState& State = Game->State;
	const CivSim::City* City = State.FindCity(CityId);
	const CivSim::PlayerId Active = State.Players[State.ActivePlayerIndex].Id;
	if (!City || City->Owner != Active || BuildChoices.Num() == 0)
	{
		const TCHAR* Why = !City ? TEXT("there is no such city")
			: City->Owner != Active ? TEXT("it is not that city's player's turn")
			: TEXT("there is nothing to choose");
		Report(FString::Printf(TEXT("Cannot change city %d: %s"), CityId, Why), true);
		return false;
	}
	// The choice after the current one; the first when the city builds something else.
	const int32 Current = BuildChoices.Find(UTF8_TO_TCHAR(City->Producing.c_str()));
	const FString& Next = BuildChoices[(Current + 1) % BuildChoices.Num()];
	std::string Error;
	if (!CivSim::SetProduction(Game->Rules, State, CityId, TCHAR_TO_UTF8(*Next), Error))
	{
		Report(FString::Printf(TEXT("City %d cannot build '%s': %s"), CityId, *Next, UTF8_TO_TCHAR(Error.c_str())), true);
		return false;
	}
	Report(FString::Printf(TEXT("City %d of %s now builds: %s"), CityId, *PlayerLabel(Active),
		*CivView::CityBuildText(Game->Rules, *State.FindCity(CityId))));
	DrawGame();
	return true;
}

void ACivViewBoardActor::SelectCity(int32 CityId)
{
	// Selecting the selected city again deselects it.
	const bool bWasSelected = Game->SelectedCity == CityId;
	Game->Selected = CivSim::NoUnit;
	Game->SelectedCity = bWasSelected ? CivSim::NoCity : CityId;
	Report(FString::Printf(TEXT("%s city %d"), bWasSelected ? TEXT("Deselected") : TEXT("Selected"), CityId));
	DrawGame();
}

void ACivViewBoardActor::CycleSelectedCityBuild()
{
	if (!Game)
	{
		return;
	}
	if (IsAiTurn())
	{
		Report(FString::Printf(TEXT("Not your turn: %s is playing"), *PlayerLabel(AiPlayer)), true);
		return;
	}
	if (!Game->State.FindCity(Game->SelectedCity))
	{
		Report(TEXT("Select one of your cities first (click it)"), true);
		return;
	}
	CycleCityBuild(Game->SelectedCity);
}

void ACivViewBoardActor::ReportCityTurns(const std::vector<CivSim::CityTurnResult>& Results)
{
	for (const CivSim::CityTurnResult& Result : Results)
	{
		const CivSim::City* City = Game->State.FindCity(Result.City);
		if (!City)
		{
			continue;
		}
		if (const CivSim::Unit* Unit = Game->State.FindUnit(Result.Built))
		{
			ReportAbout(City->Owner, Unit->Position.Q, Unit->Position.R, FString::Printf(TEXT("Turn %d: city %d of %s completed %s %d at (%d, %d), owner %d; next: %s"),
				Game->State.Turn, City->Id, *PlayerLabel(City->Owner), UTF8_TO_TCHAR(Unit->Type.c_str()), Unit->Id,
				Unit->Position.Q, Unit->Position.R, Unit->Owner, *CivView::CityBuildText(Game->Rules, *City)));
		}
		else if (Result.bBlocked)
		{
			ReportAbout(City->Owner, City->Position.Q, City->Position.R, FString::Printf(TEXT("Turn %d: city %d of %s is blocked: its finished %s waits for a free tile (%d production held)"),
				Game->State.Turn, City->Id, *PlayerLabel(City->Owner), UTF8_TO_TCHAR(City->Producing.c_str()), City->Production), true);
		}
	}
}
