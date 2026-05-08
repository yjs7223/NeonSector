#include "NInventoryComponent.h"

#include "NItemDefinition.h"
#include "System/ItemManagementSubsystem.h"
#include "System/ItemDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "NPlayerState.h"

namespace
{
	struct FSortableInventoryEntry
	{
		FItemInstance Item;
		ENItemType ItemType = ENItemType::None;
		ENItemRarity ItemRarity = ENItemRarity::Common;
		FName StableId = NAME_None;
	};
}

UNInventoryComponent::UNInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UNInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 현재 프로젝트는 수동 Client Sync 기반
	// DOREPLIFETIME(UNInventoryComponent, Slots);
}

void UNInventoryComponent::InitializeSlot()
{
	if (bEquipmentRules)
	{
		SlotCount = 5;
		Slots.SetNum(SlotCount);

		int32 Count = 0;
		for (FItemSlot& S : Slots)
		{
			S.Clear();
			S.SlotIndex = Count;

			if (Count <= 1)
			{
				S.SetEquipType(static_cast<ENEquipType>(0));
			}
			else
			{
				S.SetEquipType(static_cast<ENEquipType>(Count - 1));
			}

			++Count;
		}
	}
	else
	{
		Slots.SetNum(SlotCount);

		int32 Count = 0;
		for (FItemSlot& S : Slots)
		{
			S.Clear();
			S.SlotIndex = Count;
			++Count;
		}
	}
}

void UNInventoryComponent::InitializeSlot(int32 p_SlotCount)
{
	if (bEquipmentRules)
	{
		SlotCount = 5;
		Slots.SetNum(SlotCount);

		int32 Count = 0;
		for (FItemSlot& S : Slots)
		{
			S.Clear();
			S.SlotIndex = Count;

			if (Count <= 1)
			{
				S.SetEquipType(static_cast<ENEquipType>(0));
			}
			else
			{
				S.SetEquipType(static_cast<ENEquipType>(Count));
			}

			++Count;
		}
	}
	else
	{
		SlotCount = p_SlotCount;
		Slots.SetNum(SlotCount);

		int32 Count = 0;
		for (FItemSlot& S : Slots)
		{
			S.Clear();
			S.SlotIndex = Count;

			if (InvenType != ENSlotType::ItemBox)
			{
				S.bIdentified = true;
			}

			++Count;
		}
	}
}

void UNInventoryComponent::InitializeSlot(ENSlotType p_InvenType)
{
	InvenType = p_InvenType;
	InitializeSlot();
}

void UNInventoryComponent::InitializeSlot(int32 p_SlotCount, ENSlotType p_InvenType)
{
	InvenType = p_InvenType;
	InitializeSlot(p_SlotCount);
}

void UNInventoryComponent::Debug_InventoryFunc()
{
	if (!HasServerAuthority()) return;

	ANPlayerState* PS = Cast<ANPlayerState>(GetOwner());
	if (!PS) return;

	UGameInstance* GI = PS->GetGameInstance();
	if (!GI) return;

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys) return;

	const int32 Index = GetFirstEmptySlot();
	if (Index != -1)
	{
		SetSlotItem(Index, ItemDefSys->MakeItemInstanceById(TEXT("Item_Temp")));
	}
}

void UNInventoryComponent::Debug_AddItemFunc(FName p_DefId)
{
	if (!HasServerAuthority()) return;

	ANPlayerState* PS = Cast<ANPlayerState>(GetOwner());
	if (!PS) return;

	UGameInstance* GI = PS->GetGameInstance();
	if (!GI) return;

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys) return;

	const int32 Index = GetFirstEmptySlot();
	if (Index != -1)
	{
		SetSlotItem(Index, ItemDefSys->MakeItemInstanceById(p_DefId, 99));
	}
}

FName UNInventoryComponent::GetItemDefId(int32 p_SlotIndex)
{
	const FItemSlot* Slot = GetSlot(p_SlotIndex);
	if (!Slot)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]GetItemDefId: SlotIndex Out of Range!"));
		return NAME_None;
	}

	if (Slot->IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]GetItemDefId: Slot is Empty!"));
		return NAME_None;
	}

	return Slot->GetDefId();
}

int32 UNInventoryComponent::GetItemQuantity(int32 p_SlotIndex)
{
	const FItemSlot* Slot = GetSlot(p_SlotIndex);
	if (!Slot)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]GetItemQuantity: SlotIndex Out of Range!"));
		return -1;
	}

	if (Slot->IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]GetItemQuantity: Slot is Empty!"));
		return -1;
	}

	return Slot->Item.Quantity;
}

int32 UNInventoryComponent::GetTotalItemQuantityById(FName p_DefId) const
{
	if (p_DefId.IsNone())
	{
		return 0;
	}

	int32 Total = 0;
	for (const FItemSlot& S : Slots)
	{
		if (!S.IsEmpty() && S.Item.DefId == p_DefId)
		{
			Total += S.Item.Quantity;
		}
	}

	return Total;
}

bool UNInventoryComponent::IsValidSlotIndex(int32 Index) const
{
	return Index >= 0 && Index < SlotCount && Slots.IsValidIndex(Index);
}

bool UNInventoryComponent::TryGetSlot(int32 Index, FItemSlot& OutSlot) const
{
	const FItemSlot* Slot = GetSlot(Index);
	if (!Slot)
	{
		return false;
	}

	OutSlot = *Slot;
	return true;
}

const FItemSlot* UNInventoryComponent::GetSlot(int32 Index) const
{
	if (!IsValidSlotIndex(Index))
	{
		return nullptr;
	}

	return &Slots[Index];
}

FItemSlot* UNInventoryComponent::GetSlotMutable(int32 Index)
{
	if (!IsValidSlotIndex(Index))
	{
		return nullptr;
	}

	return &Slots[Index];
}

bool UNInventoryComponent::IsSlotEmpty(int32 Index) const
{
	const FItemSlot* Slot = GetSlot(Index);
	return Slot ? Slot->IsEmpty() : true;
}

bool UNInventoryComponent::SetSlotItem(int32 Index, const FItemInstance& Item)
{
	FItemSlot* Slot = GetSlotMutable(Index);
	if (!Slot)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]SetSlotItem: SlotIndex Out of Range!"));
		return false;
	}

	Slot->SetItem(Item);
	OnUpdateInvenUI.Broadcast();
	return true;
}

bool UNInventoryComponent::ClearSlot(int32 Index)
{
	FItemSlot* Slot = GetSlotMutable(Index);
	if (!Slot)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]ClearSlot: SlotIndex Out of Range!"));
		return false;
	}

	Slot->Clear();
	OnUpdateInvenUI.Broadcast();
	return true;
}

bool UNInventoryComponent::SwapSlots(int32 A, int32 B)
{
	if (!IsValidSlotIndex(A) || !IsValidSlotIndex(B))
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]SwapSlots: SlotIndex Out of Range! A=%d, B=%d"), A, B);
		return false;
	}

	if (A == B)
	{
		return true;
	}

	FItemSlot Temp = Slots[A];
	Slots[A] = Slots[B];
	Slots[B] = Temp;

	Slots[A].SlotIndex = A;
	Slots[B].SlotIndex = B;

	OnUpdateInvenUI.Broadcast();
	return true;
}

bool UNInventoryComponent::IncreaseSlotQuantity(int32 Index, int32 Amount)
{
	if (Amount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]IncreaseSlotQuantity: Amount must be > 0"));
		return false;
	}

	FItemSlot* Slot = GetSlotMutable(Index);
	if (!Slot || Slot->IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]IncreaseSlotQuantity: Invalid or Empty Slot"));
		return false;
	}

	Slot->IncreaseQuantity(Amount);
	OnUpdateInvenUI.Broadcast();
	return true;
}

bool UNInventoryComponent::DecreaseSlotQuantity(int32 Index, int32 Amount)
{
	if (Amount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]DecreaseSlotQuantity: Amount must be > 0"));
		return false;
	}

	FItemSlot* Slot = GetSlotMutable(Index);
	if (!Slot || Slot->IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv]DecreaseSlotQuantity: Invalid or Empty Slot"));
		return false;
	}

	Slot->ReduceQuantity(Amount);

	if (Slot->GetQuantity() <= 0)
	{
		Slot->Clear();
	}

	OnUpdateInvenUI.Broadcast();
	return true;
}

int32 UNInventoryComponent::FindFirstEmptySlot() const
{
	for (const FItemSlot& S : Slots)
	{
		if (S.IsEmpty())
		{
			return S.SlotIndex;
		}
	}

	return -1;
}

int32 UNInventoryComponent::FindFirstSlotByDefId(FName DefId) const
{
	if (DefId.IsNone())
	{
		return -1;
	}

	for (const FItemSlot& S : Slots)
	{
		if (!S.IsEmpty() && S.GetDefId() == DefId)
		{
			return S.SlotIndex;
		}
	}

	return -1;
}

bool UNInventoryComponent::IsEquipmentInventory() const
{
	return bEquipmentRules;
}

ENSlotType UNInventoryComponent::GetInventoryType() const
{
	return InvenType;
}

ENEquipType UNInventoryComponent::GetSlotEquipType(int32 Index) const
{
	const FItemSlot* Slot = GetSlot(Index);
	if (!Slot)
	{
		return ENEquipType::None;
	}

	return Slot->GetEquipType();
}

int32 UNInventoryComponent::ResizeInventoryPreserveItems(int32 RequestedSlotCount)
{
	if (bEquipmentRules)
	{
		return SlotCount;
	}

	const int32 SanitizedSlotCount = FMath::Max(1, RequestedSlotCount);
	int32 RequiredSlotCount = 0;

	for (int32 Index = Slots.Num() - 1; Index >= 0; --Index)
	{
		if (!Slots[Index].IsEmpty())
		{
			RequiredSlotCount = Index + 1;
			break;
		}
	}

	const int32 FinalSlotCount = FMath::Max(SanitizedSlotCount, RequiredSlotCount);
	if (FinalSlotCount == SlotCount && Slots.Num() == FinalSlotCount)
	{
		return SlotCount;
	}

	const int32 PreviousSlotCount = SlotCount;
	TArray<FItemSlot> PreviousSlots = Slots;

	SlotCount = FinalSlotCount;
	Slots.SetNum(SlotCount);

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		if (PreviousSlots.IsValidIndex(Index))
		{
			Slots[Index] = PreviousSlots[Index];
			Slots[Index].SlotIndex = Index;
			continue;
		}

		Slots[Index].Clear();
		Slots[Index].SlotIndex = Index;

		if (InvenType != ENSlotType::ItemBox)
		{
			Slots[Index].bIdentified = true;
		}
	}

	if (FinalSlotCount != SanitizedSlotCount)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[inv]ResizeInventoryPreserveItems: Requested=%d, Applied=%d to preserve occupied slots"),
			SanitizedSlotCount, FinalSlotCount);
	}
	else
	{
		UE_LOG(LogTemp, Log,
			TEXT("[inv]ResizeInventoryPreserveItems: Resized inventory from %d to %d"),
			PreviousSlotCount, FinalSlotCount);
	}

	OnUpdateInvenUI.Broadcast();
	return SlotCount;
}

bool UNInventoryComponent::SortInventoryContents(int32 RequestedSlotCount)
{
	if (bEquipmentRules)
	{
		return false;
	}

	const int32 RequestedCount = RequestedSlotCount == INDEX_NONE ? SlotCount : RequestedSlotCount;
	TArray<FItemSlot> SortedSlots;
	CanSortSlotsFitWithinSlotCount(Slots, RequestedCount, &SortedSlots);

	if (SortedSlots.Num() == 0)
	{
		SortedSlots.SetNum(FMath::Max(1, RequestedCount));
		for (int32 Index = 0; Index < SortedSlots.Num(); ++Index)
		{
			SortedSlots[Index].Clear();
			SortedSlots[Index].SlotIndex = Index;
			if (InvenType != ENSlotType::ItemBox)
			{
				SortedSlots[Index].bIdentified = true;
			}
		}
	}

	SlotCount = SortedSlots.Num();
	Slots = MoveTemp(SortedSlots);
	OnUpdateInvenUI.Broadcast();
	return true;
}

bool UNInventoryComponent::CanSortSlotsFitWithinSlotCount(const TArray<FItemSlot>& SourceSlots, int32 TargetSlotCount, TArray<FItemSlot>* OutSortedSlots) const
{
	const int32 SanitizedTargetSlotCount = FMath::Max(1, TargetSlotCount);
	TArray<FSortableInventoryEntry> SortableEntries;
	SortableEntries.Reserve(SourceSlots.Num());

	for (const FItemSlot& SourceSlot : SourceSlots)
	{
		if (SourceSlot.IsEmpty())
		{
			continue;
		}

		FSortableInventoryEntry Entry;
		Entry.Item = SourceSlot.Item;
		Entry.StableId = SourceSlot.GetDefId();

		if (const UNItemDefinition* Def = ResolveDef(SourceSlot.GetDefId()))
		{
			Entry.ItemType = Def->ItemType;
			Entry.ItemRarity = Def->ItemRarity;
			if (!Def->StableId.IsNone())
			{
				Entry.StableId = Def->StableId;
			}
		}

		SortableEntries.Add(Entry);
	}

	SortableEntries.Sort([](const FSortableInventoryEntry& A, const FSortableInventoryEntry& B)
	{
		if (A.ItemType != B.ItemType)
		{
			return static_cast<uint8>(A.ItemType) < static_cast<uint8>(B.ItemType);
		}

		if (A.ItemRarity != B.ItemRarity)
		{
			return static_cast<uint8>(A.ItemRarity) > static_cast<uint8>(B.ItemRarity);
		}

		return A.StableId.LexicalLess(B.StableId);
	});

	TArray<FItemInstance> PackedItems;
	for (const FSortableInventoryEntry& Entry : SortableEntries)
	{
		FItemInstance WorkingItem = Entry.Item;
		const int32 MaxStack = GetMaxStack(WorkingItem.DefId);

		if (MaxStack > 1)
		{
			while (WorkingItem.Quantity > 0)
			{
				bool bMerged = false;
				for (FItemInstance& PackedItem : PackedItems)
				{
					if (PackedItem.DefId != WorkingItem.DefId || PackedItem.Quantity >= MaxStack)
					{
						continue;
					}

					const int32 AddAmount = FMath::Min(MaxStack - PackedItem.Quantity, WorkingItem.Quantity);
					PackedItem.Quantity += AddAmount;
					WorkingItem.Quantity -= AddAmount;
					bMerged = true;

					if (WorkingItem.Quantity <= 0)
					{
						break;
					}
				}

				if (!bMerged)
				{
					FItemInstance NewPackedItem = WorkingItem;
					NewPackedItem.Quantity = FMath::Min(MaxStack, WorkingItem.Quantity);
					PackedItems.Add(NewPackedItem);
					WorkingItem.Quantity -= NewPackedItem.Quantity;
				}
			}

			continue;
		}

		PackedItems.Add(WorkingItem);
	}

	const int32 RequiredSlotCount = PackedItems.Num();
	if (OutSortedSlots)
	{
		const int32 FinalSlotCount = FMath::Max(SanitizedTargetSlotCount, RequiredSlotCount);
		OutSortedSlots->SetNum(FinalSlotCount);

		for (int32 Index = 0; Index < FinalSlotCount; ++Index)
		{
			FItemSlot& SortedSlot = (*OutSortedSlots)[Index];
			SortedSlot.Clear();
			SortedSlot.SlotIndex = Index;
			if (InvenType != ENSlotType::ItemBox)
			{
				SortedSlot.bIdentified = true;
			}
		}

		for (int32 Index = 0; Index < PackedItems.Num(); ++Index)
		{
			(*OutSortedSlots)[Index].SetItem(PackedItems[Index], Index);
			if (InvenType != ENSlotType::ItemBox)
			{
				(*OutSortedSlots)[Index].bIdentified = true;
			}
		}
	}

	return RequiredSlotCount <= SanitizedTargetSlotCount;
}

//
// =========================
// Legacy / Compatibility API
// =========================
//

void UNInventoryComponent::AddItemById(FName p_DefId, int32 p_Amount)
{
	if (!HasServerAuthority()) return;

	if (p_Amount <= 0 || p_Amount > 500)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]AddItemById: p_Amount is out of Range!"));
		return;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI) return;

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys) return;

	int32 Index = GetFirstItemSlot(p_DefId);

	if (Index == -1)
	{
		Index = GetFirstEmptySlot();
	}
	else
	{
		const int32 Remain = GetRemainQuantity(Index);
		if (Remain < p_Amount)
		{
			IncreaseSlotQuantity(Index, Remain);
			AddItemById(p_DefId, p_Amount - Remain);
			return;
		}
		else
		{
			IncreaseSlotQuantity(Index, p_Amount);
			return;
		}
	}

	if (Index == -1)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]AddItemById: Not Enough slot!"));
		return;
	}

	SetSlotItem(Index, ItemDefSys->MakeItemInstanceById(p_DefId, p_Amount));
}

void UNInventoryComponent::AddItemByIdToSlot(FName p_DefId, int32 p_SlotIndex, int32 p_Amount)
{
	if (!HasServerAuthority()) return;

	if (p_Amount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]AddItemByIdToSlot: Invalid Amount"));
		return;
	}

	if (!IsValidSlotIndex(p_SlotIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]AddItemByIdToSlot: SlotIndex Out of Range!"));
		return;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI) return;

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys) return;

	FItemSlot* Slot = GetSlotMutable(p_SlotIndex);
	if (!Slot)
	{
		return;
	}

	if (Slot->IsEmpty())
	{
		const int32 Max = GetMaxStack(p_DefId);
		const int32 AddAmount = (Max >= 0) ? FMath::Min(Max, p_Amount) : p_Amount;
		SetSlotItem(p_SlotIndex, ItemDefSys->MakeItemInstanceById(p_DefId, AddAmount));
		return;
	}

	if (Slot->Item.DefId == p_DefId)
	{
		const int32 Remain = GetRemainQuantity(p_SlotIndex);
		const int32 AddAmount = FMath::Min(Remain, p_Amount);

		if (AddAmount > 0)
		{
			IncreaseSlotQuantity(p_SlotIndex, AddAmount);
		}
	}
}

void UNInventoryComponent::RemoveItemById(FName p_DefId, int32 p_Amount)
{
	if (!HasServerAuthority()) return;

	if (p_Amount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]RemoveItemById: Invalid Amount"));
		return;
	}

	if (!HasItemAtLeast(p_DefId, p_Amount))
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]RemoveItemById: Don't have enough Item!"));
		return;
	}

	int32 Index = FindFirstSlotByDefId(p_DefId);
	while (Index != -1 && p_Amount > 0)
	{
		FItemSlot* Slot = GetSlotMutable(Index);
		if (!Slot || Slot->IsEmpty())
		{
			break;
		}

		const int32 CurQty = Slot->GetQuantity();
		if (CurQty <= p_Amount)
		{
			p_Amount -= CurQty;
			ClearSlot(Index);
		}
		else
		{
			DecreaseSlotQuantity(Index, p_Amount);
			p_Amount = 0;
		}

		Index = FindFirstSlotByDefId(p_DefId);
	}
}

void UNInventoryComponent::RemoveItemBySlot(int32 p_SlotIndex, int32 p_Amount)
{
	if (!HasServerAuthority()) return;

	if (p_Amount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]RemoveItemBySlot: Invalid Amount"));
		return;
	}

	if (!IsValidSlotIndex(p_SlotIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]RemoveItemBySlot: SlotIndex Out of Range!"));
		return;
	}

	if (IsSlotEmpty(p_SlotIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("[inv][Legacy]RemoveItemBySlot: Slot already Empty!"));
		return;
	}

	DecreaseSlotQuantity(p_SlotIndex, p_Amount);
}

bool UNInventoryComponent::HasItemAtLeast(FName p_DefId, int32 p_Amount)
{
	return GetTotalItemQuantityById(p_DefId) >= p_Amount;
}

void UNInventoryComponent::OnRep_Slots()
{
	ANPlayerState* PS = Cast<ANPlayerState>(GetOwner());
	if (!PS) return;

	OnUpdateInvenUI.Broadcast();
}

bool UNInventoryComponent::HasServerAuthority() const
{
	AActor* Owner = GetOwner();
	return Owner ? Owner->HasAuthority() : false;
}

const UNItemDefinition* UNInventoryComponent::ResolveDef(FName DefId) const
{
	if (DefId.IsNone()) return nullptr;

	const UWorld* World = GetWorld();
	if (!World) return nullptr;

	UGameInstance* GI = World->GetGameInstance();
	if (!GI) return nullptr;

	UItemDefinitionSubsystem* Sys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!Sys) return nullptr;

	return Sys->FindItemDefinition(DefId);
}

int32 UNInventoryComponent::GetFirstEmptySlot()
{
	return FindFirstEmptySlot();
}

int32 UNInventoryComponent::GetFirstItemSlot(FName p_DefId) const
{
	for (const FItemSlot& S : Slots)
	{
		if (S.GetDefId() == p_DefId)
		{
			if (!CheckSlotQuantityIsMax(S.SlotIndex))
			{
				return S.SlotIndex;
			}
		}
	}

	return -1;
}

bool UNInventoryComponent::CheckSlotQuantityIsMax(int32 p_SlotIndex) const
{
	const FItemSlot* Slot = GetSlot(p_SlotIndex);
	if (!Slot || Slot->IsEmpty())
	{
		return false;
	}

	const int32 Max = GetMaxStack(Slot->Item.DefId);
	return Max != -1 && Slot->Item.Quantity >= Max;
}

int32 UNInventoryComponent::GetRemainQuantity(int32 p_SlotIndex) const
{
	const FItemSlot* Slot = GetSlot(p_SlotIndex);
	if (!Slot || Slot->IsEmpty())
	{
		return 0;
	}

	const int32 Max = GetMaxStack(Slot->Item.DefId);
	if (Max == -1)
	{
		return 0;
	}

	return Max - Slot->Item.Quantity;
}

int32 UNInventoryComponent::GetMaxStack(FName p_DefId) const
{
	const UNItemDefinition* Def = ResolveDef(p_DefId);
	return Def ? Def->GetMaxStack() : -1;
}

const UTexture2D* UNInventoryComponent::GetIconTexture(FName p_DefId) const
{
	const UNItemDefinition* Def = ResolveDef(p_DefId);
	if (!Def || Def->Icon.IsNull())
	{
		return nullptr;
	}

	return Def->Icon.Get();
}

bool UNInventoryComponent::CheckCanAddItem(FName p_DefId, int32 p_Quant)
{
	int32 Index = GetFirstEmptySlot();
	if (Index == -1)
	{
		Index = GetFirstItemSlot(p_DefId);
		if (Index == -1)
		{
			return false;
		}

		const int32 Remain = GetRemainQuantity(Index);
		return Remain >= p_Quant;
	}

	return true;
}
