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
		// Computers in generated games choose their own build; the two player scenario
		// starts both cities on the same one.
		const CivSim::Player* CityPlayer = Game->State.FindPlayer(City.Owner);
		if (Game->State.Players.size() != 2 && CityPlayer && CityPlayer->bAi)
		{
			continue;
		}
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
	// The next choice after the current one that the city can build; from the first when the
	// city builds something else.
	const int32 Current = BuildChoices.Find(UTF8_TO_TCHAR(City->Producing.c_str()));
	bool bChanged = false;
	for (int32 Step = 1; Step <= BuildChoices.Num() && !bChanged; ++Step)
	{
		const FString& Next = BuildChoices[(Current + Step) % BuildChoices.Num()];
		std::string Error;
		bChanged = CivSim::SetProduction(Game->Rules, State, CityId, TCHAR_TO_UTF8(*Next), Error);
		if (!bChanged)
		{
			Report(FString::Printf(TEXT("City %d cannot build '%s': %s"), CityId, *Next, UTF8_TO_TCHAR(Error.c_str())), true);
		}
	}
	if (!bChanged)
	{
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
		Report(FString::Printf(TEXT("Not your turn: %s is playing"), *PlayerLabel(Game->State.Players[Game->State.ActivePlayerIndex].Id)), true);
		return;
	}
	if (!Game->State.FindCity(Game->SelectedCity))
	{
		Report(TEXT("Select one of your cities first (click it)"), true);
		return;
	}
	CycleCityBuild(Game->SelectedCity);
}

bool ACivViewBoardActor::FoundCity(int32 UnitId)
{
	if (!Game)
	{
		return false;
	}
	CivSim::GameState& State = Game->State;
	std::string Error;
	const CivSim::CityId Id = CivSim::TryFoundCity(Game->Rules, State, UnitId, Error);
	if (Id == CivSim::NoCity)
	{
		Report(FString::Printf(TEXT("Cannot found a city with unit %d: %s"), UnitId, UTF8_TO_TCHAR(Error.c_str())), true);
		return false;
	}
	const CivSim::PlayerId Founder = State.FindCity(Id)->Owner;
	if (BuildChoices.Num() > 0 && !CivSim::SetProduction(Game->Rules, State, Id, TCHAR_TO_UTF8(*BuildChoices[0]), Error))
	{
		Report(FString::Printf(TEXT("City %d cannot build '%s': %s"), Id, *BuildChoices[0], UTF8_TO_TCHAR(Error.c_str())), true);
	}
	const CivSim::City& City = *State.FindCity(Id);
	Game->Selected = CivSim::NoUnit;
	Game->SelectedCity = Id;
	ReportAbout(Founder, City.Position.Q, City.Position.R, FString::Printf(TEXT("%s founded city %d at (%d, %d): %s"),
		*PlayerLabel(Founder), Id, City.Position.Q, City.Position.R, *CivView::CityBuildText(Game->Rules, City)));
	DrawGame();
	return true;
}

void ACivViewBoardActor::FoundWithSelectedUnit()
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
	if (!Game->State.FindUnit(Game->Selected))
	{
		Report(TEXT("Select one of your settlers first (click it)"), true);
		return;
	}
	FoundCity(Game->Selected);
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
		if (Result.bGrew)
		{
			ReportAbout(City->Owner, City->Position.Q, City->Position.R, FString::Printf(
				TEXT("[Growth] Turn %d: city %d of player %d grew to population %d (%d food for the next)"),
				Game->State.Turn, City->Id, City->Owner, City->Population, CivSim::GrowthThreshold(Game->Rules, City->Population)));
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
