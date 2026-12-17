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
	virtual void OnUpdate(float DeltaTime) override;
	
	virtual bool IsDone() const override { 	return false; }
	
	bool ShouldHoldUpHands() const;
	
	//TODO: Remove this
	void SetMoveArm(UMoveArm* InArm)
	{
		MoveArmRef = InArm;
	}
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<UMoveArm> MoveArmRef = nullptr;
};
