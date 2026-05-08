// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_SpikanAttack.h"

#include "AIController.h"
#include "SpikanAICharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_SpikanAttack::UBTTask_SpikanAttack()
{
	NodeName = TEXT("SpikanAttack");
}

EBTNodeResult::Type UBTTask_SpikanAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController)
	{
		ASpikanAICharacter* AICharacter = Cast<ASpikanAICharacter>(OwnerComp.GetAIOwner()->GetPawn());

		if (AICharacter)
		{
			AActor* TargetActor = Cast<AActor>(AIController->GetBlackboardComponent()->GetValueAsObject(FName("TargetActor")));
			if (TargetActor)
			{
				AIController->SetFocus(TargetActor, EAIFocusPriority::Gameplay);
				AICharacter->FaceTargetActor(TargetActor);
				AICharacter->Server_PlayRandomAttack();
				AICharacter->ScheduleClearAttackFocus();
				return EBTNodeResult::Succeeded;
			}
		}
	}

	return EBTNodeResult::Failed;
}
