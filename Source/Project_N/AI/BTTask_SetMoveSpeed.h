// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_SetMoveSpeed.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API UBTTask_SetMoveSpeed : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UBTTask_SetMoveSpeed();

protected:
	// 설정할 이동 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float NewMoveSpeed = 300.f;

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
