#include "WorldObjects/Camera/PlayerCamera.h"
#include "Public/CameraPoint.h"
#include "Kismet/GameplayStatics.h"

APlayerCamera::APlayerCamera()
{
	PrimaryActorTick.bCanEverTick = true;
}

void APlayerCamera::BeginPlay()
{
	Super::BeginPlay();
}

void APlayerCamera::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void APlayerCamera::SetNewCameraPoint(ACameraPoint* NewCameraPoint)
{
	if(!IsValid(NewCameraPoint))
	{
		return;
	}
	
	const FTransform NewCameraTransform = NewCameraPoint->GetActorTransform();
	
	StartTransform = NewCameraTransform;
	CurrentCameraPoint = NewCameraPoint;
}

APlayerCamera* APlayerCamera::GetCamera(const UObject* WorldContext)
{
	if (!WorldContext)
	{
		return nullptr;
	}
	
	const UWorld* World = WorldContext->GetWorld();
	
	if (!World)
	{
		return nullptr;
	}
	
	return Cast<APlayerCamera>(UGameplayStatics::GetActorOfClass(World,APlayerCamera::StaticClass()));
}
