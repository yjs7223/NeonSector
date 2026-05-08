// Fill out your copyright notice in the Description page of Project Settings.

#include "Inventory/NUI_StashPanel.h"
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

void UNUI_StashPanel::NativeConstruct()
{
	Super::NativeConstruct();

	if (ANPlayerController* PlayerController = GetOwningPlayer<ANPlayerController>())
	{
		PlayerController->OnBindStashComp.AddUObject(this, &UNUI_StashPanel::BindStorage);

		if (ANPlayerState* PlayerState = PlayerController->GetPlayerState<ANPlayerState>())
		{
			BindStorage(PlayerState->HideoutStash);
		}
	}
}

FReply UNUI_StashPanel::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_StashPanel::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UNUI_StashPanel::HandleSlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition)
{

	OnPanelSlotClicked.Broadcast(Storage, SlotIndex, MouseButton, ViewportPosition);
}

void UNUI_StashPanel::BindStorage(UNInventoryComponent* InBoundStorage)
{
	if (!InBoundStorage)
	{
		return;
	}

	if (BoundStorage && StorageUpdatedHandle.IsValid())
	{
		BoundStorage->OnUpdateInvenUI.Remove(StorageUpdatedHandle);
		StorageUpdatedHandle.Reset();
	}

	BoundStorage = InBoundStorage;
	StorageUpdatedHandle = BoundStorage->OnUpdateInvenUI.AddUObject(this, &UNUI_StashPanel::RefreshAllSlots);

	BuildSlots();
	RefreshAllSlots();
}

void UNUI_StashPanel::BuildSlots()
{
	if (!BoundStorage || !Stash_WrapBox || !SlotWidgetClass)
	{
		return;
	}

	ClearSlotWidgets();

	for (int32 Index = 0; Index < BoundStorage->SlotCount; ++Index)
	{
		UNUI_ItemSlotWidget* ItemSlot = CreateWidget<UNUI_ItemSlotWidget>(this, SlotWidgetClass);
		if (!ItemSlot)
		{
			continue;
		}

		ItemSlot->InitSlot(BoundStorage, Index);
		ItemSlot->SetCachedSlot(BoundStorage->IsValidSlotIndex(Index) ? BoundStorage->Slots[Index] : FItemSlot());
		ItemSlot->OnItemSlotClicked.AddDynamic(this, &UNUI_StashPanel::HandleSlotClicked);

		if (UWrapBoxSlot* WrapSlot = Stash_WrapBox->AddChildToWrapBox(ItemSlot))
		{
			WrapSlot->SetPadding(FMargin(5.0f));
			WrapSlot->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
			WrapSlot->SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
		}

		SlotWidgets.Add(ItemSlot);
	}
}

void UNUI_StashPanel::ClearSlotWidgets()
{
	for (UNUI_ItemSlotWidget* SlotWidget : SlotWidgets)
	{
		if (!SlotWidget)
		{
			continue;
		}

		SlotWidget->OnItemSlotClicked.RemoveDynamic(this, &UNUI_StashPanel::HandleSlotClicked);
		SlotWidget->RemoveFromParent();
	}

	SlotWidgets.Empty();

	if (Stash_WrapBox)
	{
		Stash_WrapBox->ClearChildren();
	}
}

void UNUI_StashPanel::RefreshAllSlots()
{
	if (!BoundStorage)
	{
		return;
	}

	if (SlotWidgets.Num() != BoundStorage->SlotCount)
	{
		BuildSlots();
	}

	for (UNUI_ItemSlotWidget* SlotWidget : SlotWidgets)
	{
		if (!SlotWidget)
		{
			continue;
		}

		const int32 SlotIndex = SlotWidget->GetSlotIndex();
		SlotWidget->UpdateItemSlotWidget(BoundStorage->IsValidSlotIndex(SlotIndex) ? BoundStorage->Slots[SlotIndex] : FItemSlot());
	}
}

void UNUI_StashPanel::UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex)
{
	if (!Storage || Storage->InvenType != ENSlotType::Stash)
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

UNUI_ItemSlotWidget* UNUI_StashPanel::GetItemSlotWidget(int32 SlotIndex)
{
	return SlotWidgets.IsValidIndex(SlotIndex) ? SlotWidgets[SlotIndex] : nullptr;
}

UNInventoryComponent* UNUI_StashPanel::GetBoundStorage()
{
	return BoundStorage;
}
