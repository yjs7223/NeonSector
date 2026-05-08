// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "NInventoryComponent.h"
#include "NInteractableBase.h"
#include "NInteractCrate.generated.h"


class UBoxComponent;

USTRUCT(BlueprintType)
struct FFixedLootEntry
{
	GENERATED_BODY()

	// 아이템
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UNItemDefinition> Item;

	// 수량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1"))
	int32 Quantity = 1;
};

UCLASS()
class PROJECT_N_API ANInteractCrate : public ANInteractableBase
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANInteractCrate();

	//상자 열기
	UFUNCTION()
	void OpenCrate(APlayerCharacter* Player);

	//상자 닫기
	void CloseCrate();

	//블루 프린트 상자 열기
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OpenCrate();

	//블루 프린트 상자 닫기
	UFUNCTION(BlueprintImplementableEvent)
	void BP_CloseCrate();

	//상자 UI를 열면서 상자 슬롯 초기화
	UFUNCTION(Client, Reliable)
	void Client_OpenCrateInventory(APlayerCharacter* Player, const TArray<FItemSlot>& Slots, int32 p_SlotCount);

	//캐릭터 상호작용
	virtual void Interact(ACharacter* Player) override;
	virtual FString GetInteractObjectName() const override;

	virtual bool IsLocked() const override { return bLocked; }
	virtual FName GetRequiredKeyID() const override { return RequiredKeyID; }

	//기본 아이템 지급하는 상자 관련 함수
	void ConfigureStarterCrate(FName CurrentSpawnTag, int32 PlayerCount);
protected:
	void StartRevealSequence();
	void ScheduleNextReveal();
	void RevealNextSlot();
	void SyncCrateInventoryToCurrentUser();
	float GetRevealDelayForSlot(int32 SlotIndex);

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


protected:
	//스태틱 메시
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> CrateMesh;

	//스켈리탈 메시
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)

	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	//인벤토리 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UNInventoryComponent* CrateInventory;

	//어떤 아이템 상자인지 분류
	UPROPERTY(EditAnywhere, Category = "Loot")
	UDataTable* LootTable;

	//해당 상자 이름
	UPROPERTY(EditAnywhere, Category = "Loot")
	FName LootRowName;

	// UI에 표시할 상자 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot|UI")
	FText CrateDisplayName;

	//최소 스폰되는 아이템 등급 설정
	UPROPERTY(EditAnywhere, Category = "Loot")
	ENItemRarity MinRarity = ENItemRarity::Common;

	//상자 열었을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> OpenSound;

	//상자 닫았을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> CloseSound;

	//상자 잠겼을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> LockSound;
	
	//상자 잠금 해제 시 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> UnLockSound;

	//사운드 어테뉴에이션,이게 있어야만 거리별 사운드 음량을 다르게 나타낼수 있음
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundAttenuation> AttenuationSettings;

	TArray<int32> PendingRevealSlotIndices;
	FTimerHandle RevealNextSlotTimerHandle;

	//상자 잠금 확인
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bLocked = false;

	//잠금 해제 시 해당 키 값이 필요함
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RequiredKeyID;

	//RepNotify 상자 열었는지 작동 여부
	UPROPERTY(ReplicatedUsing = OnRep_CrateOpen)
	bool bCrateOpen = false;

	UFUNCTION()
	void OnRep_CrateOpen();

	//상자 열리는 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayOpenSound();

	//상자 닫히는 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayCloseSound();

	//상자 잠김 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayLockSound();

	//상자 잠금 해제 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayUnLockSound();

	//상자를 연 사람만 애니메이션이 작동되게 하는 플레이어 오브젝트
	UPROPERTY()
	APlayerCharacter* CurrentUser = nullptr;

	// 확정 아이템 사용 여부
	UPROPERTY(EditAnywhere, Category = "Loot")
	bool bUseFixedLoot = false;

	// 확정 아이템 리스트
	UPROPERTY(EditAnywhere, Category = "Loot")
	TArray<FFixedLootEntry> FixedItems;

	// 확정 아이템 후 랜덤 추가 여부
	UPROPERTY(EditAnywhere, Category = "Loot")
	bool bAddRandomLootAfterFixed = false;

	//스폰 태그, 플레이어가 스폰했을때 스폰 위치 태그에 따라 상자가 스폰함
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StarterCrate")
	FName SpawnTag = NAME_None;

	//최소 인원, 만일 스폰인원이 2명이라면 2개의 상자가 스폰함
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StarterCrate", meta = (ClampMin = "1"))
	int32 MinPlayerCountToEnable = 1;

	//기본아이템을 지급하는 상자인지?
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StarterCrate")
	bool bStarterCrate = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StarterCrate")
	bool bCrateEnabled = true;

	//상자 하이드, 콜리전 처리하기 
	void SetCrateEnabled(bool bEnabled);

private:
	//상자 안의 아이템을 생성하는 함수
	void GenerateLoot();

	//상자 안의 아이템이 생성됬는지 확인하는 변수, false면 생성, true는 생성 안함
	bool bLootGenerated = false;

	//상자 열었을때 검색 시간
	float SearchTime = 1.f;

	//아이템 희귀도에 따라 확률 설정
	float GetRarityWeight(ENItemRarity Rarity);

	//아이템 희귀도에 따라 검색 시간 설정
	float GetSearchTimeByRarity(ENItemRarity Rarity);

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;


};
