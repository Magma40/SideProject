#include "ActionStack/AnimModelActionStack/LegActionStack.h"

#include "LegActions/ActionLegMovingMovement.h"
#include "ProcedualAnimation/MoveLeg.h"
#include "ProcedualAnimation/MovingModel.h"

void ULegActionStack::Init(const TArray<TInstancedStruct<FActionDependency>>& Dependencies)
{
	Super::Init(Dependencies);

	const USceneComponent* Outer = Cast<USceneComponent>(GetOuter());
	
	if (!IsValid(Outer))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::Init() - Could not find Outer"), *GetName());
		
		return;
	}

	const AActor* Owner = Outer->GetOwner();
	
	if (!IsValid(Owner))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::Init() - Could not find Owner"), *GetName());
		
		return;
	}
	
	UMovingModel* MovingModel = UMovingModel::GetMovingModel(Owner);
	
	Joints = MovingModel->GetJoints(this);
	Limbs = MovingModel->GetLimbs(this);
}

void ULegActionStack::InitializeBaseActions()
{
	Super::InitializeBaseActions();
	
	USceneComponent* Outer = Cast<USceneComponent>(GetOuter());
	
	if (!IsValid(Outer))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::InitializeBaseActions() - Could not find Outer"), *GetName())
		
		return;
	}
	
	AActor* Owner = Outer->GetOwner();
	
	if (!IsValid(Owner))
	{
		UE_LOG(ActionStackLogCategory, Error, TEXT("%s::InitializeBaseActions() - Could not find Owner"), *GetName())
		
		return;
	}
	
	UMoveLeg* Leg = NewObject<UMoveLeg>(
		Owner, 
		NAME_None, 
		RF_Transactional);

	Owner->AddInstanceComponent(Leg);
	Leg->SetupAttachment(Outer);
	
	Leg->RegisterComponent();
	
	TArray<USceneComponent*> SceneLimbs;
	for (UJoint* sc : Joints)
	{
		SceneLimbs.Add(Cast<USceneComponent>(sc));
	}
	
	Leg->SetLegs(SceneLimbs);
	
	PushAction(UActionLegMovingMovement::StaticClass());
}
