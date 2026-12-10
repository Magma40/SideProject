#include "CameraManagerMain.h"
#include "CameraMovementCurve.h"
#include "PlayerCamera.h"
#include "ActionStack/ActionStacksSubsystem.h"
#include "ActionStack/CameraActionStack/CameraActionStack.h"
#include "Tools/GenericCalls.h"

void ACameraManagerMain::BeginPlay()
{
	Super::BeginPlay();
	
	for (ACameraMovementCurve* CameraMovementCurve : CameraMovementCurves)
	{
		CameraMovementCurve->BuildBezierCurve();
	}
	
	if (!IsValid(CurrentCameraMovementCurve) && 
		!CameraMovementCurves.IsEmpty())
	{
		CurrentCameraMovementCurve = CameraMovementCurves[0];
	}
	
	UActionStacksSubsystem* ActionStacksSubsystem =  GenericCalls::GetSubsystem<UActionStacksSubsystem>(this);
	check(IsValid(ActionStacksSubsystem));
	
	PlayerCamera = GetWorld()->SpawnActor<APlayerCamera>(
		APlayerCamera::StaticClass());
	
	CameraActionStack = 
	Cast<UCameraActionStack>(ActionStacksSubsystem->PushNewActionStack(this, 
		UCameraActionStack::StaticClass(),
		ActionDependencies));
}
