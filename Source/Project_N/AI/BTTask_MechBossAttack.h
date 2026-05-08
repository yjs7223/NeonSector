// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_MechBossAttack.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API UBTTask_MechBossAttack : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UBTTask_MechBossAttack();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
