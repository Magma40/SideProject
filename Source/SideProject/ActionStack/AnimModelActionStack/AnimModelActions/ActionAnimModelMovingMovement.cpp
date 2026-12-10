#include "ActionStack/AnimModelActionStack/AnimModelActions/ActionAnimModelMovingMovement.h"
#include "ProcedualAnimation/MovingModel.h"

void UActionAnimModelMovingMovement::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (UMovingModel* FoundMovingModel = Cast<UMovingModel>(DependencyOBJ))
		{
			MovingModel = FoundMovingModel;
		}		
	}
}

void UActionAnimModelMovingMovement::OnBegin(bool bFirstTime)
{
	Super::OnBegin(bFirstTime);
	
	// //Setup base hip height reference 
	// const FTransform ParentXform = GetComponentTransform();
	//
	// const float HipLocalZ  = ParentXform.InverseTransformPosition(Hips_Ref->GetComponentLocation()).Z;
	// const float FootLocalZ = ParentXform.InverseTransformPosition(Legs[0].End->GetComponentLocation()).Z;
	//
	// BaseHipHeight = HipLocalZ - FootLocalZ;
}

void UActionAnimModelMovingMovement::OnUpdate(const float DeltaTime) 
{
	Super::OnUpdate(DeltaTime);
	
	check(IsValid(MovingModel));
	
	UpdateHips();
}

void UActionAnimModelMovingMovement::UpdateHips()
{
	// if (Legs.Num() == 0 ||
	// 	!IsValid(Hips_Ref))
	// {
	// 	return;
	// }
	//
	// const float HipSway = GetHipSway();
	//
	// //Simulate a constant vertical hip sway
	// const float DesiredHipHeight = BaseHipHeight;
	// const float HipHeight = DesiredHipHeight + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.0f) * 0.5f;
	// const FVector NewHipLocalPos = FVector(0, 0, HipHeight) + HipSway;
	//
	// //Apply New Hip Location
	// Hips_Ref->SetRelativeLocation(NewHipLocalPos);
}

//Get if the legs are stepping, return hip sway, else don't 
float UActionAnimModelMovingMovement::GetHipSway()
{
	// float HipSway = 0.0f;
	//
	// //Leg Logic
	// for (const FLimbChain& Leg : Legs)
	// {
	// 	const UMoveLeg* UpperLeg = Cast<UMoveLeg>(Leg.Upper);
	// 	
	// 	if (!IsValid(UpperLeg))
	// 	{
	// 		continue;
	// 	}
	// 	
	// 	if (UpperLeg->IsStepping())
	// 	{
	// 		const float Lift = UpperLeg->GetLiftAmount();
	// 		const bool IsRight = UpperLeg->GetName().EndsWith(TEXT("_R"));
	// 		
	// 		HipSway = Lift * (IsRight ? 1.f : -1.f);
	// 	}
	// }
	//
	// HipSway = HipSway * 0.1f;
	//
	// return HipSway;
	return 0.0f;
}