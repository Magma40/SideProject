#include "ProcedualAnimation/MovingModel.h"
#include "Joint.h"
#include "Limb.h"
#include "ActionStack/ActionStacksSubsystem.h"
#include "Tools/GenericCalls.h"

DEFINE_LOG_CATEGORY(ProceduralAnimationLogCategory);

UMovingModel::UMovingModel()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UMovingModel* UMovingModel::GetMovingModel(const UObject* InOuterOrOwner)
{
	if (const AActor* ActorRef = Cast<AActor>(InOuterOrOwner))
	{
		return ActorRef->GetComponentByClass<UMovingModel>();
	}
	else if (const USceneComponent* SceneCompRef = Cast<USceneComponent>(InOuterOrOwner))
	{
		if (const AActor* OwnerRef = Cast<AActor>(SceneCompRef->GetOwner()))
		{
			return OwnerRef->GetComponentByClass<UMovingModel>();
		}
	}
	
	FString FailureReason = TEXT("InOBJRef was not valid");
	
	if (IsValid(InOuterOrOwner))
	{
		FailureReason = FString::Printf(TEXT("Could not find UMovingModel on (%s)"), 
			*InOuterOrOwner->GetName());
		
		if (const USceneComponent* SceneCompRef = Cast<USceneComponent>(InOuterOrOwner))
		{
			if (const AActor* OwnerRef = Cast<AActor>(SceneCompRef->GetOwner()))
			{
				FailureReason = FString::Printf(TEXT("Could not find UMovingModel on (%s) or its Owner (%s)"), 
					*InOuterOrOwner->GetName(),
					*OwnerRef->GetName());
			}
		}
	}
		
	UE_LOG(ProceduralAnimationLogCategory, Error, TEXT("%s::GetMovingModel() - Failed To Get Moving Model: \n%s"), 
		*UMovingModel::StaticClass()->GetName(), 
		*FailureReason);
		
	return nullptr;
}

#if WITH_EDITOR
void UMovingModel::PreEditChange(FProperty* PropertyAboutToChange)
{
	Super::PreEditChange(PropertyAboutToChange);

	JointCountsBeforeEdit.Reset(ProceduralBodyParts.Num());
	
	for (const FProceduralBodyPart& Part : ProceduralBodyParts)
	{
		JointCountsBeforeEdit.Add(Part.GetJointDefinitions().Num());
	}
}

void UMovingModel::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	const FName BodyPartsName = GET_MEMBER_NAME_CHECKED(UMovingModel, ProceduralBodyParts);

	static const FName JointDefsName(TEXT("JointDefinitions"));

	const bool bBodyPartsChanged = Event.GetMemberPropertyName() == BodyPartsName;

	if (bBodyPartsChanged &&
		Event.GetPropertyName() == JointDefsName &&
		(Event.ChangeType & EPropertyChangeType::ArrayAdd) != 0 &&
		JointCountsBeforeEdit.Num() == ProceduralBodyParts.Num())
	{
		const int32 NewIndex = Event.GetArrayIndex(JointDefsName.ToString());

		for (int32 i = 0; i < ProceduralBodyParts.Num(); ++i)
		{
			FProceduralBodyPart& Part = ProceduralBodyParts[i];

			if (Part.GetJointDefinitions().Num() != JointCountsBeforeEdit[i] + 1 ||
				!Part.GetJointDefinitions().IsValidIndex(NewIndex - 1))
			{
				continue;
			}
			
			TArray<FProceduralJointDefinition> JointDefinitions;
    		
			for (int32 n = 0; n < Part.GetJointDefinitions().Num() - 1; ++n)
			{
				JointDefinitions.Add(Part.GetJointDefinitions()[n]);
			}
			
			const FProceduralJointDefinition LastJointDef = Part.GetJointDefinitions()[NewIndex - 1];
    		
			JointDefinitions.Add(LastJointDef);
			
			Part.SetJointDefinitions(JointDefinitions);

			break;
		}
	}
	
	JointCountsBeforeEdit.Reset();

	
	if (bBodyPartsChanged)
	{
		BuildProceduralBodyParts(GetOwner());
	}

	Super::PostEditChangeProperty(Event);
}
#endif

void UMovingModel::BuildProceduralBodyParts(AActor* InOwner)
{
    // if (!IsValid(Owner) || 
    // 	!GetWorld() || 
    // 	GetWorld()->IsGameWorld())
    // {
    //     return;
    // }
	
	if (!IsValid(InOwner))
	{
		return;
	}

    InOwner->Modify();
    Modify();
	
	//Find and destroy all existing ULimb and UJoint components owned by this UMovingModel
	TArray<USceneComponent*> AttachedChildren;
	InOwner->GetComponents<USceneComponent>(AttachedChildren, true);

	//Destroy in reverse so children are destroyed before parents
	for (int32 i = AttachedChildren.Num() - 1; i >= 0; --i)
	{
		USceneComponent* Child = AttachedChildren[i];
		
		if (IsValid(Child) && 
			(Child->IsA<ULimb>() || 
			 Child->IsA<UJoint>()))
		{
			Child->Modify();
			InOwner->RemoveInstanceComponent(Child);
			Child->DestroyComponent();
		}
	}

    for (FProceduralBodyPart& Part : ProceduralBodyParts)
    {
    	Part.ResetBodyPart();
    	
        UJoint* PreviousJoint = nullptr;
        FVector PreviousPosition = FVector::ZeroVector;
    	
    	TArray<UJoint*> InstanceJoints;
    	TArray<ULimb*> InstanceLimbs;

        for (const FProceduralJointDefinition& Def : Part.GetJointDefinitions())
        {
            //Both authored positions are in MovingModel space.
            //Their difference is the offset from the previous joint.
        	const FVector AuthoredDelta = Def.GetPosition() - PreviousPosition;
        	
        	const FVector Offset = (Part.GetConstantLengthOfLimbs() != 0.0f)
        		? (PreviousJoint ? AuthoredDelta.GetSafeNormal() * Part.GetConstantLengthOfLimbs() : Def.GetPosition())
				: AuthoredDelta;
        	
        	//Should current Joint and following Limb be visible?
        	const bool bVisibility = Def.IsVisible() && (!PreviousJoint || PreviousJoint->IsVisible());
        	
        	//Create new instance Joint.
        	UJoint* InstanceJoint = BuildJoint(InOwner,
        		PreviousJoint
				? static_cast<USceneComponent*>(PreviousJoint)
				: static_cast<USceneComponent*>(this),
        		Part,
        		Def,
        		Offset,
        		bVisibility);
        	
        	InstanceJoints.Add(InstanceJoint);

        	//Get the distance between current and last known Joint.
            const float Distance = Offset.Size();
        	
        	//Get the length the Limb needs to reach both ends of the Joints It's connected to. 
        	const float MeshLengthZ = IsValid(Def.GetLimbMesh())
				? 2.0f * Def.GetLimbMesh()->GetBounds().BoxExtent.Z
				: 0.0f;
        	
        	//Check if the required distance is met.
            if (PreviousJoint && 
            	Distance > KINDA_SMALL_NUMBER
                && MeshLengthZ > KINDA_SMALL_NUMBER)
            {
            	//Create new instance Limb.
            	ULimb* InstanceLimb = BuildLimb(InOwner,
            	PreviousJoint, 
            	Part,
				Def,
				Offset,
				Distance,
				MeshLengthZ, 
				bVisibility);
            	
            	InstanceLimbs.Add(InstanceLimb);
            }

            PreviousJoint = InstanceJoint;
            PreviousPosition = Def.GetPosition();
        }
    	
    	//Set the Joints & Limbs for this body part.
    	Part.SetJoints(InstanceJoints);
    	Part.SetLimbs(InstanceLimbs);
    }

    InOwner->MarkPackageDirty();
}

UJoint* UMovingModel::BuildJoint(AActor* InOwner, 
	USceneComponent* InAttachmentComponent,
	const FProceduralBodyPart& InPart,
	const FProceduralJointDefinition& InDef,
	const FVector& InOffset,
	const bool bIsVisible) const
{
	//Create the Joint
	UJoint* Joint = NewObject<UJoint>(
		InOwner, 
		NAME_None, 
		RF_Transactional);

	//Set up its parent and editor presence.
	InOwner->AddInstanceComponent(Joint);
	Joint->SetupAttachment(InAttachmentComponent);
	
	//After everything has been set up,
	//Register the component to mark it as a real component.
	Joint->RegisterComponent();
        	
	//Set the mesh of the Limb.
	Joint->SetMeshComponent(InDef.GetJointMesh());
	
	//Set the material of the mesh.
	Joint->SetMaterial(InDef.GetJointMaterial());
        	
	//Set the location and scale of the joint.
	Joint->SetRelativeLocation(InOffset);
	Joint->SetVisualScale(InPart.GetBodyPartSize());
	
	//Set if the mesh should be visible.
	Joint->SetVisibility(bIsVisible);
	
	return Joint;
}
	
ULimb* UMovingModel::BuildLimb(AActor* InOwner, 
	USceneComponent* InAttachmentComponent, 
	const FProceduralBodyPart& InPart,
	const FProceduralJointDefinition& InDef,
	const FVector& InOffset,
	const float InDistance,
	const float InMeshLengthZ,
	const bool bIsVisible) const
{
	//Create the Limb.
	ULimb* Limb = NewObject<ULimb>(
		InOwner, 
		NAME_None, 
		RF_Transactional);

	//Set up its parent and editor presence.
	InOwner->AddInstanceComponent(Limb);
	Limb->SetupAttachment(InAttachmentComponent);
	
	//After everything has been set up,
	//Register the component to mark it as a real component.
	Limb->RegisterComponent();
	
	//Set the mesh of the Limb.
	Limb->SetMeshComponent(InDef.GetLimbMesh());
	
	//Set the material of the mesh.
	Limb->SetMaterial(InDef.GetLimbMaterial());

	//Center the mesh, aim its Z axis, then fit its length.
	Limb->SetRelativeLocation(InOffset * 0.5f);
	Limb->SetRelativeRotation(FRotationMatrix::MakeFromZ(InOffset).Rotator());
	Limb->SetVisualScale(FVector(InPart.GetBodyPartSize().X, InPart.GetBodyPartSize().Y, InDistance / InMeshLengthZ));
            	
	//Set if the mesh should be visible.
	Limb->SetVisibility(bIsVisible);
	
	return Limb;
}

void UMovingModel::BeginPlay()
{
	Super::BeginPlay();
	
	BuildProceduralBodyParts(GetOwner());
	
	UActionStacksSubsystem* ActionStacksSubsystem = GenericCalls::GetSubsystem<UActionStacksSubsystem>(this);
	check(IsValid(ActionStacksSubsystem));
	
	for (FProceduralBodyPart& BodyPart : ProceduralBodyParts)
	{
		if (BodyPart.GetActionStackType().GetDefaultObject() == nullptr)
		{
			continue;
		}
		
		BodyPart.SetActionStack(
			ActionStacksSubsystem->PushNewActionStack(this, 
				BodyPart.GetActionStackType(),
				ActionDependencies));
	}
}

TArray<TObjectPtr<UJoint>> UMovingModel::GetJoints(const UActionStack* InActionStack) const
{
	for (const FProceduralBodyPart& BodyPart : ProceduralBodyParts)
	{
		if (BodyPart.GetActionStack() == InActionStack)
		{
			TArray<TObjectPtr<UJoint>> Joints;
	
			for (UJoint* Joint : BodyPart.GetJoints())
			{
				Joints.Add(Joint);
			}
			
			return Joints;
		}
	}
	
	return TArray<TObjectPtr<UJoint>>();
}
	
TArray<TObjectPtr<ULimb>> UMovingModel::GetLimbs(const UActionStack* InActionStack) const
{
	for (const FProceduralBodyPart& BodyPart : ProceduralBodyParts)
	{
		if (BodyPart.GetActionStack() == InActionStack)
		{
			TArray<TObjectPtr<ULimb>> Limbs;
	
			for (ULimb* Limb : BodyPart.GetLimbs())
			{
				Limbs.Add(Limb);
			}
			
			return Limbs;
		}
	}
	
	return TArray<TObjectPtr<ULimb>>();
}