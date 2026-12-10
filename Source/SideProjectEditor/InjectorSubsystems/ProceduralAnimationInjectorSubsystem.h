// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "ProceduralAnimationInjectorSubsystem.generated.h"

UCLASS()
class SIDEPROJECTEDITOR_API UProceduralAnimationInjectorSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

	//FUNCTIONS:
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void OnAssetOpened(UObject* Asset);
};