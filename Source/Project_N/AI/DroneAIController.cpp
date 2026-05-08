// Fill out your copyright notice in the Description page of Project Settings.


#include "DroneAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

DEFINE_LOG_CATEGORY(DroneAIController)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(DroneAIController, Warning, TEXT(FMT), ##__VA_ARGS__);

ADroneAIController::ADroneAIController()
	: AttackDamage(50.f)
{
	// BT 불러오기
	// /Script/AIModule.BehaviorTree'/Game/AI/DroneAI/BT_DroneAI.BT_DroneAI'
	static ConstructorHelpers::FObjectFinder<UBehaviorTree> BTAsset(TEXT("BehaviorTree'/Game/AI/DroneAI/BT_DroneAI.BT_DroneAI'"));

	if (BTAsset.Succeeded())
	{
		UE_LOG(DroneAIController, Log, TEXT("Load BT Succeeded"));
		BehaviorTree = BTAsset.Object;
	}
}

void ADroneAIController::OnPossess(APawn* InPawn)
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
			BlackBoard->SetValueAsFloat(TEXT("AttackDamage"), AttackDamage);
		}
	}
}

void ADroneAIController::OnUnPossess()
{
	// 빙의가 해제되면 행동트리는 멈춘다.
	UBehaviorTreeComponent* BTComponent = Cast<UBehaviorTreeComponent>(BrainComponent);

	if (BTComponent)
	{
		BTComponent->StopTree();
	}

	Super::OnUnPossess();
}
