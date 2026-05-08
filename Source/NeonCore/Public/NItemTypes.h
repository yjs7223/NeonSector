// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class ENItemType : uint8
{
	None		UMETA(DisplayName = "None"),
	Equip		UMETA(DisplayName = "Equip"),
	Usable		UMETA(DisplayName = "Usable"),
	Material	UMETA(DisplayName = "Material"),
	Key		    UMETA(DisplayName = "Key"),
	Ammo		UMETA(DisplayName = "Ammo"),
	WeaponPart	UMETA(DisplayName = "WeaponPart"),
	Max			UMETA(DisplayName = "Max"),
};

UENUM(BlueprintType)
enum class ENEquipType : uint8
{
	Weapon			UMETA(DisplayName = "Weapon"),
	Head			UMETA(DisplayName = "Head"),
	Chest			UMETA(DisplayName = "Chest"),
	Backpack		UMETA(DisplayName = "Backpack"),
	None			UMETA(DisplayName = "None"),
	Max				UMETA(DisplayName = "Max"),
};

FORCEINLINE int32 ToEquipIndex(ENEquipType Slot) { return static_cast<int32>(Slot); }

UENUM(BlueprintType)
enum class EItemMoveResult : uint8
{
	None				UMETA(DisplayName = "None"),
	Success				UMETA(DisplayName = "Success"),				//성공
	InvalidRequest		UMETA(DisplayName = "InvalidRequest"),		//잘못된요청
	EmptySource			UMETA(DisplayName = "EmptySource"),			//소스가 비었음(옮기고자하는 아이템이 없음)
	InvalidSrcIndex		UMETA(DisplayName = "InvalidSrcIndex"),		//잘못된 src 인덱스
	InvalidDestIndex	UMETA(DisplayName = "InvalidDestIndex"),	//잘못된 desr 인덱스
	DestFull			UMETA(DisplayName = "DestFull"),			//슬롯이 꽉차있음
	EquipSlotMismatch	UMETA(DisplayName = "EquipSlotMismatch"),	//장착슬롯이 다름	
	InventoryCapacityExceeded UMETA(DisplayName = "InventoryCapacityExceeded"), // 장착 변경 후 인벤토리 수용량 초과
	UnknownError		UMETA(DisplayName = "UnknownError"),		//알려지지않은 에러
	Max					UMETA(DisplayName = "Max"),
};

UENUM(BlueprintType)
enum class ENItemRarity : uint8
{
	Common			UMETA(DisplayName = "Common"),
	Rare			UMETA(DisplayName = "Rare"),
	Unique			UMETA(DisplayName = "Unique"),
	Epic			UMETA(DisplayName = "Epic"),
	Max				UMETA(DisplayName = "Max"),
};

UENUM(BlueprintType)
enum class ENSlotType : uint8
{
	None			UMETA(DisplayName = "None"),
	Inventory		UMETA(DisplayName = "Inventory"),
	Equipment		UMETA(DisplayName = "Equipment"),
	Stash			UMETA(DisplayName = "Stash"),
	ItemBox			UMETA(DisplayName = "ItemBox"),
	Tooltip			UMETA(DisplayName = "Tooltip"),
	Max				UMETA(DisplayName = "Max"),
};

UENUM(BlueprintType)
enum class ENUsableType : uint8
{
	None			UMETA(DisplayName = "None"),
	HpRecover		UMETA(DisplayName = "HpRecover"),
	StRecover		UMETA(DisplayName = "StRecover"),
	StRegenRate		UMETA(DisplayName = "StRegenRate"),
	ShieldRecover	UMETA(DisplayName = "ShieldRecover"),
	ShieldRegenRate	UMETA(DisplayName = "ShieldRegenRate"),
	Max				UMETA(DisplayName = "Max"),
};
