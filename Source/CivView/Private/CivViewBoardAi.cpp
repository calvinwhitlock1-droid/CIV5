// Running computer players on the board, and a testing aid that plays many rounds at once
// and checks them. Every AI decision is made by CivSim from its own player's view.

#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Ai.h"
#include "CivSim/Visibility.h"

#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "TimerManager.h"
#include "Engine/World.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>

using CivView::Report;

namespace
{
	CivSim::AiSettings MakeAiSettings(int32 Seed, int32 ActionLimit)
	{
		CivSim::AiSettings Settings; // every tuning value has its default there
		Settings.Seed = static_cast<uint32_t>(Seed);
		if (ActionLimit >= 0)
		{
			Settings.MaxActionsPerTurn = ActionLimit;
		}
		return Settings;
	}
}

CivSim::AiTurnReport ACivViewBoardActor::PlayAiPlayer()
{
	const CivSim::AiSettings Settings = MakeAiSettings(AiSeed, AiActionLimit);
	const CivSim::AiTurnReport Turn = CivSim::PlayAiTurn(Game->Rules, Game->State, Settings);

	// Always in the log; on screen only what happens where the viewer can see.
	const auto Tell = [this](CivSim::HexCoord At, const FString& Message, bool bRejected)
	{
		if (CanView(At.Q, At.R))
		{
			Report(Message, bRejected);
		}
		else
		{
			UE_LOG(LogCivView, Log, TEXT("%s"), *Message);
		}
	};
	for (const CivSim::AiAction& Action : Turn.Actions)
	{
		const FString Prefix = FString::Printf(TEXT("[AI] P%d:"), Turn.Player);
		const FString Outcome = Action.bAccepted ? FString() : FString::Printf(TEXT(" - REJECTED: %s"), UTF8_TO_TCHAR(Action.Refusal.c_str()));
		switch (Action.Kind)
		{
		case CivSim::AiActionKind::Attack:
			Tell(Action.Target, Action.bAccepted
				? FString::Printf(TEXT("%s unit %d attacks unit %d at (%d, %d): %d damage, %d health left%s"), *Prefix, Action.Unit,
					Action.Attack.Defender, Action.Target.Q, Action.Target.R, Action.Attack.Damage, Action.Attack.DefenderHealth,
					Action.Attack.bDefenderDestroyed ? TEXT(" - destroyed") : TEXT(""))
				: FString::Printf(TEXT("%s unit %d attacks (%d, %d)%s"), *Prefix, Action.Unit, Action.Target.Q, Action.Target.R, *Outcome),
				!Action.bAccepted);
			break;
		case CivSim::AiActionKind::Move:
			Tell(Action.Target, FString::Printf(TEXT("%s unit %d moves to (%d, %d) towards %s at (%d, %d)%s"), *Prefix, Action.Unit,
				Action.Target.Q, Action.Target.R, UTF8_TO_TCHAR(Action.Why.c_str()), Action.Goal.Q, Action.Goal.R, *Outcome), !Action.bAccepted);
			break;
		case CivSim::AiActionKind::Found:
			Tell(Action.Target, Action.bAccepted
				? FString::Printf(TEXT("%s unit %d founds city %d at (%d, %d)"), *Prefix, Action.Unit, Action.City, Action.Target.Q, Action.Target.R)
				: FString::Printf(TEXT("%s unit %d founds a city at (%d, %d)%s"), *Prefix, Action.Unit, Action.Target.Q, Action.Target.R, *Outcome),
				!Action.bAccepted);
			break;
		case CivSim::AiActionKind::Build:
			// What another player builds is not shown on screen.
			UE_LOG(LogCivView, Log, TEXT("%s city %d builds %s%s"), *Prefix, Action.City, UTF8_TO_TCHAR(Action.Item.c_str()), *Outcome);
			break;
		}
	}
	if (Turn.bActionCapHit || Turn.bTimeCapHit)
	{
		UE_LOG(LogCivView, Log, TEXT("[AI] P%d: %s cap hit after %d actions and %.2f ms; ending its turn"), Turn.Player,
			Turn.bActionCapHit ? TEXT("action") : TEXT("time"), static_cast<int32>(Turn.Actions.size()), Turn.Milliseconds);
	}
	UE_LOG(LogCivView, Log, TEXT("[AI] P%d: done, %d actions, %d rejected, %.2f ms"), Turn.Player,
		static_cast<int32>(Turn.Actions.size()), Turn.Rejected, Turn.Milliseconds);
	return Turn;
}

void ACivViewBoardActor::RunAiTurn()
{
	if (!IsAiTurn())
	{
		return;
	}
	PlayAiPlayer();
	AdvanceTurn();
}

void ACivViewBoardActor::SimulateRounds(int32 Rounds)
{
	if (!Game || Rounds <= 0)
	{
		return;
	}
	CivSim::GameState& State = Game->State;
	const CivSim::AiSettings Settings = MakeAiSettings(AiSeed, AiActionLimit);
	const double MemoryBefore = FPlatformMemory::GetStats().UsedPhysical / (1024.0 * 1024.0);
	const int32 FirstTurn = State.Turn;
	const int32 LastTurn = FirstTurn + Rounds;

	int32 AiTurns = 0, HumanTurns = 0, Attacks = 0, Moves = 0, Builds = 0, Founded = 0, Rejected = 0, ActionCaps = 0, TimeCaps = 0;
	int32 Destroyed = 0, Completed = 0, MostActions = 0, MostCities = 0;
	int32 OrderErrors = 0, OwnershipErrors = 0, SightErrors = 0;
	double AiTotal = 0.0, AiWorst = 0.0, TurnTotal = 0.0, TurnWorst = 0.0, RoundTotal = 0.0, RoundWorst = 0.0, RoundTime = 0.0;
	std::map<CivSim::PlayerId, int32> TakenThisRound;
	std::set<std::string> Refusals;

	// A round can never take more turns than there are players, so this always ends.
	const int32 MostTurns = Rounds * static_cast<int32>(State.Players.size()) + 1;
	for (int32 Count = 0; Count < MostTurns && State.Turn < LastTurn; ++Count)
	{
		const CivSim::PlayerId Id = State.Players[State.ActivePlayerIndex].Id;
		const bool bAi = IsAiTurn();
		const int32 Round = State.Turn;
		++TakenThisRound[Id];
		const double Start = FPlatformTime::Seconds();

		if (bAi)
		{
			++AiTurns;
			// Audit of the fog rule: the view the AI decides from holds nothing out of sight.
			const CivSim::GameState View = CivSim::MakePlayerView(State, Id);
			for (const CivSim::Unit& Unit : View.Units)
			{
				SightErrors += Unit.Owner != Id && CivSim::TileVisibility(State, Id, Unit.Position) != CivSim::Visibility::Visible ? 1 : 0;
			}
			for (const CivSim::City& City : View.Cities)
			{
				SightErrors += City.Owner != Id && CivSim::TileVisibility(State, Id, City.Position) != CivSim::Visibility::Visible ? 1 : 0;
			}
			const std::vector<CivSim::Unit> UnitsBefore = State.Units;
			const std::vector<CivSim::City> CitiesBefore = State.Cities;
			const CivSim::HexMap MapBefore = State.Map;
			const double AuditDone = FPlatformTime::Seconds();

			const CivSim::AiTurnReport Turn = PlayAiPlayer();

			AiTotal += Turn.Milliseconds;
			AiWorst = FMath::Max(AiWorst, Turn.Milliseconds);
			MostActions = FMath::Max(MostActions, static_cast<int32>(Turn.Actions.size()));
			Rejected += Turn.Rejected;
			ActionCaps += Turn.bActionCapHit ? 1 : 0;
			TimeCaps += Turn.bTimeCapHit ? 1 : 0;
			std::set<CivSim::UnitId> Hit;
			for (const CivSim::AiAction& Action : Turn.Actions)
			{
				if (!Action.bAccepted)
				{
					Refusals.insert(Action.Refusal);
					continue;
				}
				Attacks += Action.Kind == CivSim::AiActionKind::Attack ? 1 : 0;
				Moves += Action.Kind == CivSim::AiActionKind::Move ? 1 : 0;
				Builds += Action.Kind == CivSim::AiActionKind::Build ? 1 : 0;
				Founded += Action.Kind == CivSim::AiActionKind::Found ? 1 : 0;
				SightErrors += Action.Kind == CivSim::AiActionKind::Found && !Action.bTargetInSight ? 1 : 0;
				if (Action.Kind == CivSim::AiActionKind::Attack)
				{
					Hit.insert(Action.Attack.Defender);
					Destroyed += Action.Attack.bDefenderDestroyed ? 1 : 0;
					SightErrors += Action.bTargetInSight ? 0 : 1;
				}
			}
			// Nothing of another player's may change, except health where it was attacked.
			for (const CivSim::Unit& Old : UnitsBefore)
			{
				if (Old.Owner == Id)
				{
					continue;
				}
				const CivSim::Unit* Now = State.FindUnit(Old.Id);
				const bool bSame = Now && Now->Position == Old.Position && Now->MovementRemaining == Old.MovementRemaining
					&& (Now->Health == Old.Health || Hit.count(Old.Id));
				OwnershipErrors += bSame || (!Now && Hit.count(Old.Id)) ? 0 : 1;
			}
			for (const CivSim::City& Old : CitiesBefore)
			{
				const CivSim::City* Now = State.FindCity(Old.Id);
				OwnershipErrors += Old.Owner != Id && (!Now || Now->Producing != Old.Producing || Now->Production != Old.Production) ? 1 : 0;
			}
			// A city founded in this turn is the player's own and takes no tile from anyone else.
			for (size_t i = CitiesBefore.size(); i < State.Cities.size(); ++i)
			{
				OwnershipErrors += State.Cities[i].Owner != Id ? 1 : 0;
			}
			for (int32 R = 0; R < State.Map.GetHeight(); ++R)
			{
				for (int32 Q = 0; Q < State.Map.GetWidth(); ++Q)
				{
					const CivSim::CityId Was = MapBefore.TileAt({Q, R})->OwnerCity;
					const CivSim::City* Holder = Was == CivSim::NoCity ? nullptr : State.FindCity(Was);
					OwnershipErrors += Holder && Holder->Owner != Id && State.Map.TileAt({Q, R})->OwnerCity != Was ? 1 : 0;
				}
			}
			UE_LOG(LogCivView, Verbose, TEXT("audit %.2f ms"), (AuditDone - Start) * 1000.0);
		}
		else
		{
			++HumanTurns; // the human passes
		}

		CivSim::UnitId HighestBefore = CivSim::NoUnit;
		for (const CivSim::Unit& Unit : State.Units)
		{
			HighestBefore = std::max(HighestBefore, Unit.Id);
		}
		if (!AdvanceTurn())
		{
			break;
		}
		for (const CivSim::Unit& Unit : State.Units)
		{
			Completed += Unit.Id > HighestBefore ? 1 : 0;
		}

		const double Spent = (FPlatformTime::Seconds() - Start) * 1000.0;
		TurnTotal += Spent;
		TurnWorst = FMath::Max(TurnWorst, Spent);
		RoundTime += Spent;
		if (State.Turn != Round)
		{
			// Every player still alive had exactly one turn in the round; nobody had two.
			for (const CivSim::Player& Player : State.Players)
			{
				const int32 Times = TakenThisRound[Player.Id];
				OrderErrors += Times > 1 || (Player.bAlive && Times != 1) ? 1 : 0;
			}
			TakenThisRound.clear();
			FString Counts;
			for (const CivSim::Player& Player : State.Players)
			{
				const int32 Owned = static_cast<int32>(std::count_if(State.Cities.begin(), State.Cities.end(),
					[&Player](const CivSim::City& City) { return City.Owner == Player.Id; }));
				MostCities = FMath::Max(MostCities, Owned);
				Counts += FString::Printf(TEXT(" P%d=%d"), Player.Id, Owned);
			}
			UE_LOG(LogCivView, Log, TEXT("SIMROUND %d cities:%s"), Round, *Counts);
			RoundTotal += RoundTime;
			RoundWorst = FMath::Max(RoundWorst, RoundTime);
			RoundTime = 0.0;
		}
	}
	GetWorld()->GetTimerManager().ClearTimer(AiTimer);

	const int32 Played = State.Turn - FirstTurn;
	int32 Alive = 0;
	for (const CivSim::Player& Player : State.Players)
	{
		Alive += Player.bAlive ? 1 : 0;
	}
	UE_LOG(LogCivView, Log, TEXT("SIM players %d on %dx%d: %d rounds (turn %d to %d), %d AI turns, %d human turns, %d alive"),
		static_cast<int32>(State.Players.size()), State.Map.GetWidth(), State.Map.GetHeight(), Played, FirstTurn, State.Turn, AiTurns, HumanTurns, Alive);
	UE_LOG(LogCivView, Log, TEXT("SIM actions: %d moves, %d attacks (%d destroyed), %d build changes, %d cities founded, %d units built, %d units and %d cities now; most in one turn %d of %d"),
		Moves, Attacks, Destroyed, Builds, Founded, Completed, static_cast<int32>(State.Units.size()), static_cast<int32>(State.Cities.size()),
		MostActions, Settings.MaxActionsPerTurn);
	UE_LOG(LogCivView, Log, TEXT("SIM checks: %d turn order errors, %d changes to other players, %d sight errors; %d rejected, %d action caps, %d time caps (%.0f ms)"),
		OrderErrors, OwnershipErrors, SightErrors, Rejected, ActionCaps, TimeCaps, Settings.TimeBudgetMs);
	UE_LOG(LogCivView, Log, TEXT("SIM cities: most held by one player %d, computer target %d"), MostCities, Settings.WantedCities);
	for (const std::string& Reason : Refusals)
	{
		UE_LOG(LogCivView, Log, TEXT("SIM rejection reason: %s"), UTF8_TO_TCHAR(Reason.c_str()));
	}
	UE_LOG(LogCivView, Log, TEXT("SIM time ms: AI decisions average %.3f, worst %.3f; whole turn (with checks and drawing) average %.3f, worst %.3f; round average %.1f, worst %.1f"),
		AiTurns ? AiTotal / AiTurns : 0.0, AiWorst, AiTurns + HumanTurns ? TurnTotal / (AiTurns + HumanTurns) : 0.0, TurnWorst,
		Played ? RoundTotal / Played : 0.0, RoundWorst);
	UE_LOG(LogCivView, Log, TEXT("SIM memory: fog %d bytes for %d tiles; process %.0f MB before, %.0f MB after"),
		static_cast<int32>((State.VisibleBits.size() + State.ExploredBits.size()) * sizeof(uint64_t)),
		State.Map.GetWidth() * State.Map.GetHeight(), MemoryBefore, FPlatformMemory::GetStats().UsedPhysical / (1024.0 * 1024.0));
}
