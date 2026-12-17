#include "ActionStack/AnimModelActionStack/LegActionStack.h"

#include "LegActions/ActionLegMovingMovement.h"
#include "ProcedualAnimation/MoveLeg.h"
#include "ProcedualAnimation/MovingModel.h"

void ULegActionStack::UpdateActions(float DeltaTime)
{
	UActionStack::UpdateActions(DeltaTime);
	
	check(IsValid(LegToHandle));
	
	LegToHandle->UpdateIK(DeltaTime);
}

void ULegActionStack::Init(const TArray<TInstancedStruct<FActionDependency>>& Dependencies)
{
	Super::Init(Dependencies);
	
	const USceneComponent* Outer = Cast<USceneComponent>(GetOuter());
	
	if (!IsValid(Outer))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::Init() - Could not find Outer"), *GetName());
		
		return;
	}
	
	AActor* Owner = Outer->GetOwner();
	
	if (!IsValid(Owner))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::Init() - Could not find Owner"), *GetName());
		
		return;
	}
	
	LegToHandle = NewObject<UMoveLeg>(
		Owner, 
		NAME_None, 
		RF_Transactional);
}

void ULegActionStack::InitializeBaseActions()
{
	UActionStack::InitializeBaseActions();
	
	check(IsValid(LegToHandle));
	
	const UMovingModel* MovingModel = UMovingModel::GetMovingModel(GetOuter());
	
	if (!IsValid(MovingModel))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::Init() - Could not find MovingModel"), *GetName());

		return;
	}
	
	AActor* Owner = MovingModel->GetOwner();
	
	if (!IsValid(Owner))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::InitializeBaseActions() - Could not find Owner"), *GetName());
		
		return;
	}
	
	LegToHandle->SetJoints(MovingModel->GetJoints(this));
	LegToHandle->SetLimbs(MovingModel->GetLimbs(this));
	
	TArray<TObjectPtr<UMoveLeg>> FoundOtherLegs;
	
	for (const FProceduralBodyPart& BodyPart : MovingModel->GetBodyParts())
	{
		if (ULegActionStack* LegActionStack = Cast<ULegActionStack>(BodyPart.GetActionStack()))
		{
			if (LegActionStack != this)
			{
				FoundOtherLegs.Add(LegActionStack->GetLegToHandle());
			}
		}
	}
	
	LegToHandle->SetOtherLegs(FoundOtherLegs);
	
	PushAction(UActionLegMovingMovement::StaticClass());
	
	if (UActionLegMovingMovement* MovementAction = GetAction<UActionLegMovingMovement>())
	{
		MovementAction->SetMoveLeg(LegToHandle);
	}
}