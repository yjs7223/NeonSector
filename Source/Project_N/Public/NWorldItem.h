// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NInteractableBase.h"
#include "NItemDefinition.h"
#include "ItemStructures.h"
#include "NWorldItem.generated.h"

class UBoxComponent;

UCLASS()
class PROJECT_N_API ANWorldItem : public ANInteractableBase
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANWorldItem();

protected:
	void SnapToGround();

	//아이템 스태틱 메시 (외형)
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Mesh;
	
	//상자 닫았을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> PickUpSound;

	//아이템 수량, 재료나 탄약 같은 건 여러개가 스폰될 수 있음
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ItemCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	bool bSnapToGroundEnabled = true;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;


	//어떤 아이템인지
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_ItemDef)
	UNItemDefinition* ItemDef;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated)
	FItemInstance StoredItemInstance;

	UFUNCTION()
	void OnRep_ItemDef();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	//아이템 획득 상호작용
	void Interact(class ACharacter* Player) override;

	//아이템 스폰할 때 호출, 월드에 보이는 메시 설정
	void InitItem(UNItemDefinition* NewItemDef);
	void InitItemInstance(const FItemInstance& NewItemInstance, UNItemDefinition* NewItemDef = nullptr);
	void SetSnapToGroundEnabled(bool bEnabled) { bSnapToGroundEnabled = bEnabled; }

	void SetItemCount(int32 NewItemCount);

	//플레이어와 가까이 닿으면 ui 아이템 이름 출력
	virtual FString GetInteractObjectName() const override;
	virtual FString GetInteractActionName() const override;
};
