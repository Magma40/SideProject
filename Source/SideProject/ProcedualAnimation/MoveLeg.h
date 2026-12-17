#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MoveLeg.generated.h"

class UJoint;
class ULimb;

/// <Summary>
/// struct equivalent for Pose.
/// It stores a Position & Rotation.
/// <Summary>
USTRUCT()
struct FLegsPose
{
	GENERATED_BODY()
	
	void Blend(const FLegsPose& ToLegPoseToBlend, const float InBlend)
	{
		//Where is location needed to be.
		const FTransform NewTarget = FTransform(ToLegPoseToBlend.Rotation,
			ToLegPoseToBlend.Position);
        
		//Where is current location
		const FTransform OldTarget = FTransform(Rotation,
			Position);
		
		FTransform BlendTransform;
        
		BlendTransform.Blend(OldTarget, 
			NewTarget, 
			InBlend);
        
		Position = BlendTransform.GetLocation(),
		Rotation = BlendTransform.GetRotation();
	}

	//Position of the Pose (Relative Location).
	UPROPERTY()
	FVector Position = FVector::ZeroVector;

	//Rotation of the Pose (Relative Rotation)
	UPROPERTY()
	FQuat Rotation = FQuat::Identity;
};

/// <Summary>
/// Move Leg UObject.
/// Class that tracks procedural animation for legs.
/// It uses IK Solution.
/// Does support several movement variants (e.g. idle, moving, jumping).
/// <Summary>
UCLASS()
class SIDEPROJECT_API UMoveLeg : public UObject
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//Update the Ik solution (Call this after LegPoses has been set).
	void UpdateIK(float DeltaTime);
	
	//Force set the foot transform.
	//Current stepping animation will follow through to match newly applied foot transform.
	void SetToFootTransform(FTransform& InToFootTransform);
	
	//Clear the current applied foot transform.
	//Call this before SetToFootTransform();
	void ClearFootTransformOverride();
	
	//Check if this leg should step.
	//Note that this compares to other legs as well.
	bool ShouldStep() const;
	
	//Start the step animation.
	//This should get called if ShouldStep() returns true.
	void StartStep();
	
	//~ Begin Getters & Setters
	//Init function.
	//Set the joints of this leg,
	//Initialize the Positions and the JointIndices once.
	void SetJoints(const TArray<TObjectPtr<UJoint>>& InJoints);
	
	//Init function.
	//Set the Limbs of this leg.
	FORCEINLINE void SetLimbs(const TArray<TObjectPtr<ULimb>>& InLimbs);
	
	//Is this leg currently doing a stepping animation?
	FORCEINLINE bool IsStepping() const
	{
		return bIsStepping;
	}
	
	//Get the joints that are applied to this leg.
	FORCEINLINE const TArray<UJoint*>& GetJoints() const
	{
		return Joints;
	}
	
	//Get the limbs that are applied to this leg.
	FORCEINLINE const TArray<ULimb*>& GetLimbs() const
	{
		return Limbs;
	}
	
	//Set the other legs that parent UMovingModel uses.
	//This will also check if this leg can step or not.
	FORCEINLINE void SetOtherLegs(const TArray<TObjectPtr<UMoveLeg>>& InOtherLegs)
	{
		OtherLegs = InOtherLegs;
	}
	//~ End Getters & Setters
	
private:
	//Update the current stepping animation.
	void UpdateStepping(float DeltaTime);
	
	//Check if this leg's joints or limbs has been cut off.
	bool HasFootLink() const;
	
	//Plant the foot at its current location.
	void PlantAtCurrentFoot();
	
	//Calculate the IK solution for the joints and limbs.
	//TargetWS refers to the new foot location.
	void SolveFootIK(const FTransform& TargetWS);
	
	//Get where the foot should be placed.
	FLegsPose GetGroundPose(const float LookAheadSeconds = 0.0f) const;
	
	//FIELDS:
protected:
	//Maximum amount of iterations the IK solution will try to do before it declares itself as failed tick.
	UPROPERTY(EditAnywhere, Category = "Leg|IK", meta = (ClampMin = "1"))
	int32 MaxIKIterations = 24;
	
	//Min amount of distance between old foot location and new foot location.
	UPROPERTY(EditAnywhere, Category = "Leg|IK", meta = (ClampMin = "0.001"))
	float IKTolerance = 0.1f; //cm
	
	//The bend direction for checking which leg this is.
	//If right or left, it will differ the IK solution.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	FVector BendHintLocal = FVector::ZeroVector;
	
	//General direction that the middle joint will point towards.
	//This is so we can simulate knee bending.
	UPROPERTY(EditAnywhere, Category = "IK")
	FVector KneePoleDirectionLocal = FVector::ForwardVector;
	
	//Maximum amount that the step is allowed to take with each step forward.
	UPROPERTY(EditAnywhere, Category = "Leg|Gait", meta = (ClampMin = "0"))
	float MaxStepLead = 120.0f;
	
	//Cooldown that the leg needs to wait before it can step again.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	float StepCooldown = 0.05f;
	
	//The general step time that the leg will step from A -> B.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	float StepTime = 0.4f;
	
	//The height the foot will take for each step.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	float StepHeight = 40.0f;
	
	//The forward distance the foot will try to place itself each step.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	float FootRangeStepForward = 20.0f;
	
	//Offset to apply for custom foot placement.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	float GroundOffset = 0.0f;
	
	//The distance needed before it will trigger a new step.
	UPROPERTY(EditAnywhere, Category = "Leg|IK")
	float StepTrigger = 10.0f;
	
private:
	//Joints of the leg (e.g. Hip, Knee, Foot).
	UPROPERTY(Transient)
	TArray<TObjectPtr<UJoint>> Joints;
	
	//Limbs between the joints (e.g. Thigh, Calf)
	UPROPERTY(Transient)
	TArray<TObjectPtr<ULimb>> Limbs;
	
	//Transform the foot will move to.
	//This will only be used if SetToFootTransform() has been called.
	UPROPERTY(Transient)
	FTransform ToFootTransform = FTransform::Identity;
	
	//The distance between each joint.
	UPROPERTY(Transient)
	TArray<double> RestLengths;
	
	//The positions for each joint.
	UPROPERTY(Transient)
	TArray<FVector> Positions;
	
	//The joints and their current index through the leg tree.
	UPROPERTY(Transient)
	TMap<UJoint*, int32> JointIndices;
	
	//Location and Rotation of the planted foot.
	UPROPERTY(Transient)
	FLegsPose LockedFootPosition;
	
	//Location and Rotation of where the foot currently is.
	UPROPERTY(Transient)
	FLegsPose TargetPose;
	
	//Location and Rotation of where the foot is stepping from.
	UPROPERTY(Transient)
	FLegsPose SourcePose;
	
	//Location and Rotation of where the foot will step to.
	UPROPERTY(Transient)
	FLegsPose StepTargetPose;
	
	//Cached array of all other respective legs used by UMovingModel.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMoveLeg>> OtherLegs;
	
	//Is the foot using forced transform placement?
	bool bUseFootTransform = false;
	
	//Is the leg currently stepping?
	bool bIsStepping = false;
	
	//The current lift amount of the current step.
	float LiftAmount = 0.0f;
	
	//Is the foot planted in its current location.
	bool bFootPlanted = false;
	
	//Is the leg currently not touching the ground?
	bool bIsJumping = false;
	
	//The cached TimeSeconds of when the last step finished.
	float LastStepEndTime = 0.0f;
	
	//The elapsed time of the current step.
	float StepElapsed = 0.0f;
};