// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_Attack.h"

#include "NAICharacter.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Project_N/Actor/GunActor.h"

UBTTask_Attack::UBTTask_Attack()
{
	NodeName = TEXT("Attack");
}

EBTNodeResult::Type UBTTask_Attack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController)
	{
		ANAICharacter* AICharacter = Cast<ANAICharacter>(OwnerComp.GetAIOwner()->GetPawn());

		if (AICharacter)
		{
			AActor* TargetActor = Cast<AActor>(AIController->GetBlackboardComponent()->GetValueAsObject(FName("TargetActor")));
			if (TargetActor)
			{
				AICharacter->Server_FireAtTarget(TargetActor);
				return EBTNodeResult::Succeeded;
			}
		}
	}

	return EBTNodeResult::Failed;
}
