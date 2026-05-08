// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "AISpawnRow.generated.h"

USTRUCT(BlueprintType)
struct FAISpawnRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	// 스폰할 AI 클래스
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> AIClass;

	// 총 몇 마리 생성할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SpawnCount = 1;

	// 첫 스폰 위치
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector SpawnLocation = FVector::ZeroVector;

	// 첫 스폰 회전값
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator SpawnRotation = FRotator::ZeroRotator;

	// 한 마리 스폰 후 다음 마리 스폰까지의 간격
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpawnInterval = 1.0f;

	// 스폰 위치를 조금씩 흩뿌릴 반경
	// 0이면 정확히 SpawnLocation에 생성
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RandomRadius = 0.f;
};
