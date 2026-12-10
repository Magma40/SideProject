#include "BezierCurvePreviewComponent.h"

#include "BezierCurve.h"
#include "Runtime/Engine/Public/PrimitiveSceneProxy.h"
#include "SceneManagement.h"
#include "SceneView.h"

#if WITH_EDITOR
namespace 
{
    struct FPreviewLine
    {
        FVector A;
        FVector B;
        FLinearColor Color;
        float Thickness;
    };
    
    class FBezierCurvePreviewProxy final : public FPrimitiveSceneProxy
    {
    public:
        explicit FBezierCurvePreviewProxy(const UBezierCurvePreviewComponent* InComponent) : FPrimitiveSceneProxy(InComponent)
        {
            const TArray<FBezierCurvePreviewPoint>& Points = InComponent->GetControlPoints();
            const int32 Num = Points.Num();
            const int32 Steps = FMath::Clamp(InComponent->GetSegmentsPerCurve(), 2, 256);
            const double Radius = FMath::Max(0.1, double(InComponent->GetPointRadius()));
            const double Dash = FMath::Max(0.1, double(InComponent->GetDashLength()));
            
            //White cubic Segments
            const int32 NumCurves = Num < 2 ? 0 : (InComponent->IsClosed() ? Num : Num - 1);
            
            for (int32 S = 0; S < NumCurves; ++S)
            {
                const FBezierCurvePreviewPoint& Start = Points[S];
                const FBezierCurvePreviewPoint& End = Points[(S + 1) % Num];
                
                const BezierCurve::FControlPoint A{Start.Position, Start.Tangent};
                const BezierCurve::FControlPoint B{End.Position, End.Tangent};
                
                FVector Previous = A.Position;
                
                for (int32 I = 1; I <= Steps; ++I)
                {
                    const FVector Next = BezierCurve::GetPosition(A, B, double(I) / Steps);
                    
                    Add(Previous, Next, FLinearColor::White, 1.5f);
                    Previous = Next;
                }
            }
            
            for (const FBezierCurvePreviewPoint& Point : Points)
            {
                const FVector& P = Point.Position;
                const FVector& T = Point.Tangent;
                const double Length = T.Size();
                
                if (Length > UE_SMALL_NUMBER)
                {
                    //Positive side: solid all the way to the outgoing handle.
                    Add(P, P + T, FLinearColor::Green, 2.0f);
                    
                    //Negative side: alternating dashes and gaps. Keep even
                    //short handles visibly broken, and cap work for huge ones.
                    const FVector Back = -T / Length;
                    const double D = FMath::Clamp(Dash, Length / 512.0, Length / 3.0);
                    
                    for (double Start = 0.0; Start < Length; Start += 2.0 * D)
                    {
                        const double End = FMath::Min(Start + D, Length);
                        Add(P + Back * Start, P + Back * End, FLinearColor::Green, 2.0f);
                    }
                }
                
                //Three perpendicular circles make a small red wire sphere
                AddRing(P, FVector::ForwardVector, FVector::RightVector, Radius);
                AddRing(P, FVector::RightVector, FVector::UpVector, Radius);
                AddRing(P, FVector::UpVector, FVector::ForwardVector, Radius);
            }
        }
        
        virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, 
            const FSceneViewFamily& ViewFamily, 
            uint32 VisibilityMap, 
            class FMeshElementCollector& Collector) const override
        {
            if (ViewFamily.EngineShowFlags.HitProxies)
            {
                return; //Never submit preview geometry for picking.
            }

            const FMatrix& ToWorld = GetLocalToWorld();
            
            for (int32 ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
            {
                if (!(VisibilityMap & 
                    (1u << ViewIndex)))
                {
                    continue;
                }

                FPrimitiveDrawInterface* PDI = Collector.GetPDI(ViewIndex);
                
                for (const FPreviewLine& Line : Lines)
                {
                    PDI->DrawLine(
                        ToWorld.TransformPosition(Line.A),
                        ToWorld.TransformPosition(Line.B),
                        Line.Color,
                        SDPG_Foreground,
                        Line.Thickness,
                        0.0f,
                        true); //Screen-space line thickness
                }
            }
        }

        virtual FPrimitiveViewRelevance GetViewRelevance(
            const FSceneView* View) const override
        {
            FPrimitiveViewRelevance Result;
            
            Result.bDrawRelevance = IsShown(View) && View->Family->EngineShowFlags.Editor;
            Result.bDynamicRelevance = true;
            Result.bEditorPrimitiveRelevance = UseEditorCompositing(View);
            
            return Result;
        }

        virtual bool CanBeOccluded() const override
        {
            return false;
        }

        virtual uint32 GetMemoryFootprint() const override
        {
            return sizeof(*this) + Lines.GetAllocatedSize();
        }

        virtual SIZE_T GetTypeHash() const override
        {
            static size_t Unique;
            
            return reinterpret_cast<SIZE_T>(&Unique);
        }

    private:
        TArray<FPreviewLine> Lines;

        void Add(const FVector& A, 
            const FVector& B,
            const FLinearColor& Color, 
            float Thickness)
        {
            Lines.Add(FPreviewLine{A, B, Color, Thickness});
        }

        void AddRing(const FVector& Center, 
            const FVector& U,
            const FVector& V, 
            double Radius)
        {
            constexpr int32 Sides = 24;
            FVector Previous = Center + U * Radius;
            
            for (int32 I = 1; I <= Sides; ++I)
            {
                const double Angle = (2.0 * UE_PI * I) / Sides;
                const FVector Next = Center + Radius *
                    (U * FMath::Cos(Angle) + V * FMath::Sin(Angle));
                
                Add(Previous, Next, FLinearColor::Red, 1.5f);
                
                Previous = Next;
            }
        }
    };
}
#endif // WITH_EDITOR

UBezierCurvePreviewComponent::UBezierCurvePreviewComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    SetHiddenInGame(true);
    CastShadow = false;

#if WITH_EDITORONLY_DATA
    bUseEditorCompositing = true;
#endif

    //A new component immediately shows a curve instead of an empty viewport.
    FBezierCurvePreviewPoint A;
    A.Tangent = FVector(100, 100, 0);

    FBezierCurvePreviewPoint B;
    B.Position = FVector(300, 0, 0);
    B.Tangent = FVector(100, -100, 0);

    ControlPoints = { A, B };
}

FPrimitiveSceneProxy* UBezierCurvePreviewComponent::CreateSceneProxy()
{
#if WITH_EDITOR
    if (!ControlPoints.IsEmpty())
    {
        return new FBezierCurvePreviewProxy(this);
    }
#endif
    return nullptr;
}

FBoxSphereBounds UBezierCurvePreviewComponent::CalcBounds(
    const FTransform& LocalToWorld) const
{
    FBox Box(ForceInit);
    
    for (const FBezierCurvePreviewPoint& Point : ControlPoints)
    {
        Box += Point.Position;
        Box += Point.Position + Point.Tangent;
        Box += Point.Position - Point.Tangent;
    }

    if (!Box.IsValid)
    {
        Box += FVector::ZeroVector;
    }

    //Cubics stay inside the convex hull of their four Bézier controls.
    //Including handle endpoints also keeps the green indicators in bounds.
    Box = Box.ExpandBy(FMath::Max(0.1, double(PointRadius)));
    
    return FBoxSphereBounds(Box).TransformBy(LocalToWorld);
}

void UBezierCurvePreviewComponent::RefreshPreview()
{
    UpdateBounds();
    
    MarkRenderStateDirty();
}

#if WITH_EDITOR
void UBezierCurvePreviewComponent::PostEditChangeProperty(
    FPropertyChangedEvent& PropertyChangedEvent)
{
    //Super can reconstruct Blueprint-created components. Refresh this
    //instance before that happens; a replacement builds its own proxy.
    RefreshPreview();
    
    Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

