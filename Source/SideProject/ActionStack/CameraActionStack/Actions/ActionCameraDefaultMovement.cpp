#include "ActionStack/CameraActionStack/Actions/ActionCameraDefaultMovement.h"
#include "EnhancedInputComponent.h"
#include "EnhancedPlayerInput.h"
#include "Core/BezierCurve/BezierCurve.h"
#include "Core/BezierCurve/BezierCurvePreviewComponent.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GameFramework/InputSettings.h"
#include "Player/MainCharacter.h"
#include "WorldObjects/Camera/CameraManagerMain.h"
#include "WorldObjects/Camera/CameraMovementCurve.h"
#include "WorldObjects/Camera/PlayerCamera.h"

void UActionCameraDefaultMovement::Init(TInstancedStruct<FActionDependency>& Dependency)
{
	Super::Init(Dependency);
	
	FActionDependency& MutableDependency = Dependency.GetMutable();
	
	for (UObject* DependencyOBJ : MutableDependency.ActionDependencies)
	{
		if (AMainCharacter* FoundCharacter = Cast<AMainCharacter>(DependencyOBJ))
		{
			OwnerCharacter = FoundCharacter;
		}
		else if (APlayerCamera* FoundCamera = Cast<APlayerCamera>(DependencyOBJ))
		{
			PlayerCamera = FoundCamera;
		}
		else if (APlayerController* FoundPlayerController = Cast<APlayerController>(DependencyOBJ))
		{
			PlayerController = FoundPlayerController;
		}
		else if (UInputDeviceSubsystem* FoundInputSubsystem = Cast<UInputDeviceSubsystem>(DependencyOBJ))
		{
			InputDeviceSubsystem = FoundInputSubsystem;
		}
		else if (ACameraManagerMain* FoundCameraManager = Cast<ACameraManagerMain>(DependencyOBJ))
		{
			CameraManager = FoundCameraManager;
		}
	}
}

void UActionCameraDefaultMovement::OnBegin(const bool bFirstTime)
{
	Super::OnBegin(bFirstTime);
	
	check(IsValid(PlayerController));
	check(IsValid(PlayerCamera));
	
	PlayerController->SetViewTarget(PlayerCamera);
	
	check(IsValid(OwnerCharacter));

	const APlayerController* PC = Cast<APlayerController>(OwnerCharacter->GetController());
	check(IsValid(PC));

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PC->InputComponent);
	check(IsValid(Input));

	Input->BindAction(OwnerCharacter->GetLookAction(), ETriggerEvent::Triggered, this, &UActionCameraDefaultMovement::LimitLookRangeForCamera);
}

void UActionCameraDefaultMovement::OnUpdate(float DeltaTime)
{
	UAction::OnUpdate(DeltaTime);
	
	LimitMoveRangeForCamera();
}

void UActionCameraDefaultMovement::LimitLookRangeForCamera(const FInputActionValue& Value)
{
	check(IsValid(PlayerController));
	check(IsValid(InputDeviceSubsystem));
	
	FVector2D LookInput = Value.Get<FVector2D>();

	//Check if player is using controller, if so, invert look input Y.
	//Note that this should probably be done through input mapping in blueprint.
	const FPlatformUserId UserId = PlayerController->GetPlatformUserId();
	const FHardwareDeviceIdentifier Device =
		InputDeviceSubsystem->GetMostRecentlyUsedHardwareDevice(UserId);

	if (Device.PrimaryDeviceType == EHardwareDevicePrimaryType::Gamepad)
	{
		LookInput.Y *= -1.0f;
	}

	//Retains existing sensitivity and input scaling.
	const float Step = 50.0f * GetWorld()->GetDeltaSeconds();

	LookYawOffset = FMath::Clamp(
		LookYawOffset + LookInput.X * Step, 
		-RotationLimit, 
		RotationLimit);

	LookPitchOffset = FMath::Clamp(
		LookPitchOffset + LookInput.Y * Step, 
		-RotationLimit, 
		RotationLimit);
}

void UActionCameraDefaultMovement::LimitMoveRangeForCamera()
{
	check(IsValid(CameraManager));
	check(IsValid(OwnerCharacter));
	check(IsValid(PlayerCamera));

	const ACameraMovementCurve* CurveActor = CameraManager->GetCurrentCameraMovementCurve();
	
	if (!IsValid(CurveActor))
	{
		return;
	}

	const FTransform CurveToWorld =
		CurveActor->GetBezierCurvePreviewComponent()->GetComponentTransform();
	const FVector PlayerLocation = OwnerCharacter->GetActorLocation();

	BezierCurve::FCurveSample Sample;
	
	if (!BezierCurve::FindClosestPointXY(
			CurveActor->GetBuiltBezierCurve(), 
			CurveToWorld, 
			PlayerLocation, 
			Sample))
	{
		return;
	}

	const FVector CameraLocation = CurveToWorld.TransformPosition(Sample.Position);
	const FVector ToPlayer = PlayerLocation - CameraLocation;

	//Inside a 1 cm horizontal dead zone, keep the last valid yaw.
	if (ToPlayer.SizeSquared2D() > 1.0)
	{
		BaseLookYaw = ToPlayer.Rotation().Yaw;
	}

	const FRotator StartRotation = PlayerCamera->GetStartCameraTransform().Rotator();
	
	const FRotator CameraRotation(
		StartRotation.Pitch + LookPitchOffset,
		BaseLookYaw + LookYawOffset,
		StartRotation.Roll);

	PlayerCamera->SetActorLocationAndRotation(CameraLocation, CameraRotation);
}