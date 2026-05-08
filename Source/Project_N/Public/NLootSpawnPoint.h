// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NItemDefinition.h"
#include "NInteractable.h"
#include "NWorldItem.h"
#include "NLootSpawnPoint.generated.h"

class UBoxComponent;

UCLASS()
class PROJECT_N_API ANLootSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANLootSpawnPoint();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// 스폰할 수 있는 아이템 목록
	UPROPERTY(EditAnywhere)
	TArray<UNItemDefinition*> LootItems;

	// 스폰할 월드아이템 클래스
	UPROPERTY(EditAnywhere)
	TSubclassOf<ANWorldItem> WorldItemClass;

	// 해당 스폰 포인트에 아이템 스폰 확률(0~100%)
	UPROPERTY(EditAnywhere, Category = "Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SpawnChance = 1.0f;

	// 테이블/선반 같은 수동 배치 포인트는 스냅을 꺼서 에디터 위치를 그대로 사용한다.
	UPROPERTY(EditAnywhere, Category = "Loot")
	bool bSnapSpawnedItemToGround = true;

	// 스폰 포인트 기준 로컬 오프셋. 메시 피벗이 어긋난 아이템을 미세 조정할 때 사용한다.
	UPROPERTY(EditAnywhere, Category = "Loot")
	FVector SpawnOffset = FVector::ZeroVector;

	//아이템 루트 스폰
	void SpawnLoot();

	//아이템 랜덤 스폰
	UNItemDefinition* GetRandomLoot();

	//아이템 희귀도에 따라 확률 설정
	float GetRarityWeight(ENItemRarity Rarity);
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
