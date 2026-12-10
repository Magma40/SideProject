#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ActionStacksSubsystem.generated.h"

class UActionStack;
class UAction;
struct FActionDependency;

DECLARE_LOG_CATEGORY_EXTERN(ActionStackSubsystemLogCategory, Log, All);

UCLASS()
class SIDEPROJECT_API UActionStacksSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//~ Begin UTickableWorldSubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	virtual void Deinitialize() override;
	
	virtual TStatId GetStatId() const override;
	
	virtual bool IsTickable() const override;
	
	virtual void Tick(float DeltaTime) override;
	//~ End UTickableWorldSubsystem interface
	
	virtual void PushNewAction(TSubclassOf<UObject>& InOuterOfActionStack, 
	TSubclassOf<UActionStack>& InActionStackType, 
	TSubclassOf<UAction>& InActionType);
	
	virtual UActionStack* PushNewActionStack(UObject* InOuterOfActionStack, 
		const TSubclassOf<UActionStack>& ActionStackClass,
		const TArray<TInstancedStruct<FActionDependency>>& Dependencies);
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TMap<TObjectPtr<UObject>, TObjectPtr<UActionStack>> ActionStacks;
	
	bool bShouldTick = false;
};