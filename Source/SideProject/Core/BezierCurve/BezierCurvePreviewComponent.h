#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "BezierCurvePreviewComponent.generated.h"

USTRUCT(BlueprintType)
struct FBezierCurvePreviewPoint
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, Category = "Bezier")
    FVector Position = FVector::ZeroVector;
    
    //Local-space handle offset, not a normalized direction.
    UPROPERTY(EditAnywhere, Category = "Bezier")
    FVector Tangent = FVector(100.0, 0.0, 0.0);
};

/// <summary>
/// Bezier-Curve Preview Component, add this component to any actor/component.
/// Will create a visualization of the Bezier-Curve.
/// Visualizers:
/// ControlPoints - Red ring spheres.
/// Curves - White lines.
/// Positive Tangents - Full green lines.
/// Negative Tangents - Dashed green lines
/// </summary>
UCLASS(ClassGroup = (Bezier), meta = (BlueprintSpawnableComponent))
class UBezierCurvePreviewComponent : public UPrimitiveComponent
{
    GENERATED_BODY()
    
    //FUNCTIONS:
public:
    UBezierCurvePreviewComponent();
    
    //Call once after changing points or preview settings from C++.
    void RefreshPreview();
    
    virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
    
    virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
    
#if WITH_EDITOR
    virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
    
    //~Begin Getters & Setters
    //Get the Control Points of this bezier-curve.
    FORCEINLINE const TArray<FBezierCurvePreviewPoint>& GetControlPoints() const
    {
        return ControlPoints;
    }
    
    //Get if the bezier should wrap itself to be closed.
    FORCEINLINE bool IsClosed() const
    {
        return bIsClosed;
    }
    
    //Get the segments per curve.
    FORCEINLINE int32 GetSegmentsPerCurve() const
    {
        return SegmentsPerCurve;
    }
    
    //Get the radius of the Control Points.
    FORCEINLINE float GetPointRadius() const
    {
        return PointRadius;
    }
    
    //Get the length of the Dashed lines.
    FORCEINLINE float GetDashLength() const
    {
        return PointRadius;
    }
    
    //~End Getters & Setters
    
    //FIELDS:    
protected:
    //The bezier-curve.
    UPROPERTY(EditAnywhere, Category = "Bezier")
    TArray<FBezierCurvePreviewPoint> ControlPoints;
    
    //Should the bezier-curve wrap itself closed?
    UPROPERTY(EditAnywhere, Category = "Bezier")
    bool bIsClosed = false;
    
    //How many segments should each curve be able to have?
    //Note, having riduculs amount of segments will tank performance.
    UPROPERTY(EditAnywhere, Category = "Bezier|Preview", meta = (ClampMin ="2", ClampMax = "256"))
    int32 SegmentsPerCurve = 32;
    
    //What radius should the ControlPoint's visualization will have.
    UPROPERTY(EditAnywhere, Category = "Bezier|Preview", meta = (ClampMin ="0.1", Units = "cm"))
    float PointRadius = 5.0f;
    
    //What should the length for the negative tangent of each ControlPoint be?
    UPROPERTY(EditAnywhere, Category = "Bezier|Preview", meta = (ClampMin ="0.1", Units = "cm"))
    float DashLength = 10.0f;
};
