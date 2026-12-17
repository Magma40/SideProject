#include "ProcedualAnimation/MoveLeg.h"

#include "Joint.h"
#include "Limb.h"

void UMoveLeg::SetJoints(const TArray<TObjectPtr<UJoint>>& InJoints)
{
    Joints = InJoints;
    JointIndices.Reset();
    Positions.SetNum(Joints.Num());
    RestLengths.Init(0.0, FMath::Max(0, Joints.Num() - 1));
    
    for (int32 i = 0; i < Joints.Num(); ++i)
    {
        UJoint* Joint = Joints[i].Get();
        
        if (!IsValid(Joint))
        {
            continue;
        }
        
        JointIndices.Add(Joint, i);
        
        //Cache the lengths between the current joint and its parent joint.
        if (i > 0)
        {
            UJoint* Parent = Joints[i - 1].Get();
            
            if (IsValid(Parent) 
                && Joint->GetAttachParent() == Parent)
            {
                RestLengths[i - 1] = FVector::Distance(
                    Parent->GetComponentLocation(),
                    Joint->GetComponentLocation());
            }
        }
    }
    
    bIsStepping = false;
    LiftAmount = 0.0f;
    
    if (!bUseFootTransform)
    {
        PlantAtCurrentFoot();
    }
}

void UMoveLeg::SetLimbs(const TArray<TObjectPtr<ULimb>>& InLimbs)
{
    Limbs = InLimbs;
}

void UMoveLeg::PlantAtCurrentFoot()
{
    bFootPlanted = HasFootLink();
    
    if (!bFootPlanted)
    {
        return;
    }
    
    const UJoint* Foot = Joints.Last().Get();
    LockedFootPosition.Position = Foot->GetComponentLocation();
    LockedFootPosition.Rotation = Foot->GetComponentQuat();
    TargetPose = LockedFootPosition;
}

void UMoveLeg::SolveFootIK(const FTransform& TargetWS)
{
    if (!HasFootLink())
    {
        return;
    }
    
    const int32 Foot = Joints.Num() - 1;
    
    int32 Root = Foot;
    
    //Find the root index of the leg tree, start from foot and built up to [0].
    //We build from foot since if foot, knee or other is destroyed, we don't want to involve into IK solution.
    while (Root > 0)
    {
        const UJoint* Child = Joints[Root].Get();
        const UJoint* Parent = Joints[Root - 1].Get();
        
        if (!IsValid(Parent)
            || Child->GetAttachParent() != Parent)
        {
            break;
        }
        
        --Root;
    }
    
    //Find the total reach distance between the hip -> foot.
    double Reach = 0.0;
    for (int32 i = Root; i <= Foot; ++i)
    {
        Positions[i] = Joints[i]->GetComponentLocation();
        
        if (i < Foot)
        {
            Reach += RestLengths[i];
        }
    }
    
    const AActor* Owner = Joints.Last()->GetOwner();
    const FVector Anchor = Positions[Root];
    const FVector Goal = TargetWS.GetLocation();
    const FVector ToGoal = Goal - Anchor;
    const double GoalDistance = ToGoal.Size();
    const double ToleranceSq = FMath::Square(double(IKTolerance));
    
    //Lambda for checking if inserted Vector V's direction is valid or not.
    //Use this for stopping Ik solution from doing impossible calculations.
    auto UnitOr = [](const FVector& V, const FVector& FallBack) -> FVector
    {
        const FVector N = V.GetSafeNormal();
        return N.IsNearlyZero() 
        ? FallBack
        : N;
    };
    
    //Get the goal axis that foot is compared to the hip.
    const FVector Axis = UnitOr(ToGoal, 
        UnitOr(
            Positions[Foot] - Anchor, 
            FVector::DownVector));
    
    //If the desired foot location reaches over total leg length.
    //Do fall back (Clamp the leg, it applied to e.g. jumping).
    if (GoalDistance >= Reach)
    {
        for (int32 i = Root + 1; i <= Foot; ++i)
        {
            Positions[i] = Positions[i - 1] + Axis * RestLengths[i - 1];
        }
    }
    //If the distance between foot and new foot location is a "real step" distance. 
    else if (FVector::DistSquared(Positions[Foot], Goal) > ToleranceSq)
    {
        bool bCollinear = true;
        
        //Check if any of the joints are at exact same location,
        //if so, we will reset the locations of the joints later.
        for (int32 i = Root + 1; i <= Foot; ++i)
        {
            const FVector Offset = Positions[i] - Anchor;
            
            if (FVector::VectorPlaneProject(
                Offset, 
                Axis).SizeSquared() 
                > ToleranceSq)
            {
                bCollinear = false;
                break;
            }
        }
        
        //Force apply a small distance between joints to make sure IK solution will compute.
        if (bCollinear 
            && Foot - Root > 1)
        {
            //Check which side this leg is currently on, left or right?
            FVector Side = FVector::VectorPlaneProject(
                Joints[Root]->GetComponentQuat().RotateVector(BendHintLocal),
                Axis).GetSafeNormal();
            
            //Fallback.
            if (Side.IsNearlyZero())
            {
                FVector Unused;
                Axis.FindBestAxisVectors(Side, Unused);
            }
            
            //Force apply the new locations.
            for (int32 i = Root + 1; i <= Foot; ++i)
            {
                const double T = double(i - Root) / double(Foot - Root);
                Positions[i] += Side * (0.05 * Reach * FMath::Sin(PI * T));
            }
        }
        
        //Compute IK solution.
        for (int32 Iteration = 0; Iteration < MaxIKIterations; ++Iteration)
        {
            //Build IK solution from new foot location.
            Positions[Foot] = Goal;
            
            for (int32 i = Foot - 1; i >= Root; --i)
            {
                const FVector Dir = UnitOr(Positions[i] - Positions[i + 1], -Axis);
                Positions[i] = Positions[i + 1] + Dir * RestLengths[i];
            }
            
            //Build IK solution from current hip location.
            Positions[Root] = Anchor;
            
            for (int32 i = Root + 1; i <= Foot; ++i)
            {
                const FVector Dir = UnitOr(Positions[i] - Positions[i - 1], Axis);
                Positions[i] = Positions[i - 1] + Dir * RestLengths[i - 1];
            }
            
            //If IK Solution still does not validate, break, continuing will cause crash.
            //We will wait for next tick to make accurate IK computing.
            if (FVector::DistSquared(Positions[Foot], Goal) <= ToleranceSq)
            {
                break;
            }
        }
    }
    
    //Apply knee bending to the middle part of the leg.
    if (IsValid(Owner))
    {
        const int32 MiddleBend = (FMath::Fmod(Joints.Num() / 2.0f, 1.0f) != 0.0f)
        ? (int32)(Joints.Num() / 2.0f - 0.5f)
        : (int32)(Joints.Num() / 2.0f);
        
        const FVector AxisBend = (Positions[Foot] - Anchor).GetSafeNormal();

        if (!AxisBend.IsNearlyZero())
        {
            const FVector PoleDirWorld = Owner->GetActorTransform()
                .TransformVectorNoScale(KneePoleDirectionLocal);

            //Find the center of the circle the knee can rotate around,
            //without changing its distance from either the hip or the ankle.
            const FVector Center = Anchor + AxisBend * FVector::DotProduct(
                Positions[MiddleBend] - Anchor, AxisBend);
            
            const double Radius = FVector::Dist(Positions[MiddleBend], Center);

            const FVector BendDir = FVector::VectorPlaneProject(
                PoleDirWorld, AxisBend).GetSafeNormal();

            if (!BendDir.IsNearlyZero())
            {
                Positions[MiddleBend] = Center + BendDir * Radius;
            }
        }
    }
    
    //Apply the computed IK solution locations. 
    for (int32 i = Root + 1; i < Foot; ++i)
    {
        Joints[i]->SetWorldLocation(Positions[i]);
    }
    
    //Set the location of the foot joint to the new foot location.
    Joints[Foot]->SetWorldLocationAndRotation(
        Positions[Foot], 
        TargetWS.GetRotation());
    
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
        
        const int32* Index = JointIndices.Find(Parent);
        
        if (!Index 
            || *Index < Root
            || *Index >= Foot)
        {
            continue;
        }
        
        const FVector A = Positions[*Index];
        const FVector B = Positions[*Index + 1];
        const FVector Segment = B - A;
        
        if (!Segment.IsNearlyZero())
        {
            Limb->SetWorldLocationAndRotation(
                (A + B) * 0.5,
                FRotationMatrix::MakeFromZ(Segment).ToQuat());
        }
    }
}

void UMoveLeg::SetToFootTransform(FTransform& InToFootTransform)
{
    if (InToFootTransform.ContainsNaN())
    {
        return;
    }
    
    InToFootTransform.NormalizeRotation();
    InToFootTransform.SetScale3D(FVector::OneVector);
    ToFootTransform = InToFootTransform;
    
    bUseFootTransform = true;
    bIsStepping = false;
    bFootPlanted = false;
    LiftAmount = 0.0f;
    
    TargetPose.Position = ToFootTransform.GetLocation();
    TargetPose.Rotation = ToFootTransform.GetRotation();
}

void UMoveLeg::ClearFootTransformOverride()
{
    bUseFootTransform = false;
    PlantAtCurrentFoot();
}

bool UMoveLeg::ShouldStep() const
{
    if (bUseFootTransform 
        || bIsJumping 
        || bIsStepping 
        || !HasFootLink() 
        || !GetWorld())
    {
        return false;
    }
    
    //Has enough time passed for leg to be allowed to step again?
    if (GetWorld()->GetTimeSeconds() - LastStepEndTime < StepCooldown)
    {
        return false;
    }
    
    const UJoint* Hip = Joints[0].Get();
    const UJoint* Foot = Joints.Last().Get();
    const AActor* Owner = IsValid(Hip) 
    ? Hip->GetOwner()
    : nullptr;
    
    if (!IsValid(Owner))
    {
        return false;
    }

    FVector Velocity = Owner->GetVelocity();
    Velocity.Z = 0.0;

    const double Speed = Velocity.Size();
    
    if (Speed < 200.0f) //cm/s: don't start a walking step while stopped
    {
        return false;
    }

    //Has enough distance between the hip and the planted foot been surpassed? 
    const FVector MoveDir = Velocity / Speed;
    const double FootLag = FVector::DotProduct(
        Hip->GetComponentLocation() - LockedFootPosition.Position,
        MoveDir);

    if (FootLag <= StepTrigger)
    {
        return false;
    }
    
    //Are any of the other legs currently moving?
    for (const TObjectPtr<UMoveLeg>& Other : OtherLegs)
    {
        if (IsValid(Other.Get()) 
            && Other->IsStepping())
        {
            return false;
        }
    }
    
    //Ease in and out of accelerating the stepping speed.
    const FVector HomeNow = GetGroundPose(0.0f).Position;
    const float PlantError = FVector::Distance(LockedFootPosition.Position, HomeNow);
    
    return !bIsStepping 
            && PlantError > StepTrigger;
}

void UMoveLeg::StartStep()
{
    if (bUseFootTransform 
        || bIsStepping 
        || !HasFootLink())
    {
        return;
    }
    
    const UJoint* Foot = Joints.Last().Get();
    SourcePose.Position = Foot->GetComponentLocation();
    SourcePose.Rotation = Foot->GetComponentQuat();
    StepTargetPose = GetGroundPose(StepTime);
    
    StepElapsed = 0.0f;
    bIsStepping = true;
    bFootPlanted = false;
}

bool UMoveLeg::HasFootLink() const
{
    const int32 Foot = Joints.Num() - 1;
    
    return Foot >= 1
        && IsValid(Joints[Foot].Get())
        && IsValid(Joints[Foot - 1].Get())
        && Joints[Foot]->GetAttachParent() == Joints[Foot - 1].Get();
}

void UMoveLeg::UpdateStepping(float DeltaTime)
{
    StepElapsed += DeltaTime;
    
    const float Duration = FMath::Max(StepTime, KINDA_SMALL_NUMBER);
    const float Alpha = FMath::Clamp(StepElapsed / Duration, 0.0f, 1.0f);
    
    LiftAmount = FMath::Sin(PI * Alpha) * StepHeight;
    
    TargetPose.Position = 
        FMath::Lerp(SourcePose.Position, 
            StepTargetPose.Position, 
                Alpha) 
            + FVector::UpVector * LiftAmount;
    
    TargetPose.Rotation = FQuat::Slerp(
        SourcePose.Rotation, 
        StepTargetPose.Rotation, 
        Alpha).GetNormalized();
    
    if (Alpha >= 1.0f) //Has step been finished?
    {
        TargetPose = StepTargetPose;
        LockedFootPosition = TargetPose;
        bIsStepping = false;
        bFootPlanted = true;
        LastStepEndTime = GetWorld()->GetTimeSeconds();
        LiftAmount = 0.0f;
    }
    else if (Alpha < 0.7f) //Is step not close to finishing?
    {
        //Blend the current step with a modified step.
        //This will make it so we can ease in and out to make quicker steps become bigger the more time the step has taken.
        const float TimeLeft = FMath::Max(0.0f, Duration - StepElapsed);
        const float Blend = 1.0f - FMath::Exp(-18.0f * DeltaTime);
        
        StepTargetPose.Blend(GetGroundPose(TimeLeft), Blend);
    }
}

void UMoveLeg::UpdateIK(float DeltaTime)
{
    //Has leg's parts been destroyed?
    if (!HasFootLink())
    {
        return;
    }
    
    //Should leg force a foot placement?
    if (bUseFootTransform)
    {
        SolveFootIK(ToFootTransform);
        
        return;
    }
    
    //Is leg stepping?
    if (bIsStepping) //Update the stepping variables.
    {
        UpdateStepping(DeltaTime);
    }
    else if (bFootPlanted) //Else stay planted at where current foot is.
    {
        TargetPose = LockedFootPosition;
    }
    
    //Build IK Solution.
    SolveFootIK(
        FTransform(TargetPose.Rotation, 
            TargetPose.Position));
}

FLegsPose UMoveLeg::GetGroundPose(const float LookAheadSeconds) const
{
    FLegsPose Pose = TargetPose;
    
    if (!HasFootLink() 
        || !IsValid(Joints[0].Get())
        || !GetWorld())
    {
        return Pose;
    }
    
    const UJoint* Hip = Joints[0].Get();
    const AActor* Owner = Hip->GetOwner();
    
    FVector Velocity = IsValid(Owner) 
    ? Owner->GetVelocity() 
    : FVector::ZeroVector;
    
    Velocity.Z = 0.0f;
    
    const FVector MoveDir = Velocity.GetSafeNormal(); //Velocity.Z is already zero

    //First cover the distance the hip travels during the swing.
    //Then add the distance the foot should be ahead at touchdown.
    const FVector RequestedLead = LookAheadSeconds > 0.0f 
    ? Velocity * LookAheadSeconds + MoveDir * FootRangeStepForward
    : FVector::ZeroVector;
    
    const FVector Lead = RequestedLead.GetClampedToMaxSize(MaxStepLead);
    const FVector TraceCenter = Hip->GetComponentLocation() + Lead;
    
    const FVector Start = TraceCenter + FVector::UpVector * 50.0f;
    const FVector End = TraceCenter - FVector::UpVector * 200.0f;
    
    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Owner);
    
    if (GetWorld()->LineTraceSingleByChannel(
        Hit, 
        Start, 
        End, 
        ECC_Visibility,
        Params))
    {
        Pose.Position = Hit.ImpactPoint + Hit.ImpactNormal * GroundOffset;
        
        const FQuat FootRot = Joints.Last()->GetComponentQuat();
        
        const FQuat Tilt = FQuat::FindBetweenNormals(
            FootRot.GetUpVector(), 
            Hit.ImpactNormal.GetSafeNormal());
        
        Pose.Rotation = (Tilt * FootRot).GetNormalized();
    }
    
    return Pose;
}