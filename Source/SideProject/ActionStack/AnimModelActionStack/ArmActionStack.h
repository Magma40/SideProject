#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ArmActionStack.generated.h"

class UMoveArm;

UCLASS()
class SIDEPROJECT_API UArmActionStack : public UActionStack
{
	GENERATED_BODY()
	
public:
	virtual void UpdateActions(float DeltaTime) override;
	
	//~ Begin Getters & Setters
	FORCEINLINE const TObjectPtr<UMoveArm>& GetArmToHandle() const
	{
		return ArmToHandle;
	}
	//~ End Getters & Setters
	
protected:
	virtual void InitializeBaseActions() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMoveArm> ArmToHandle;
};