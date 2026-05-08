// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_MechBossAttack.h"

#include "MechBossAICharacter.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_MechBossAttack::UBTTask_MechBossAttack()
{
	NodeName = TEXT("MechBossAttack");
}

EBTNodeResult::Type UBTTask_MechBossAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController)
	{
		AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(OwnerComp.GetAIOwner()->GetPawn());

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
