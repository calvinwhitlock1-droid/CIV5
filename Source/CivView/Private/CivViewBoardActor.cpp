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
#include "UObject/ConstructorHelpers.h"

#include <cmath>
#include <string>

DEFINE_LOG_CATEGORY_STATIC(LogCivView, Log, All);

namespace
{
	// Terrain names in slot order. Slots 0-5 are terrain; slots 6-7 are owners 1 and 2.
	constexpr int32 TerrainSlotCount = 6;
	constexpr int32 SlotCount = TerrainSlotCount + 2;
	const char* const TerrainNames[TerrainSlotCount] = {"Grassland", "Plains", "Hills", "Forest", "Mountain", "Ocean"};

	// Presentation only: colours per slot. Rules never read these.
	FLinearColor SlotColor(int32 Slot)
	{
		switch (Slot)
		{
		case 0: return FLinearColor(0.25f, 0.60f, 0.20f); // Grassland
		case 1: return FLinearColor(0.80f, 0.75f, 0.35f); // Plains
		case 2: return FLinearColor(0.45f, 0.35f, 0.20f); // Hills
		case 3: return FLinearColor(0.10f, 0.35f, 0.12f); // Forest
		case 4: return FLinearColor(0.50f, 0.50f, 0.50f); // Mountain
		case 5: return FLinearColor(0.10f, 0.30f, 0.70f); // Ocean
		case 6: return FLinearColor(0.10f, 0.30f, 1.00f); // owner 1
		default: return FLinearColor(1.00f, 0.20f, 0.20f); // owner 2
		}
	}

	int32 TerrainSlot(const std::string& Terrain)
	{
		for (int32 i = 0; i < TerrainSlotCount; ++i)
		{
			if (Terrain == TerrainNames[i])
			{
				return i;
			}
		}
		return 0; // unknown terrain is drawn as Grassland; the rule tables should list every terrain
	}

	int32 OwnerSlot(CivSim::PlayerId Owner)
	{
		return TerrainSlotCount + (Owner == 1 ? 0 : 1);
	}

	// Transforms for one instanced mesh.
	struct FSlotBatch
	{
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
				// Land units cannot stand on every terrain, so take the first free tile eastwards.
			for (int32 Offset = 0; Offset < 4; ++Offset)
			{
				if (CivSim::SpawnUnit(Rules, State, Owner, Type, {Q + Offset, R}) != CivSim::NoUnit)
				{
					break;
				}
			}
			}
		}
		return State;
	}
}

ACivViewBoardActor::ACivViewBoardActor()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	// Flat-topped hexagonal prism: 100 units corner to corner and 100 tall, centred.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HexAsset(TEXT("/Game/CivView/SM_HexTile.SM_HexTile"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = MaterialAsset.Object;

	for (int32 Slot = 0; Slot < SlotCount; ++Slot)
	{
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Batch%d"), Slot));
		Component->SetupAttachment(Root);
		Component->SetStaticMesh(Slot < TerrainSlotCount ? HexAsset.Object : CylinderAsset.Object);
		Component->SetMaterial(0, BaseMaterial);
		BatchComponents.Add(Component);
	}
}

void ACivViewBoardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildBoard();
}

void ACivViewBoardActor::RebuildBoard()
{
	const double StartSeconds = FPlatformTime::Seconds();
	for (UInstancedStaticMeshComponent* Component : BatchComponents)
	{
		if (Component)
		{
			Component->ClearInstances();
		}
	}

	const FString Folder = FPaths::Combine(FPaths::ProjectDir(), DataFolder);
	CivSim::RuleTables Rules;
	std::string Error;
	if (!CivSim::LoadRuleTables(TCHAR_TO_UTF8(*Folder), Rules, Error))
	{
		UE_LOG(LogCivView, Error, TEXT("Cannot load rule tables from %s: %s"), *Folder, UTF8_TO_TCHAR(Error.c_str()));
		return;
	}
	if (!BaseMaterial || BatchComponents.Num() != SlotCount || !BatchComponents[0]->GetStaticMesh() || !BatchComponents[TerrainSlotCount]->GetStaticMesh())
	{
		UE_LOG(LogCivView, Error, TEXT("Board mesh or material assets are missing"));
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

	// Both meshes are 100 units across and 100 units tall, centred on their origin.
	// A hex of corner radius Size is 2 * Size across; 0.97 leaves a thin seam between tiles.
	const FVector TileScale(Size * 0.97f / 50.0f, Size * 0.97f / 50.0f, 0.1f);
	const FVector UnitScale(Size * 0.5f / 100.0f, Size * 0.5f / 100.0f, 0.6f);

	TArray<FSlotBatch> Batches;
	Batches.SetNum(SlotCount);
	int32 TileCount = 0;
	for (int32 R = 0; R < State.Map.GetHeight(); ++R)
	{
		for (int32 Q = 0; Q < State.Map.GetWidth(); ++Q)
		{
			const CivSim::HexCoord Coord{Q, R};
			const CivSim::Tile* Tile = State.Map.TileAt(Coord);
			FVector Location = ToWorld(Coord);
			Location.Z = 5.0f; // half of the 10-unit-thick tile
			Batches[TerrainSlot(Tile->Terrain)].Transforms.Add(FTransform(FQuat::Identity, Location, TileScale));
			++TileCount;
		}
	}

	for (const CivSim::Unit& Unit : State.Units)
	{
		FVector Location = ToWorld(Unit.Position);
		Location.Z = 40.0f; // on top of the tile: 10 + half of the 60-unit-tall piece
		Batches[OwnerSlot(Unit.Owner)].Transforms.Add(FTransform(FQuat::Identity, Location, UnitScale));
	}

	int32 UsedBatches = 0;
	for (int32 Slot = 0; Slot < SlotCount; ++Slot)
	{
		if (Batches[Slot].Transforms.Num() == 0)
		{
			continue;
		}
		UInstancedStaticMeshComponent* Component = BatchComponents[Slot];
		UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Dynamic->SetVectorParameterValue(TEXT("Color"), SlotColor(Slot));
		Component->SetMaterial(0, Dynamic);
		Component->AddInstances(Batches[Slot].Transforms, false);
		++UsedBatches;
	}

	const double ElapsedMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
	UE_LOG(LogCivView, Log, TEXT("Board %dx%d: %d tiles, %d units, %d draw batches, rebuilt in %.1f ms"),
		State.Map.GetWidth(), State.Map.GetHeight(), TileCount, static_cast<int32>(State.Units.size()),
		UsedBatches, ElapsedMs);
}
