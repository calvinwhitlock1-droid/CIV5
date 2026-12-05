#include "CivViewBoardActor.h"

#include "CivSim/Map.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"

#include <cmath>
#include <string>

DEFINE_LOG_CATEGORY_STATIC(LogCivView, Log, All);

namespace
{
	// Presentation only: colours per terrain name. Rules never read these.
	FLinearColor TerrainColor(const std::string& Terrain)
	{
		if (Terrain == "Grassland") return FLinearColor(0.25f, 0.60f, 0.20f);
		if (Terrain == "Plains")    return FLinearColor(0.80f, 0.75f, 0.35f);
		if (Terrain == "Hills")     return FLinearColor(0.45f, 0.35f, 0.20f);
		if (Terrain == "Forest")    return FLinearColor(0.10f, 0.35f, 0.12f);
		if (Terrain == "Mountain")  return FLinearColor(0.50f, 0.50f, 0.50f);
		if (Terrain == "Ocean")     return FLinearColor(0.10f, 0.30f, 0.70f);
		return FLinearColor(1.0f, 0.0f, 1.0f); // unknown terrain: magenta
	}

	// Presentation only: colour per owner. Player ids are 1 and 2 in the demo scene.
	FLinearColor OwnerColor(CivSim::PlayerId Owner)
	{
		return Owner == 1 ? FLinearColor(0.10f, 0.30f, 1.00f) : FLinearColor(1.00f, 0.20f, 0.20f);
	}

	// Transforms for one instanced mesh, all drawn with one colour.
	struct FPieceBatch
	{
		FLinearColor Color = FLinearColor::White;
		TArray<FTransform> Transforms;
	};

	// Demo scene, sized by the caller. Terrain comes from a fixed pattern and units
	// from a fixed grid, so the same size always gives the same board. Replace with real setup later.
	CivSim::GameState MakeScene(const CivSim::RuleTables& Rules, int32 Width, int32 Height)
	{
		static const char* const Pattern[] = {
			"Grassland", "Grassland", "Grassland", "Grassland", "Grassland",
			"Plains", "Hills", "Forest", "Forest", "Mountain", "Ocean"};
		constexpr int32 PatternSize = sizeof(Pattern) / sizeof(Pattern[0]);

		CivSim::GameState State;
		State.Map = CivSim::HexMap(Width, Height, "Grassland");
		State.Players = {CivSim::Player{1, "Alice"}, CivSim::Player{2, "Bob"}};

		for (int32 R = 0; R < Height; ++R)
		{
			for (int32 Q = 0; Q < Width; ++Q)
			{
				const int32 Pick = (Q * 7 + R * 13 + (Q * R) % 5) % PatternSize;
				State.Map.SetTerrain({Q, R}, Pattern[Pick]);
			}
		}

		// One warrior or scout every 4 columns and 3 rows, alternating owners.
		for (int32 R = 1; R < Height; R += 3)
		{
			for (int32 Q = 1; Q < Width; Q += 4)
			{
				const CivSim::PlayerId Owner = ((Q / 4 + R / 3) % 2) == 0 ? 1 : 2;
				const char* Type = ((Q + R) % 2) == 0 ? "Warrior" : "Scout";
				CivSim::SpawnUnit(Rules, State, Owner, Type, {Q, R});
			}
		}
		return State;
	}
}

ACivViewBoardActor::ACivViewBoardActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ACivViewBoardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildBoard();
}

void ACivViewBoardActor::RebuildBoard()
{
	const double StartSeconds = FPlatformTime::Seconds();
	ClearBoard();

	const FString Folder = FPaths::Combine(FPaths::ProjectDir(), DataFolder);
	CivSim::RuleTables Rules;
	std::string Error;
	if (!CivSim::LoadRuleTables(TCHAR_TO_UTF8(*Folder), Rules, Error))
	{
		UE_LOG(LogCivView, Error, TEXT("Cannot load rule tables from %s: %s"), *Folder, UTF8_TO_TCHAR(Error.c_str()));
		return;
	}

	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cylinder || !BaseMaterial)
	{
		UE_LOG(LogCivView, Error, TEXT("Engine basic shape assets are missing"));
		return;
	}

	const CivSim::GameState State = MakeScene(Rules, MapWidth, MapHeight);
	const float Size = HexSize;
	const float Sqrt3 = std::sqrt(3.0f);

	// Flat-topped hexes, axial coordinates: x = 1.5*q*size, y = sqrt(3)*(r + q/2)*size.
	auto ToWorld = [Size, Sqrt3](CivSim::HexCoord C)
	{
		return FVector(1.5f * Size * C.Q, Sqrt3 * Size * (C.R + C.Q / 2.0f), 0.0f);
	};

	// Basic cylinder is 100 units across and 100 units tall, centred on its origin.
	const FVector TileScale(Size * 0.9f / 100.0f, Size * 0.9f / 100.0f, 0.1f);
	const FVector UnitScale(Size * 0.5f / 100.0f, Size * 0.5f / 100.0f, 0.6f);

	TMap<FString, FPieceBatch> Batches;
	int32 TileCount = 0;
	for (int32 R = 0; R < State.Map.GetHeight(); ++R)
	{
		for (int32 Q = 0; Q < State.Map.GetWidth(); ++Q)
		{
			const CivSim::HexCoord Coord{Q, R};
			const CivSim::Tile* Tile = State.Map.TileAt(Coord);
			FVector Location = ToWorld(Coord);
			Location.Z = 5.0f; // half of the 10-unit-thick tile

			FPieceBatch& Batch = Batches.FindOrAdd(FString(TEXT("Terrain:")) + UTF8_TO_TCHAR(Tile->Terrain.c_str()));
			Batch.Color = TerrainColor(Tile->Terrain);
			Batch.Transforms.Add(FTransform(FQuat::Identity, Location, TileScale));
			++TileCount;
		}
	}

	for (const CivSim::Unit& Unit : State.Units)
	{
		FVector Location = ToWorld(Unit.Position);
		Location.Z = 40.0f; // on top of the tile: 10 + half of the 60-unit-tall piece

		FPieceBatch& Batch = Batches.FindOrAdd(FString::Printf(TEXT("Owner:%d"), Unit.Owner));
		Batch.Color = OwnerColor(Unit.Owner);
		Batch.Transforms.Add(FTransform(FQuat::Identity, Location, UnitScale));
	}

	for (const TPair<FString, FPieceBatch>& Pair : Batches)
	{
		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
		Component->SetStaticMesh(Cylinder);

		UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Dynamic->SetVectorParameterValue(TEXT("Color"), Pair.Value.Color);
		Component->SetMaterial(0, Dynamic);

		Component->SetupAttachment(RootComponent);
		Component->RegisterComponent();
		AddInstanceComponent(Component);
		Component->AddInstances(Pair.Value.Transforms, false);
		BatchComponents.Add(Component);
	}

	const double ElapsedMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
	UE_LOG(LogCivView, Log, TEXT("Board %dx%d: %d tiles, %d units, %d draw batches, rebuilt in %.1f ms"),
		State.Map.GetWidth(), State.Map.GetHeight(), TileCount, static_cast<int32>(State.Units.size()),
		BatchComponents.Num(), ElapsedMs);
}

void ACivViewBoardActor::ClearBoard()
{
	for (UInstancedStaticMeshComponent* Component : BatchComponents)
	{
		if (Component)
		{
			RemoveInstanceComponent(Component);
			Component->DestroyComponent();
		}
	}
	BatchComponents.Reset();
}
