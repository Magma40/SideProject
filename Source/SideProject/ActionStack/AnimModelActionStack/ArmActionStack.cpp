#include "ActionStack/AnimModelActionStack/ArmActionStack.h"

#include "ArmActions/ActionArmMovingMovement.h"
#include "ProcedualAnimation/MoveArm.h"
#include "ProcedualAnimation/MovingModel.h"

void UArmActionStack::Init(const TArray<TInstancedStruct<FActionDependency>>& Dependencies)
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

void UArmActionStack::InitializeBaseActions()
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
	
	UMoveArm* Arm = NewObject<UMoveArm>(
		Owner, 
		NAME_None, 
		RF_Transactional);

	Owner->AddInstanceComponent(Arm);
	Arm->SetupAttachment(Outer);
	
	Arm->RegisterComponent();
	
	TArray<USceneComponent*> SceneLimbs;
	for (UJoint* sc : Joints)
	{
		SceneLimbs.Add(Cast<USceneComponent>(sc));
	}
	
	Arm->SetArm(SceneLimbs);
	
	PushAction(UActionArmMovingMovement::StaticClass());
}
