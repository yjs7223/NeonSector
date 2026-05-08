#include "System/InventoryRuleSubsystem.h"

#include "NInventoryComponent.h"
#include "System/ItemDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UInventoryRuleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

EItemMoveResult UInventoryRuleSubsystem::MoveItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity)
{
	EItemMoveResult Result = ValidateCommonRequest(p_Src, p_Dest);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	Result = ValidateSourceSlotNotEmpty(p_Src);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	FItemSlot& SrcSlot = p_Src.InvenRef->Slots[p_Src.Index];
	FItemSlot& DestSlot = p_Dest.InvenRef->Slots[p_Dest.Index];

	if (p_Dest.InvenRef->bEquipmentRules)
	{
		if (!CanEquipItemToSlot(SrcSlot, DestSlot))
		{
			return EItemMoveResult::EquipSlotMismatch;
		}
	}

	if (DestSlot.IsEmpty())
	{
		return ApplyMoveToEmptySlot(SrcSlot, DestSlot, p_Quantity);
	}

	return ApplyStackOrSwap(SrcSlot, DestSlot);
}

EItemMoveResult UInventoryRuleSubsystem::EquipItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity)
{
	EItemMoveResult Result = ValidateCommonRequest(p_Src, p_Dest);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	Result = ValidateSourceSlotNotEmpty(p_Src);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	Result = ValidateEquipRequest(p_Src, p_Dest);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	FItemSlot& SrcSlot = p_Src.InvenRef->Slots[p_Src.Index];
	FItemSlot& DestSlot = p_Dest.InvenRef->Slots[p_Dest.Index];

	if (DestSlot.IsEmpty())
	{
		DestSlot.SetItem(SrcSlot.Item);
		SrcSlot.Clear();
		return EItemMoveResult::Success;
	}

	return ApplySwap(SrcSlot, DestSlot);
}

EItemMoveResult UInventoryRuleSubsystem::UnEquipItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity)
{
	EItemMoveResult Result = ValidateCommonRequest(p_Src, p_Dest);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	Result = ValidateSourceSlotNotEmpty(p_Src);
	if (Result != EItemMoveResult::Success)
	{
		return Result;
	}

	FItemSlot& SrcSlot = p_Src.InvenRef->Slots[p_Src.Index];
	FItemSlot& DestSlot = p_Dest.InvenRef->Slots[p_Dest.Index];

	if (DestSlot.IsEmpty())
	{
		return ApplyMoveToEmptySlot(SrcSlot, DestSlot, p_Quantity);
	}

	return ApplyStackOrSwap(SrcSlot, DestSlot);
}

void UInventoryRuleSubsystem::PrintLogMoveResult(EItemMoveResult p_result)
{
	switch (p_result)
	{
	case EItemMoveResult::None:
		UE_LOG(LogTemp, Log, TEXT("[IRS]PrintLogMoveResult: Result = None"));
		break;
	case EItemMoveResult::Success:
		UE_LOG(LogTemp, Log, TEXT("[IRS]PrintLogMoveResult: Result = Success"));
		break;
	case EItemMoveResult::InvalidRequest:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = InvalidRequest"));
		break;
	case EItemMoveResult::EmptySource:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = EmptySource"));
		break;
	case EItemMoveResult::InvalidSrcIndex:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = InvalidSrcIndex"));
		break;
	case EItemMoveResult::InvalidDestIndex:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = InvalidDestIndex"));
		break;
	case EItemMoveResult::DestFull:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = DestFull"));
		break;
	case EItemMoveResult::EquipSlotMismatch:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = EquipSlotMismatch"));
		break;
	case EItemMoveResult::InventoryCapacityExceeded:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = InventoryCapacityExceeded"));
		break;
	case EItemMoveResult::UnknownError:
		UE_LOG(LogTemp, Warning, TEXT("[IRS]PrintLogMoveResult: Result = UnknownError"));
		break;
	default:
		break;
	}
}

EItemMoveResult UInventoryRuleSubsystem::ValidateCommonRequest(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest) const
{
	if (!p_Src.InvenRef || !p_Dest.InvenRef)
	{
		return EItemMoveResult::InvalidRequest;
	}

	if (!IsValidInventoryIndex(p_Src.InvenRef, p_Src.Index))
	{
		return EItemMoveResult::InvalidSrcIndex;
	}

	if (!IsValidInventoryIndex(p_Dest.InvenRef, p_Dest.Index))
	{
		return EItemMoveResult::InvalidDestIndex;
	}

	return EItemMoveResult::Success;
}

EItemMoveResult UInventoryRuleSubsystem::ValidateSourceSlotNotEmpty(const FItemMoveRequest& p_Src) const
{
	if (!p_Src.InvenRef)
	{
		return EItemMoveResult::InvalidRequest;
	}

	if (!IsValidInventoryIndex(p_Src.InvenRef, p_Src.Index))
	{
		return EItemMoveResult::InvalidSrcIndex;
	}

	if (p_Src.InvenRef->Slots[p_Src.Index].IsEmpty())
	{
		return EItemMoveResult::EmptySource;
	}

	return EItemMoveResult::Success;
}

EItemMoveResult UInventoryRuleSubsystem::ValidateEquipRequest(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest) const
{
	if (!p_Src.InvenRef || !p_Dest.InvenRef)
	{
		return EItemMoveResult::InvalidRequest;
	}

	const FItemSlot& SrcSlot = p_Src.InvenRef->Slots[p_Src.Index];
	const FItemSlot& DestSlot = p_Dest.InvenRef->Slots[p_Dest.Index];

	if (DestSlot.SlotEquipType == ENEquipType::None)
	{
		return EItemMoveResult::EquipSlotMismatch;
	}

	if (!CanEquipItemToSlot(SrcSlot, DestSlot))
	{
		return EItemMoveResult::EquipSlotMismatch;
	}

	return EItemMoveResult::Success;
}

EItemMoveResult UInventoryRuleSubsystem::ApplyMoveToEmptySlot(FItemSlot& SrcSlot, FItemSlot& DestSlot, int32 p_Quantity)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return EItemMoveResult::UnknownError;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return EItemMoveResult::UnknownError;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return EItemMoveResult::UnknownError;
	}

	if (p_Quantity == -1)
	{
		DestSlot.SetItem(SrcSlot.Item);
		SrcSlot.Clear();
	}
	else
	{
		const int32 Amount = ResolveMoveQuantity(SrcSlot, p_Quantity);
		if (Amount <= 0)
		{
			return EItemMoveResult::InvalidRequest;
		}

		DestSlot.SetItem(ItemDefSys->MakeItemInstanceById(SrcSlot.GetDefId(), Amount));
		SrcSlot.Item.Quantity -= Amount;

		if (SrcSlot.Item.Quantity <= 0)
		{
			SrcSlot.Clear();
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("[IRS]ApplyMoveToEmptySlot: src_Item = %s src_Quantity = %d, dest_Item = %s dest_Quantity = %d"),
		*SrcSlot.GetDefId().ToString(), SrcSlot.Item.Quantity,
		*DestSlot.GetDefId().ToString(), DestSlot.Item.Quantity);

	return EItemMoveResult::Success;
}

EItemMoveResult UInventoryRuleSubsystem::ApplyStackOrSwap(FItemSlot& SrcSlot, FItemSlot& DestSlot)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return EItemMoveResult::UnknownError;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return EItemMoveResult::UnknownError;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return EItemMoveResult::UnknownError;
	}

	if (SrcSlot.GetDefId() == DestSlot.GetDefId())
	{
		const int32 Remain = ItemDefSys->GetRemainQuantity(DestSlot.GetDefId(), DestSlot.GetQuantity());

		if (Remain == 0)
		{
			const int32 DestQuantity = DestSlot.GetQuantity();
			DestSlot.SetQuantity(SrcSlot.GetQuantity());
			SrcSlot.SetQuantity(DestQuantity);
			return EItemMoveResult::Success;
		}

		if (Remain < SrcSlot.GetQuantity())
		{
			DestSlot.IncreaseQuantity(Remain);
			SrcSlot.ReduceQuantity(Remain);
		}
		else
		{
			const int32 MoveAll = SrcSlot.GetQuantity();
			DestSlot.IncreaseQuantity(MoveAll);
			SrcSlot.Clear();
		}

		return EItemMoveResult::Success;
	}

	return ApplySwap(SrcSlot, DestSlot);
}

EItemMoveResult UInventoryRuleSubsystem::ApplySwap(FItemSlot& SrcSlot, FItemSlot& DestSlot)
{
	const FItemInstance TempItem = SrcSlot.Item;
	SrcSlot.SetItem(DestSlot.Item);
	DestSlot.SetItem(TempItem);

	return EItemMoveResult::Success;
}

bool UInventoryRuleSubsystem::IsValidInventoryIndex(const UNInventoryComponent* Inventory, int32 Index) const
{
	if (!Inventory)
	{
		return false;
	}

	return Index >= 0 && Index < Inventory->SlotCount && Inventory->Slots.IsValidIndex(Index);
}

int32 UInventoryRuleSubsystem::ResolveMoveQuantity(const FItemSlot& SrcSlot, int32 p_Quantity) const
{
	if (p_Quantity <= 0)
	{
		return SrcSlot.GetQuantity();
	}

	return FMath::Min(SrcSlot.GetQuantity(), p_Quantity);
}

bool UInventoryRuleSubsystem::CanEquipItemToSlot(const FItemSlot& SrcSlot, const FItemSlot& DestSlot) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return false;
	}

	const UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return false;
	}

	const FName SrcId = SrcSlot.GetDefId();
	const ENEquipType EquipType = ItemDefSys->GetEquipTypeById(SrcId);

	return DestSlot.GetEquipType() == EquipType;
}
