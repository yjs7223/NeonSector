// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "NItemDefinition.h"
#include "ItemStructures.h"
#include "ItemDefinitionSubsystem.generated.h"

UCLASS()
class PROJECT_N_API UItemDefinitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Items")
	void BuildItemDefinitionCache();

	UFUNCTION(BlueprintCallable, Category = "Items")
	const UNItemDefinition* FindItemDefinition(FName StableId) const;

	UFUNCTION(BlueprintCallable, Category = "Items")
	FItemInstance MakeItemInstanceById(FName p_Id, int32 p_Quantity = 1);

	FItemInstance MakeItemInstanceByDef(const UNItemDefinition* p_Definition, int32 p_Quantity = 1);

	UFUNCTION(BlueprintCallable, Category = "Items")
	TArray<UNItemDefinition*> GetItemDifinitionCache(ENItemType p_type) const;

	UFUNCTION(BlueprintCallable, Category = "Items")
	ENEquipType GetEquipTypeById(FName p_DefId) const;

	UFUNCTION(BlueprintCallable, Category = "Items")
	int32 GetRemainQuantity(FName p_DefId, int32 p_Quantity) const;

	UFUNCTION(BlueprintCallable, Category = "Items")
	bool IsItemDefinitionCacheReady() const { return bCacheAsyncLoadCompleted; }

private:
	void HandleItemDefinitionCacheLoaded();

	UPROPERTY()
	TMap<FName, TSoftObjectPtr<UNItemDefinition>> DefById;

	UPROPERTY()
	TArray<TSoftObjectPtr<UNItemDefinition>> PendingDefinitions;

	UPROPERTY()
	bool bCacheBuilt = false;

	UPROPERTY()
	bool bCacheAsyncLoadCompleted = false;

	TSharedPtr<FStreamableHandle> ItemDefinitionLoadHandle;
};
