#include "ActionStack/Characters/CompanionActions/ActionPickUpItem.h"
#include "Player/BaseInteractableCharacter.h"

void UActionPickUpItem::Init(TInstancedStruct<FActionDependency>& Dependency)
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

void UActionPickUpItem::OnBegin(const bool bFirstTime)
{
	Super::OnBegin(bFirstTime);
	
	check(IsValid(CompanionCharacter));
	
	CompanionCharacter->TryToPickUpItem();
	
	TriedToPickUpItem = true;
}

bool UActionPickUpItem::IsDone() const
{
	return TriedToPickUpItem;
}