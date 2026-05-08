// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NUI_InvenPanel.h"
#include "Components/UniformGridPanel.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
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
}

void UNUI_InvenPanel::NativeConstruct()
{
	Super::NativeConstruct();
	ANPlayerController* pc = GetOwningPlayer<ANPlayerController>();
	if (pc)
	{
		pc->OnBindInvenComp.AddUObject(this, &UNUI_InvenPanel::BindStorage);

		if (ANPlayerState* PS = pc->GetPlayerState<ANPlayerState>())
		{
			BindStorage(PS->Inventory);
		}
	}
}

void UNUI_InvenPanel::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
}

FReply UNUI_InvenPanel::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_InvenPanel::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UNUI_InvenPanel::HandleSlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition)
{

	OnPanelSlotClicked.Broadcast(Storage, SlotIndex, MouseButton, ViewportPosition);
}

void UNUI_InvenPanel::UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex)
{
	if (!Storage || Storage->InvenType != ENSlotType::Inventory)
	{
		if (SelectedSlotIndex != INDEX_NONE && SlotWidgets.IsValidIndex(SelectedSlotIndex))
		{
			SlotWidgets[SelectedSlotIndex]->DeselectedSlot();
		}

		SelectedSlotIndex = INDEX_NONE;
		return;
	}

	if (!SlotWidgets.IsValidIndex(SlotIndex))
	{
		return;
	}

	if (SelectedSlotIndex != INDEX_NONE && SlotWidgets.IsValidIndex(SelectedSlotIndex))
	{
		SlotWidgets[SelectedSlotIndex]->DeselectedSlot();
	}

	SelectedSlotIndex = SlotIndex;
	SlotWidgets[SelectedSlotIndex]->SelectedSlot();
}

void UNUI_InvenPanel::BindStorage(UNInventoryComponent* p_BoundStorage)
{
	if (!p_BoundStorage)
	{
		return;
	}

	if (BoundStorage && StorageUpdatedHandle.IsValid())
	{
		BoundStorage->OnUpdateInvenUI.Remove(StorageUpdatedHandle);
		StorageUpdatedHandle.Reset();
	}

	BoundStorage = p_BoundStorage;
	StorageUpdatedHandle = BoundStorage->OnUpdateInvenUI.AddUObject(this, &UNUI_InvenPanel::RefreshAllSlots);

	BuildSlots();
	RefreshAllSlots();
}

void UNUI_InvenPanel::BuildSlots()
{
	if (!BoundStorage) return;
	if (!Inven_WrapBox) return;
	if (!SlotWidgetClass) return;

	ClearSlotWidgets();

	for (int i = 0; i < BoundStorage->SlotCount; ++i)
	{
		UNUI_ItemSlotWidget* itemslot = CreateWidget<UNUI_ItemSlotWidget>(this, SlotWidgetClass);
		if (!itemslot)
		{
			continue;
		}
		
		itemslot->InitSlot(BoundStorage, i);
		itemslot->SetCachedSlot(BoundStorage->IsValidSlotIndex(i) ? BoundStorage->Slots[i] : FItemSlot());
		itemslot->OnItemSlotClicked.AddDynamic(this, &UNUI_InvenPanel::HandleSlotClicked);
		itemslot->Priority = 101;
		UWrapBoxSlot* wbslot = Inven_WrapBox->AddChildToWrapBox(itemslot);
		if (wbslot)
		{
			
			wbslot->SetPadding(FMargin(10.0f));
			wbslot->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
			wbslot->SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
		}

		SlotWidgets.Add(itemslot);
	}
}

void UNUI_InvenPanel::ClearSlotWidgets()
{
	for (UNUI_ItemSlotWidget* SlotWidget : SlotWidgets)
	{
		if (!SlotWidget)
		{
			continue;
		}

		SlotWidget->OnItemSlotClicked.RemoveDynamic(this, &UNUI_InvenPanel::HandleSlotClicked);
		SlotWidget->RemoveFromParent();
	}

	SlotWidgets.Empty();

	if (Inven_WrapBox)
	{
		Inven_WrapBox->ClearChildren();
	}
}

void UNUI_InvenPanel::RefreshAllSlots()
{
	if (!BoundStorage)
	{
		return;
	}

	if (SlotWidgets.Num() != BoundStorage->SlotCount)
	{
		BuildSlots();
	}

	for (auto& s : SlotWidgets)
	{
		if (!s)
		{
			continue;
		}

		const int32 SlotIndex = s->GetSlotIndex();
		s->UpdateItemSlotWidget(BoundStorage->IsValidSlotIndex(SlotIndex) ? BoundStorage->Slots[SlotIndex] : FItemSlot());
	}

}

UNUI_ItemSlotWidget* UNUI_InvenPanel::GetItemSlotWidget(int32 p_SlotIndex)
{
	if (p_SlotIndex < 0 || !SlotWidgets.IsValidIndex(p_SlotIndex))
	{
		return nullptr;
	}


	return SlotWidgets[p_SlotIndex];
}

UNInventoryComponent* UNUI_InvenPanel::GetBoundStorage()
{
	if (BoundStorage)
	{
		return BoundStorage;
	}

	return nullptr;
}

int32 UNUI_InvenPanel::GetSelectedSlotIndex()
{
	return SelectedSlotIndex;
}
