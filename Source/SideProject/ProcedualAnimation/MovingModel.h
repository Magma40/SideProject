#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MovingModel.generated.h"

class ULimb;
class UJoint;
class UActionStack;
struct FActionDependency;

DECLARE_LOG_CATEGORY_EXTERN(ProceduralAnimationLogCategory, Log, All);

USTRUCT(BlueprintType)
struct FProceduralJointDefinition
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//~ Begin Getters & Setters
	//Get the position of this joint definition.
	FORCEINLINE const FVector& GetPosition() const
	{
		return Position;
	}
	
	//Get the static mesh for this joint definition.
	FORCEINLINE UStaticMesh* GetJointMesh() const
	{
		return JointMesh;
	}
	
	//Get the material interface for this joint definition.
	FORCEINLINE UMaterialInterface* GetJointMaterial() const
	{
		return JointMaterial;
	}
	
	//Get the static mesh for the limb between this and last joint definition.
	FORCEINLINE UStaticMesh* GetLimbMesh() const
	{
		return LimbMesh;
	}
	
	//Get the material interface for the limb between this and last joint definition.
	FORCEINLINE UMaterialInterface* GetLimbMaterial() const
	{
		return LimbMaterial;
	}
	
	//Get if this joint definition should be visible or not.
	FORCEINLINE bool IsVisible() const
	{
		return bVisible;
	}
	//~ End Getters & Setters

	//FIELDS:
protected:
	//Relative to the MovingModel, not relative to the previous joint.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Position = FVector::ZeroVector;
	
	//Mesh component the joints will use.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BodyParts")
	TObjectPtr<UStaticMesh> JointMesh = nullptr;
	
	//Material the joint will use.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UMaterialInterface> JointMaterial = nullptr;
	
	//Mesh component the limb between current and joint definition will use.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BodyParts")
	TObjectPtr<UStaticMesh> LimbMesh = nullptr;
	
	//Material the joint between current and joint definition will use.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UMaterialInterface> LimbMaterial = nullptr;

	//Should this joint be visible?
	//This will take effect on its child components.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bVisible = true;
};

USTRUCT(BlueprintType)
struct FProceduralBodyPart
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//Resets the joints and limbs for this body part
	FORCEINLINE void ResetBodyPart()
	{
		Joints.Reset();
		Limbs.Reset();
	}
	
	//~ Begin Getters & Setters
	//Get the action stack of this body part.
	FORCEINLINE UActionStack* GetActionStack() const
	{
		return ActionStack;
	}
	
	//Set the action stack of this body part.
	FORCEINLINE void SetActionStack(UActionStack* InActionStack)
	{
		ActionStack = InActionStack;
	}
	
	//Get the joints for this body part.
	FORCEINLINE TConstArrayView<UJoint*> GetJoints() const
	{
		return MakeConstArrayView(Joints);
	}
	
	//Set the joints for this body part.
	FORCEINLINE void SetJoints(const TArray<UJoint*>& InJoints)
	{
		Joints = InJoints;
	}
	
	//Get the limbs for this body part.
	FORCEINLINE TConstArrayView<ULimb*> GetLimbs() const
	{
		return MakeConstArrayView(Limbs);
	}
	
	//Set the limbs for this body part.
	FORCEINLINE void SetLimbs(const TArray<ULimb*>& InLimbs)
	{
		Limbs = InLimbs;
	}
	
	//Get the general size of the body part.
	FORCEINLINE const FVector& GetBodyPartSize() const 
	{
		return BodyPartSize;
	}
	
	//Get the constant length of the limbs.
	//If float = 0.0f, this variable won't apply.
	FORCEINLINE float GetConstantLengthOfLimbs() const 
	{
		return ConstantLengthOfLimbs;
	}
	
	//Get the JointDefinitions for this body part.
	FORCEINLINE TConstArrayView<FProceduralJointDefinition> GetJointDefinitions() const 
	{
		return JointDefinitions;
	}
	
	//Set the JointDefinitions for this body part.
	FORCEINLINE void SetJointDefinitions(const TArray<FProceduralJointDefinition>& InJointDefinitions)
	{
		JointDefinitions = InJointDefinitions;
	}
	
	FORCEINLINE TSubclassOf<UActionStack> GetActionStackType() const
	{
		return ActionStackType;
	}
	//~ End Getters & Setters
	
	//FIELDS:
protected:
	//Type of action stack class this body part should replicate.
	UPROPERTY(EditAnywhere , BlueprintReadOnly)
	TSubclassOf<UActionStack> ActionStackType = nullptr;
	
	//General size of the body part.
	UPROPERTY(EditAnywhere , BlueprintReadOnly)
	FVector BodyPartSize = FVector::ZeroVector;
	
	//The constant length of the limbs.
	//If float = 0.0f, this variable won't apply.
	UPROPERTY(EditAnywhere , BlueprintReadOnly)
	float ConstantLengthOfLimbs = 0.0f; 
	
	//Positions of the joints for the body part.
	//True = mesh is visible, False = mesh is invisible. 
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FProceduralJointDefinition> JointDefinitions = {};
	
private:
	UPROPERTY(Transient)
	TObjectPtr<UActionStack> ActionStack = nullptr;
	
	UPROPERTY()
	TArray<TObjectPtr<UJoint>> Joints = TArray<TObjectPtr<UJoint>>();
	
	UPROPERTY()
	TArray<TObjectPtr<ULimb>> Limbs = TArray<TObjectPtr<ULimb>>();
};

/// <summary>
/// Moving Model Component, add this to any actor to have a procedural animated body.
/// Build the procedural animated body using ProceduralBodyParts.
/// </summary>
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SIDEPROJECT_API UMovingModel : public USceneComponent
{
	GENERATED_BODY()
	
	UMovingModel();
	
	//FUNCTIONS
public:
	static UMovingModel* GetMovingModel(const UObject* InOuterOrOwner);
	
#if WITH_EDITOR
	virtual void PreEditChange(FProperty* PropertyAboutToChange) override;
	
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif WITH_EDITOR
	
	virtual void BeginPlay() override;
	
	//Build all the body parts that's going to be used for procedural animation.
	void BuildProceduralBodyParts(AActor* InOwner);
		
	//~ Begin Getters & Setters
	TArray<TObjectPtr<UJoint>> GetJoints(const UActionStack* InActionStack) const;
	
	TArray<TObjectPtr<ULimb>> GetLimbs(const UActionStack* InActionStack) const;
	
	const TArray<FProceduralBodyPart>& GetBodyParts() const
	{
		return ProceduralBodyParts;
	}
	//~ End Getters & Setters

private:
	//Build a new UJoint instance.
	UJoint* BuildJoint(AActor* InOwner, 
	USceneComponent* InAttachmentComponent,
	const FProceduralBodyPart& InPart,
	const FProceduralJointDefinition& InDef,
	const FVector& InOffset,
	const bool bIsVisible) const;
	
	//Build a new ULimb instance.
	ULimb* BuildLimb(AActor* InOwner, 
	USceneComponent* InAttachmentComponent, 
	const FProceduralBodyPart& InPart,
	const FProceduralJointDefinition& InDef,
	const FVector& InOffset,
	const float InDistance,
	const float InMeshLengthZ,
	const bool bIsVisible) const;

	//FIELDS:
protected:
	//Procedural body parts.
	//Key defines where first joint should start from.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyParts") 
	TArray<FProceduralBodyPart> ProceduralBodyParts;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyParts") 
	TArray<TInstancedStruct<FActionDependency>> ActionDependencies;
	
private:
	TArray<int32> JointCountsBeforeEdit;
};