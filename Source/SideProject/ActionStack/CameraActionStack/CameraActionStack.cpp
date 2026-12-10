#include "CameraActionStack.h"

#include "Actions/ActionCameraDefaultMovement.h"

void UCameraActionStack::InitializeBaseActions()
{
    Super::InitializeBaseActions();
	
    PushAction(UActionCameraDefaultMovement::StaticClass());
}
