#include "ActionTryToInteractWithWorld.h"
#include "Player/BaseInteractableCharacter.h"

void UActionTryToInteractWithWorld::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (ABaseInteractableCharacter* FoundChar = Cast<ABaseInteractableCharacter>(DependencyOBJ))
		{
			CompanionCharacter = FoundChar;
		}
	}
}

void UActionTryToInteractWithWorld::OnBegin(const bool bFirstTime)
{
	Super::OnBegin(bFirstTime);
	
	check(IsValid(CompanionCharacter));
	
	CompanionCharacter->TryToInteractWithWorld();
	
	TriedToInteractWithWorld = true;
}

bool UActionTryToInteractWithWorld::IsDone() const
{
	return TriedToInteractWithWorld;
}