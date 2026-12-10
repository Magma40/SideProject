#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionArmMovingMovement.generated.h"

class UMoveArm;

UCLASS()
class SIDEPROJECT_API UActionArmMovingMovement : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnBegin(bool bFirstTime) override;
	
	virtual void OnUpdate(float DeltaTime) override;
	
	virtual bool IsDone() const override { 	return false; }
	
	bool ShouldHoldUpHands() const;
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<UMoveArm> MoveArmRef = nullptr;
};
