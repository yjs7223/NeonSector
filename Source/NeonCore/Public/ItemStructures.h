// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NItemTypes.h"
#include "GameplayTagContainer.h"
#include "ItemStructures.generated.h"

//아이템 인스턴스 구조체(NItemDefinition과 치환)
USTRUCT(BlueprintType)
struct FItemInstance
{
	GENERATED_BODY()

public:
	//stableID값 받을 공간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName DefId;

	//GUID값 저장
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FGuid InstanceId;

	//아이템 갯수
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Quantity = -1;

	//내구도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	float Durability = 0.f;

public:
	FORCEINLINE bool IsValid() const
	{
		return !DefId.IsNone() && Quantity > 0;
	}

	FORCEINLINE void EnsureGuid()
	{
		if (!InstanceId.IsValid())
		{
			InstanceId = FGuid::NewGuid();
		}
	}

	FORCEINLINE void Clear()
	{
		DefId = NAME_None;
		Quantity = -1;
		InstanceId.Invalidate();
		Durability = 0.f;
	}
};

//아이템 슬롯 구조체
USTRUCT(BlueprintType)
struct FItemSlot
{
	GENERATED_BODY()

public:
	//item인스턴스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	FItemInstance Item;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	int32 SlotIndex = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	ENEquipType SlotEquipType = ENEquipType::None;

	//슬롯에 아이템 존재 여부
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	bool bOccupied = false;

	//아이템 식별여부
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	bool bIdentified = false;

public:
	FORCEINLINE bool IsEmpty() const { return !bOccupied || !Item.IsValid(); }

	FORCEINLINE void Clear()
	{
		bOccupied = false;
		Item.Clear();
	}

	FORCEINLINE void SetItem(const FItemInstance& NewItem)
	{
		bOccupied = NewItem.IsValid();
		Item = NewItem;
	}

	FORCEINLINE void SetItem(const FItemInstance& NewItem, int32 NewIndex)
	{
		bOccupied = NewItem.IsValid();
		SlotIndex = NewIndex;
		Item = NewItem;
	}

	FORCEINLINE void SetEquipType(ENEquipType p_type)
	{
		SlotEquipType = p_type;
	}

	FORCEINLINE FName GetDefId() const
	{
		return bOccupied ? Item.DefId : NAME_None;
	}

	FORCEINLINE void ReduceQuantity(int32 p_Amount) 
	{
		Item.Quantity -= p_Amount;
		if (Item.Quantity < 0)
		{
			Item.Quantity = 0;
		}

		return;
	}

	FORCEINLINE void IncreaseQuantity(int32 p_Amount)
	{
		Item.Quantity += p_Amount;
		
		return;
	}

	FORCEINLINE void SetQuantity(int32 p_Amount)
	{
		Item.Quantity = p_Amount;

		return;
	}

	FORCEINLINE int32 GetQuantity() const
	{
		return bOccupied ? Item.Quantity : -1;
	}

	FORCEINLINE int32 GetIndex() const
	{
		return SlotIndex;
	}

	FORCEINLINE ENEquipType GetEquipType() const
	{
		return SlotEquipType;
	}
};
