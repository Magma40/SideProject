#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionLegMovingMovement.generated.h"

class UMoveLeg;

UCLASS()
class SIDEPROJECT_API UActionLegMovingMovement : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnUpdate(float DeltaTime) override;
	
	virtual bool IsDone() const override { return false; }
	
	//TODO: Remove this
	void SetMoveLeg(UMoveLeg* InLeg)
	{
		MoveLegRef = InLeg;
	}
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<UMoveLeg> MoveLegRef;
};
