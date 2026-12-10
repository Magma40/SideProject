#include "ActionStacksSubsystem.h"
#include "ActionStack/ActionStack.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ActionStacksSubsystem)

DEFINE_LOG_CATEGORY(ActionStackSubsystemLogCategory);

bool UActionStacksSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		if (World->WorldType == EWorldType::EditorPreview || World->WorldType == EWorldType::Inactive)
		{
			return false;
		}
	}
	
	return true;
}

void UActionStacksSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UActionStacksSubsystem::Deinitialize()
{
	bShouldTick = false;
	
	Super::Deinitialize();
}

TStatId UActionStacksSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UActionStacksSubsystem, STATGROUP_Tickables);
}

bool UActionStacksSubsystem::IsTickable() const
{
	return bShouldTick;
}

void UActionStacksSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	for (const TPair<TObjectPtr<UObject>, TObjectPtr<UActionStack>>& ActionStack : ActionStacks)
	{
		if (IsValid(ActionStack.Value))
		{
			ActionStack.Value->UpdateActions(DeltaTime);
		}	
	}
}

void UActionStacksSubsystem::PushNewAction(TSubclassOf<UObject>& InOuterOfActionStack, 
	TSubclassOf<UActionStack>& InActionStackType, 
	TSubclassOf<UAction>& InActionType)
{
	if (!IsValid(InOuterOfActionStack) ||
		!IsValid(InActionStackType) ||
		!IsValid(InActionType))
	{
		UE_LOG(ActionStackSubsystemLogCategory, Error, 
			TEXT("%s::PushNewAction() - Failed to push new action \n")
			TEXT("InOuterOfActionStack - %s \n")
			TEXT("InActionStackType - %s \n")
			TEXT("InActionType - %s \n"),
			
			*GetName(),
			IsValid(InOuterOfActionStack) ? TEXT("true") : TEXT("false"),
			IsValid(InActionStackType) ? TEXT("true") : TEXT("false"),
			IsValid(InActionType) ? TEXT("true") : TEXT("false")
			);
		
		return;
	}
	
	for (const TPair<TObjectPtr<UObject>, TObjectPtr<UActionStack>>& ActionStack : ActionStacks)
	{
		const UClass* OuterClass = Cast<UClass>(ActionStack.Key);
		const UClass* ActionStackClass =  Cast<UClass>(ActionStack.Value);
		
		if (!IsValid(OuterClass) || 
			!IsValid(ActionStackClass))
		{
			UE_LOG(ActionStackSubsystemLogCategory, Error, 
				TEXT("%s::PushNewAction() - Could not cast to correct class \n")
				TEXT("OuterClass - %s \n")
				TEXT("ActionStackClass - %s \n"),
					
				*GetName(),
				IsValid(OuterClass) ? TEXT("true") : TEXT("false"),
				IsValid(ActionStackClass) ? TEXT("true") : TEXT("false")
				);
		
			return;
		}
		
		if (OuterClass->IsChildOf(InOuterOfActionStack) && 
			ActionStackClass->IsChildOf(InActionType))
		{
			ActionStack.Value->PushAction(InActionType);
		}
	}
}

UActionStack* UActionStacksSubsystem::PushNewActionStack(UObject* InOuterOfActionStack, 
	const TSubclassOf<UActionStack>& ActionStackClass,
	const TArray<TInstancedStruct<FActionDependency>>& Dependencies)
{
	if (!IsValid(InOuterOfActionStack) ||
		!IsValid(ActionStackClass))
	{
		UE_LOG(ActionStackSubsystemLogCategory, Error, 
			TEXT("%s::PushNewActionStack() - Failed to push new action stack \n")
			TEXT("InOuterOfActionStack - %s \n")
			TEXT("ActionStackClass - %s \n"),
			
			*GetName(),
			IsValid(InOuterOfActionStack) ? TEXT("true") : TEXT("false"),
			IsValid(ActionStackClass) ? TEXT("true") : TEXT("false")
			);
		
		return nullptr;
	}
	
	if (UActionStack* ConstructedActionStack = UActionStack::CreateActionStack(InOuterOfActionStack, 
		ActionStackClass, 
		Dependencies))
	{
		ActionStacks.Add(InOuterOfActionStack, ConstructedActionStack);
		
		bShouldTick = true;
		
		return ConstructedActionStack;
	}
	
	return nullptr;
}