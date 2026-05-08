#include "BTTask_FindPatrolPos.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_FindPatrolPos::UBTTask_FindPatrolPos()
{
	NodeName = TEXT("Random Find Patrol Pos");
}

EBTNodeResult::Type UBTTask_FindPatrolPos::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		UE_LOG(LogTemp, Warning, TEXT("BTTask_FindPatrolPos: AIController is null"));
		return EBTNodeResult::Failed;
	}

	APawn* AIPawn = AIController->GetPawn();
	if (!AIPawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("BTTask_FindPatrolPos: AIPawn is null"));
		return EBTNodeResult::Failed;
	}

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		UE_LOG(LogTemp, Warning, TEXT("BTTask_FindPatrolPos: BlackboardComp is null"));
		return EBTNodeResult::Failed;
	}

	const FVector OriginPos = AIPawn->GetActorLocation();

	UNavigationSystemV1* NaviSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(AIPawn->GetWorld());
	if (!NaviSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("BTTask_FindPatrolPos: NaviSystem is null"));
		return EBTNodeResult::Failed;
	}

	FNavLocation NextPos;
	const bool bFound = NaviSystem->GetRandomReachablePointInRadius(OriginPos, SearchRadius, NextPos);

	if (bFound)
	{
		BlackboardComp->SetValueAsVector(PatrolPosKey.SelectedKeyName, NextPos.Location);

		UE_LOG(LogTemp, Warning, TEXT("BTTask_FindPatrolPos: Found Patrol Pos = %s"), *NextPos.Location.ToString());
		return EBTNodeResult::Succeeded;
	}

	//UE_LOG(LogTemp, Warning, TEXT("BTTask_FindPatrolPos: Failed to find patrol position"));
	return EBTNodeResult::Failed;
}