// Fill out your copyright notice in the Description page of Project Settings.

#include "BTDecorator_CanAttack.h"

#include "AIController.h"
#include "PlayerCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTDecorator_CanAttack::UBTDecorator_CanAttack()
{
	NodeName = TEXT("CanAttack");
}

bool UBTDecorator_CanAttack::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController == nullptr)
	{
		return false;
	}

	APawn* AIPawn = AIController->GetPawn();
	if (AIPawn == nullptr)
	{
		return false;
	}

	APlayerCharacter* MyCharacter = Cast<APlayerCharacter>(
		OwnerComp.GetBlackboardComponent()->GetValueAsObject(TEXT("TargetActor"))
	);

	if (MyCharacter == nullptr)
	{
		return false;
	}

	// 먼저 공격 가능 거리 안에 있는지 확인
	const float AttackRange = OwnerComp.GetBlackboardComponent()->GetValueAsFloat(AttackRangeKey.SelectedKeyName);
	const float DistanceToTarget = MyCharacter->GetDistanceTo(AIPawn);

	if (DistanceToTarget > AttackRange)
	{
		return false;
	}

	// AI가 현재 바라보는 정면 방향 벡터
	const FVector ForwardVector = AIPawn->GetActorForwardVector();

	// AI 위치에서 타겟 위치로 향하는 방향 벡터
	FVector ToTarget = MyCharacter->GetActorLocation() - AIPawn->GetActorLocation();
	ToTarget.Z = 0.f; // 높이 차이는 무시하고 평면상 방향만 비교
	ToTarget = ToTarget.GetSafeNormal();

	// 내적 계산
	// 1에 가까울수록 정면, 0이면 옆, -1이면 뒤쪽
	const float Dot = FVector::DotProduct(ForwardVector, ToTarget);

	// 정면 판정 기준
	// 0.5f는 대략 정면 기준 약 60도 정도 범위
	const float FrontDotThreshold = 0.6f;

	const bool bIsInFront = (Dot >= FrontDotThreshold);

	return bIsInFront;
}