#include "CivViewBoardActor.h"

#include "CivSim/Map.h"
#include "CivSim/Tables.h"
#include "CivSim/Units.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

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

	// Demo scene: a small fixed map with two players. Replace with real setup later.
	CivSim::GameState MakeDemoScene(const CivSim::RuleTables& Rules)
	{
		CivSim::GameState State;
		State.Map = CivSim::HexMap(8, 6, "Grassland");
		State.Players = {CivSim::Player{1, "Alice"}, CivSim::Player{2, "Bob"}};

		State.Map.SetTerrain({2, 1}, "Forest");
		State.Map.SetTerrain({4, 2}, "Hills");
		State.Map.SetTerrain({5, 2}, "Hills");
		State.Map.SetTerrain({6, 1}, "Mountain");
		State.Map.SetTerrain({1, 4}, "Plains");
		State.Map.SetTerrain({0, 5}, "Ocean");

		CivSim::SpawnUnit(Rules, State, 1, "Warrior", {1, 1});
		CivSim::SpawnUnit(Rules, State, 1, "Settler", {2, 3});
		CivSim::SpawnUnit(Rules, State, 2, "Scout", {6, 4});
		CivSim::SpawnUnit(Rules, State, 2, "Warrior", {5, 4});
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

	const CivSim::GameState State = MakeDemoScene(Rules);
	const float Size = HexSize;
	const float Sqrt3 = std::sqrt(3.0f);

	// Flat-topped hexes, axial coordinates: x = 1.5*q*size, y = sqrt(3)*(r + q/2)*size.
	auto ToWorld = [Size, Sqrt3](CivSim::HexCoord C)
	{
		return FVector(1.5f * Size * C.Q, Sqrt3 * Size * (C.R + C.Q / 2.0f), 0.0f);
	};

	// Basic cylinder is 100 units across and 100 units tall, centred on its origin.
	const float TileScale = Size * 0.9f / 100.0f;
	for (int32 R = 0; R < State.Map.GetHeight(); ++R)
	{
		for (int32 Q = 0; Q < State.Map.GetWidth(); ++Q)
		{
			const CivSim::HexCoord Coord{Q, R};
			const CivSim::Tile* Tile = State.Map.TileAt(Coord);
			FVector Location = ToWorld(Coord);
			Location.Z = 5.0f; // half of the 10-unit-thick tile
			AddPiece(Cylinder, BaseMaterial, TerrainColor(Tile->Terrain), Location, FVector(TileScale, TileScale, 0.1f));
		}
	}

	const float UnitScale = Size * 0.5f / 100.0f;
	for (const CivSim::Unit& Unit : State.Units)
	{
		FVector Location = ToWorld(Unit.Position);
		Location.Z = 30.0f + 10.0f; // on top of the tile, half of the 60-unit-tall piece
		AddPiece(Cylinder, BaseMaterial, OwnerColor(Unit.Owner), Location, FVector(UnitScale, UnitScale, 0.6f));
	}

	UE_LOG(LogCivView, Log, TEXT("Board: %d x %d tiles, %d units, turn %d"),
		State.Map.GetWidth(), State.Map.GetHeight(), static_cast<int32>(State.Units.size()), State.Turn);
}

void ACivViewBoardActor::ClearBoard()
{
	for (UStaticMeshComponent* Piece : PieceComponents)
	{
		if (Piece)
		{
			RemoveInstanceComponent(Piece);
			Piece->DestroyComponent();
		}
	}
	PieceComponents.Reset();
}

UStaticMeshComponent* ACivViewBoardActor::AddPiece(UStaticMesh* Mesh, UMaterialInterface* Material, FLinearColor Color, FVector Location, FVector Scale)
{
	UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
	Piece->SetStaticMesh(Mesh);

	UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Material, this);
	Dynamic->SetVectorParameterValue(TEXT("Color"), Color);
	Piece->SetMaterial(0, Dynamic);

	Piece->SetupAttachment(RootComponent);
	Piece->SetRelativeLocation(Location);
	Piece->SetRelativeScale3D(Scale);
	Piece->RegisterComponent();
	AddInstanceComponent(Piece);

	PieceComponents.Add(Piece);
	return Piece;
}
