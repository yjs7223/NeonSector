// Fill out your copyright notice in the Description page of Project Settings.


#include "AISpawnerActor.h"

#include "NavigationSystem.h"
#include "Components/SphereComponent.h"
#include "PlayerCharacter.h"
#include "Components/CapsuleComponent.h"

// Sets default values
AAISpawnerActor::AAISpawnerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	SetRootComponent(TriggerSphere);
	TriggerSphere->InitSphereRadius(TriggerRadius);
	ConfigureTriggerCollision();

	CurrentRowIndex = 0;
	CurrentSpawnedCount = 0;
}

// Called when the game starts or when spawned
void AAISpawnerActor::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(TriggerSphere))
	{
		TriggerSphere->SetSphereRadius(TriggerRadius);
		ConfigureTriggerCollision();
		TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &AAISpawnerActor::OnTriggerSphereBeginOverlap);
	}
}

void AAISpawnerActor::ConfigureTriggerCollision()
{
	if (!IsValid(TriggerSphere))
	{
		return;
	}

	// AI 스포너는 플레이어 감지만 필요하므로 총알/월드다이나믹/기타 액터와는 Overlap/Hit을 만들지 않는다.
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerSphere->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerSphere->SetGenerateOverlapEvents(true);
	TriggerSphere->SetNotifyRigidBodyCollision(false);
}

void AAISpawnerActor::StartSpawnSequence()
{
	if (bHasTriggeredSpawn)
	{
		return;
	}

	if (!SpawnDataTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnDataTable is not set"));
		return;
	}

	CachedRowNames = SpawnDataTable->GetRowNames();

	if (CachedRowNames.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No DataTable Row"));
		return;
	}

	CurrentRowIndex = 0;
	CurrentSpawnedCount = 0;
	bHasTriggeredSpawn = true;

	SpawnNextAI();
}

void AAISpawnerActor::OnTriggerSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bHasTriggeredSpawn || !HasAuthority())
	{
		return;
	}

	if (!IsValid(OtherActor) || !Cast<APlayerCharacter>(OtherActor))
	{
		return;
	}

	StartSpawnSequence();
}

void AAISpawnerActor::SpawnNextAI()
{
	if (!SpawnDataTable)
	{
		return;
	}

	if (!CachedRowNames.IsValidIndex(CurrentRowIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("All AI is Spawned"));
		return;
	}

	const FName CurrentRowName = CachedRowNames[CurrentRowIndex];
	const FAISpawnRow* SpawnRow = SpawnDataTable->FindRow<FAISpawnRow>(CurrentRowName, TEXT("AISpawnerActor"));

	if (!SpawnRow)
	{
		UE_LOG(LogTemp, Warning, TEXT("Row is not found : %s"), *CurrentRowName.ToString());
		MoveToNextRow();
		return;
	}

	if (!SpawnRow->AIClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AIClass is empty Row: %s"), *CurrentRowName.ToString());
		MoveToNextRow();
		return;
	}

	// 현재 Row에서 아직 SpawnCount만큼 생성 안 했으면 계속 생성
	if (CurrentSpawnedCount < SpawnRow->SpawnCount)
	{
		SpawnSingleAI(*SpawnRow);
		CurrentSpawnedCount++;

		// 아직 더 생성할 AI가 남아 있으면 같은 Row로 타이머 재호출
		if (CurrentSpawnedCount < SpawnRow->SpawnCount)
		{
			GetWorld()->GetTimerManager().SetTimer(
				SpawnTimerHandle,
				this,
				&AAISpawnerActor::SpawnNextAI,
				SpawnRow->SpawnInterval,
				false
			);
		}
		else
		{
			// 이 Row 생성이 끝났으면 다음 Row로 이동
			MoveToNextRow();
		}
	}
	else
	{
		MoveToNextRow();
	}
}

void AAISpawnerActor::MoveToNextRow()
{
	CurrentRowIndex++;
	CurrentSpawnedCount = 0;

	if (!CachedRowNames.IsValidIndex(CurrentRowIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("All Rows in DataTable are spawned"));
		return;
	}

 	// 다음 Row는 즉시 시작
	SpawnNextAI();
}

void AAISpawnerActor::SpawnSingleAI(const FAISpawnRow& SpawnRow)
{
	if (!GetWorld() || !SpawnRow.AIClass)
	{
		return;
	}

	const FVector FinalSpawnLocation = GetSpawnLocationWithRandomRadius(SpawnRow);
	const FRotator FinalSpawnRotation = SpawnRow.SpawnRotation;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* SpawnedAI = GetWorld()->SpawnActor<AActor>(
		SpawnRow.AIClass,
		FinalSpawnLocation,
		FinalSpawnRotation,
		SpawnParams
	);

	if (SpawnedAI)
	{
		UE_LOG(LogTemp, Warning, TEXT("AI Spawn Success : %s / Location : %s"),
			*SpawnedAI->GetName(),
			*FinalSpawnLocation.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AI Spawn Failed"));
	}
}

FVector AAISpawnerActor::GetSpawnLocationWithRandomRadius(const FAISpawnRow& SpawnRow) const
{
	// 기본 스폰 위치
	FVector BaseLocation = SpawnRow.SpawnLocation;

	// RandomRadius가 있으면 XY만 랜덤하게 퍼뜨린다.
	if (SpawnRow.RandomRadius > 0.0f)
	{
		const FVector2D Random2D = FMath::RandPointInCircle(SpawnRow.RandomRadius);
		BaseLocation.X += Random2D.X;
		BaseLocation.Y += Random2D.Y;
	}

	// 랜덤 XY 위치 기준으로 위에서 아래로 라인트레이스를 쏴서 실제 바닥 위치를 찾음
	const FVector TraceStart = BaseLocation + FVector(0.f, 0.f, 1000.f);
	const FVector TraceEnd = BaseLocation - FVector(0.f, 0.f, 2000.f);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.bTraceComplex = false;

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	// 바닥 후보 위치
	FVector CandidateLocation = BaseLocation;

	if (bHit)
	{
		CandidateLocation = HitResult.Location;
	}

	// NavMesh 위로 투영
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		UE_LOG(LogTemp, Warning, TEXT("NavigationSystem not found"));
		return BaseLocation;
	}

	FNavLocation NavLocation;
	const FVector QueryExtent(200.f, 200.f, 300.f);

	const bool bProjected = NavSys->ProjectPointToNavigation(
		CandidateLocation,
		NavLocation,
		QueryExtent
	);

	// NavMesh 위 점을 찾지 못하면 BaseLocation 반환
	if (!bProjected)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to project spawn point to NavMesh"));
		return BaseLocation;
	}

	FVector FinalLocation = NavLocation.Location;

	// Character 계열이면 캡슐 절반 높이만큼 올려서 발이 바닥에 닿게 보정
	if (SpawnRow.AIClass)
	{
		const ACharacter* DefaultCharacter = Cast<ACharacter>(SpawnRow.AIClass->GetDefaultObject());
		if (DefaultCharacter && DefaultCharacter->GetCapsuleComponent())
		{
			FinalLocation.Z += DefaultCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		}
	}

	return FinalLocation;
}

