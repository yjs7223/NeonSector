// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_SetMoveSpeed.h"

#include "AIController.h"
#include "ShortRangeAICharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

UBTTask_SetMoveSpeed::UBTTask_SetMoveSpeed()
{
	NodeName = TEXT("SetMoveSpeed");
}

EBTNodeResult::Type UBTTask_SetMoveSpeed::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!IsValid(AIController))
	{
		return EBTNodeResult::Failed;
	}

	APawn* AIPawn = AIController->GetPawn();
	if (!IsValid(AIPawn))
	{
		return EBTNodeResult::Failed;
	}

	ACharacter* AICharacter = Cast<ACharacter>(AIPawn);
	if (!IsValid(AICharacter))
	{
		return EBTNodeResult::Failed;
	}

	UCharacterMovementComponent* MoveComp = AICharacter->GetCharacterMovement();
	if (!IsValid(MoveComp))
	{
		return EBTNodeResult::Failed;
	}

	MoveComp->MaxWalkSpeed = NewMoveSpeed;

	return EBTNodeResult::Succeeded;
}
