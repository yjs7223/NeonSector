// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_SpikanAttack.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API UBTTask_SpikanAttack : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UBTTask_SpikanAttack();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
