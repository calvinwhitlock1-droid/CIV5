#pragma once

#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"

#include <vector>

#include "CivViewBoardActor.generated.h"

class FReply;
class SWidget;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UTextRenderComponent;
struct EVisibility;
struct FCivViewGame;
namespace CivSim
{
	struct CityTurnResult;
	struct AiTurnReport;
}

// A unit placed on the board when play starts.
USTRUCT(BlueprintType)
struct FCivViewStartUnit
{
	GENERATED_BODY()

	// Player id, from 1.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Play")
	int32 Player = 1;

	// A unit type name from the rule tables.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Play")
	FString Type = TEXT("Warrior");

	// Axial coordinates. The nearest allowed land tile is used if this one is not.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Play")
	FIntPoint Tile = FIntPoint(0, 0);
};

// Draws a CivSim demo game in the level: terrain, forests, rivers, roads, cities,
// borders and units. In the editor it shows a demo with many units; in play up to 64
// players take turns, each human or computer. Humans select and move units by clicking;
// Enter or the on-screen button ends their turn.
// Everything of one kind and colour shares an instanced mesh, so the board costs a handful of draw
// calls however large it is. Components are created once in the constructor;
// OnConstruction only changes their instances, so placing and moving the actor in
// the editor does not create objects.
UCLASS(Blueprintable)
class CIVVIEW_API ACivViewBoardActor : public AActor
{
	GENERATED_BODY()

public:
	ACivViewBoardActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// What the human's left click on the tile at axial (Q, R) does. One of the active player's
	// units there is selected; clicking again selects the next one there, then their city
	// under them, or nothing.
	// Their empty city is selected unless the selected unit can move there. Otherwise the
	// selected unit attacks the enemy there or moves there.
	UFUNCTION(BlueprintCallable, Category = "Play")
	void ClickTile(int32 Q, int32 R);

	// Moves a unit of the player whose turn it is. Returns false, logs why and changes
	// nothing when it is another player's unit or the rules do not allow the move.
	UFUNCTION(BlueprintCallable, Category = "Play")
	bool MoveUnit(int32 UnitId, int32 Q, int32 R);

	// A unit of the player whose turn it is attacks the enemy unit on an adjacent tile.
	// Returns false, logs why and changes nothing when the rules do not allow it.
	UFUNCTION(BlueprintCallable, Category = "Play")
	bool AttackUnit(int32 UnitId, int32 Q, int32 R);

	// A settler of the player whose turn it is founds a city on its tile. Returns false, logs
	// why and changes nothing when the rules do not allow it.
	UFUNCTION(BlueprintCallable, Category = "Play")
	bool FoundCity(int32 UnitId);

	// The human ends their turn. Refused while the AI is playing.
	UFUNCTION(BlueprintCallable, Category = "Play")
	void EndTurn();

	// The active computer player's whole turn. Runs by itself after its turn starts.
	UFUNCTION(BlueprintCallable, Category = "Play")
	void RunAiTurn();

	// Testing aid: plays whole rounds at once, with humans passing, and logs checks and timings.
	UFUNCTION(BlueprintCallable, Category = "Debug")
	void SimulateRounds(int32 Rounds);

	// Changes what a city of the player whose turn it is builds, to the next of BuildChoices.
	// Stored production is discarded. Returns false, logs why and changes nothing otherwise.
	UFUNCTION(BlueprintCallable, Category = "Play")
	bool CycleCityBuild(int32 CityId);

	// Testing aid: logs what the selection panel says.
	UFUNCTION(BlueprintCallable, Category = "Debug")
	void LogPanel() const;

	// Testing aid: logs what each player sees and what is drawn.
	UFUNCTION(BlueprintCallable, Category = "Debug")
	void LogVisibility() const;

	// Testing aid: places a unit on the given tile, or the nearest tile the rules allow.
	UFUNCTION(BlueprintCallable, Category = "Debug")
	void DebugSpawnUnit(int32 Player, const FString& Type, int32 Q, int32 R);

	// Logs the turn, the active player, every unit and every city.
	UFUNCTION(BlueprintCallable, Category = "Play")
	void LogState() const;

	// Units created when play starts.
	UPROPERTY(EditAnywhere, Category = "Play")
	TArray<FCivViewStartUnit> StartUnits;

	// What the B key switches a city between, skipping what the city cannot build; an empty
	// name builds nothing. Cities start on the first.
	UPROPERTY(EditAnywhere, Category = "Play")
	TArray<FString> BuildChoices;

	// Number of players. With 2 the hand-made scenario (StartUnits, two cities) is used;
	// other counts get generated starts on a larger map. -CivPlayers= overrides it.
	UPROPERTY(EditAnywhere, Category = "Play", meta = (ClampMin = "1", ClampMax = "64"))
	int32 PlayerCount = 2;

	// Ids of the players controlled by people; all others are computer players.
	// -CivHumans=1,2 overrides it.
	UPROPERTY(EditAnywhere, Category = "Play")
	TArray<int32> HumanPlayers;

	// Seed of the computer players' random choices.
	UPROPERTY(EditAnywhere, Category = "Play")
	int32 AiSeed = 1;

	// Distance between generated starting cities.
	UPROPERTY(EditAnywhere, Category = "Board", meta = (ClampMin = "5", ClampMax = "50"))
	int32 StartSpacing = 8;

	// Pause after a human's turn before the computer players act.
	UPROPERTY(EditAnywhere, Category = "Play", meta = (ClampMin = "0.1"))
	float AiTurnSeconds = 1.5f;

	// Hex size in centimetres, from the centre of a hex to a corner.
	UPROPERTY(EditAnywhere, Category = "Board", meta = (ClampMin = "20.0"))
	float HexSize = 100.0f;

	// Map size in hexes. Large values are a stress test for rebuild and draw cost.
	UPROPERTY(EditAnywhere, Category = "Board", meta = (ClampMin = "1", ClampMax = "500"))
	int32 MapWidth = 16;

	UPROPERTY(EditAnywhere, Category = "Board", meta = (ClampMin = "1", ClampMax = "500"))
	int32 MapHeight = 12;

	// Rounds played after the demo cities are founded, so borders and cities can grow.
	UPROPERTY(EditAnywhere, Category = "Board", meta = (ClampMin = "0", ClampMax = "500"))
	int32 SimulatedTurns = 60;

	// Folder with the rule tables, relative to the project folder.
	UPROPERTY(EditAnywhere, Category = "Board")
	FString DataFolder = TEXT("Source/CivSim/Data");

private:
	// Height of the tile surface above the actor.
	static constexpr float TileTop = 10.0f;

	void RebuildBoard();
	void ReadCommandLine();
	void SpawnStartUnits();
	// Creates a fresh game from the rule tables; demo units are for the editor view only.
	bool LoadGame(bool bDemoUnits);
	void DrawGame();
	void SpawnStartUnit(const FCivViewStartUnit& Start);
	void SetUpControls();
	void HandleClick();
	// Shows Texts at Spots using the pooled text components in Pool, hiding any left over.
	void DrawLabels(TArray<TObjectPtr<UTextRenderComponent>>& Pool, const TArray<FVector>& Spots, const TArray<FString>& Texts);

	// Fog of war (CivViewBoardFog.cpp). The player whose view is on screen; 0 shows everything.
	int32 ViewPlayer() const;
	// True when the tile is in that player's sight.
	bool CanView(int32 Q, int32 R) const;
	// Shows a message about OwnerId's thing on (Q, R) only if the viewer may know; always logs it.
	void ReportAbout(int32 OwnerId, int32 Q, int32 R, const FString& Message, bool bRejected = false) const;
	// How many tiles and units are drawn, for LogVisibility.
	void LogDrawnBoard() const;

	// City production (CivViewBoardCities.cpp).
	void StartCityBuilds();
	void CycleSelectedCityBuild();
	void SelectCity(int32 CityId);
	void FoundWithSelectedUnit();

	// Selection panel (CivViewBoardPanel.cpp).
	FText SelectionText() const;
	EVisibility BuildButtonVisibility() const;
	FReply OnBuildClicked();
	EVisibility FoundButtonVisibility() const;
	FReply OnFoundClicked();
	void ReportCityTurns(const std::vector<CivSim::CityTurnResult>& Results);

	// Turn flow and the turn panel (CivViewBoardTurns.cpp).
	bool IsAiTurn() const;
	FString PlayerLabel(int32 PlayerId) const;
	FText TurnText() const;
	void BeginTurn(bool bAfterHuman = true);
	bool AdvanceTurn();

	// Computer players (CivViewBoardAi.cpp).
	CivSim::AiTurnReport PlayAiPlayer();
	int32 AiActionLimit = -1; // -CivAiActions= overrides the action cap; -1 keeps it
	void ShowTurnPanel();
	FReply OnEndTurnClicked();

	FTimerHandle AiTimer;
	TSharedPtr<SWidget> TurnPanel;

	// Flat-topped hexes in axial coordinates, in the actor's local space.
	FVector HexToLocal(int32 Q, int32 R) const;
	FIntPoint LocalToHex(const FVector& Location) const;

	TSharedPtr<FCivViewGame> Game;

	UPROPERTY(VisibleAnywhere, Category = "Play")
	TObjectPtr<UCameraComponent> PlayCamera;

	// One per kind of thing drawn. Created in the constructor; never loaded from a saved level,
	// so levels saved with an older set of batches still work.
	UPROPERTY(VisibleAnywhere, Transient, Category = "Board")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> BatchComponents;

	// Text above units and cities, during play only. Created as needed and reused.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> HealthLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> CityLabels;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;
};
