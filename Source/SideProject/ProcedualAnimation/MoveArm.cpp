#include "ProcedualAnimation/MoveArm.h"
#include "Joint.h"
#include "Limb.h"

void UMoveArm::SetJoints(const TArray<TObjectPtr<UJoint>>& InJoints)
{
	Joints = InJoints;
	SegmentLengths.Reset();
	RestDirections.Reset();
	Points.Reset();
	TotalLength = 0.0f;
	
	const int32 N = Joints.Num();
	
	if (N < 2 
		|| !IsValid(Joints[0].Get()))
	{
		return;
	}
	
	const FTransform RootFrame = Joints[0]->GetComponentTransform();
	
	for (int32 I = 1; I < N; ++I)
	{
		const UJoint* Parent = Joints[I - 1].Get();
		const UJoint* Child = Joints[I].Get();
		
		//Return if arm is incomplete from beginning.
		//TODO: Make body part log category.
		if (!IsValid(Child)
			|| Child->GetAttachParent() != Parent)
		{
			return;
		}
		
		const FVector A = RootFrame.InverseTransformPosition(
			Parent->GetComponentLocation());
		
		const FVector B = RootFrame.InverseTransformPosition(
			Child->GetComponentLocation());
		
		const FVector Delta = B - A;
		const float Length = Delta.Size();
		
		if (Length <= KINDA_SMALL_NUMBER)
		{
			return;
		}
		
		SegmentLengths.Add(Length);
		RestDirections.Add(Delta / Length);
		TotalLength += Length;
	}
	
	//Only mark the chain ready once the entire chain is valid.
	Points.SetNum(N);
}

void UMoveArm::UpdateIK(float DeltaTime)
{
	const int32 N = Joints.Num();
	
	if (!bHasHandTarget 
		|| N < 2 
		|| Points.Num() != N)
	{
		return;
	}
	
	//If something has been cut off, return early.
	for (const TObjectPtr<UJoint>& Joint : Joints)
	{
		if (!IsValid(Joint.Get()))
		{
			return;
		}
	}
	
	const FTransform RootFrame = Joints[0]->GetComponentTransform();
	const FVector Target = TargetPoseLocal.GetLocation();
	
	for (int32 I = 0; I < N; ++I)
	{
		Points[I] = RootFrame.InverseTransformPosition(
			Joints[I]->GetComponentLocation());
	}
	
	const FVector Root = Points[0];
	const FVector RootToTarget = Target - Root;
	
	//Lambda for checking if inserted Vector V's direction is valid or not.
	//Use this for stopping Ik solution from doing impossible calculations.
	auto UnitOr = [](const FVector& V, const FVector& FallBack) -> FVector
	{
		return V.IsNearlyZero() 
		? FallBack
		: V.GetSafeNormal();
	};
	
	//If the desired hand location reaches over total arm length.
	//Do fall back (Clamp the arm, it applied to e.g. jumping).
	if (RootToTarget.SizeSquared() >= FMath::Square(TotalLength))
	{
		const FVector Dir = UnitOr(RootToTarget, RestDirections[0]);
		
		for (int32 I = 0; I < N - 1; ++I)
		{
			Points[I + 1] = Points[I] + Dir * SegmentLengths[I];
		}
	}
	else //If the distance between hand and new hand location is enough distance. 
	{
		if (N > 2
			&& !RootToTarget.IsNearlyZero()) 
		{
			const FVector Axis = RootToTarget.GetSafeNormal();
			bool BCollinear = true;
			
			//Check if any of the joints are at exact same location,
			//if so, we will reset the locations of the joints later.
			for (int32 I = 1; I < N; ++I)
			{
				if (FVector::VectorPlaneProject(Points[I] - Root, Axis)
					.SizeSquared() > FMath::Square(0.01f))
				{
					BCollinear = false;
					break;
				}
			}
			
			//Force apply a small distance between joints to make sure IK solution will compute.
			if (BCollinear)
			{
				//Check which side this arm is currently on, left or right?
				FVector Side = FVector::VectorPlaneProject(
					-FVector::RightVector, Axis).GetSafeNormal();
				
				//Fallback.
				if (Side.IsNearlyZero())
				{
					Side = FVector::VectorPlaneProject(
						FVector::UpVector, Axis).GetSafeNormal();
				}
				
				//Force apply the new locations.
				for (int32 I = 1; I < N - 1; ++I)
				{
					const float T = float(I) / float(N - 1);
					
					Points[I] += Side * (0.02f * TotalLength * FMath::Sin(PI * T)); 
				}
			}
		}
	}
	
	//Compute IK solution.
	for (int32 Iter = 0; Iter < MaxIKIterations; ++Iter)
	{
		//Hand -> Shoulder: Pull the tip to its goal.
		Points.Last() = Target;
		
		for (int32 I = N - 2; I >= 0; --I)
		{
			const FVector Dir = UnitOr(
				Points[I] - Points[I + 1],
				-RestDirections[I]);
			
			Points[I] = Points[I + 1] + Dir * SegmentLengths[I];
		}
		
		//Shoulder -> Hand: Restore the anchor and segment lengths.
		Points[0] = Root;
		
		for (int32 I = 0; I < N - 1; ++I)
		{
			const FVector Dir = UnitOr(
				Points[I + 1] - Points[I],
				 RestDirections[I]);
			
			Points[I + 1] = Points[I] + Dir * SegmentLengths[I];
		}
		
		//If IK Solution still does not validate, break, continuing will cause crash.
		//We will wait for next tick to make accurate IK computing.
		if (FVector::DistSquared(Points.Last(), Target)
			<= FMath::Square(IKTolerance))
		{
			break;
		}
	}
	
	//Solve first, then write parent -> child.
	//Moving a parent also moves its children, so we don't read back intermediate positions.
	for (int32 I = 1; I < N; ++I)
	{
		Joints[I]->SetWorldLocation(
			RootFrame.TransformPosition(Points[I]));
	}
	
	Joints.Last()->SetWorldRotation(
		RootFrame.TransformRotation(
			TargetPoseLocal.GetRotation()));
	
	//After joints have been set, 
	//calculate the locations of the limbs.
	for (const TObjectPtr<ULimb>& Entry : Limbs)
	{
		ULimb* Limb = Entry.Get();
        
		if (!IsValid(Limb))
		{
			continue;
		}
        
		UJoint* Parent = Cast<UJoint>(Limb->GetAttachParent());
        
		if (!IsValid(Parent))
		{
			continue;
		}
        
		const int32 HandIndex = Joints.Num() - 1;
		const int32 Index = Joints.Find(Parent);
		
		if (Index < 0
			|| Index >= HandIndex)
		{
			continue;
		}
        
		const FVector A = RootFrame.TransformPosition(Points[Index]);
		const FVector B = RootFrame.TransformPosition(Points[Index + 1]);
		const FVector Segment = B - A;
        
		if (!Segment.IsNearlyZero())
		{
			Limb->SetWorldLocationAndRotation(
				(A + B) * 0.5,
				FRotationMatrix::MakeFromZ(Segment).ToQuat());
		}
	}
}