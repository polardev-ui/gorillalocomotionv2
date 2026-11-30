#include "GorillaPlayer.h"
#include "GorillaSurfaceComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "MotionControllerComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/EngineVersionComparison.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"

AGorillaPlayer::AGorillaPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	AutoPossessPlayer = EAutoReceiveInput::Player0;

	VROrigin = CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin"));
	SetRootComponent(VROrigin);

	HeadCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("HeadCamera"));
	HeadCamera->SetupAttachment(VROrigin);
	HeadCamera->bLockToHmd = true;

	HeadCollider = CreateDefaultSubobject<USphereComponent>(TEXT("HeadCollider"));
	HeadCollider->SetupAttachment(HeadCamera);
	HeadCollider->InitSphereRadius(15.0f);

	BodyCollider = CreateDefaultSubobject<UCapsuleComponent>(TEXT("BodyCollider"));
	BodyCollider->SetupAttachment(VROrigin);
	BodyCollider->InitCapsuleSize(15.0f, 25.0f);

	for (UPrimitiveComponent* Prim : TArray<UPrimitiveComponent*>{ HeadCollider.Get(), BodyCollider.Get() })
	{
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Prim->SetCollisionObjectType(ECC_Pawn);
		Prim->SetCollisionResponseToAllChannels(ECR_Overlap);
		Prim->SetGenerateOverlapEvents(true);
	}

	LeftController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftController"));
	LeftController->SetupAttachment(VROrigin);
	LeftController->SetTrackingMotionSource(FName(TEXT("Left")));

	RightController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightController"));
	RightController->SetupAttachment(VROrigin);
	RightController->SetTrackingMotionSource(FName(TEXT("Right")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	LeftHandFollower = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftHandFollower"));
	RightHandFollower = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightHandFollower"));
	for (UStaticMeshComponent* Hand : TArray<UStaticMeshComponent*>{ LeftHandFollower.Get(), RightHandFollower.Get() })
	{
		Hand->SetupAttachment(VROrigin);
		Hand->SetUsingAbsoluteLocation(true);
		Hand->SetUsingAbsoluteRotation(true);
		Hand->SetWorldScale3D(FVector(0.1f));
		Hand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hand->SetGenerateOverlapEvents(false);
		Hand->CastShadow = true;
		if (SphereMesh.Succeeded())
		{
			Hand->SetStaticMesh(SphereMesh.Object);
		}
	}

	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(HeadCamera);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);
	BodyMesh->bOwnerNoSee = true;

	LeftHandMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftHandMesh"));
	RightHandMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightHandMesh"));
	for (UStaticMeshComponent* HandMesh : TArray<UStaticMeshComponent*>{ LeftHandMesh.Get(), RightHandMesh.Get() })
	{
		HandMesh->SetupAttachment(VROrigin);
		HandMesh->SetUsingAbsoluteLocation(true);
		HandMesh->SetUsingAbsoluteRotation(true);
		HandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HandMesh->SetGenerateOverlapEvents(false);
	}
}

AGorillaPlayer* AGorillaPlayer::GetGorillaPlayer(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AGorillaPlayer> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void AGorillaPlayer::BeginPlay()
{
	Super::BeginPlay();

#if UE_VERSION_OLDER_THAN(5, 3, 0)
	UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Floor);
#else
	UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
#endif

	PrimaryActorTick.AddPrerequisite(LeftController, LeftController->PrimaryComponentTick);
	PrimaryActorTick.AddPrerequisite(RightController, RightController->PrimaryComponentTick);

	InitializeValues();
}

void AGorillaPlayer::InitializeValues()
{
	VelocityHistorySize = FMath::Max(1, VelocityHistorySize);
	VelocityHistory.Init(FVector::ZeroVector, VelocityHistorySize);
	VelocityIndex = 0;
	DenormalizedVelocityAverage = FVector::ZeroVector;

	LastLeftHandPosition = CurrentLeftHandPosition();
	LastRightHandPosition = CurrentRightHandPosition();
	LeftHandFollower->SetWorldLocation(LastLeftHandPosition);
	RightHandFollower->SetWorldLocation(LastRightHandPosition);
	LastHeadPosition = HeadPosition();
	LastPosition = GetActorLocation();
	bInitialized = true;
}

FVector AGorillaPlayer::HeadPosition() const
{
	return HeadCollider->GetComponentLocation();
}

float AGorillaPlayer::HeadRadius() const
{
	return HeadCollider->GetScaledSphereRadius();
}

FVector AGorillaPlayer::PositionWithOffset(const USceneComponent* Comp, const FVector& Offset) const
{
	return Comp->GetComponentLocation() + Comp->GetComponentQuat().RotateVector(Offset);
}

FVector AGorillaPlayer::ClampToArm(const FVector& HandPos) const
{
	const FVector Head = HeadPosition();
	const FVector ToHand = HandPos - Head;
	if (ToHand.Size() < MaxArmLength)
	{
		return HandPos;
	}
	return Head + ToHand.GetSafeNormal() * MaxArmLength;
}

FVector AGorillaPlayer::CurrentLeftHandPosition() const
{
	return ClampToArm(PositionWithOffset(LeftController, LeftHandOffset));
}

FVector AGorillaPlayer::CurrentRightHandPosition() const
{
	return ClampToArm(PositionWithOffset(RightController, RightHandOffset));
}

bool AGorillaPlayer::SphereCast(const FVector& Start, float Radius, const FVector& Direction, float MaxDistance, FHitResult& OutHit) const
{
	OutHit = FHitResult();
	const FVector Dir = Direction.GetSafeNormal();
	if (Dir.IsZero() || MaxDistance <= 0.0f || Radius <= 0.0f)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GorillaSphereCast), false, this);
	const bool bHit = GetWorld()->SweepSingleByChannel(OutHit, Start, Start + Dir * MaxDistance, FQuat::Identity,
		LocomotionChannel, FCollisionShape::MakeSphere(Radius), Params);

	return bHit && !OutHit.bStartPenetrating;
}

bool AGorillaPlayer::Raycast(const FVector& Start, const FVector& Direction, float MaxDistance, FHitResult& OutHit) const
{
	OutHit = FHitResult();
	const FVector Dir = Direction.GetSafeNormal();
	if (Dir.IsZero() || MaxDistance <= 0.0f)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GorillaRaycast), false, this);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(OutHit, Start, Start + Dir * MaxDistance, LocomotionChannel, Params);
	return bHit && !OutHit.bStartPenetrating;
}

void AGorillaPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bInitialized || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	DeltaTime = FMath::Min(DeltaTime, MaxFrameDeltaTime);

	UpdateTurning(DeltaTime);
	UpdateBodyCollider();
	StepRigidBody(DeltaTime);
	UpdateLocomotion(DeltaTime);
	UpdateBodyCollider();
}

void AGorillaPlayer::UpdateBodyCollider()
{
	const FRotator Yaw(0.0f, HeadCamera->GetComponentRotation().Yaw, 0.0f);
	BodyCollider->SetWorldLocationAndRotation(HeadPosition() + Yaw.RotateVector(BodyOffsetFromHead), Yaw);
}

void AGorillaPlayer::UpdateRigMeshes()
{
	const bool bHasHandMesh = (LeftHandMesh && LeftHandMesh->GetStaticMesh() != nullptr) || (RightHandMesh && RightHandMesh->GetStaticMesh() != nullptr);
	if (bHideHandSpheresWhenMeshSet)
	{
		LeftHandFollower->SetVisibility(!bHasHandMesh);
		RightHandFollower->SetVisibility(!bHasHandMesh);
	}

	if (LeftHandMesh && LeftHandMesh->GetStaticMesh())
	{
		LeftHandMesh->SetWorldLocationAndRotation(LastLeftHandPosition, LeftController->GetComponentQuat() * LeftHandMeshRotationOffset.Quaternion());
	}
	if (RightHandMesh && RightHandMesh->GetStaticMesh())
	{
		RightHandMesh->SetWorldLocationAndRotation(LastRightHandPosition, RightController->GetComponentQuat() * RightHandMeshRotationOffset.Quaternion());
	}

	if (BodyMesh && BodyMesh->GetSkeletalMeshAsset())
	{
		const FRotator Yaw(0.0f, HeadCamera->GetComponentRotation().Yaw, 0.0f);
		BodyMesh->SetWorldLocationAndRotation(HeadPosition() + Yaw.RotateVector(BodyMeshOffset), Yaw.Quaternion() * BodyMeshRotationOffset.Quaternion());
	}
}

void AGorillaPlayer::UpdateLocomotion(float DeltaTime)
{
	bool bLeftHandColliding = false;
	bool bRightHandColliding = false;
	FVector FinalPosition;
	FVector RigidBodyMovement = FVector::ZeroVector;
	FVector FirstIterationLeftHand = FVector::ZeroVector;
	FVector FirstIterationRightHand = FVector::ZeroVector;
	FHitResult HitInfo;

	const float GravityMagnitude = FMath::Abs(GravityZOverride != 0.0f ? GravityZOverride : GetWorld()->GetGravityZ());
	const FVector GravityNudge = FVector(0.0f, 0.0f, -1.0f) * 2.0f * GravityMagnitude * DeltaTime * DeltaTime;

	FVector DistanceTraveled = CurrentLeftHandPosition() - LastLeftHandPosition + GravityNudge;
	if (IterativeCollisionSphereCast(LastLeftHandPosition, MinimumRaycastDistance, DistanceTraveled, DefaultPrecision, FinalPosition, true))
	{
		FirstIterationLeftHand = bWasLeftHandTouching
			? LastLeftHandPosition - CurrentLeftHandPosition()
			: FinalPosition - CurrentLeftHandPosition();
		PlayerVelocity = FVector::ZeroVector;
		bLeftHandColliding = true;
	}

	DistanceTraveled = CurrentRightHandPosition() - LastRightHandPosition + GravityNudge;
	if (IterativeCollisionSphereCast(LastRightHandPosition, MinimumRaycastDistance, DistanceTraveled, DefaultPrecision, FinalPosition, true))
	{
		FirstIterationRightHand = bWasRightHandTouching
			? LastRightHandPosition - CurrentRightHandPosition()
			: FinalPosition - CurrentRightHandPosition();
		PlayerVelocity = FVector::ZeroVector;
		bRightHandColliding = true;
	}

	const bool bBothHands = (bLeftHandColliding || bWasLeftHandTouching) && (bRightHandColliding || bWasRightHandTouching);
	RigidBodyMovement = bBothHands
		? (FirstIterationLeftHand + FirstIterationRightHand) / 2.0f
		: FirstIterationLeftHand + FirstIterationRightHand;

	const FVector HeadNow = HeadPosition();
	if (IterativeCollisionSphereCast(LastHeadPosition, HeadRadius(), HeadNow + RigidBodyMovement - LastHeadPosition, DefaultPrecision, FinalPosition, false))
	{
		RigidBodyMovement = FinalPosition - LastHeadPosition;

		const FVector HeadDelta = HeadNow - LastHeadPosition + RigidBodyMovement;
		if (Raycast(LastHeadPosition, HeadDelta, HeadDelta.Size() + HeadRadius() * DefaultPrecision * 0.999f, HitInfo))
		{
			RigidBodyMovement = LastHeadPosition - HeadNow;
		}
	}

	if (!RigidBodyMovement.IsZero())
	{
		AddActorWorldOffset(RigidBodyMovement, false, nullptr, ETeleportType::TeleportPhysics);
	}

	LastHeadPosition = HeadPosition();

	const bool bBothHandsFinal = (bLeftHandColliding || bWasLeftHandTouching) && (bRightHandColliding || bWasRightHandTouching);

	DistanceTraveled = CurrentLeftHandPosition() - LastLeftHandPosition;
	if (IterativeCollisionSphereCast(LastLeftHandPosition, MinimumRaycastDistance, DistanceTraveled, DefaultPrecision, FinalPosition, !bBothHandsFinal))
	{
		LastLeftHandPosition = FinalPosition;
		bLeftHandColliding = true;
	}
	else
	{
		LastLeftHandPosition = CurrentLeftHandPosition();
	}

	DistanceTraveled = CurrentRightHandPosition() - LastRightHandPosition;
	if (IterativeCollisionSphereCast(LastRightHandPosition, MinimumRaycastDistance, DistanceTraveled, DefaultPrecision, FinalPosition, !bBothHandsFinal))
	{
		LastRightHandPosition = FinalPosition;
		bRightHandColliding = true;
	}
	else
	{
		LastRightHandPosition = CurrentRightHandPosition();
	}

	StoreVelocities(DeltaTime);

	if ((bRightHandColliding || bLeftHandColliding) && !bDisableMovement)
	{
		const float AvgSpeed = DenormalizedVelocityAverage.Size();
		if (AvgSpeed > VelocityLimit)
		{
			PlayerVelocity = (AvgSpeed * JumpMultiplier > MaxJumpSpeed)
				? DenormalizedVelocityAverage.GetSafeNormal() * MaxJumpSpeed
				: JumpMultiplier * DenormalizedVelocityAverage;
		}
	}

	const FVector Head = HeadPosition();
	{
		const FVector Hand = CurrentLeftHandPosition();
		if (bLeftHandColliding && (Hand - LastLeftHandPosition).Size() > UnStickDistance &&
			!SphereCast(Head, MinimumRaycastDistance * DefaultPrecision, Hand - Head, (Hand - Head).Size() - MinimumRaycastDistance, HitInfo))
		{
			LastLeftHandPosition = Hand;
			bLeftHandColliding = false;
		}
	}
	{
		const FVector Hand = CurrentRightHandPosition();
		if (bRightHandColliding && (Hand - LastRightHandPosition).Size() > UnStickDistance &&
			!SphereCast(Head, MinimumRaycastDistance * DefaultPrecision, Hand - Head, (Hand - Head).Size() - MinimumRaycastDistance, HitInfo))
		{
			LastRightHandPosition = Hand;
			bRightHandColliding = false;
		}
	}

	LeftHandFollower->SetWorldLocation(LastLeftHandPosition);
	RightHandFollower->SetWorldLocation(LastRightHandPosition);
	LeftHandFollower->SetWorldRotation(LeftController->GetComponentQuat());
	RightHandFollower->SetWorldRotation(RightController->GetComponentQuat());

	UpdateRigMeshes();

	const bool bLeftStarted = bLeftHandColliding && !bWasLeftHandTouching;
	const bool bRightStarted = bRightHandColliding && !bWasRightHandTouching;

	bWasLeftHandTouching = bLeftHandColliding;
	bWasRightHandTouching = bRightHandColliding;

	if (bLeftStarted)
	{
		OnHandTouch.Broadcast(true);
	}
	if (bRightStarted)
	{
		OnHandTouch.Broadcast(false);
	}
}

bool AGorillaPlayer::IterativeCollisionSphereCast(const FVector& StartPosition, float SphereRadius, const FVector& MovementVector, float Precision, FVector& OutEndPosition, bool bSingleHand) const
{
	FHitResult HitInfo;

	if (CollisionsSphereCast(StartPosition, SphereRadius * Precision, MovementVector, Precision, OutEndPosition, HitInfo))
	{
		const FVector FirstPosition = OutEndPosition;

		const UGorillaSurfaceComponent* Surface = nullptr;
		if (const AActor* HitActor = HitInfo.GetActor())
		{
			Surface = HitActor->FindComponentByClass<UGorillaSurfaceComponent>();
		}
		const float SlipPercentage = Surface ? Surface->SlipPercentage : (!bSingleHand ? DefaultSlideFactor : 0.001f);

		const FVector MovementToProjectedAboveCollisionPlane =
			FVector::VectorPlaneProject(StartPosition + MovementVector - FirstPosition, HitInfo.Normal) * SlipPercentage;

		if (CollisionsSphereCast(OutEndPosition, SphereRadius, MovementToProjectedAboveCollisionPlane, Precision * Precision, OutEndPosition, HitInfo))
		{
			return true;
		}
		if (CollisionsSphereCast(MovementToProjectedAboveCollisionPlane + FirstPosition, SphereRadius,
			StartPosition + MovementVector - (MovementToProjectedAboveCollisionPlane + FirstPosition),
			Precision * Precision * Precision, OutEndPosition, HitInfo))
		{
			return true;
		}

		OutEndPosition = FirstPosition;
		return true;
	}

	if (CollisionsSphereCast(StartPosition, SphereRadius * Precision * 0.66f,
		MovementVector.GetSafeNormal() * (MovementVector.Size() + SphereRadius * Precision * 0.34f),
		Precision * 0.66f, OutEndPosition, HitInfo))
	{
		OutEndPosition = StartPosition;
		return true;
	}

	OutEndPosition = FVector::ZeroVector;
	return false;
}

bool AGorillaPlayer::CollisionsSphereCast(const FVector& StartPosition, float SphereRadius, const FVector& MovementVector, float Precision, FVector& OutFinalPosition, FHitResult& OutHit) const
{
	FHitResult InnerHit;
	if (SphereCast(StartPosition, SphereRadius * Precision, MovementVector, MovementVector.Size() + SphereRadius * (1.0f - Precision), OutHit))
	{
		OutFinalPosition = OutHit.ImpactPoint + OutHit.Normal * SphereRadius;

		const FVector ToFinal = OutFinalPosition - StartPosition;
		if (SphereCast(StartPosition, SphereRadius * Precision * Precision, ToFinal, ToFinal.Size() + SphereRadius * (1.0f - Precision * Precision), InnerHit))
		{
			OutFinalPosition = StartPosition + ToFinal.GetSafeNormal() * FMath::Max(0.0f, OutHit.Distance - SphereRadius * (1.0f - Precision * Precision));
			OutHit = InnerHit;
		}

		else if (Raycast(StartPosition, ToFinal, ToFinal.Size() + SphereRadius * Precision * Precision * 0.999f, InnerHit))
		{
			OutFinalPosition = StartPosition;
			OutHit = InnerHit;
			return true;
		}
		return true;
	}

	if (Raycast(StartPosition, MovementVector, MovementVector.Size() + SphereRadius * Precision * 0.999f, OutHit))
	{
		OutFinalPosition = StartPosition;
		return true;
	}

	OutFinalPosition = FVector::ZeroVector;
	return false;
}

void AGorillaPlayer::StoreVelocities(float DeltaTime)
{
	if (VelocityHistory.Num() == 0)
	{
		return;
	}
	VelocityIndex = (VelocityIndex + 1) % VelocityHistory.Num();
	const FVector OldestVelocity = VelocityHistory[VelocityIndex];
	CurrentVelocity = (GetActorLocation() - LastPosition) / DeltaTime;
	DenormalizedVelocityAverage += (CurrentVelocity - OldestVelocity) / static_cast<float>(VelocityHistory.Num());
	VelocityHistory[VelocityIndex] = CurrentVelocity;
	LastPosition = GetActorLocation();
}

void AGorillaPlayer::StepRigidBody(float DeltaTime)
{
	const float MaxStep = 1.0f / FMath::Max(PhysicsSubstepHz, 30.0f);
	const int32 NumSteps = FMath::Clamp(FMath::CeilToInt(DeltaTime / MaxStep), 1, 32);
	const float Step = DeltaTime / NumSteps;
	for (int32 i = 0; i < NumSteps; ++i)
	{
		IntegrateBody(Step);
	}
}

void AGorillaPlayer::IntegrateBody(float DeltaTime)
{
	if (bUseGravity)
	{
		PlayerVelocity.Z += (GravityZOverride != 0.0f ? GravityZOverride : GetWorld()->GetGravityZ()) * DeltaTime;
	}

	FVector Delta = PlayerVelocity * DeltaTime;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GorillaBody), false, this);

	for (int32 Iteration = 0; Iteration < 4 && !Delta.IsNearlyZero(1.0e-4f); ++Iteration)
	{
		FHitResult BodyHit, HeadHit, Hit;
		const FVector BodyStart = BodyCollider->GetComponentLocation();
		const FVector HeadStart = HeadPosition();
		const bool bBodyHit = GetWorld()->SweepSingleByChannel(BodyHit, BodyStart, BodyStart + Delta, BodyCollider->GetComponentQuat(),
			BodyChannel, BodyCollider->GetCollisionShape(), Params);
		const bool bHeadHit = GetWorld()->SweepSingleByChannel(HeadHit, HeadStart, HeadStart + Delta, FQuat::Identity,
			BodyChannel, FCollisionShape::MakeSphere(HeadRadius()), Params);

		if (!bBodyHit && !bHeadHit)
		{
			AddActorWorldOffset(Delta, false, nullptr, ETeleportType::TeleportPhysics);
			break;
		}
		Hit = (bBodyHit && (!bHeadHit || BodyHit.Time <= HeadHit.Time)) ? BodyHit : HeadHit;

		if (Hit.bStartPenetrating)
		{
			AddActorWorldOffset(Hit.Normal * (Hit.PenetrationDepth + 0.1f), false, nullptr, ETeleportType::TeleportPhysics);
			const float Into = FVector::DotProduct(PlayerVelocity, Hit.Normal);
			if (Into < 0.0f)
			{
				PlayerVelocity -= Hit.Normal * Into;
			}
			Delta = FVector::VectorPlaneProject(Delta, Hit.Normal);
			continue;
		}

		const float MoveDist = FMath::Max(0.0f, Delta.Size() * Hit.Time - 0.1f);
		const FVector Moved = Delta.GetSafeNormal() * MoveDist;
		AddActorWorldOffset(Moved, false, nullptr, ETeleportType::TeleportPhysics);

		const float Into = FVector::DotProduct(PlayerVelocity, Hit.Normal);
		if (Into < 0.0f)
		{
			PlayerVelocity -= Hit.Normal * Into;
		}
		Delta = FVector::VectorPlaneProject(Delta - Moved, Hit.Normal);
		UpdateBodyCollider();
	}
}

void AGorillaPlayer::Turn(float Degrees)
{
	const FVector Head = HeadPosition();
	const FVector OldLocation = GetActorLocation();
	const FRotator Rot(0.0f, Degrees, 0.0f);
	const FVector NewLocation = Head + Rot.RotateVector(OldLocation - Head);

	SetActorLocationAndRotation(NewLocation, Rot.Quaternion() * GetActorQuat(), false, nullptr, ETeleportType::TeleportPhysics);

	LastPosition += NewLocation - OldLocation;

	DenormalizedVelocityAverage = Rot.RotateVector(DenormalizedVelocityAverage);
	for (FVector& V : VelocityHistory)
	{
		V = Rot.RotateVector(V);
	}
	PlayerVelocity = Rot.RotateVector(PlayerVelocity);
}

void AGorillaPlayer::UpdateTurning(float DeltaTime)
{
	const float Axis = TurnAxisValue;
	if (bSmoothTurn)
	{
		if (FMath::Abs(Axis) > 0.15f)
		{
			Turn(Axis * SmoothTurnDegreesPerSecond * DeltaTime);
		}
		return;
	}

	if (!bSnapTurnLatched && FMath::Abs(Axis) >= TurnDeadzone)
	{
		Turn(FMath::Sign(Axis) * SnapTurnDegrees);
		bSnapTurnLatched = true;
	}
	else if (bSnapTurnLatched && FMath::Abs(Axis) < TurnDeadzone * 0.5f)
	{
		bSnapTurnLatched = false;
	}
}

void AGorillaPlayer::OnTurnInput(const FInputActionValue& Value)
{
	TurnAxisValue = Value.Get<float>();
}

void AGorillaPlayer::OnTurnReleased(const FInputActionValue& Value)
{
	TurnAxisValue = 0.0f;
}

void AGorillaPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!TurnAction)
	{
		TurnAction = NewObject<UInputAction>(this, TEXT("IA_GorillaTurn"));
		TurnAction->ValueType = EInputActionValueType::Axis1D;
	}
	if (!InputMapping)
	{
		InputMapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Gorilla"));
		InputMapping->MapKey(TurnAction, EKeys::OculusTouch_Right_Thumbstick_X);
		InputMapping->MapKey(TurnAction, EKeys::ValveIndex_Right_Thumbstick_X);
		InputMapping->MapKey(TurnAction, EKeys::Gamepad_RightX);
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InputMapping, 0);
		}
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(TurnAction, ETriggerEvent::Triggered, this, &AGorillaPlayer::OnTurnInput);
		EIC->BindAction(TurnAction, ETriggerEvent::Completed, this, &AGorillaPlayer::OnTurnReleased);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("GorillaPlayer: Enhanced Input is not the default input component class - turning disabled."));
	}
}
