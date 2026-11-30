#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Engine/EngineTypes.h"
#include "GorillaPlayer.generated.h"

class USceneComponent;
class UCameraComponent;
class USphereComponent;
class UCapsuleComponent;
class UStaticMeshComponent;
class UMotionControllerComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGorillaHandTouchSignature, bool, bIsLeftHand);

UCLASS(Blueprintable, meta = (DisplayName = "Gorilla Player (by Polar)"))
class GORILLALOCOMOTION_API AGorillaPlayer : public APawn
{
	GENERATED_BODY()

public:
	AGorillaPlayer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<USceneComponent> VROrigin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<UCameraComponent> HeadCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<USphereComponent> HeadCollider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<UCapsuleComponent> BodyCollider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<UMotionControllerComponent> LeftController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<UMotionControllerComponent> RightController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<UStaticMeshComponent> LeftHandFollower;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Components")
	TObjectPtr<UStaticMeshComponent> RightHandFollower;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Rig")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Rig")
	TObjectPtr<UStaticMeshComponent> LeftHandMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gorilla|Rig")
	TObjectPtr<UStaticMeshComponent> RightHandMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Rig")
	bool bHideHandSpheresWhenMeshSet = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Rig")
	FVector BodyMeshOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Rig")
	FRotator BodyMeshRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Rig")
	FRotator LeftHandMeshRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Rig")
	FRotator RightHandMeshRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion", meta = (ClampMin = "1"))
	int32 VelocityHistorySize = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float MaxArmLength = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float UnStickDistance = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float VelocityLimit = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float MaxJumpSpeed = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float JumpMultiplier = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float MinimumRaycastDistance = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float DefaultSlideFactor = 0.03f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	float DefaultPrecision = 0.995f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	FVector LeftHandOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	FVector RightHandOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	TEnumAsByte<ECollisionChannel> LocomotionChannel = ECC_WorldStatic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Locomotion")
	bool bDisableMovement = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Gorilla|State")
	bool bWasLeftHandTouching = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Gorilla|State")
	bool bWasRightHandTouching = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category = "Gorilla|Physics")
	FVector PlayerVelocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Physics", meta = (ClampMin = "30.0", ClampMax = "1000.0"))
	float PhysicsSubstepHz = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Physics", meta = (ClampMin = "0.005", ClampMax = "0.1"))
	float MaxFrameDeltaTime = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Physics")
	bool bUseGravity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Physics")
	float GravityZOverride = -980.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Physics")
	TEnumAsByte<ECollisionChannel> BodyChannel = ECC_Pawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Physics")
	FVector BodyOffsetFromHead = FVector(-6.0f, 0.0f, -24.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Turning")
	bool bSmoothTurn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Turning")
	float SnapTurnDegrees = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Turning")
	float SmoothTurnDegreesPerSecond = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Turning", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float TurnDeadzone = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Input")
	TObjectPtr<UInputAction> TurnAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorilla|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(BlueprintAssignable, Category = "Gorilla")
	FGorillaHandTouchSignature OnHandTouch;

	UFUNCTION(BlueprintCallable, Category = "Gorilla")
	void InitializeValues();

	UFUNCTION(BlueprintPure, Category = "Gorilla")
	bool IsHandTouching(bool bForLeftHand) const { return bForLeftHand ? bWasLeftHandTouching : bWasRightHandTouching; }

	UFUNCTION(BlueprintCallable, Category = "Gorilla")
	void Turn(float Degrees);

	UFUNCTION(BlueprintPure, Category = "Gorilla")
	FVector GetAverageVelocity() const { return DenormalizedVelocityAverage; }

	UFUNCTION(BlueprintPure, Category = "Gorilla|Rig")
	FVector GetLeftHandWorldPosition() const { return LastLeftHandPosition; }

	UFUNCTION(BlueprintPure, Category = "Gorilla|Rig")
	FVector GetRightHandWorldPosition() const { return LastRightHandPosition; }

	UFUNCTION(BlueprintPure, Category = "Gorilla|Rig")
	FRotator GetLeftHandWorldRotation() const { return LeftController ? LeftController->GetComponentRotation() : FRotator::ZeroRotator; }

	UFUNCTION(BlueprintPure, Category = "Gorilla|Rig")
	FRotator GetRightHandWorldRotation() const { return RightController ? RightController->GetComponentRotation() : FRotator::ZeroRotator; }

	UFUNCTION(BlueprintPure, Category = "Gorilla|Rig")
	FTransform GetHeadWorldTransform() const { return HeadCamera ? HeadCamera->GetComponentTransform() : FTransform::Identity; }

	UFUNCTION(BlueprintPure, Category = "Gorilla", meta = (WorldContext = "WorldContextObject"))
	static AGorillaPlayer* GetGorillaPlayer(const UObject* WorldContextObject);

private:
	void UpdateRigMeshes();
	void UpdateLocomotion(float DeltaTime);
	void StepRigidBody(float DeltaTime);
	void IntegrateBody(float DeltaTime);
	void UpdateBodyCollider();
	void UpdateTurning(float DeltaTime);
	void StoreVelocities(float DeltaTime);
	void OnTurnInput(const FInputActionValue& Value);
	void OnTurnReleased(const FInputActionValue& Value);

	FVector HeadPosition() const;
	float HeadRadius() const;
	FVector PositionWithOffset(const USceneComponent* Comp, const FVector& Offset) const;
	FVector CurrentLeftHandPosition() const;
	FVector CurrentRightHandPosition() const;
	FVector ClampToArm(const FVector& HandPos) const;

	bool IterativeCollisionSphereCast(const FVector& StartPosition, float SphereRadius, const FVector& MovementVector, float Precision, FVector& OutEndPosition, bool bSingleHand) const;
	bool CollisionsSphereCast(const FVector& StartPosition, float SphereRadius, const FVector& MovementVector, float Precision, FVector& OutFinalPosition, FHitResult& OutHit) const;

	bool SphereCast(const FVector& Start, float Radius, const FVector& Direction, float MaxDistance, FHitResult& OutHit) const;
	bool Raycast(const FVector& Start, const FVector& Direction, float MaxDistance, FHitResult& OutHit) const;

	FVector LastLeftHandPosition = FVector::ZeroVector;
	FVector LastRightHandPosition = FVector::ZeroVector;
	FVector LastHeadPosition = FVector::ZeroVector;
	FVector LastPosition = FVector::ZeroVector;

	TArray<FVector> VelocityHistory;
	int32 VelocityIndex = 0;
	FVector CurrentVelocity = FVector::ZeroVector;
	FVector DenormalizedVelocityAverage = FVector::ZeroVector;

	float TurnAxisValue = 0.0f;
	bool bSnapTurnLatched = false;
	bool bInitialized = false;
};
