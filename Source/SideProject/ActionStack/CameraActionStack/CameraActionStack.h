#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "CameraActionStack.generated.h"

UCLASS()
class SIDEPROJECT_API UCameraActionStack : public UActionStack
{
	GENERATED_BODY()
	
protected:
	virtual void InitializeBaseActions() override;
};