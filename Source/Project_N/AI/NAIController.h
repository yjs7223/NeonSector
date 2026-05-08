// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "NAIController.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(NAIController, Log, All);

/**
 * 
 */
UCLASS()
class PROJECT_N_API ANAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	ANAIController();

	// 빙의
	// 어떤 폰에 컨트롤러가 빙의되었을때 호출되는 함수
	virtual void OnPossess(APawn* InPawn) override;

	// 빙의가 해제됬을때
	virtual void OnUnPossess() override;

	// AI 능력치들
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIState")
	float AttackRange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIState")
	float AttackDamage;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "AIState")
	bool CanAttack;

protected:
	// 사용할 행동트리 BT
	UPROPERTY(BlueprintReadWrite, Category = "AI")
	class UBehaviorTree* BehaviorTree;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
};
