// Turn flow and the turn panel. The rules for ending a turn are CivSim's (EndTurn);
// this file adds who controls each player and how the player is told.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/TurnLoop.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#include <string>

using CivView::Report;

bool ACivViewBoardActor::IsAiTurn() const
{
	return Game && Game->State.Players[Game->State.ActivePlayerIndex].bAi;
}

FString ACivViewBoardActor::PlayerLabel(int32 PlayerId) const
{
	const CivSim::Player* Player = Game ? Game->State.FindPlayer(PlayerId) : nullptr;
	return FString::Printf(TEXT("%s (%s)"), Player ? UTF8_TO_TCHAR(Player->Name.c_str()) : TEXT("?"),
		Player && Player->bAi ? TEXT("AI") : TEXT("human"));
}

FText ACivViewBoardActor::TurnText() const
{
	if (!Game)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("Turn %d: %s to play"), Game->State.Turn,
		*PlayerLabel(Game->State.Players[Game->State.ActivePlayerIndex].Id)));
}

void ACivViewBoardActor::BeginTurn(bool bAfterHuman)
{
	if (!IsAiTurn())
	{
		Report(TurnText().ToString());
		return;
	}
	UE_LOG(LogCivView, Log, TEXT("%s"), *TurnText().ToString()); // too many to show on screen
	// A pause after a human so the change can be seen; between computers, the next frame,
	// so one runs per frame and none holds up the game.
	GetWorld()->GetTimerManager().SetTimer(AiTimer, this, &ACivViewBoardActor::RunAiTurn,
		bAfterHuman ? FMath::Max(AiTurnSeconds, 0.1f) : 0.001f, false);
}

bool ACivViewBoardActor::AdvanceTurn()
{
	GetWorld()->GetTimerManager().ClearTimer(AiTimer);
	const bool bWasHuman = !IsAiTurn();
	const int32 Round = Game->State.Turn;
	std::string Error;
	std::vector<CivSim::CityTurnResult> Cities;
	if (!CivSim::EndTurn(Game->Rules, Game->State, Error, &Cities))
	{
		Report(FString::Printf(TEXT("Cannot end the turn: %s"), UTF8_TO_TCHAR(Error.c_str())), true);
		return false;
	}
	Game->Selected = CivSim::NoUnit;
	Game->SelectedCity = CivSim::NoCity;
	BeginTurn(bWasHuman);
	ReportCityTurns(Cities);
	// Redrawing between every two computers would cost more than their turns.
	if (!IsAiTurn() || Game->State.Turn != Round)
	{
		DrawGame();
	}
	return true;
}

void ACivViewBoardActor::EndTurn()
{
	if (!Game)
	{
		return;
	}
	if (IsAiTurn())
	{
		Report(FString::Printf(TEXT("Cannot end the turn: %s is playing"), *PlayerLabel(Game->State.Players[Game->State.ActivePlayerIndex].Id)), true);
		return;
	}
	AdvanceTurn();
}

FReply ACivViewBoardActor::OnEndTurnClicked()
{
	EndTurn();
	return FReply::Handled();
}

void ACivViewBoardActor::ShowTurnPanel()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport || TurnPanel)
	{
		return;
	}
	TurnPanel = SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(24.0f)
		[
			SNew(SBorder)
			.Padding(12.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
				[
					SNew(STextBlock).Text_UObject(this, &ACivViewBoardActor::TurnText)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					// Not focusable, so the keyboard stays with the board after a click.
					SNew(SButton)
					.IsFocusable(false)
					.OnClicked_UObject(this, &ACivViewBoardActor::OnEndTurnClicked)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("End Turn (Enter)")))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock).Text_UObject(this, &ACivViewBoardActor::SelectionText)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.IsFocusable(false)
					.Visibility_UObject(this, &ACivViewBoardActor::BuildButtonVisibility)
					.OnClicked_UObject(this, &ACivViewBoardActor::OnBuildClicked)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("Change build (B)")))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.IsFocusable(false)
					.Visibility_UObject(this, &ACivViewBoardActor::FoundButtonVisibility)
					.OnClicked_UObject(this, &ACivViewBoardActor::OnFoundClicked)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("Found city (F)")))
					]
				]
			]
		];
	Viewport->AddViewportWidgetContent(TurnPanel.ToSharedRef());
}

void ACivViewBoardActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(AiTimer);
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && TurnPanel)
	{
		Viewport->RemoveViewportWidgetContent(TurnPanel.ToSharedRef());
	}
	TurnPanel.Reset();
	Super::EndPlay(EndPlayReason);
}
