#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "LegActionStack.generated.h"

class UMoveLeg;
class ULimb;
class UJoint;

UCLASS()
class SIDEPROJECT_API ULegActionStack : public UActionStack
{
	GENERATED_BODY()
	
public:
	virtual void UpdateActions(float DeltaTime) override;
	
	virtual void InitializeBaseActions() override;
	
	//~ Begin Getters & Setters
	FORCEINLINE const TObjectPtr<UMoveLeg>& GetLegToHandle() const
	{
		return LegToHandle;
	}
	//~ End Getters & Setters
	
protected:
	virtual void Init(const TArray<TInstancedStruct<FActionDependency>>& Dependencies) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMoveLeg> LegToHandle;
};
