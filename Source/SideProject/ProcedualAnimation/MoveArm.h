#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MoveArm.generated.h"

class ULimb;
class UJoint;

/// <Summary>
/// Move Arm UObject.
/// Class that tracks procedural animation for arms.
/// It uses IK Solution.
/// Does support several movement variants (e.g. idle, moving, jumping).
/// <Summary>
UCLASS()
class SIDEPROJECT_API UMoveArm : public UObject
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//Update the Ik solution (Call this after ArmPoses has been set).
	void UpdateIK(float DeltaTime);
	
	//Force set the hand transform.
	//Current arm animation will follow through to match newly applied hand transform.
	FORCEINLINE void SetToHandTransformLocal(const FTransform& InPose)
	{
		TargetPoseLocal = InPose;
		bHasHandTarget = true;
	}
	
	//Clear the current applied hand transform.
	//Call this before SetToHandTransformLocal();
	FORCEINLINE void ClearHandTarget()
	{
		bHasHandTarget = false;
	}
	
	//~ Begin Getters & Setters
	//Init function.
	//Set the joints of this arm,
	//Initialize the Positions.
	void SetJoints(const TArray<TObjectPtr<UJoint>>& InJoints);
	
	//Init function.
	//Set the Limbs of this arm.
	FORCEINLINE void SetLimbs(const TArray<TObjectPtr<ULimb>>& InLimbs)
	{
		Limbs = InLimbs;
	}
	
	//Get the joints that are applied to this arm
	FORCEINLINE const TArray<UJoint*>& GetJoints() const
	{
		return Joints;
	}
	
	//Get the limbs that are applied to this arm.
	FORCEINLINE const TArray<ULimb*>& GetLimbs() const
	{
		return Limbs;
	}
	//~ End Getters & Setters
	
	//FIELDS:
protected:
	//Maximum amount of iterations the IK solution will try to do before it declares itself as failed tick.
	UPROPERTY(EditAnywhere, Category = "Leg|IK", meta = (ClampMin = "1"))
	int32 MaxIKIterations = 16;
	
	//Min amount of distance between old foot location and new foot location.
	UPROPERTY(EditAnywhere, Category = "Leg|IK", meta = (ClampMin = "0.001"))
	float IKTolerance = 0.25f; //cm
	
private:
	//Joints of the leg (e.g. Shoulder, Elbow, Hand).
	UPROPERTY(Transient)
	TArray<TObjectPtr<UJoint>> Joints;
	
	//Limbs between the joints (e.g. UpperArm, ForeArm).
	UPROPERTY(Transient)
	TArray<TObjectPtr<ULimb>> Limbs;
	
	//Target location and rotations for the hand,
	//This is local and not world space.
	UPROPERTY(Transient)
	FTransform TargetPoseLocal = FTransform::Identity;
	
	//The lengths between each joint.
	UPROPERTY(Transient)
	TArray<float> SegmentLengths;
	
	//The cached directions for each joint.
	UPROPERTY(Transient)
	TArray<FVector> RestDirections;
	
	//The locations for each joint.
	UPROPERTY(Transient)
	TArray<FVector> Points;
	
	//The total length of the whole arm.
	float TotalLength = 0.0f;
	
	//Is the arm using forced transform placement?
	bool bHasHandTarget = false;
};