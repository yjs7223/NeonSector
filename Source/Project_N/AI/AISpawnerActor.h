// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AISpawnRow.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "AISpawnerActor.generated.h"

UCLASS()
class PROJECT_N_API AAISpawnerActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AAISpawnerActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI Spawn")
	TObjectPtr<USphereComponent> TriggerSphere;

	// 스폰 데이터를 담고 있는 데이터 테이블
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI Spawn")
	class UDataTable* SpawnDataTable;

	// 플레이어가 이 반경 안으로 들어오면 스폰 시작
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI Spawn")
	float TriggerRadius = 800.f;

	// 한 번 스폰이 시작된 뒤 재트리거를 막기 위한 플래그
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI Spawn")
	bool bHasTriggeredSpawn = false;

	// 현재 처리중인 Row 인덱스
	int32 CurrentRowIndex;

	// 현재 Row에서 몇 마리까지 생성했는지
	int32 CurrentSpawnedCount;

	// 데이터 테이블 Row 이름 목록
	UPROPERTY()
	TArray<FName> CachedRowNames;

	// 현재 스폰 타이머 핸들
	FTimerHandle SpawnTimerHandle;

protected:
	UFUNCTION()
	void OnTriggerSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ConfigureTriggerCollision();

	// 데이터 테이블 스폰 시작
	void StartSpawnSequence();

	// 현재 Row를 기준으로 1마리 생성
	void SpawnNextAI();

	// 다음 Row로 이동
	void MoveToNextRow();

	// 실제 AI를 생성하는 함수
	void SpawnSingleAI(const FAISpawnRow& SpawnRow);

	// 랜덤 반경 포함 최종 위치 계산
	FVector GetSpawnLocationWithRandomRadius(const FAISpawnRow& SpawnRow) const;
};
