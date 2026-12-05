#pragma once

#include "GameFramework/Actor.h"

#include "CivViewBoardActor.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// Draws the CivSim hex board and its units in the level. Place it in a level and
// it rebuilds whenever its properties change (including in the editor viewport).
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

	// Folder with terrain_costs.csv and unit_types.csv, relative to the project folder.
	UPROPERTY(EditAnywhere, Category = "Board")
	FString DataFolder = TEXT("Source/CivSim/Data");

private:
	void RebuildBoard();
	void ClearBoard();
	UStaticMeshComponent* AddPiece(UStaticMesh* Mesh, UMaterialInterface* Material, FLinearColor Color, FVector Location, FVector Scale);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PieceComponents;
};
