#include "ActionStack/AnimModelActionStack/LegActions/ActionLegMovingMovement.h"

#include "ProcedualAnimation/Joint.h"
#include "ProcedualAnimation/MoveLeg.h"

void UActionLegMovingMovement::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (UMoveLeg* FoundLeg = Cast<UMoveLeg>(DependencyOBJ))
		{
			MoveLegRef = FoundLeg;
		}
	}
}

void UActionLegMovingMovement::OnUpdate(const float DeltaTime) 
{
	Super::OnUpdate(DeltaTime);
	
	check(IsValid(MoveLegRef));
	
	if (MoveLegRef->ShouldStep())
	{
		MoveLegRef->StartStep();
	}
}