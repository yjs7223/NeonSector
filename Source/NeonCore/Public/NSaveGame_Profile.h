// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "NeonCoreTypes.h"
#include "ItemStructures.h"
#include "NQuestDefinition.h"
#include "NSaveGame_Profile.generated.h"

/**
 * 
 */
UCLASS()
class NEONCORE_API UNSaveGame_Profile : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FString PlayerID;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FString PlayerDisplayName;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TArray<FItemSlot> InvenSlots;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 InvenSlotCount;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TArray<FItemSlot> EquipSlots;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TArray<FItemSlot> StashSlots;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 StashSlotCount = 100;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TArray<int32> QuickSlotInventoryIndices;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TArray<FName> QuickSlotItemIds;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TArray<FQuestProgressSyncData> SavedQuestProgresses;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	bool bHasSavedPlayerStats = false;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedCurrentHP = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedMaxHP = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedShield = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedMaxShield = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedStamina = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedMaxStamina = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedDefense = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	float SavedCriticalChance = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedLevel = 1;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedCurrentExp = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedExpToNextLevel = 100;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	bool bHasSavedWeaponAmmo = false;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedRifleAmmo = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedPistolAmmo = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedShotgunAmmo = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	int32 SavedSniperAmmo = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FName SavedRifleAmmoItemId = NAME_None;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FName SavedPistolAmmoItemId = NAME_None;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FName SavedShotgunAmmoItemId = NAME_None;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FName SavedSniperAmmoItemId = NAME_None;


	//TMap<FString, FPlayerProfileData> SavedDataPlayerProfile;


	
	
};
