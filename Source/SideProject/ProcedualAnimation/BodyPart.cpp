#include "BodyPart.h"

void UBodyPart::OnRegister()
{
	Super::OnRegister();
	
	AActor* Owner = GetOwner();
	
	if (!IsValid(Owner))
	{
		return;
	}

	if (!IsValid(MeshComponent))
	{
		MeshComponent = NewObject<UStaticMeshComponent>(Owner,
			NAME_None, 
			RF_Transactional);

		MeshComponent->SetCollisionProfileName("NoCollision");
		
		MeshComponent->SetupAttachment(this);
		Owner->AddInstanceComponent(MeshComponent);
		
		MeshComponent->RegisterComponent();
	}
}

void UBodyPart::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	if (IsValid(MeshComponent))
	{
		if (AActor* Owner = GetOwner())
		{
			Owner->RemoveInstanceComponent(MeshComponent);
		}
		
		MeshComponent->DestroyComponent();
		MeshComponent = nullptr;
	}
	
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}