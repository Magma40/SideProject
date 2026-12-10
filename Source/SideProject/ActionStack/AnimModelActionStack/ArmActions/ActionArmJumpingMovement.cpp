#include "ActionStack/AnimModelActionStack/ArmActions/ActionArmJumpingMovement.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Player/BaseInteractableCharacter.h"
#include "ProcedualAnimation/MoveArm.h"

void UActionArmJumpingMovement::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (ABaseInteractableCharacter* FoundCharacter = Cast<ABaseInteractableCharacter>(DependencyOBJ))
		{
			OwnerCharacter = FoundCharacter;
		}
		else if (UMoveArm* FoundArm = Cast<UMoveArm>(DependencyOBJ))
		{
			MoveArmRef = FoundArm;
		}
	}
}

bool UActionArmJumpingMovement::IsDone() const
{
	check(IsValid(OwnerCharacter));
	check(IsValid(OwnerCharacter->GetMovementComponent()));
	
	return !OwnerCharacter->GetMovementComponent()->IsFalling();
}