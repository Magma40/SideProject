#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionAnimModelMovingMovement.generated.h"

class UMovingModel;

UCLASS()
class SIDEPROJECT_API UActionAnimModelMovingMovement : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnBegin(bool bFirstTime) override;
	
	virtual void OnUpdate(float DeltaTime) override;
	
	virtual bool IsDone() const override { return false; }
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
private:
	void UpdateHips();
	
	float GetHipSway();

	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<UMovingModel> MovingModel = nullptr;
	
	float BaseHipHeight = 0.0f;

	UPROPERTY() 
	float HipSwayAmount = 0.1f;
	
	UPROPERTY() 
	float MoveSpeed = 1.0f; 
	
	UPROPERTY() 
	float RotationSpeed = 100.0f;
	
};
