#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GlobalStructs/ActionDependency.h"
#include "ActionStack.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(ActionStackLogCategory, Log, All);

struct FActionDependency;

/// <summary>
/// Action UObject, this will exist behind the scenes of the game.
/// This handles all global logic an Action should do.
/// </summary>
UCLASS(Abstract)
class SIDEPROJECT_API UAction : public UObject
{
	GENERATED_BODY()

public:
	//Creates the Action type with its dependencies
	static UAction* CreateAction(UObject* Outer, 
		const TSubclassOf<UAction> ActionClass,
		TInstancedStruct<FActionDependency>& Dependency)
	{
		if (!IsValid(ActionClass))
		{
			return nullptr;
		}
		
		UAction* ConstructedAction = NewObject<UAction>(Outer, ActionClass, NAME_None, RF_Transactional);
		
		ConstructedAction->Init(Dependency);
		
		return ConstructedAction;
	}
	
	//Gets called once after the action has been pushed onto a stack.
	virtual void OnBegin(bool bFirstTime) {} 
	
	//Gets called on update if action is on top of the stack.
	virtual void OnUpdate(float DeltaTime) {}
	
	//Gets called once before the action is about to be removed from the stack.
	virtual void OnEnd() {}
	
	//Check if current action is finished and should be removed from the stack.
	virtual bool IsDone() const { return true; }
	
	//Check if the current action is allowed to be pushed onto a stack
	virtual bool CanBeAdded() const { return true; }
	
protected:
	//The dependency struct that will hold all variable needed for this action.
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency);

	//FIELDS
protected:
	//Array of actions that this action needs to be on a stack before getting pushed onto stack
	//This is used in CanBeAdded()
	UPROPERTY()
	TArray<TSubclassOf<UAction>> ActionsNeeded;
	
	//Array of actions that block this action from getting pushed onto stack
	//This is used in CanBeAdded()
	UPROPERTY()
	TArray<TSubclassOf<UAction>> ActionBlockers;
};

/// <summary>
/// Action Stack UObject, this will exist behind the scenes of the game.
/// This handles all the calls the Action should do.
/// </summary>
UCLASS(Abstract)
class SIDEPROJECT_API UActionStack : public UObject
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//Creates the ActionStack type with its dependencies
	static UActionStack* CreateActionStack(UObject* Outer, 
		const TSubclassOf<UActionStack> ActionStackClass,
		const TArray<TInstancedStruct<FActionDependency>>& Dependencies)
	{
		if (!IsValid(ActionStackClass))
		{
			return nullptr;
		}
		
		UActionStack* ConstructedActionStack = NewObject<UActionStack>(Outer, 
			ActionStackClass, 
			NAME_None, 
			RF_Transactional);
		
		ConstructedActionStack->Init(Dependencies);
		
		return ConstructedActionStack;
	}
	
	//Push an action onto the top of the ActionStack
	virtual void PushAction(const TSubclassOf<UAction>& InActionClass);
	
	//Update the top action in the ActionStack
	virtual void UpdateActions(float DeltaTime);
	
	//Initialize the base action of this ActionStack.
	//Note that this is called after a single tick.
	virtual void InitializeBaseActions() {}

protected:
	//Pop an action from the top of the ActionStack
	virtual void PopAction(UAction& Action);
	
	//Does the ActionStack contain the inserted action class?
	virtual bool Contains(const TSubclassOf<UAction>& InActionClass) const;
	
	//Is the ActionStack empty?
	FORCEINLINE virtual bool IsEmpty() const;
	
	//Get an action inside this ActionStack.
	template<typename T>
	T* GetAction() const;
		
	//Init the variables needed for this ActionStack.
	virtual void Init(const TArray<TInstancedStruct<FActionDependency>>& Dependencies)
	{
		ActionDependencies = Dependencies;	
	}
	
	//FIELDS:
private:
	//A Stack of actions, ticks only the top Action.
	UPROPERTY(Transient) 
	TArray<TObjectPtr<UAction>> ActionStack;
	
	//The dependencies that this ActionStack will use for Actions.
	UPROPERTY(Transient)
	TArray<TInstancedStruct<FActionDependency>> ActionDependencies;
};