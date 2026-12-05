#pragma once

#include "GameFramework/Actor.h"

#include "CivViewBoardActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

// Draws the CivSim hex board and its units in the level. Tiles of one terrain and
// units of one owner share an instanced mesh, so the board costs a handful of draw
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
	int32 MapWidth = 8;

	UPROPERTY(EditAnywhere, Category = "Board", meta = (ClampMin = "1", ClampMax = "500"))
	int32 MapHeight = 6;

	// Folder with terrain_costs.csv and unit_types.csv, relative to the project folder.
	UPROPERTY(EditAnywhere, Category = "Board")
	FString DataFolder = TEXT("Source/CivSim/Data");

private:
	void RebuildBoard();

	// Fixed set: one per terrain (6) and one per owner (2). Created in the constructor.
	UPROPERTY(VisibleAnywhere, Category = "Board")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> BatchComponents;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;
};
