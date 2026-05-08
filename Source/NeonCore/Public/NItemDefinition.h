// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NeonCoreTypes.h"
#include "NItemTypes.h"
#include "GameplayTagContainer.h"
#include "NItemDefinition.generated.h"

UENUM(BlueprintType)
enum class ENAmmoType : uint8
{
	None UMETA(DisplayName = "None"),
	Small UMETA(DisplayName = "Small"),
	Medium UMETA(DisplayName = "Medium"),
	Large UMETA(DisplayName = "Large"),
	Buckshot UMETA(DisplayName = "Buckshot")
};

UCLASS()
class NEONCORE_API UNItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Stable id used for save/load and item lookup.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Id")
	FName StableId;

	// Display name shown in UI.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	FText DisplayName = FText::GetEmpty();

	// Item description shown in UI.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI", meta = (MultiLine = "true"))
	FText Description;

	// Tooltip-only direct input value such as 9mm or 5.56mm.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	FText TooltipCaliber = FText::GetEmpty();

	// Inventory icon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSoftObjectPtr<UTexture2D> Icon;

	// World mesh used when the item is spawned in the world.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World")
	TSoftObjectPtr<UStaticMesh> WorldMesh;

	// High-level item type.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Type")
	ENItemType ItemType = ENItemType::None;

	// Item rarity used for visuals and balance.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Type")
	ENItemRarity ItemRarity = ENItemRarity::Common;

	// Maximum stack size for stackable items.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stack", meta = (ClampMin = "1"))
	int32 MaxStack = 99;

	// Equipment slot type for equippable items.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Equip")
	ENEquipType EquipSlotType = ENEquipType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equip")
	TArray<FEquipmentEffectEntry> EquipEffects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Use")
	ENUsableType UsableType = ENUsableType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Use")
	float ItemUseValue = 0.f;

	// Ammo type used when ItemType is Ammo.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	ENAmmoType AmmoType = ENAmmoType::None;

	// Whether this ammo item is a grenade.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	bool bIsGrenade = false;

	// Whether the item is consumed on use.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use")
	bool bConsumeOnUse = false;

public:
	UFUNCTION(BlueprintCallable, Category = "Item")
	bool IsStackable() const
	{
		return ItemType == ENItemType::Material
			|| ItemType == ENItemType::Ammo
			|| ItemType == ENItemType::Usable;
	}

	UFUNCTION(BlueprintCallable, Category = "Item")
	int32 GetMaxStack() const
	{
		return IsStackable() ? FMath::Max(1, MaxStack) : 1;
	}

	UFUNCTION(BlueprintCallable, Category = "Item")
	bool IsEquippable() const
	{
		return ItemType == ENItemType::Equip;
	}

	UFUNCTION(BlueprintCallable, Category = "Item")
	bool IsUsable() const
	{
		return ItemType == ENItemType::Usable;
	}

	UFUNCTION(BlueprintCallable, Category = "Item")
	ENEquipType GetEquipSlotType() const { return EquipSlotType; }

	UFUNCTION(BlueprintCallable, Category = "Item")
	bool HasValidId() const { return !StableId.IsNone(); }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	void ApplyPolicyAndAutoTags();
};
