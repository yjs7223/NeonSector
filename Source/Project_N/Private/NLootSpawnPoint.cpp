// Fill out your copyright notice in the Description page of Project Settings.


#include "NLootSpawnPoint.h"
#include "NWorldItem.h"
#include "Engine/World.h"

// Sets default values
ANLootSpawnPoint::ANLootSpawnPoint()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
}

// Called when the game starts or when spawned
void ANLootSpawnPoint::BeginPlay()
{
	Super::BeginPlay();

	//게임 시작하자마자 아이템 생성
	if (HasAuthority())
	{
		SpawnLoot();
	}
}

// Called every frame
void ANLootSpawnPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANLootSpawnPoint::SpawnLoot()
{

	// 스폰 확률 체크
	if (FMath::FRand() > SpawnChance)
	{
		return; // 실패하면? → 해당 위치에 아무것도 안 뜸
	}

	//아이템 리스트가 없으면 스폰 X
	if (LootItems.Num() == 0 || !WorldItemClass)
		return;

	//아이템 구조체에서 아이템을 고름
	UNItemDefinition* SelectedItem = GetRandomLoot();

	//아이템 없으면 스폰 안함
	if (!SelectedItem)
		return;

	const FTransform SpawnTransform(
		GetActorRotation(),
		GetActorTransform().TransformPositionNoScale(SpawnOffset),
		FVector::OneVector);

	ANWorldItem* Item = GetWorld()->SpawnActorDeferred<ANWorldItem>(
		WorldItemClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	//해당 아이템 메시 설정 및 갯수 설정
	if (Item)
	{
		Item->SetSnapToGroundEnabled(bSnapSpawnedItemToGround);
		Item->FinishSpawning(SpawnTransform);
		Item->InitItem(SelectedItem);
	}
}

UNItemDefinition* ANLootSpawnPoint::GetRandomLoot()
{
	//전체 확률
	float TotalWeight = 0.f;

	// 전체 확률 계산
	for (auto Item : LootItems)
	{
		if (!Item) continue;
		TotalWeight += GetRarityWeight(Item->ItemRarity);
	}

	//확률 못 잡으면 return;
	if (TotalWeight <= 0.f)
	{
		return nullptr;
	}

	// 랜덤 값
	float Rand = FMath::FRandRange(0.f, TotalWeight);

	float Acc = 0.f;

	//확률 구간을 나눠놓고 그 안에 Rand가 들어가면 선택
	for (auto Item : LootItems)
	{
		if (!Item) continue;

		Acc += GetRarityWeight(Item->ItemRarity);

		if (Rand <= Acc)
		{
			return Item;
		}
	}
	return nullptr;
}

//아이템 희귀도에 따라 확률 설정, 희귀도가 높을수록 확률이 낮음
float ANLootSpawnPoint::GetRarityWeight(ENItemRarity Rarity)
{
	switch (Rarity)
	{
		case ENItemRarity::Common: return 72.f;
		case ENItemRarity::Rare: return 20.5f;
		case ENItemRarity::Unique: return 6.f;
		case ENItemRarity::Epic: return 1.5f;
		default: return 1.f;
	}
}
