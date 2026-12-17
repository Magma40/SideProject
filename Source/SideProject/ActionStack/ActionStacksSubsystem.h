#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ActionStacksSubsystem.generated.h"

class UActionStack;
class UAction;
struct FActionDependency;

DECLARE_LOG_CATEGORY_EXTERN(ActionStackSubsystemLogCategory, Log, All);

/// <summary>
/// Action Stack Subsystem UTickableWorldSubsystem, this will exist behind the scenes of the game.
/// This ticks all the UActionStack's being used inside scene.
/// </summary>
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
	
	//Push a new action onto every ActionStack variant.
	virtual void PushNewAction(TSubclassOf<UActionStack>& InActionStackType, 
	TSubclassOf<UAction>& InActionType);
	
	//Push a new ActionStack and start ticking it.
	virtual UActionStack* PushNewActionStack(UObject* InOuterOfActionStack, 
		const TSubclassOf<UActionStack>& ActionStackClass,
		const TArray<TInstancedStruct<FActionDependency>>& Dependencies);
	
	//FIELDS:
private:
	//The ActionStacks that are being ticked.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UActionStack>> ActionStacks;
	
	//ActionStacks that were just pushed, needs to have a single validity check before being able to get ticked safety.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UActionStack>> FirstTimeActionStacks;
	
	//Should this subsystem tick?
	bool bShouldTick = false;
};