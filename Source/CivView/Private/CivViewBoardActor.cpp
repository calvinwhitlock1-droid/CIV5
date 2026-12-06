#include "CivViewBoardActor.h"

#include "CivViewGame.h"

#include "CivSim/Cities.h"
#include "CivSim/Map.h"
#include "CivSim/Movement.h"
#include "CivSim/Tables.h"
#include "CivSim/TurnLoop.h"
#include "CivSim/Units.h"
#include "CivSim/Visibility.h"

#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

#include <cmath>
#include <string>

DEFINE_LOG_CATEGORY(LogCivView);

namespace
{
	// Draw batches. Terrain slots come first, in TerrainNames order.
	constexpr int32 TerrainSlotCount = 6;
	constexpr int32 ForestSlot = 6;
	constexpr int32 RiverSlot = 7;
	constexpr int32 RoadSlot = 8;
	// Players share a palette, repeating after PaletteSize.
	constexpr int32 PaletteSize = 8;
	constexpr int32 UnitSlot = 9;                          // units, one slot per palette colour
	constexpr int32 CitySlot = UnitSlot + PaletteSize;     // cities and borders, likewise
	constexpr int32 SelectSlot = CitySlot + PaletteSize;   // under the selected unit
	constexpr int32 ReachSlot = SelectSlot + 1;            // tiles it can move to
	constexpr int32 KindCount = ReachSlot + 1;
	// The player count of the hand-made scenario (StartUnits and its two cities).
	constexpr int32 AuthoredPlayers = 2;
	// Fog of war: a black tile for the unseen, and a dimmed copy of every kind for the explored.
	constexpr int32 UnseenSlot = KindCount;
	constexpr int32 DimOffset = KindCount + 1;
	constexpr int32 SlotCount = DimOffset + KindCount;
	constexpr float DimFactor = 0.25f;
	const char* const TerrainNames[TerrainSlotCount] = {"Grassland", "Plains", "Hills", "Mountain", "Coast", "Ocean"};

	// Presentation only: colours per slot. Rules never read these.
	FLinearColor SlotColor(int32 Slot)
	{
		static const FLinearColor Players[PaletteSize] = {
			FLinearColor(0.10f, 0.30f, 1.00f), FLinearColor(1.00f, 0.15f, 0.15f), FLinearColor(1.00f, 0.55f, 0.00f),
			FLinearColor(0.80f, 0.10f, 0.80f), FLinearColor(0.00f, 0.85f, 0.85f), FLinearColor(0.95f, 0.45f, 0.65f),
			FLinearColor(0.02f, 0.02f, 0.02f), FLinearColor(0.60f, 0.90f, 0.10f)};
		if (Slot >= UnitSlot && Slot < CitySlot)
		{
			return Players[Slot - UnitSlot];
		}
		if (Slot >= CitySlot && Slot < SelectSlot)
		{
			return Players[Slot - CitySlot] * 0.65f;
		}
		switch (Slot)
		{
		case 0: return FLinearColor(0.25f, 0.60f, 0.20f);  // Grassland
		case 1: return FLinearColor(0.80f, 0.75f, 0.35f);  // Plains
		case 2: return FLinearColor(0.45f, 0.35f, 0.20f);  // Hills
		case 3: return FLinearColor(0.50f, 0.50f, 0.50f);  // Mountain
		case 4: return FLinearColor(0.20f, 0.55f, 0.75f);  // Coast
		case 5: return FLinearColor(0.05f, 0.18f, 0.50f);  // Ocean
		case ForestSlot: return FLinearColor(0.03f, 0.22f, 0.06f);
		case RiverSlot: return FLinearColor(0.15f, 0.65f, 1.00f);
		case RoadSlot: return FLinearColor(0.22f, 0.12f, 0.05f);
		case SelectSlot: return FLinearColor(1.00f, 0.95f, 0.00f);
		default: return FLinearColor(1.00f, 1.00f, 1.00f); // reach markers
		}
	}

	FLinearColor DrawColor(int32 Slot)
	{
		if (Slot == UnseenSlot)
		{
			return FLinearColor(0.005f, 0.005f, 0.008f);
		}
		return Slot < DimOffset ? SlotColor(Slot) : SlotColor(Slot - DimOffset) * DimFactor;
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

	int32 OwnerOffset(CivSim::PlayerId Owner)
	{
		return (FMath::Max(Owner, 1) - 1) % PaletteSize;
	}

	// Transforms for one instanced mesh.
	struct FSlotBatch
	{
		TArray<FTransform> Transforms;
	};

	// Demo game, sized by the caller: fixed terrain with a river, a road and a sea shore,
	// two cities, some rounds of play, then optionally a grid of units. The same arguments
	// always give the same board. Replace with real game setup later.
	CivSim::GameState MakeScene(const CivSim::RuleTables& Rules, int32 Width, int32 Height, int32 Rounds, bool bUnits,
		int32 PlayerCount, int32 Spacing)
	{
		static const char* const Pattern[] = {
			"Grassland", "Grassland", "Grassland", "Grassland", "Grassland",
			"Plains", "Plains", "Plains", "Hills", "Hills", "Mountain"};
		constexpr int32 PatternSize = sizeof(Pattern) / sizeof(Pattern[0]);

		CivSim::GameState State;
		State.Map = CivSim::HexMap(Width, Height, "Grassland");
		for (int32 Id = 1; Id <= PlayerCount; ++Id)
		{
			const std::string Name = Id == 1 ? "Alice" : Id == 2 ? "Bob" : "Player " + std::to_string(Id);
			State.Players.push_back(CivSim::Player{Id, Name});
		}

		const int32 RoadRow = Height / 2;
		const int32 RiverColumn = Width / 2 - 1;
		for (int32 R = 0; R < Height; ++R)
		{
			for (int32 Q = 0; Q < Width; ++Q)
			{
				const int32 Pick = (Q * 7 + R * 13 + (Q * R) % 5) % PatternSize;
				State.Map.SetTerrain({Q, R}, Pattern[Pick]);
				if ((Q * 5 + R * 3) % 7 == 0 && Pick < 8)
				{
					State.Map.SetFeature({Q, R}, "Forest");
				}
				if (Width > 6 && Q >= Width - 2)
				{
					State.Map.SetTerrain({Q, R}, Q == Width - 1 ? "Ocean" : "Coast");
					State.Map.SetFeature({Q, R}, "");
				}
			}
			// The sides facing the next column, east and north-east, form one unbroken river.
			State.Map.SetRiver({RiverColumn, R}, 0);
			State.Map.SetRiver({RiverColumn, R}, 1);
		}
		for (int32 Q = 0; Q + 2 < Width; ++Q)
		{
			if (State.Map.TileAt({Q, RoadRow})->Terrain == "Mountain")
			{
				State.Map.SetTerrain({Q, RoadRow}, "Plains");
			}
			State.Map.SetRoad({Q, RoadRow}, true);
		}

		// One city per player. The hand-made scenario places two, each building a monument so
		// its borders spread; otherwise the sites form a grid.
		const bool bAuthored = PlayerCount == AuthoredPlayers;
		const int32 Columns = FMath::CeilToInt32(FMath::Sqrt(static_cast<float>(PlayerCount)));
		std::string Error;
		for (int32 i = 0; i < PlayerCount; ++i)
		{
			const CivSim::HexCoord Site = !bAuthored
				? CivSim::HexCoord{(i % Columns) * Spacing + Spacing / 2, (i / Columns) * Spacing + Spacing / 2}
				: i == 0 ? CivSim::HexCoord{3, RoadRow} : CivSim::HexCoord{Width - 5, RoadRow - 2};
			if (!State.Map.Contains(Site))
			{
				continue;
			}
			State.Map.SetTerrain(Site, "Grassland");
			State.Map.SetFeature(Site, "");
			for (const CivSim::HexCoord Beside : CivSim::HexNeighbors(Site))
			{
				if (!bAuthored && State.Map.Contains(Beside))
				{
					State.Map.SetTerrain(Beside, "Grassland"); // room for the starting units
					State.Map.SetFeature(Beside, "");
				}
			}
			const CivSim::UnitId Settler = CivSim::SpawnUnit(Rules, State, State.Players[i].Id, "Settler", Site);
			const CivSim::CityId City = CivSim::FoundCity(Rules, State, Settler, Error);
			if (City != CivSim::NoCity && bAuthored)
			{
				CivSim::SetProduction(Rules, State, City, "Monument", Error);
			}
		}
		for (int32 Turn = 0; bAuthored && Turn < Rounds * PlayerCount; ++Turn)
		{
			if (!CivSim::EndTurn(Rules, State, Error))
			{
				break;
			}
		}

		// One warrior or scout every 4 columns and 3 rows, alternating owners.
		for (int32 R = 1; bUnits && R < Height; R += 3)
		{
			for (int32 Q = 1; Q < Width; Q += 4)
			{
				const CivSim::PlayerId Owner = (Q / 4 + R / 3) % PlayerCount + 1;
				const char* Type = ((Q + R) % 2) == 0 ? "Warrior" : "Scout";
				// Land units cannot stand on every tile, so take the first free one eastwards.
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

	PlayCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PlayCamera"));
	PlayCamera->SetupAttachment(Root);
	PlayCamera->bConstrainAspectRatio = false;

	const auto Start = [this](int32 Player, const TCHAR* Type, int32 Q, int32 R)
	{
		FCivViewStartUnit Unit;
		Unit.Player = Player;
		Unit.Type = Type;
		Unit.Tile = FIntPoint(Q, R);
		StartUnits.Add(Unit);
	};
	Start(1, TEXT("Warrior"), 5, 5);
	Start(1, TEXT("Scout"), 2, 8);
	Start(2, TEXT("Warrior"), 10, 6);
	Start(2, TEXT("Scout"), 12, 2);
	HumanPlayers = {1};
	BuildChoices = {TEXT("Warrior"), TEXT("Settler"), FString()};

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	// Flat-topped hexagonal prism: 100 units corner to corner and 100 tall, centred.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HexAsset(TEXT("/Game/CivView/SM_HexTile.SM_HexTile"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = MaterialAsset.Object;

	for (int32 Slot = 0; Slot < SlotCount; ++Slot)
	{
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Draw%d"), Slot));
		Component->SetupAttachment(Root);
		UStaticMesh* Mesh = CubeAsset.Object;
		const int32 Kind = Slot >= DimOffset ? Slot - DimOffset : Slot;
		if (Kind < TerrainSlotCount || Kind == SelectSlot || Slot == UnseenSlot)
		{
			Mesh = HexAsset.Object;
		}
		else if (Kind == ForestSlot)
		{
			Mesh = ConeAsset.Object;
		}
		else if ((Kind >= UnitSlot && Kind < CitySlot) || Kind == ReachSlot)
		{
			Mesh = CylinderAsset.Object;
		}
		Component->SetStaticMesh(Mesh);
		Component->SetMaterial(0, BaseMaterial);
		BatchComponents.Add(Component);
	}
}

void ACivViewBoardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (HasActorBegunPlay())
	{
		DrawGame(); // keep the game being played
	}
	else
	{
		RebuildBoard();
	}
}

void ACivViewBoardActor::RebuildBoard()
{
	const double StartSeconds = FPlatformTime::Seconds();
	if (!LoadGame(true))
	{
		return;
	}
	DrawGame();

	const CivSim::GameState& State = Game->State;
	UE_LOG(LogCivView, Log, TEXT("Board %dx%d: %d cities, %d units, turn %d, rebuilt in %.1f ms"),
		State.Map.GetWidth(), State.Map.GetHeight(), static_cast<int32>(State.Cities.size()),
		static_cast<int32>(State.Units.size()), State.Turn, (FPlatformTime::Seconds() - StartSeconds) * 1000.0);
}

bool ACivViewBoardActor::LoadGame(bool bDemoUnits)
{
	Game.Reset();
	for (UInstancedStaticMeshComponent* Component : BatchComponents)
	{
		if (Component)
		{
			Component->ClearInstances();
		}
	}

	const FString Folder = FPaths::Combine(FPaths::ProjectDir(), DataFolder);
	TSharedPtr<FCivViewGame> Loaded = MakeShared<FCivViewGame>();
	std::string Error;
	if (!CivSim::LoadRuleTables(TCHAR_TO_UTF8(*Folder), Loaded->Rules, Error))
	{
		UE_LOG(LogCivView, Error, TEXT("Cannot load rule tables from %s: %s"), *Folder, UTF8_TO_TCHAR(Error.c_str()));
		return false;
	}
	const int32 Players = FMath::Clamp(PlayerCount, 1, CivSim::MaxPlayers);
	const int32 Spacing = FMath::Max(StartSpacing, 5);
	int32 Width = MapWidth;
	int32 Height = MapHeight;
	if (Players != AuthoredPlayers)
	{
		// Large enough for one start per player.
		const int32 Columns = FMath::CeilToInt32(FMath::Sqrt(static_cast<float>(Players)));
		Width = FMath::Max(Width, Columns * Spacing);
		Height = FMath::Max(Height, FMath::DivideAndRoundUp(Players, Columns) * Spacing);
	}
	Loaded->State = MakeScene(Loaded->Rules, Width, Height, SimulatedTurns, bDemoUnits, Players, Spacing);
	for (CivSim::Player& Player : Loaded->State.Players)
	{
		Player.bAi = !HumanPlayers.Contains(Player.Id);
	}
	Game = Loaded;
	return true;
}

FVector ACivViewBoardActor::HexToLocal(int32 Q, int32 R) const
{
	// x = 1.5*q*size, y = sqrt(3)*(r + q/2)*size.
	return FVector(1.5f * HexSize * Q, std::sqrt(3.0f) * HexSize * (R + Q / 2.0f), 0.0f);
}

FIntPoint ACivViewBoardActor::LocalToHex(const FVector& Location) const
{
	// Invert HexToLocal, then round in cube coordinates (q + r + s = 0): round all three
	// and recompute the one that moved furthest.
	const double Q = Location.X / (1.5 * HexSize);
	const double R = Location.Y / (std::sqrt(3.0) * HexSize) - Q / 2.0;
	const double S = -Q - R;
	double RoundQ = FMath::RoundToDouble(Q);
	double RoundR = FMath::RoundToDouble(R);
	const double RoundS = FMath::RoundToDouble(S);
	const double OffQ = FMath::Abs(RoundQ - Q);
	const double OffR = FMath::Abs(RoundR - R);
	const double OffS = FMath::Abs(RoundS - S);
	if (OffQ > OffR && OffQ > OffS)
	{
		RoundQ = -RoundR - RoundS;
	}
	else if (OffR > OffS)
	{
		RoundR = -RoundQ - RoundS;
	}
	return FIntPoint(static_cast<int32>(RoundQ), static_cast<int32>(RoundR));
}

void ACivViewBoardActor::DrawGame()
{
	if (!Game)
	{
		return;
	}
	if (!BaseMaterial || BatchComponents.Num() != SlotCount || BatchComponents.ContainsByPredicate([](const UInstancedStaticMeshComponent* C) { return !C || !C->GetStaticMesh(); }))
	{
		UE_LOG(LogCivView, Error, TEXT("Board mesh or material assets are missing"));
		return;
	}

	const CivSim::RuleTables& Rules = Game->Rules;
	const CivSim::GameState& State = Game->State;
	const float Size = HexSize;
	const auto ToWorld = [this](CivSim::HexCoord C) { return HexToLocal(C.Q, C.R); };

	// All meshes are 100 units across and 100 units tall, centred on their origin.
	// A hex of corner radius Size is 2 * Size across; 0.97 leaves a thin seam between tiles.
	const FVector TileScale(Size * 0.97f / 50.0f, Size * 0.97f / 50.0f, 0.1f);

	TArray<FSlotBatch> Batches;
	Batches.SetNum(SlotCount);
	const auto Place = [&Batches](int32 Slot, const FVector& Location, const FVector& Scale, float Yaw = 0.0f)
	{
		Batches[Slot].Transforms.Add(FTransform(FRotator(0.0f, Yaw, 0.0f).Quaternion(), Location, Scale));
	};
	// What the player on screen knows of a tile. Without a viewer everything is in sight.
	const int32 Viewer = ViewPlayer();
	const auto See = [&State, Viewer](CivSim::HexCoord C)
	{
		return Viewer == 0 ? CivSim::Visibility::Visible : CivSim::TileVisibility(State, Viewer, C);
	};
	// The slot for something remembered or in sight.
	const auto Lit = [](int32 Slot, CivSim::Visibility Seen)
	{
		return Seen == CivSim::Visibility::Visible ? Slot : Slot + DimOffset;
	};
	// A flat bar on the tile surface, long along or across the line towards a neighbour.
	const auto Bar = [&Place, Size](int32 Slot, const FVector& From, const FVector& To, float Fraction, float Z,
		float Along, float Across)
	{
		const FVector Step = To - From;
		FVector Location = From + Step * Fraction;
		Location.Z = Z;
		Place(Slot, Location, FVector(Along * Size / 100.0f, Across * Size / 100.0f, 0.04f),
			static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Step.Y, Step.X))));
	};
	const auto TileOwner = [&State](CivSim::HexCoord C) -> CivSim::PlayerId
	{
		const CivSim::Tile* T = State.Map.TileAt(C);
		const CivSim::City* City = T ? State.FindCity(T->OwnerCity) : nullptr;
		return City ? City->Owner : 0;
	};

	for (int32 R = 0; R < State.Map.GetHeight(); ++R)
	{
		for (int32 Q = 0; Q < State.Map.GetWidth(); ++Q)
		{
			const CivSim::HexCoord Coord{Q, R};
			const CivSim::Tile* Tile = State.Map.TileAt(Coord);
			const FVector Centre = ToWorld(Coord);
			const CivSim::Visibility Seen = See(Coord);
			const bool bKnown = Seen != CivSim::Visibility::Unseen;
			Place(bKnown ? Lit(TerrainSlot(Tile->Terrain), Seen) : UnseenSlot, Centre + FVector(0.0f, 0.0f, 5.0f), TileScale); // 10 units thick

			if (bKnown && !Tile->Feature.empty())
			{
				Place(Lit(ForestSlot, Seen), Centre + FVector(-Size * 0.25f, Size * 0.2f, 25.0f), FVector(Size * 0.6f / 100.0f, Size * 0.6f / 100.0f, 0.3f));
			}

			const CivSim::PlayerId Holder = TileOwner(Coord);
			const auto Neighbors = CivSim::HexNeighbors(Coord);
			for (int32 Side = 0; Side < 6; ++Side)
			{
				const FVector Next = ToWorld(Neighbors[Side]);
				// Shared sides and road links are drawn once, from the tile that sees them as east or north.
				if ((Tile->RiverEdges & (1 << Side)) != 0 && (Side < 3 || !State.Map.Contains(Neighbors[Side])))
				{
					// A river runs between two tiles: knowing either one shows it.
					const CivSim::Visibility Best = FMath::Max(Seen, See(Neighbors[Side]));
					if (Best != CivSim::Visibility::Unseen)
					{
						Bar(Lit(RiverSlot, Best), Centre, Next, 0.5f, 12.0f, 0.18f, 1.05f);
					}
				}
				const CivSim::Tile* Other = State.Map.TileAt(Neighbors[Side]);
				if (Side < 3 && Tile->bRoad && Other && Other->bRoad && bKnown && See(Neighbors[Side]) != CivSim::Visibility::Unseen)
				{
					Bar(Lit(RoadSlot, FMath::Min(Seen, See(Neighbors[Side]))), Centre, Next, 0.5f, 13.0f, 1.75f, 0.14f);
				}
				if (bKnown && Holder != 0 && TileOwner(Neighbors[Side]) != Holder)
				{
					Bar(Lit(CitySlot + OwnerOffset(Holder), Seen), Centre, Next, 0.42f, 14.0f, 0.09f, 0.92f);
				}
			}
		}
	}

	for (const CivSim::City& City : State.Cities)
	{
		const CivSim::Visibility Seen = See(City.Position);
		if (Seen != CivSim::Visibility::Unseen)
		{
			Place(Lit(CitySlot + OwnerOffset(City.Owner), Seen), ToWorld(City.Position) + FVector(0.0f, 0.0f, 35.0f),
				FVector(Size * 0.8f / 100.0f, Size * 0.8f / 100.0f, 0.5f));
		}
	}

	TArray<FVector> LabelSpots;
	TArray<FString> LabelTexts;
	for (const CivSim::Unit& Unit : State.Units)
	{
		// Other players' units exist on screen only while in sight.
		if (Unit.Owner != Viewer && See(Unit.Position) != CivSim::Visibility::Visible)
		{
			continue;
		}
		const CivSim::UnitTypeRule* Type = Rules.FindUnitType(Unit.Type);
		const bool bCombat = !Type || Type->bCombat;
		FVector Location = ToWorld(Unit.Position);
		// Civilians are smaller and sit to one side, so a stacked pair stays visible.
		const float Width = Size * (bCombat ? 0.5f : 0.3f) / 100.0f;
		Location.X += bCombat ? 0.0f : Size * 0.45f;
		Location.Z = CivSim::CityAt(State, Unit.Position) ? 90.0f : 40.0f; // on the city block or the tile
		Place(UnitSlot + OwnerOffset(Unit.Owner), Location, FVector(Width, Width, 0.6f));
		LabelSpots.Add(Location + FVector(0.0f, 0.0f, 35.0f)); // just above the unit
		// With more than two players colours repeat, so the label names the owner too.
		LabelTexts.Add(State.Players.size() > 2 ? FString::Printf(TEXT("P%d %d"), Unit.Owner, Unit.Health) : FString::FromInt(Unit.Health));
	}
	if (HasActorBegunPlay())
	{
		DrawLabels(HealthLabels, LabelSpots, LabelTexts);

		TArray<FVector> CitySpots;
		TArray<FString> CityTexts;
		for (const CivSim::City& City : State.Cities)
		{
			if (City.Owner != Viewer && See(City.Position) != CivSim::Visibility::Visible)
			{
				continue;
			}
			// Towards the bottom of the screen, clear of a unit standing on the city.
			CitySpots.Add(ToWorld(City.Position) + FVector(0.0f, Size * 0.65f, 95.0f));
			CityTexts.Add(FString::Printf(TEXT("Pop %d  %s"), City.Population, *CivView::CityBuildText(Rules, City)));
		}
		DrawLabels(CityLabels, CitySpots, CityTexts);
	}

	if (const CivSim::Unit* Selected = State.FindUnit(Game->Selected))
	{
		Place(SelectSlot, ToWorld(Selected->Position) + FVector(0.0f, 0.0f, TileTop + 0.6f),
			FVector(Size * 0.9f / 50.0f, Size * 0.9f / 50.0f, 0.012f));
		for (const CivSim::HexCoord Coord : CivSim::ReachableTiles(Rules, State, Selected->Id))
		{
			if (Coord != Selected->Position && See(Coord) != CivSim::Visibility::Unseen)
			{
				Place(ReachSlot, ToWorld(Coord) + FVector(0.0f, 0.0f, TileTop + 7.0f),
					FVector(Size * 0.3f / 100.0f, Size * 0.3f / 100.0f, 0.03f));
			}
		}
	}

	if (const CivSim::City* Selected = State.FindCity(Game->SelectedCity))
	{
		Place(SelectSlot, ToWorld(Selected->Position) + FVector(0.0f, 0.0f, TileTop + 0.6f),
			FVector(Size * 0.9f / 50.0f, Size * 0.9f / 50.0f, 0.012f));
	}

	for (int32 Slot = 0; Slot < SlotCount; ++Slot)
	{
		UInstancedStaticMeshComponent* Component = BatchComponents[Slot];
		Component->ClearInstances();
		if (Batches[Slot].Transforms.Num() == 0)
		{
			continue;
		}
		UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
		if (!Dynamic)
		{
			Dynamic = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Component->SetMaterial(0, Dynamic);
		}
		Dynamic->SetVectorParameterValue(TEXT("Color"), DrawColor(Slot));
		Component->AddInstances(Batches[Slot].Transforms, false);
	}
}

void ACivViewBoardActor::LogDrawnBoard() const
{
	if (BatchComponents.Num() != SlotCount)
	{
		return;
	}
	const auto Count = [this](int32 Slot) { return BatchComponents[Slot]->GetInstanceCount(); };
	int32 Lit = 0;
	int32 Dimmed = 0;
	for (int32 Slot = 0; Slot < TerrainSlotCount; ++Slot)
	{
		Lit += Count(Slot);
		Dimmed += Count(Slot + DimOffset);
	}
	int32 Drawn = 0;
	for (int32 Slot = UnitSlot; Slot < CitySlot; ++Slot)
	{
		Drawn += Count(Slot);
	}
	const int32 Viewer = ViewPlayer();
	int32 Own = 0;
	for (const CivSim::Unit& Unit : Game->State.Units)
	{
		Own += Unit.Owner == Viewer ? 1 : 0;
	}
	UE_LOG(LogCivView, Log, TEXT("Screen shows player %d: %d tiles lit, %d dimmed, %d black; units drawn: %d own, %d of others"),
		Viewer, Lit, Dimmed, Count(UnseenSlot), Own, Drawn - Own);
}

void ACivViewBoardActor::DrawLabels(TArray<TObjectPtr<UTextRenderComponent>>& Pool, const TArray<FVector>& Spots, const TArray<FString>& Texts)
{
	// Flat on the board, facing up, with the top of the text towards the top of the screen.
	const FRotator Facing = FRotationMatrix::MakeFromXZ(FVector::UpVector, FVector(0.0f, -1.0f, 0.0f)).Rotator();

	while (Pool.Num() < Spots.Num())
	{
		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		Label->SetupAttachment(GetRootComponent());
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetTextRenderColor(FColor::White);
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->RegisterComponent();
		Pool.Add(Label);
	}
	for (int32 i = 0; i < Pool.Num(); ++i)
	{
		UTextRenderComponent* Label = Pool[i];
		Label->SetVisibility(i < Spots.Num());
		if (i < Spots.Num())
		{
			Label->SetText(FText::FromString(Texts[i]));
			Label->SetWorldSize(HexSize * 0.45f);
			Label->SetRelativeLocationAndRotation(Spots[i], Facing);
		}
	}
}
