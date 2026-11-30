#include "GorillaPlayground.h"
#include "GorillaSurfaceComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AGorillaPlayground::AGorillaPlayground()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cube.Succeeded())
	{
		CubeMesh = Cube.Object;
	}
	if (Cylinder.Succeeded())
	{
		CylinderMesh = Cylinder.Object;
	}
}

void AGorillaPlayground::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

UStaticMeshComponent* AGorillaPlayground::AddPiece(const FVector& Location, const FRotator& Rotation, const FVector& Scale, float Slip, bool bCylinder)
{
	AActor* OwnerActor = this;
	USceneComponent* AttachTo = Root;

	if (Slip > 0.0f)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		AActor* SlickActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), GetActorTransform(), Params);
		if (SlickActor)
		{
			USceneComponent* SlickRoot = NewObject<USceneComponent>(SlickActor);
			SlickActor->SetRootComponent(SlickRoot);
			SlickRoot->RegisterComponent();
			SlickActor->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);

			UGorillaSurfaceComponent* Surface = NewObject<UGorillaSurfaceComponent>(SlickActor);
			Surface->SlipPercentage = Slip;
			Surface->RegisterComponent();
			SlickActor->AddInstanceComponent(Surface);

			OwnerActor = SlickActor;
			AttachTo = SlickRoot;
			SlickPieces.Add(SlickActor);
		}
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(OwnerActor);
	Comp->SetStaticMesh(bCylinder ? CylinderMesh : CubeMesh);
	Comp->SetupAttachment(AttachTo);
	Comp->RegisterComponent();
	Comp->SetRelativeLocationAndRotation(Location, Rotation);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Comp->SetCollisionObjectType(ECC_WorldStatic);
	Comp->SetCollisionProfileName(TEXT("BlockAll"));
	Comp->SetMobility(EComponentMobility::Static);

	UMaterialInterface* Mat = Slip > 0.25f ? SlickMaterial : (Slip <= 0.01f && Scale.Z > 2.0f ? ClimbMaterial : GroundMaterial);
	if (Mat)
	{
		Comp->SetMaterial(0, Mat);
	}

	Pieces.Add(Comp);
	return Comp;
}

void AGorillaPlayground::Rebuild()
{
	for (UStaticMeshComponent* Old : Pieces)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	Pieces.Reset();

	for (AActor* Slick : SlickPieces)
	{
		if (Slick)
		{
			Slick->Destroy();
		}
	}
	SlickPieces.Reset();

	if (!CubeMesh || !CylinderMesh)
	{
		return;
	}

	FRandomStream Rng(RandomSeed);

	if (bBuildGroundRing)
	{
		AddPiece(FVector(0, 0, -50), FRotator::ZeroRotator, FVector(CourseRadius / 50.0f, CourseRadius / 50.0f, 1.0f), 0.0f, false);
		const int32 WallSegments = 16;
		for (int32 i = 0; i < WallSegments; ++i)
		{
			const float Angle = (360.0f / WallSegments) * i;
			const FVector Dir = FRotator(0, Angle, 0).Vector();
			AddPiece(Dir * CourseRadius + FVector(0, 0, 400), FRotator(0, Angle, 0), FVector(0.5f, CourseRadius / 50.0f / 2.0f, 9.0f), 0.0f, false);
		}
	}

	for (int32 t = 0; t < TowerCount; ++t)
	{
		const float Angle = (360.0f / FMath::Max(1, TowerCount)) * t + Rng.FRandRange(-12.0f, 12.0f);
		const float Dist = Rng.FRandRange(CourseRadius * 0.25f, CourseRadius * 0.7f);
		const FVector Base = FRotator(0, Angle, 0).Vector() * Dist;
		const int32 Steps = Rng.RandRange(4, 8);
		float Height = 0.0f;
		for (int32 s = 0; s < Steps; ++s)
		{
			const float StepH = Rng.FRandRange(120.0f, 220.0f);
			const FVector Scale(Rng.FRandRange(2.5f, 5.0f), Rng.FRandRange(2.5f, 5.0f), StepH / 100.0f);
			const FVector Offset(Rng.FRandRange(-90.0f, 90.0f), Rng.FRandRange(-90.0f, 90.0f), 0.0f);
			AddPiece(Base + Offset + FVector(0, 0, Height + StepH * 0.5f), FRotator(0, Rng.FRandRange(0.0f, 45.0f), 0), Scale, 0.0f, Rng.FRand() < 0.25f);
			Height += StepH + Rng.FRandRange(40.0f, 120.0f);
		}
		AddPiece(Base + FVector(0, 0, Height + 25.0f), FRotator::ZeroRotator, FVector(3.0f, 3.0f, 0.5f), 0.0f, false);
	}

	for (int32 p = 0; p < FloatingPlatforms; ++p)
	{
		const FVector Loc(Rng.FRandRange(-CourseRadius, CourseRadius), Rng.FRandRange(-CourseRadius, CourseRadius), Rng.FRandRange(250.0f, 1500.0f));
		const bool bSlick = Rng.FRand() < 0.2f;
		AddPiece(Loc, FRotator(Rng.FRandRange(-8.0f, 8.0f), Rng.FRandRange(0.0f, 360.0f), 0), FVector(Rng.FRandRange(1.5f, 3.5f), Rng.FRandRange(1.5f, 3.5f), 0.4f), bSlick ? Rng.FRandRange(0.4f, 0.8f) : 0.0f, false);
	}

	if (bBuildHalfPipe)
	{
		const int32 Ribs = 8;
		const float PipeR = 600.0f;
		const FVector Center(CourseRadius * 0.15f, -CourseRadius * 0.45f, 0);
		for (int32 i = 0; i <= Ribs; ++i)
		{
			const float A = FMath::Lerp(180.0f, 360.0f, (float)i / Ribs);
			const float Rad = FMath::DegreesToRadians(A);
			const FVector Pos = Center + FVector(FMath::Cos(Rad) * PipeR, 0, FMath::Sin(Rad) * PipeR + PipeR);
			AddPiece(Pos, FRotator(A - 270.0f, 0, 0), FVector(0.4f, 8.0f, 1.2f), 0.0f, false);
		}
	}
}
