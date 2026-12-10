#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "LegActionStack.generated.h"

class ULimb;
class UJoint;

UCLASS()
class SIDEPROJECT_API ULegActionStack : public UActionStack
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
