#include "ActionStack/AnimModelActionStack/ArmActionStack.h"

#include "ArmActions/ActionArmMovingMovement.h"
#include "ProcedualAnimation/MoveArm.h"
#include "ProcedualAnimation/MovingModel.h"

void UArmActionStack::UpdateActions(float DeltaTime)
{
	UActionStack::UpdateActions(DeltaTime);
	
	check(IsValid(ArmToHandle));
	
	ArmToHandle->UpdateIK(DeltaTime);
}

void UArmActionStack::InitializeBaseActions()
{
	UActionStack::InitializeBaseActions();
	
	const UMovingModel* MovingModel = UMovingModel::GetMovingModel(GetOuter());
	
	if (!IsValid(MovingModel))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::InitializeBaseActions() - Could not find MovingModel"), *GetName());

		return;
	}
	
	AActor* Owner = MovingModel->GetOwner();
	
	if (!IsValid(Owner))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::InitializeBaseActions() - Could not find Owner"), *GetName());
		
		return;
	}
	
	ArmToHandle = NewObject<UMoveArm>(
		Owner, 
		NAME_None, 
		RF_Transactional);
	
	ArmToHandle->SetJoints(MovingModel->GetJoints(this));
	ArmToHandle->SetLimbs(MovingModel->GetLimbs(this));
		
	PushAction(UActionArmMovingMovement::StaticClass());
	
	if (UActionArmMovingMovement* MovementAction = GetAction<UActionArmMovingMovement>())
	{
		MovementAction->SetMoveArm(ArmToHandle);
	}
}