#include "CameraMovementCurve.h"
#include "Core/BezierCurve/BezierCurvePreviewComponent.h"

ACameraMovementCurve::ACameraMovementCurve()
{
    PrimaryActorTick.bCanEverTick = false;
    
    BezierCurvePreviewComponent = CreateDefaultSubobject<UBezierCurvePreviewComponent>(TEXT("BezierCurvePreviewComponent"));
    SetRootComponent(BezierCurvePreviewComponent);
}

void ACameraMovementCurve::BuildBezierCurve()
{
   check(IsValid(BezierCurvePreviewComponent));
    
    TArray<BezierCurve::FControlPoint> ControlPoints;
    
    for (const FBezierCurvePreviewPoint& PreviewControlPoint : BezierCurvePreviewComponent->GetControlPoints())
    {
        ControlPoints.Add(BezierCurve::FControlPoint(
            PreviewControlPoint.Position, 
            PreviewControlPoint.Tangent));
    }
    
    BuiltBezierCurve = BezierCurve::BuildBezierCurve(ControlPoints, 
        BezierCurvePreviewComponent->IsClosed(), 
        BezierCurvePreviewComponent->GetSegmentsPerCurve());
}