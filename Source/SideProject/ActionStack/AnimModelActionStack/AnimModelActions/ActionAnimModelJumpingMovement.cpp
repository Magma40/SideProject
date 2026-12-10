#include "ActionStack/AnimModelActionStack/AnimModelActions/ActionAnimModelJumpingMovement.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Player/BaseInteractableCharacter.h"

void UActionAnimModelJumpingMovement::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (ABaseInteractableCharacter* FoundCharacter = Cast<ABaseInteractableCharacter>(DependencyOBJ))
		{
			OwnerCharacter = FoundCharacter;
		}	
	}
}

bool UActionAnimModelJumpingMovement::IsDone() const
{
	check(IsValid(OwnerCharacter));
	check(IsValid(OwnerCharacter->GetMovementComponent()));
	
	return !OwnerCharacter->GetMovementComponent()->IsFalling();
}