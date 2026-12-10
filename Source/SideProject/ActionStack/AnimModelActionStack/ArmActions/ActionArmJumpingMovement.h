#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionArmJumpingMovement.generated.h"

class ABaseInteractableCharacter;
class UMoveArm;

UCLASS()
class SIDEPROJECT_API UActionArmJumpingMovement : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual bool IsDone() const override;
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<ABaseInteractableCharacter> OwnerCharacter = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UMoveArm> MoveArmRef = nullptr;
};
