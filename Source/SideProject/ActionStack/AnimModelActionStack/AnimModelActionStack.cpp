#include "AnimModelActionStack.h"
#include "AnimModelActions/ActionAnimModelMovingMovement.h"

void UAnimModelActionStack::InitializeBaseActions()
{
	Super::InitializeBaseActions();
	
	PushAction(UActionAnimModelMovingMovement::StaticClass());
}