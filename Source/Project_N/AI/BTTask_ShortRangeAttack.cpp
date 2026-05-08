// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_ShortRangeAttack.h"

#include "AIController.h"
#include "ShortRangeAICharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_ShortRangeAttack::UBTTask_ShortRangeAttack()
{
	NodeName = TEXT("ShortRangeAttack");
}

EBTNodeResult::Type UBTTask_ShortRangeAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController)
	{
		AShortRangeAICharacter* AICharacter = Cast<AShortRangeAICharacter>(OwnerComp.GetAIOwner()->GetPawn());

		if (AICharacter)
		{
			AActor* TargetActor = Cast<AActor>(AIController->GetBlackboardComponent()->GetValueAsObject(FName("TargetActor")));
			if (TargetActor)
			{
				AICharacter->Server_PlayDefaultAttack();
				return EBTNodeResult::Succeeded;
			}
		}
	}

	return EBTNodeResult::Failed;
}
