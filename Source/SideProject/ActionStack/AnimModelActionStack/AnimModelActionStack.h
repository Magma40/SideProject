#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "AnimModelActionStack.generated.h"

UCLASS()
class SIDEPROJECT_API UAnimModelActionStack : public UActionStack
{
	GENERATED_BODY()
	
protected:
	virtual void InitializeBaseActions() override;
};
