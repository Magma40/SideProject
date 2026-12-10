#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionTryToInteractWithWorld.generated.h"

class ABaseInteractableCharacter;

UCLASS()
class SIDEPROJECT_API UActionTryToInteractWithWorld : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnBegin(bool bFirstTime) override;
	
	virtual bool IsDone() const override;
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<ABaseInteractableCharacter> CompanionCharacter = nullptr;
	
	bool TriedToInteractWithWorld = false;
};
