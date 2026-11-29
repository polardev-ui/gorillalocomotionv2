#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GorillaSurfaceComponent.generated.h"

UCLASS(ClassGroup = (GorillaLocomotion), meta = (BlueprintSpawnableComponent, DisplayName = "Gorilla Surface"))
class GORILLALOCOMOTION_API UGorillaSurfaceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGorillaSurfaceComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla Surface", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SlipPercentage = 0.0f;
};
