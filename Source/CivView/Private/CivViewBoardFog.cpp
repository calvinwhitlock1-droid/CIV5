// Fog of war on the board: whose view the screen shows, and what may be reported to it.
// What a player sees is decided by CivSim.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Visibility.h"

using CivView::Report;

int32 ACivViewBoardActor::ViewPlayer() const
{
	if (!Game || !HasActorBegunPlay())
	{
		return 0; // the editor view has no fog
	}
	const int32 Active = Game->State.Players[Game->State.ActivePlayerIndex].Id;
	if (Active != AiPlayer)
	{
		return Active;
	}
	// While the AI plays, the screen keeps showing what the human sees.
	for (const CivSim::Player& Player : Game->State.Players)
	{
		if (Player.Id != AiPlayer)
		{
			return Player.Id;
		}
	}
	return Active;
}

bool ACivViewBoardActor::CanView(int32 Q, int32 R) const
{
	const int32 Viewer = ViewPlayer();
	return Game && (Viewer == 0 || CivSim::TileVisibility(Game->State, Viewer, {Q, R}) == CivSim::Visibility::Visible);
}

void ACivViewBoardActor::ReportAbout(int32 OwnerId, int32 Q, int32 R, const FString& Message, bool bRejected) const
{
	if (OwnerId == ViewPlayer() || CanView(Q, R))
	{
		Report(Message, bRejected);
	}
	else
	{
		UE_LOG(LogCivView, Log, TEXT("(out of sight) %s"), *Message);
	}
}

void ACivViewBoardActor::LogVisibility() const
{
	if (!Game)
	{
		return;
	}
	const CivSim::GameState& State = Game->State;
	const int32 Tiles = State.Map.GetWidth() * State.Map.GetHeight();
	for (const CivSim::Player& Player : State.Players)
	{
		FString Enemies;
		for (const CivSim::Unit& Unit : State.Units)
		{
			if (Unit.Owner != Player.Id && CivSim::TileVisibility(State, Player.Id, Unit.Position) == CivSim::Visibility::Visible)
			{
				Enemies += FString::Printf(TEXT(" %d at (%d, %d)"), Unit.Id, Unit.Position.Q, Unit.Position.R);
			}
		}
		const int32 Visible = static_cast<int32>(Player.Visible.size());
		const int32 Explored = static_cast<int32>(Player.Explored.size());
		UE_LOG(LogCivView, Log, TEXT("%s: %d visible, %d explored only, %d unseen; enemy units in sight:%s"),
			*PlayerLabel(Player.Id), Visible, Explored - Visible, Tiles - Explored, Enemies.IsEmpty() ? TEXT(" none") : *Enemies);
	}
	LogDrawnBoard();
}
