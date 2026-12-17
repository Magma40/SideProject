#include "ActionStack/ActionStack.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/GenericCalls.h"

DEFINE_LOG_CATEGORY(ActionStackLogCategory);

void UAction::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	const UWorld* World = GetWorld();
	
	if (!World || !Dependency.IsValid())
	{
		return;
	}
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (const TSubclassOf<UObject>& DependencyClass : Dependency.Get().ActionClassDependencies)
	{
		UClass* ResolvedClass = DependencyClass.Get();
		
		if (!ResolvedClass)
		{
			continue;
		}

		if (ResolvedClass->IsChildOf(AActor::StaticClass()))
		{
			if (AActor* FoundActor = UGameplayStatics::GetActorOfClass(World, ResolvedClass))
			{
				MutableDependency.ActionDependencies.AddUnique(FoundActor);
				continue;
			}
		}
		else if (ResolvedClass->IsChildOf(USubsystem::StaticClass()))
		{
			if (USubsystem* FoundSubsystem = GenericCalls::GetSubsystem(ResolvedClass, this))
			{
				MutableDependency.ActionDependencies.AddUnique(FoundSubsystem);
				continue;
			}
		}
		
		//Wtf, this is awful
		AActor* FoundOwner = nullptr;
		UObject* LastBestOuter = this;
	
		auto GetOuterLambda = [](UObject* InLastOuter) -> UObject*
		{
			if (!InLastOuter)
			{
				return InLastOuter;
			}
		
			return InLastOuter->GetOuter();
		};
	
		UObject* LastBestOuterInst = GetOuterLambda(LastBestOuter);
		
		while (LastBestOuterInst)
		{
			LastBestOuter = LastBestOuterInst;
			LastBestOuterInst = GetOuterLambda(LastBestOuter);
			
			if (USceneComponent* Comp = Cast<USceneComponent>(LastBestOuter))
			{
				if (AActor* Owner = Comp->GetOwner())
				{
					FoundOwner = Owner;
					break;
				}
			}
		}
	
		if (!IsValid(FoundOwner))
		{
			UE_LOG(ActionStackLogCategory, Error, TEXT("%s::Init() - Could not get the FoundOwner of this class"), *GetName());
		
			continue;
		}
		
		TArray<USceneComponent*> FoundChildComps;
	
		FoundOwner->GetComponents<USceneComponent>(FoundChildComps, true);
	
		for (USceneComponent* ChildComp : FoundChildComps)
		{
			if (!IsValid(ChildComp))
			{
				continue;
			}
		
			if (ChildComp->GetClass() == ResolvedClass)
			{
				MutableDependency.ActionDependencies.AddUnique(ChildComp);
			}
		}
	}
}

void UActionStack::PushAction(const TSubclassOf<UAction>& InActionClass)
{
	const UClass* ActionClass = InActionClass.Get();
	
	//No need to add the action if it's already on the stack
	if (Contains(InActionClass) ||
		ActionClass->HasAnyClassFlags(CLASS_Abstract))
	{
		const FString FailureReason = IsValid(ActionClass) 
		? FString::Printf(TEXT("Action (%s) is already on the stack"), *ActionClass->GetName()) 
		: TEXT("Action was not valid");
		
		UE_LOG(ActionStackLogCategory, Warning, TEXT("%s::PushAction() - Failed To Push Action: \n%s"), *GetName(), *FailureReason);
		
		return;
	}

	for (TInstancedStruct<FActionDependency>& Dependency : ActionDependencies)
	{
		if (Dependency.Get().ActionVariant.Get() != ActionClass)
		{
			continue;
		}
		
		UAction* Action = UAction::CreateAction(this, InActionClass, Dependency);
	
		//Call OnBegin on the action before adding it 
		Action->OnBegin(true);
	
		//Insert action to the top of the stack
		ActionStack.Push(Action);
	}
}

void UActionStack::UpdateActions(const float DeltaTime)
{
	//If stack is empty, no need to update any actions.
	if (IsEmpty())
	{
		return;
	}
	
	//Only update the top action.
	//If action is finished, remove it from the stack.
	if (IsValid(ActionStack.Last()) && 
		!ActionStack.Last()->IsDone())
	{
		ActionStack.Last()->OnUpdate(DeltaTime);
	}
	else
	{
		PopAction(*ActionStack.Last());
	}
}

void UActionStack::PopAction(UAction& Action)
{
	//No need to remove an action if it's not on the stack
	if (!Contains(Action.GetClass()))
	{
		const FString FailureReason = IsValid(Action.GetClass()) 
		? FString::Printf(TEXT("Action (%s) was not on the stack"), *Action.GetClass()->GetName()) 
		: TEXT("Action was not valid");
		
		UE_LOG(ActionStackLogCategory, Warning, TEXT("%s::PopAction() - Failed To Push Action: \n%s"), *GetName(), *FailureReason);
		
		return;
	}
	
	//Call OnEnd on the action before removing it
	Action.OnEnd();
	
	//Remove action from the stack
	ActionStack.Pop();
}

bool UActionStack::IsEmpty() const
{
	return ActionStack.Num() == 0;
}

template<typename T>
T* UActionStack::GetAction() const
{
	static_assert(TIsDerivedFrom<T, UAction>::IsDerived, "T must derive from UAction");
	
	for (UAction* Action : ActionStack)
	{
		if (T* ActionClass = Cast<T>(Action))
		{
			return ActionClass;
		}
	}
	
	UE_LOG(ActionStackLogCategory, Error, TEXT("%s::GetAction() - Failed To Get Action"), 
		*GetName());
	
	return nullptr;
}

bool UActionStack::Contains(const TSubclassOf<UAction>& InActionClass) const
{
	if (!IsValid(InActionClass))
	{
		return false;
	}

	//Do an iterator,
	//We use ContainsByPredicate since the stack can only contain a single action of each class.
	return ActionStack.ContainsByPredicate(
		[InActionClass](const TObjectPtr<UAction>& ExistingAction)
	{
		return IsValid(ExistingAction) && ExistingAction->IsA(InActionClass);
	});
}
