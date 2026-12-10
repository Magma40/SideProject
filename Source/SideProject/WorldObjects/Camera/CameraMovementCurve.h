#pragma once

#include "CoreMinimal.h"
#include "Core/BezierCurve/BezierCurve.h"
#include "CameraMovementCurve.generated.h"

class UBezierCurvePreviewComponent;

UCLASS()
class ACameraMovementCurve : public AActor
{
    GENERATED_BODY()
    
    //FUNCTIONS:
public:
    ACameraMovementCurve();
    
    void BuildBezierCurve();
    
    //~Begin Getters & Setters
    FORCEINLINE UBezierCurvePreviewComponent* GetBezierCurvePreviewComponent() const
    {
        return BezierCurvePreviewComponent;
    }
    
    FORCEINLINE const BezierCurve::FBuiltCurve& GetBuiltBezierCurve() const
    {
        return BuiltBezierCurve;
    }
    //~End Getters & Setters
    
    //FIELDS:
private:
    UPROPERTY(EditAnywhere)
    TObjectPtr<UBezierCurvePreviewComponent> BezierCurvePreviewComponent = nullptr;
    
    BezierCurve::FBuiltCurve BuiltBezierCurve; 
};