#pragma once

#include "GameFramework/Actor.h"

#include "CivViewBoardActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

// Draws a CivSim demo game in the level: terrain, forests, rivers, roads, cities,
// borders and units. Everything of one kind and colour shares an instanced mesh, so the board costs a handful of draw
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
	void RebuildBoard();

	// One per kind of thing drawn. Created in the constructor; never loaded from a saved level,
	// so levels saved with an older set of batches still work.
	UPROPERTY(VisibleAnywhere, Transient, Category = "Board")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> BatchComponents;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;
};
