#pragma once

#include "CoreMinimal.h"
#include "ActionDependency.generated.h"

class UAction;

USTRUCT(BlueprintType)
struct FActionDependency
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<UAction> ActionVariant = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TSubclassOf<UObject>> ActionClassDependencies;
	
	UPROPERTY()
	TArray<TObjectPtr<UObject>> ActionDependencies;
};

USTRUCT(BlueprintType)
struct FActionInterpolationDependency : public FActionDependency 
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ActionPlayRate = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FTransform> ActionTransforms;
};

USTRUCT(BlueprintType)
struct FActionInteractionDependency : public FActionDependency 
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<UObject> ObjectToInteractWith = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MinDistanceBeforeGivingUp = 0.0f;
};
