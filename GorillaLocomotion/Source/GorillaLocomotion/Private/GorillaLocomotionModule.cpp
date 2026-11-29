#include "GorillaLocomotionModule.h"

void FGorillaLocomotionModule::StartupModule()
{
	UE_LOG(LogTemp, Log, TEXT("Gorilla Locomotion loaded - Unreal port by Polar (@lmaopolar)."));
}

void FGorillaLocomotionModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FGorillaLocomotionModule, GorillaLocomotion)
