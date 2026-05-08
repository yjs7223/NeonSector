// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ShortRangeAttack.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API UBTTask_ShortRangeAttack : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UBTTask_ShortRangeAttack();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
