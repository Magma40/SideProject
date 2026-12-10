#pragma once

#include "CoreMinimal.h"
#include "ActionStack/ActionStack.h"
#include "ActionCameraDefaultMovement.generated.h"

class ACameraManagerMain;
struct FInputActionValue;
class AMainCharacter;
class APlayerCamera;

UCLASS()
class SIDEPROJECT_API UActionCameraDefaultMovement : public UAction
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnBegin(bool bFirstTime) override;
	
	virtual void OnUpdate(float DeltaTime) override;
	
	virtual bool IsDone() const override { return false; }
	
	void LimitLookRangeForCamera(const FInputActionValue& Value);
	
	void LimitMoveRangeForCamera();
	
protected:
	virtual void Init(TInstancedStruct<FActionDependency>& Dependency) override;
	
	//FIELDS:
private:
	UPROPERTY(Transient)
	TObjectPtr<AMainCharacter> OwnerCharacter = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<APlayerCamera> PlayerCamera = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<APlayerController> PlayerController = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UInputDeviceSubsystem> InputDeviceSubsystem = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<ACameraManagerMain> CameraManager = nullptr;
	
	float RotationLimit = 45.0f;
	
	float SliderMoveSpeed = 100.0f;
	
	float BaseLookYaw = 0.0f;
	
	float LookYawOffset = 0.0f;
	
	float LookPitchOffset = 0.0f;
};