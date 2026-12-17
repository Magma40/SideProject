#include "ActionStack/AnimModelActionStack/ArmActions/ActionArmMovingMovement.h"
#include "Kismet/GameplayStatics.h"
#include "ProcedualAnimation/Joint.h"
#include "ProcedualAnimation/MoveArm.h"

void UActionArmMovingMovement::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (UMoveArm* FoundArm = Cast<UMoveArm>(DependencyOBJ))
		{
			MoveArmRef = FoundArm;
		}
	}
}

void UActionArmMovingMovement::OnUpdate(const float DeltaTime) 
{
	Super::OnUpdate(DeltaTime);
	
	check(IsValid(MoveArmRef));
	
	MoveArmRef->SetToHandTransformLocal(FTransform(
		FRotator(0, 0, 0).Quaternion(),
		FVector(25,0,  -50)));
}

bool UActionArmMovingMovement::ShouldHoldUpHands() const
{
	check(IsValid(MoveArmRef));
	check(!MoveArmRef->GetJoints().IsEmpty())
	
	const FTransform Xform = MoveArmRef->GetJoints()[0]->GetComponentTransform();
	const FVector StartWorld = Xform.GetLocation();
	const FVector EndWorld   = Xform.GetLocation() + MoveArmRef->GetJoints()[0]->GetRightVector() * 150;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(MoveArmRef->GetJoints()[0]->GetOwner()->GetParentActor());
	Params.AddIgnoredActor(MoveArmRef->GetJoints()[0]->GetOwner());
	TArray<AActor*> ActorsAround;
	
	UGameplayStatics::GetAllActorsWithTag (GetWorld(), "HandHeldItem", ActorsAround);
	
	for (const AActor* Actor : ActorsAround)
	{
		Params.AddIgnoredActor(Actor);
	}
	
	if (GetWorld()->LineTraceSingleByChannel(Hit, StartWorld, EndWorld, ECC_Visibility, Params))
	{
		const FVector LocalPoint = Xform.InverseTransformPosition(Hit.ImpactPoint);
		
		MoveArmRef->SetToHandTransformLocal(FTransform(
		FQuat::FindBetweenNormals(Xform.InverseTransformVector(FVector::UpVector), Xform.InverseTransformVector(Hit.ImpactNormal).GetSafeNormal()),
		LocalPoint));
		
		return true;
	}
	
	return false;
}