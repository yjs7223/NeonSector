// Fill out your copyright notice in the Description page of Project Settings.


#include "MechBossAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

DEFINE_LOG_CATEGORY(MechBossAIController)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(MechBossAIController, Warning, TEXT(FMT), ##__VA_ARGS__);

AMechBossAIController::AMechBossAIController()
	: AttackRange(500.f), AttackDamage(40.f)
{
	// BT 불러오기
	// /Script/AIModule.BehaviorTree'/Game/AI/MechBossAI/BT_MechBossAI.BT_MechBossAI'
	static ConstructorHelpers::FObjectFinder<UBehaviorTree> BTAsset(TEXT("BehaviorTree'/Game/AI/MechBossAI/BT_MechBossAI.BT_MechBossAI'"));

	if (BTAsset.Succeeded())
	{
		UE_LOG(MechBossAIController, Log, TEXT("Load BT Succeeded"));
		BehaviorTree = BTAsset.Object;
	}
}

void AMechBossAIController::OnPossess(APawn* InPawn)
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
			BlackBoard->SetValueAsBool(TEXT("IntroFinished"), false);
		}
	}
}

void AMechBossAIController::OnUnPossess()
{
	// 빙의가 해제되면 행동트리는 멈춘다.
	UBehaviorTreeComponent* BTComponent = Cast<UBehaviorTreeComponent>(BrainComponent);

	if (BTComponent)
	{
		BTComponent->StopTree();
	}

	Super::OnUnPossess();
}
