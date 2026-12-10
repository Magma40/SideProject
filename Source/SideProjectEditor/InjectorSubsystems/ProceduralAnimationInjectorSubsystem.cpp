// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProceduralAnimationInjectorSubsystem.h"

#include "ProcedualAnimation/MovingModel.h"
#include "Engine/Blueprint.h"
#include "Containers/Ticker.h"
#include "BlueprintEditor.h"

void UProceduralAnimationInjectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UAssetEditorSubsystem* AssetEditorSubsystem = Collection.InitializeDependency<UAssetEditorSubsystem>())
	{
		AssetEditorSubsystem->OnAssetEditorOpened().AddUObject(this, &UProceduralAnimationInjectorSubsystem::OnAssetOpened);
	}
}

void UProceduralAnimationInjectorSubsystem::Deinitialize()
{
	if (GEditor)
	{
		if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
		{
			AssetEditorSubsystem->OnAssetEditorOpened().RemoveAll(this);
		}
	}
	
	Super::Deinitialize();
}

void UProceduralAnimationInjectorSubsystem::OnAssetOpened(UObject* Asset)
{
	UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
	
	if (!Blueprint || 
		!Blueprint->GeneratedClass || 
		!Blueprint->GeneratedClass->IsChildOf<AActor>())
	{
		return;
	}

	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Blueprint](float DeltaTime) -> bool
	{
		if (!IsValid(Blueprint) || !GEditor)
		{
			return false;
		}

		if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
		{
			IAssetEditorInstance* EditorInstance = AssetEditorSubsystem->FindEditorForAsset(Blueprint, false);
			if (const FBlueprintEditor* BlueprintEditor = static_cast<FBlueprintEditor*>(EditorInstance))
			{
				if (AActor* PreviewActor = BlueprintEditor->GetPreviewActor())
				{
					if (PreviewActor->GetWorld())
					{
						if (UMovingModel* MovingModel = PreviewActor->GetComponentByClass<UMovingModel>())
						{
							MovingModel->BuildProceduralBodyParts(PreviewActor);
						}
					}
				}
			}
		}
		return false;
	}));
}