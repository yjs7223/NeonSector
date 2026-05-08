#include "Inventory/NUI_EquipPanel.h"
#include "Inventory/NUI_ItemSlotWidget.h"
#include "NInventoryComponent.h"
#include "PlayerController/NPlayerController.h"
#include "NPlayerState.h"

namespace
{
	static const TCHAR* BoolToPanelText(bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}

	static UTexture2D* ResolveEquipPlaceholderTexture(
		ENEquipType EquipType,
		UTexture2D* WeaponTexture,
		UTexture2D* HeadTexture,
		UTexture2D* ChestTexture,
		UTexture2D* BackpackTexture)
	{
		switch (EquipType)
		{
		case ENEquipType::Weapon:
			return WeaponTexture;
		case ENEquipType::Head:
			return HeadTexture;
		case ENEquipType::Chest:
			return ChestTexture;
		case ENEquipType::Backpack:
			return BackpackTexture;
		default:
			return nullptr;
		}
	}
}

void UNUI_EquipPanel::NativeConstruct()
{
	Super::NativeConstruct();

	ANPlayerController* PC = GetOwningPlayer<ANPlayerController>();
	if (PC)
	{
		PC->OnBindEquipComp.AddUObject(this, &UNUI_EquipPanel::BindStorage);

		if (ANPlayerState* PS = PC->GetPlayerState<ANPlayerState>())
		{
			BindStorage(PS->Equipment);
		}
	}
}

void UNUI_EquipPanel::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
}

FReply UNUI_EquipPanel::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_EquipPanel::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UNUI_EquipPanel::HandleESlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition)
{

	OnPanelSlotClicked.Broadcast(Storage, SlotIndex, MouseButton, ViewportPosition);
}

void UNUI_EquipPanel::InitFixedEquipSlots()
{
	if (!BoundStorage)
	{
		return;
	}

	if (WeaponPrimarySlot)
	{
		WeaponPrimarySlot->InitSlot(BoundStorage, 0);
		WeaponPrimarySlot->SetCachedSlot(BoundStorage->IsValidSlotIndex(0) ? BoundStorage->Slots[0] : FItemSlot());
		ConfigureEquipSlotVisual(WeaponPrimarySlot, 0, ENEquipType::Weapon);
		WeaponPrimarySlot->OnItemSlotClicked.RemoveDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
		WeaponPrimarySlot->OnItemSlotClicked.AddDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
	}

	if (WeaponSecondarySlot)
	{
		WeaponSecondarySlot->InitSlot(BoundStorage, 1);
		WeaponSecondarySlot->SetCachedSlot(BoundStorage->IsValidSlotIndex(1) ? BoundStorage->Slots[1] : FItemSlot());
		ConfigureEquipSlotVisual(WeaponSecondarySlot, 1, ENEquipType::Weapon);
		WeaponSecondarySlot->OnItemSlotClicked.RemoveDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
		WeaponSecondarySlot->OnItemSlotClicked.AddDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
	}

	if (HeadSlot)
	{
		HeadSlot->InitSlot(BoundStorage, 2);
		HeadSlot->SetCachedSlot(BoundStorage->IsValidSlotIndex(2) ? BoundStorage->Slots[2] : FItemSlot());
		ConfigureEquipSlotVisual(HeadSlot, 2, ENEquipType::Head);
		HeadSlot->OnItemSlotClicked.RemoveDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
		HeadSlot->OnItemSlotClicked.AddDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
	}

	if (ChestSlot)
	{
		ChestSlot->InitSlot(BoundStorage, 3);
		ChestSlot->SetCachedSlot(BoundStorage->IsValidSlotIndex(3) ? BoundStorage->Slots[3] : FItemSlot());
		ConfigureEquipSlotVisual(ChestSlot, 3, ENEquipType::Chest);
		ChestSlot->OnItemSlotClicked.RemoveDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
		ChestSlot->OnItemSlotClicked.AddDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
	}

	if (BackpackSlot)
	{
		BackpackSlot->InitSlot(BoundStorage, 4);
		BackpackSlot->SetCachedSlot(BoundStorage->IsValidSlotIndex(4) ? BoundStorage->Slots[4] : FItemSlot());
		ConfigureEquipSlotVisual(BackpackSlot, 4, ENEquipType::Backpack);
		BackpackSlot->OnItemSlotClicked.RemoveDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
		BackpackSlot->OnItemSlotClicked.AddDynamic(this, &UNUI_EquipPanel::HandleESlotClicked);
	}

	bSlotsInitialized = true;
}

void UNUI_EquipPanel::ConfigureEquipSlotVisual(UNUI_ItemSlotWidget* SlotWidget, int32 SlotIndex, ENEquipType EquipType)
{
	if (!SlotWidget)
	{
		return;
	}

	UTexture2D* PlaceholderTexture = ResolveEquipPlaceholderTexture(
		EquipType,
		WeaponSlotPlaceholderTexture,
		HeadSlotPlaceholderTexture,
		ChestSlotPlaceholderTexture,
		BackpackSlotPlaceholderTexture);

	SlotWidget->SetSlotIndex(SlotIndex);
	SlotWidget->SetEquipBackgroundImage(PlaceholderTexture);
}

void UNUI_EquipPanel::BindStorage(UNInventoryComponent* p_BoundStorage)
{
	if (!p_BoundStorage)
	{
		return;
	}

	if (BoundStorage)
	{
		BoundStorage->OnUpdateInvenUI.RemoveAll(this);
	}

	BoundStorage = p_BoundStorage;
	bSlotsInitialized = false;

	BoundStorage->OnUpdateInvenUI.AddUObject(this, &UNUI_EquipPanel::RefreshAllSlots);

	BuildSlots();
}

void UNUI_EquipPanel::BuildSlots()
{
	if (!BoundStorage)
	{
		return;
	}

	InitFixedEquipSlots();
	RefreshAllSlots();
}

void UNUI_EquipPanel::RefreshAllSlots()
{
	if (!BoundStorage)
	{
		return;
	}

	if (BoundStorage->Slots.Num() < 5)
	{
		return;
	}

	if (!bSlotsInitialized)
	{
		InitFixedEquipSlots();
	}

	if (WeaponPrimarySlot)
	{
		WeaponPrimarySlot->UpdateItemSlotWidget(BoundStorage->Slots[0]);
	}

	if (WeaponSecondarySlot)
	{
		WeaponSecondarySlot->UpdateItemSlotWidget(BoundStorage->Slots[1]);
	}

	if (HeadSlot)
	{
		HeadSlot->UpdateItemSlotWidget(BoundStorage->Slots[2]);
	}

	if (ChestSlot)
	{
		ChestSlot->UpdateItemSlotWidget(BoundStorage->Slots[3]);
	}

	if (BackpackSlot)
	{
		BackpackSlot->UpdateItemSlotWidget(BoundStorage->Slots[4]);
	}
}

UNUI_ItemSlotWidget* UNUI_EquipPanel::GetSlotWidget(int32 p_SlotIndex)
{
	UNUI_ItemSlotWidget* SlotWidget = nullptr;

	switch (p_SlotIndex)
	{
	case 0:
		SlotWidget = WeaponPrimarySlot.Get();
		break;
	case 1:
		SlotWidget = WeaponSecondarySlot.Get();
		break;
	case 2:
		SlotWidget = HeadSlot.Get();
		break;
	case 3:
		SlotWidget = ChestSlot.Get();
		break;
	case 4:
		SlotWidget = BackpackSlot.Get();
		break;
	default:
		break;
	}

	return SlotWidget;
}

void UNUI_EquipPanel::UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex)
{
	UNUI_ItemSlotWidget* SlotWidget = nullptr;

	if (!Storage)
	{
		if (SelectedSlotIndex == INDEX_NONE)
		{
			return;
		}

		SlotWidget = GetSlotWidget(SelectedSlotIndex);
		if (SlotWidget)
		{
			SlotWidget->DeselectedSlot();
		}

		SelectedSlotIndex = INDEX_NONE;
		return;
	}

	if (Storage->InvenType != ENSlotType::Equipment)
	{
		if (SelectedSlotIndex == INDEX_NONE)
		{
			return;
		}

		SlotWidget = GetSlotWidget(SelectedSlotIndex);
		if (SlotWidget)
		{
			SlotWidget->DeselectedSlot();
		}

		SelectedSlotIndex = INDEX_NONE;
		return;
	}

	if (SelectedSlotIndex != INDEX_NONE)
	{
		SlotWidget = GetSlotWidget(SelectedSlotIndex);
		if (SlotWidget)
		{
			SlotWidget->DeselectedSlot();
		}
	}

	SelectedSlotIndex = SlotIndex;
	SlotWidget = GetSlotWidget(SelectedSlotIndex);
	if (SlotWidget)
	{
		SlotWidget->SelectedSlot();
	}
}

UNInventoryComponent* UNUI_EquipPanel::GetBoundStorage()
{
	return BoundStorage;
}

int32 UNUI_EquipPanel::GetSelectedSlotIndex()
{
	return SelectedSlotIndex;
}

int32 UNUI_EquipPanel::GetEquipSlotIndex(ENEquipType p_EquipType)
{
	int32 Index = -1;

	switch (p_EquipType)
	{
	case ENEquipType::Weapon:
		if (WeaponPrimarySlot && WeaponPrimarySlot->getCachedSlot().IsEmpty())
		{
			Index = 0;
			break;
		}

		if (WeaponSecondarySlot && WeaponSecondarySlot->getCachedSlot().IsEmpty())
		{
			Index = 1;
			break;
		}

		Index = 0;
		break;

	case ENEquipType::Head:
		Index = 2;
		break;

	case ENEquipType::Chest:
		Index = 3;
		break;

	case ENEquipType::Backpack:
		Index = 4;
		break;
	}

	return Index;
}
