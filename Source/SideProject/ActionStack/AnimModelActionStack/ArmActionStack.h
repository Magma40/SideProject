#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ArmActionStack.generated.h"

class UJoint;
class ULimb;

UCLASS()
class SIDEPROJECT_API UArmActionStack : public UActionStack
{
	GENERATED_BODY()
	
public:
	void SetLimbs(const TArray<ULimb*>& InLimbs)
	{
		Limbs = InLimbs;
	}
	
	void SetJoints(const TArray<UJoint*>& InJoints)
	{
		Joints = InJoints;
	}
	
protected:
	virtual void Init(const TArray<TInstancedStruct<FActionDependency>>& Dependencies) override;
	
	virtual void InitializeBaseActions() override;
	
private:
	UPROPERTY()
	TArray<TObjectPtr<ULimb>> Limbs;
	
	UPROPERTY()
	TArray<TObjectPtr<UJoint>> Joints;
};