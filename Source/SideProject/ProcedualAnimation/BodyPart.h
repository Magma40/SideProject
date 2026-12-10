#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "BodyPart.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SIDEPROJECT_API UBodyPart : public USceneComponent
{
	GENERATED_BODY()
	
	//FUNCTIONS:
public:
	virtual void OnRegister() override;
	
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
	
	//~ Begin Getters & Setters
	void SetMeshComponent(UStaticMesh* InMesh) const
	{
		if (IsValid(InMesh) && IsValid(MeshComponent))
		{
			MeshComponent->SetStaticMesh(InMesh);
		}
	}
	
	void SetVisualScale(const FVector& InScale) const
	{
		if (IsValid(MeshComponent))
		{
			MeshComponent->SetRelativeScale3D(InScale);
		}
	}
	
	void SetMaterial(UMaterialInterface* InMaterial) const
	{
		if (IsValid(MeshComponent))
		{
			MeshComponent->SetMaterial(0, InMaterial);
		}
	}
	//~ End Getters & Setters

	//FIELDS:
private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MeshComponent = nullptr;
};
