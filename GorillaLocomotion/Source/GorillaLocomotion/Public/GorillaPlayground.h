#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GorillaPlayground.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

USTRUCT(BlueprintType)
struct FGorillaPlaygroundPiece
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Gorilla Playground")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Gorilla Playground")
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "Gorilla Playground")
	FVector Scale = FVector::OneVector;

	UPROPERTY(BlueprintReadOnly, Category = "Gorilla Playground")
	float Slip = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Gorilla Playground")
	bool bCylinder = false;
};

UCLASS(Blueprintable, meta = (DisplayName = "Gorilla Playground (by Polar)"))
class GORILLALOCOMOTION_API AGorillaPlayground : public AActor
{
	GENERATED_BODY()

public:
	AGorillaPlayground();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	int32 RandomSeed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground", meta = (ClampMin = "0"))
	int32 TowerCount = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground", meta = (ClampMin = "0"))
	int32 FloatingPlatforms = 14;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	float CourseRadius = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	bool bBuildGroundRing = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	bool bBuildHalfPipe = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	TObjectPtr<UMaterialInterface> GroundMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	TObjectPtr<UMaterialInterface> ClimbMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Playground")
	TObjectPtr<UMaterialInterface> SlickMaterial;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SlickPieces;

	void Rebuild();
	UStaticMeshComponent* AddPiece(const FVector& Location, const FRotator& Rotation, const FVector& Scale, float Slip, bool bCylinder);
};
