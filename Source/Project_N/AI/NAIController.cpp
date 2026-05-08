// Fill out your copyright notice in the Description page of Project Settings.


#include "NAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY(NAIController)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(NAIController, Warning, TEXT(FMT), ##__VA_ARGS__);

ANAIController::ANAIController()
	: AttackRange(1600.f), AttackDamage(7.f), CanAttack(false)
{
	// BT 불러오기
	// /Script/AIModule.BehaviorTree'/Game/AI/BT_SoliderAI.BT_SoliderAI'
	static ConstructorHelpers::FObjectFinder<UBehaviorTree> BTAsset(TEXT("BehaviorTree'/Game/AI/BT_SoliderAI.BT_SoliderAI'"));

	if (BTAsset.Succeeded())
	{
		UE_LOG(NAIController, Log, TEXT("Load BT Succeeded"));
		BehaviorTree = BTAsset.Object;
	}
}

void ANAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (BehaviorTree)
	{
		// 비헤이비어 트리를 실행
		// 따로 BB(블랙보드)는 지정을 안해줘도 된다.
		// 왜냐하면 비헤이비어 트리랑 쌍을 이루기 때문에 자동으로 행동트리가 사용하는 BB는 AI컨트롤러가 자동으로 들고있는다.
		RunBehaviorTree(BehaviorTree);

		// 해당 행동트리가 가지고 있는 블랙보드에다가 데이터를 넣어준다.
		UBlackboardComponent* BlackBoard = GetBlackboardComponent();

		if (BlackBoard)
		{
			BlackBoard->SetValueAsFloat(TEXT("AttackRange"), AttackRange);
			BlackBoard->SetValueAsFloat(TEXT("AttackDamage"), AttackDamage);
			BlackBoard->SetValueAsBool(TEXT("CanAttack"), CanAttack);
		}
	}
}

void ANAIController::OnUnPossess()
{
	// 빙의가 해제되면 행동트리는 멈춘다.
	// BrainComponent - AI를 관리해주는 친구
	UBehaviorTreeComponent* BTComponent = Cast<UBehaviorTreeComponent>(BrainComponent);

	if (BTComponent)
	{
		BTComponent->StopTree();
	}

	// 멈춘 다음에 Super을 호출해주는 이유는 안전하게 멈추기 위해서이다.
	Super::OnUnPossess();
}

void ANAIController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANAIController, CanAttack);
}
