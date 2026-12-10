#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionArmToHolster.generated.h"

class UAnimationCurveSubsystem;
class UMoveArm;
class ABaseInteractableCharacter;

UCLASS()
class SIDEPROJECT_API UActionArmToHolster : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnBegin(bool bFirstTime) override;
	
	virtual void OnUpdate(float DeltaTime) override;
	
	virtual void OnEnd() override;
	
	virtual bool IsDone() const override;
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;

	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<ABaseInteractableCharacter> OwnerCharacter = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UMoveArm> MoveArmRef = nullptr;
	
	//TODO: Declare this as class
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> BackHolsterRef = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UAnimationCurveSubsystem> AnimSubsystem = nullptr;
	
	float PlayRate = 1.0f;
	
	UPROPERTY(Transient)
	TArray<FTransform> AnimTransforms;
	
	float ElapsedTime = 0.0f;
};
