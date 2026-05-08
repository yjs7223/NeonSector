// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NUI_ItemBoxPanel.h"
#include "Inventory/NUI_ItemSlotWidget.h"
#include "NInventoryComponent.h"
#include "PlayerController/NPlayerController.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/TextBlock.h"
#include "NInventoryComponent.h"
#include "NPlayerState.h"
#include "NInteractCrate.h"

namespace
{
	static const TCHAR* BoolToPanelText(bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}
}

void UNUI_ItemBoxPanel::NativeConstruct()
{
	Super::NativeConstruct();

	ANPlayerController* pc = GetOwningPlayer<ANPlayerController>();
	if (pc)
	{
		pc->OnBindItemBoxComp.AddUObject(this, &UNUI_ItemBoxPanel::BindStorage);
		pc->OnStartGenItemSlotUI.AddUObject(this, &UNUI_ItemBoxPanel::StartGenItem);

		if (ANPlayerState* PS = pc->GetPlayerState<ANPlayerState>())
		{
			BindStorage(PS->ItemBox);
		}
	}

	UpdateItemBoxNameText();
}

FReply UNUI_ItemBoxPanel::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_ItemBoxPanel::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UNUI_ItemBoxPanel::HandleSlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition)
{

	OnPanelSlotClicked.Broadcast(Storage, SlotIndex, MouseButton, ViewportPosition);
}

void UNUI_ItemBoxPanel::UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex)
{
	if (!Storage || Storage->InvenType != ENSlotType::ItemBox)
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

void UNUI_ItemBoxPanel::StartGenItem(float p_GenRate, int32 p_SlotIndex)
{
	if (!BoundStorage) return;
	if (p_SlotIndex == INDEX_NONE) return;
	if (!SlotWidgets.IsValidIndex(p_SlotIndex)) return;

	SlotWidgets[p_SlotIndex]->OpenGenOverlay(p_GenRate);
}

void UNUI_ItemBoxPanel::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	/*Refreshinterval += InDeltaTime;
	if (Refreshinterval >= 1.f)
	{
		RefreshAllSlots();
		Refreshinterval -= 1.f;
	}*/
}

void UNUI_ItemBoxPanel::BindStorage(UNInventoryComponent* p_BoundStorage)
{
	//바인딩
	//아이템박스 크기확인후 부족한만큼 위젯 생성
	//위젯이 많으면 그만큼 visiblity, isenable 조정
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
	StorageUpdatedHandle = BoundStorage->OnUpdateInvenUI.AddUObject(this, &UNUI_ItemBoxPanel::RefreshAllSlots);
	UpdateItemBoxNameText();

	BuildSlots();
	RefreshAllSlots();
}

void UNUI_ItemBoxPanel::UnBindStorage()
{
	if (BoundStorage && StorageUpdatedHandle.IsValid())
	{
		BoundStorage->OnUpdateInvenUI.Remove(StorageUpdatedHandle);
		StorageUpdatedHandle.Reset();
	}

	BoundStorage = nullptr;
	UpdateItemBoxNameText();
	ClearSlotWidgets();
}

void UNUI_ItemBoxPanel::UpdateItemBoxNameText()
{
	if (!ItemBoxNameText)
	{
		return;
	}

	FText DisplayText = FText::FromString(TEXT("Item Box"));
	if (BoundStorage)
	{
		if (ANInteractCrate* InteractCrate = Cast<ANInteractCrate>(BoundStorage->GetOwner()))
		{
			const FString CrateName = InteractCrate->GetInteractObjectName();
			if (!CrateName.IsEmpty())
			{
				DisplayText = FText::FromString(CrateName);
			}
		}
	}

	ItemBoxNameText->SetText(DisplayText);
}

void UNUI_ItemBoxPanel::BuildSlots()
{
	if (!BoundStorage) return;

	if (!ItemBox_WrapBox) return;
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
		itemslot->OnItemSlotClicked.AddDynamic(this, &UNUI_ItemBoxPanel::HandleSlotClicked);

		UWrapBoxSlot* wbslot = ItemBox_WrapBox->AddChildToWrapBox(itemslot);
		if (wbslot)
		{
			wbslot->SetPadding(FMargin(5.0f));
			wbslot->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
			wbslot->SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
		}

		SlotWidgets.Add(itemslot);
	}
}

void UNUI_ItemBoxPanel::ClearSlotWidgets()
{
	for (auto s : SlotWidgets)
	{
		s->OnItemSlotClicked.RemoveDynamic(this, &UNUI_ItemBoxPanel::HandleSlotClicked);
		s->RemoveFromParent();
		
	}
	SlotWidgets.Empty();

	if (ItemBox_WrapBox)
	{
		ItemBox_WrapBox->ClearChildren();
	}
}

void UNUI_ItemBoxPanel::RefreshAllSlots()
{
	if (!BoundStorage) return;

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

UNUI_ItemSlotWidget* UNUI_ItemBoxPanel::GetItemSlotWidget(int32 p_SlotIndex)
{
	return SlotWidgets.IsValidIndex(p_SlotIndex) ? SlotWidgets[p_SlotIndex] : nullptr;
}

UNInventoryComponent* UNUI_ItemBoxPanel::GetBoundStorage()
{
	return BoundStorage;
}

int32 UNUI_ItemBoxPanel::GetSelectedSlotIndex()
{
	return SelectedSlotIndex;
}
