// Fill out your copyright notice in the Description page of Project Settings.


#include "ShortRangeAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

DEFINE_LOG_CATEGORY(ShortRangeAIController)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(ShortRangeAIController, Warning, TEXT(FMT), ##__VA_ARGS__);

AShortRangeAIController::AShortRangeAIController()
	: AttackRange(200.f), AttackDamage(20.f)
{
	// BT 불러오기
	// /Script/AIModule.BehaviorTree'/Game/AI/ShortRangeAI/BT_ShortRangeAI.BT_ShortRangeAI'
	static ConstructorHelpers::FObjectFinder<UBehaviorTree> BTAsset(TEXT("BehaviorTree'/Game/AI/ShortRangeAI/BT_ShortRangeAI.BT_ShortRangeAI'"));

	if (BTAsset.Succeeded())
	{
		UE_LOG(ShortRangeAIController, Log, TEXT("Load BT Succeeded"));
		BehaviorTree = BTAsset.Object;
	}
}

void AShortRangeAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (BehaviorTree)
	{
		// 비헤이비어 트리를 실행
		RunBehaviorTree(BehaviorTree);

		// 해당 행동트리가 가지고 있는 블랙보드에다가 데이터를 넣어준다.
		UBlackboardComponent* BlackBoard = GetBlackboardComponent();

		if (BlackBoard)
		{
			BlackBoard->SetValueAsFloat(TEXT("AttackRange"), AttackRange);
			BlackBoard->SetValueAsFloat(TEXT("AttackDamage"), AttackDamage);
		}
	}
}

void AShortRangeAIController::OnUnPossess()
{
	// 빙의가 해제되면 행동트리는 멈춘다.
	UBehaviorTreeComponent* BTComponent = Cast<UBehaviorTreeComponent>(BrainComponent);

	if (BTComponent)
	{
		BTComponent->StopTree();
	}

	Super::OnUnPossess();
}