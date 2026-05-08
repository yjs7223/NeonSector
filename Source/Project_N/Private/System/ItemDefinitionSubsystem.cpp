// Fill out your copyright notice in the Description page of Project Settings.

#include "System/ItemDefinitionSubsystem.h"
#include "Engine/AssetManager.h"

void UItemDefinitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	BuildItemDefinitionCache();
}

void UItemDefinitionSubsystem::BuildItemDefinitionCache()
{
	DefById.Reset();
	PendingDefinitions.Reset();
	bCacheBuilt = false;
	bCacheAsyncLoadCompleted = false;
	ItemDefinitionLoadHandle.Reset();

	UAssetManager& AM = UAssetManager::Get();
	static const FPrimaryAssetType ItemDefType(TEXT("NItemDefinition"));

	TArray<FPrimaryAssetId> Ids;
	TArray<FSoftObjectPath> PathsToLoad;
	AM.GetPrimaryAssetIdList(ItemDefType, Ids);

	for (const FPrimaryAssetId& Id : Ids)
	{
		const FSoftObjectPath Path = AM.GetPrimaryAssetPath(Id);
		if (!Path.IsValid())
		{
			continue;
		}

		TSoftObjectPtr<UNItemDefinition> SoftDef(Path);
		PendingDefinitions.Add(SoftDef);
		PathsToLoad.AddUnique(Path);
	}

	if (PathsToLoad.IsEmpty())
	{
		bCacheBuilt = true;
		bCacheAsyncLoadCompleted = true;
		return;
	}

	ItemDefinitionLoadHandle = AM.GetStreamableManager().RequestAsyncLoad(
		PathsToLoad,
		FStreamableDelegate::CreateUObject(this, &UItemDefinitionSubsystem::HandleItemDefinitionCacheLoaded),
		FStreamableManager::DefaultAsyncLoadPriority,
		false);

	if (!ItemDefinitionLoadHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ItemDefinitionSubsystem] Failed to start async item definition preload."));
		bCacheAsyncLoadCompleted = false;
	}
}

void UItemDefinitionSubsystem::HandleItemDefinitionCacheLoaded()
{
	DefById.Reset();

	bCacheAsyncLoadCompleted = true;

	int32 LoadedCount = 0;
	for (const TSoftObjectPtr<UNItemDefinition>& SoftDef : PendingDefinitions)
	{
		const UNItemDefinition* Def = SoftDef.Get();
		if (Def && !Def->StableId.IsNone())
		{
			DefById.Add(Def->StableId, SoftDef);
			++LoadedCount;
		}
	}

	bCacheBuilt = true;

	UE_LOG(LogTemp, Log,
		TEXT("[ItemDefinitionSubsystem] Async preload complete. Registered=%d Loaded=%d"),
		PendingDefinitions.Num(),
		LoadedCount);
}

const UNItemDefinition* UItemDefinitionSubsystem::FindItemDefinition(FName StableId) const
{
	if (!bCacheBuilt && bCacheAsyncLoadCompleted)
	{
		return nullptr;
	}

	if (const TSoftObjectPtr<UNItemDefinition>* Found = DefById.Find(StableId))
	{
		if (Found->IsNull())
		{
			return nullptr;
		}

		if (const UNItemDefinition* LoadedDef = Found->Get())
		{
			return LoadedDef;
		}

		return Cast<UNItemDefinition>(Found->LoadSynchronous());
	}

	for (const TSoftObjectPtr<UNItemDefinition>& SoftDef : PendingDefinitions)
	{
		const UNItemDefinition* Def = SoftDef.Get();
		if (!Def)
		{
			Def = Cast<UNItemDefinition>(SoftDef.LoadSynchronous());
		}

		if (!Def || Def->StableId != StableId)
		{
			continue;
		}

		const_cast<UItemDefinitionSubsystem*>(this)->DefById.Add(StableId, SoftDef);
		return Def;
	}

	return nullptr;
}

FItemInstance UItemDefinitionSubsystem::MakeItemInstanceById(FName p_Id, int32 p_Quantity)
{
	const UNItemDefinition* Def = FindItemDefinition(p_Id);
	if (!Def)
	{
		const FName FallbackId = TEXT("item_temp");
		Def = FindItemDefinition(FallbackId);
	}

	return MakeItemInstanceByDef(Def, p_Quantity);
}

FItemInstance UItemDefinitionSubsystem::MakeItemInstanceByDef(const UNItemDefinition* p_Definition, int32 p_Quantity)
{
	FItemInstance Inst;

	if (!p_Definition || p_Definition->StableId.IsNone())
	{
		Inst.Clear();
		return Inst;
	}

	Inst.DefId = p_Definition->StableId;

	if (p_Definition->IsStackable())
	{
		const int32 MaxStack = p_Definition->GetMaxStack();
		Inst.Quantity = FMath::Clamp(p_Quantity <= 0 ? 1 : p_Quantity, 1, MaxStack);
	}
	else
	{
		Inst.Quantity = 1;
	}

	Inst.EnsureGuid();
	return Inst;
}

TArray<UNItemDefinition*> UItemDefinitionSubsystem::GetItemDifinitionCache(ENItemType p_type) const
{
	TArray<UNItemDefinition*> ItemCache;

	for (const auto& Item : DefById)
	{
		const UNItemDefinition* Def = Item.Value.Get();
		if (!Def)
		{
			Def = Item.Value.LoadSynchronous();
		}
		if (Def && Def->ItemType == p_type)
		{
			ItemCache.Add(const_cast<UNItemDefinition*>(Def));
		}
	}

	return ItemCache;
}

ENEquipType UItemDefinitionSubsystem::GetEquipTypeById(FName p_DefId) const
{
	const UNItemDefinition* Item = FindItemDefinition(p_DefId);
	if (Item)
	{
		return Item->EquipSlotType;
	}

	return ENEquipType::None;
}

int32 UItemDefinitionSubsystem::GetRemainQuantity(FName p_DefId, int32 p_Quantity) const
{
	const UNItemDefinition* Item = FindItemDefinition(p_DefId);
	if (Item)
	{
		int32 Remain = Item->MaxStack - p_Quantity;
		if (Remain < 0)
		{
			Remain = 0;
		}

		return Remain;
	}

	return -1;
}
