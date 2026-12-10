
#pragma once

#include "CoreMinimal.h"
#include "CameraManagerMain.generated.h"

class ACameraMovementCurve;
class UCameraActionStack;
class APlayerCamera;
struct FActionDependency;

UCLASS()
class SIDEPROJECT_API ACameraManagerMain : public AActor
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	//~ Begin Getters & Setters
	FORCEINLINE ACameraMovementCurve* GetCurrentCameraMovementCurve() const
	{
		return CurrentCameraMovementCurve;
	}
	
	FORCEINLINE void SetCurrentCameraMovementCurve(ACameraMovementCurve* InNewCurrentMovementCurve)
	{
		CurrentCameraMovementCurve = InNewCurrentMovementCurve;
	}
	//~End Getters & Setters
	
protected:
	virtual void BeginPlay() override;

	//FIELDS:
protected:
	UPROPERTY(EditAnywhere, Category= "CameraManager")
	TArray<TObjectPtr<ACameraMovementCurve>> CameraMovementCurves;
	
	UPROPERTY(EditAnywhere, Category = "CameraManager") 
	TArray<TInstancedStruct<FActionDependency>> ActionDependencies;
	
private:
	UPROPERTY(Transient) 
	TObjectPtr<APlayerCamera> PlayerCamera = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UCameraActionStack> CameraActionStack = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<ACameraMovementCurve> CurrentCameraMovementCurve = nullptr;
};