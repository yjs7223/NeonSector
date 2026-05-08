// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NUI_InventoryWidget.h"
#include "Components/Overlay.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "PlayerController/NPlayerController.h"
#include "Inventory/NUI_ContextMenuWidget.h"
#include "Inventory/NUI_InvenPanel.h"
#include "Inventory/NUI_EquipPanel.h"
#include "Inventory/NUI_StashPanel.h"
#include "Inventory/NUI_ItemBoxPanel.h"
#include "Inventory/NUI_ItemSlotWidget.h"
#include "Inventory/NUI_ItemTooltipWidget.h"
#include "Inventory/NUI_DropZoneWidget.h"
#include "Inventory/NItemDragOperation.h"
#include "NInventoryComponent.h"
#include "Project_N/Data/AmmoDataAsset.h"
#include "Project_N/Data/WeaponDataAsset.h"
#include "System/ItemManagementSubsystem.h"
#include "System/ItemDefinitionSubsystem.h"
#include "System/NCoopSubsystem.h"
#include "NPlayerState.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Animation/WidgetAnimation.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
	static const TCHAR* BoolToText(bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}

	EWeaponType GetWeaponTypeFromTooltipItemId(FName ItemId)
	{
		static const FName RifleId(TEXT("item_common_m4x"));
		static const FName PistolId(TEXT("item_common_model11"));
		static const FName ShotgunId(TEXT("item_common_rs12"));
		static const FName SniperId(TEXT("item_common_n700"));

		if (ItemId == RifleId)
		{
			return EWeaponType::Rifle;
		}

		if (ItemId == PistolId)
		{
			return EWeaponType::Pistol;
		}

		if (ItemId == ShotgunId)
		{
			return EWeaponType::Shotgun;
		}

		if (ItemId == SniperId)
		{
			return EWeaponType::Sniper;
		}

		return EWeaponType::None;
	}

	EAmmoType ToRuntimeAmmoType(ENAmmoType InAmmoType)
	{
		switch (InAmmoType)
		{
		case ENAmmoType::Small:
			return EAmmoType::Small;
		case ENAmmoType::Medium:
			return EAmmoType::Medium;
		case ENAmmoType::Large:
			return EAmmoType::Large;
		case ENAmmoType::Buckshot:
			return EAmmoType::Slug;
		default:
			return EAmmoType::None;
		}
	}
}

void UNUI_InventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	ANPlayerController* pc = GetOwningPlayer<ANPlayerController>();
	if (pc)
	{
		pc->OnOpenInven.AddUObject(this, &UNUI_InventoryWidget::OpenInven);
		pc->OnCloseInven.AddUObject(this, &UNUI_InventoryWidget::CloseInven);
		pc->OnOpenItemBox.AddUObject(this, &UNUI_InventoryWidget::OpenItemBoxPanel);
		pc->OnCloseItemBox.AddUObject(this, &UNUI_InventoryWidget::CloseItemBoxPanel);
		pc->OnBindInvenComp.AddUObject(this, &UNUI_InventoryWidget::HandleInventoryStorageBound);
		pc->OnBindEquipComp.AddUObject(this, &UNUI_InventoryWidget::HandleEquipmentStorageBound);
		pc->OnBindStashComp.AddUObject(this, &UNUI_InventoryWidget::HandleStashStorageBound);
		pc->OnBindItemBoxComp.AddUObject(this, &UNUI_InventoryWidget::HandleItemBoxStorageBound);
	}

	if (ANPlayerState* OwningPlayerState = GetOwningPlayerState<ANPlayerState>())
	{
		OwningPlayerState->OnInventoryActionMessage.RemoveAll(this);
	}
	
	if (InvenCanvas)
	{
		InvenCanvas->SetRenderOpacity(0.f);
	}

	if (ItemTooltip)
	{
		ItemTooltip->SetVisibility(ESlateVisibility::Collapsed);
		ItemTooltip->SetRenderOpacity(0.f);
		ItemTooltip->SetIsEnabled(false);
		ItemTooltip->OnResolveTypeText.BindUObject(this, &UNUI_InventoryWidget::ResolveTooltipTypeText);
		ItemTooltip->OnResolveDamageText.BindUObject(this, &UNUI_InventoryWidget::ResolveTooltipDamageText);
		ItemTooltip->OnResolveStackText.BindUObject(this, &UNUI_InventoryWidget::ResolveTooltipStackText);
	}

	if (InvenPanel)
	{
		InvenPanel->OnPanelSlotClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleAnySlotClicked);
		
	}

	if (SortButton)
	{
		SortButton->OnClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleSortButtonClicked);
	}

	if (SortStashButton)
	{
		SortStashButton->OnClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleSortStashButtonClicked);
	}

	if (DepositAllButton)
	{
		DepositAllButton->OnClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleDepositAllButtonClicked);
	}

	if (EquipPanel)
	{
		EquipPanel->OnPanelSlotClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleAnySlotClicked);
	}

	if (StashPanel)
	{
		StashPanel->OnPanelSlotClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleAnySlotClicked);
	}

	if (ItemBoxPanel)
	{
		ItemBoxPanel->OnPanelSlotClicked.AddDynamic(this, &UNUI_InventoryWidget::HandleAnySlotClicked);
		ItemBoxPanel->SetVisibility(ESlateVisibility::Collapsed);
		ItemBoxPanel->SetRenderOpacity(0.f);
		ItemBoxPanel->SetIsEnabled(false);
	}

	if (ContextMenuWidgetClass == nullptr)
	{
		ContextMenuWidgetClass = UNUI_ContextMenuWidget::StaticClass();
	}

	TArray<UNUI_ItemSlotWidget*> LegacyQuickSlotWidgets = { QuickSlot4Widget, QuickSlot5Widget, QuickSlot6Widget, QuickSlot7Widget };
	for (UNUI_ItemSlotWidget* LegacyQuickSlotWidget : LegacyQuickSlotWidgets)
	{
		if (LegacyQuickSlotWidget)
		{
			LegacyQuickSlotWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (!ContextMenuWidget && ContextMenuWidgetClass)
	{
		ContextMenuWidget = CreateWidget<UNUI_ContextMenuWidget>(GetOwningPlayer(), ContextMenuWidgetClass);
		if (ContextMenuWidget)
		{
			ContextMenuWidget->OnPrimaryClicked.AddUObject(this, &UNUI_InventoryWidget::OnClickRightMenuFirstButton);
			ContextMenuWidget->OnSecondaryClicked.AddUObject(this, &UNUI_InventoryWidget::OnClickRightMenuSecondButton);
			ContextMenuWidget->OnTertiaryClicked.AddUObject(this, &UNUI_InventoryWidget::OnClickRightMenuThirdButton);
			ContextMenuWidget->OnQuaternaryClicked.AddUObject(this, &UNUI_InventoryWidget::OnClickRightMenuFourthButton);
			ContextMenuWidget->OnSplitSubmitted.AddUObject(this, &UNUI_InventoryWidget::HandleContextSplitSubmitted);

			ContextMenuWidget->HideMenu();
		}
	}

	if (DropZoneWidget)
	{
		DropZoneWidget->OnDropZoneDrop.BindUObject(this, &UNUI_InventoryWidget::HandleDropZoneDrop);
	}

	if (InvenCloseAnim)
	{
		FWidgetAnimationDynamicEvent InvenCloseEvent;
		InvenCloseEvent.BindDynamic(this, &UNUI_InventoryWidget::FinishCloseInven);
		BindToAnimationFinished(InvenCloseAnim, InvenCloseEvent);
	}

	if (ItemBoxCloseAnim)
	{
		FWidgetAnimationDynamicEvent ItemBoxCloseEvent;
		ItemBoxCloseEvent.BindDynamic(this, &UNUI_InventoryWidget::FinishCloseItemBoxPanel);
		BindToAnimationFinished(ItemBoxCloseAnim, ItemBoxCloseEvent);
	}


	SetIsEnabled(bIsOpenInven);
	SetInteractionState(EInventoryInteractionState::Closed);
	BindQuickSlotOwnerState();
	UpdateQuickSlotWidgets();
	UpdateHideoutOnlyControls();
}

void UNUI_InventoryWidget::NativeDestruct()
{
	if (DropZoneWidget)
	{
		DropZoneWidget->OnDropZoneDrop.Unbind();
	}

	BindObservedStorage(nullptr, ObservedInventoryStorage, ObservedInventoryHandle);
	BindObservedStorage(nullptr, ObservedEquipmentStorage, ObservedEquipmentHandle);
	BindObservedStorage(nullptr, ObservedStashStorage, ObservedStashHandle);
	BindObservedStorage(nullptr, ObservedItemBoxStorage, ObservedItemBoxHandle);

	Super::NativeDestruct();
}

void UNUI_InventoryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bPendingInventoryAction)
	{
		PendingInventoryActionElapsed += InDeltaTime;
		if (PendingInventoryActionElapsed >= 2.0f)
		{
			EndPendingInventoryAction();
		}
	}

	if (bIsUseItem)
	{
		nowUseItemRate += InDeltaTime;
		if (nowUseItemRate > useItemRate)
		{
			bIsUseItem = false;
			UseSelectedItem();
		}
	}
	else
	{
		nowUseItemRate = 0.f;
	}

	if (!bInventoryMessageAnimationPlaying && InventoryMessageRemainingTime > 0.0f)
	{
		InventoryMessageRemainingTime -= InDeltaTime;
		if (InventoryMessageRemainingTime <= 0.0f && InventoryMessageText)
		{
			InventoryMessageRemainingTime = 0.0f;
			InventoryMessageText->SetVisibility(ESlateVisibility::Collapsed);
			InventoryMessageText->SetText(FText::GetEmpty());
		}
	}
}

FReply UNUI_InventoryWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_InventoryWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	if (bIsOpenInven && !bPendingInventoryAction)
	{
		const FKey ClickedButton = InMouseEvent.GetEffectingButton();
		if (ClickedButton == EKeys::LeftMouseButton || ClickedButton == EKeys::RightMouseButton)
		{

			CloseItemTooltip();
			CloseRightMenu();
			ClearSelection();

			if (!bIsUseItem)
			{
				SetInteractionState(EInventoryInteractionState::Browsing);
			}

			return FReply::Handled();
		}
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UNUI_InventoryWidget::HandleAnySlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition)
{
	if (!Storage)
	{
		return;
	}

	if (!bIsOpenInven || bPendingInventoryAction)
	{
		return;
	}

	if (InteractionState == EInventoryInteractionState::UsingItem)
	{
		return;
	}

	const FInventorySlotRef ClickedSlot = MakeSlotRef(Storage, SlotIndex);

	if (MouseButton == EKeys::LeftMouseButton)
	{
		PendingContextMenuViewportPosition = FVector2D::ZeroVector;
		CloseRightMenu();

		if (!ClickedSlot.HasItem())
		{
			ClearSelection();
			CloseItemTooltip();
			SetInteractionState(EInventoryInteractionState::Browsing);
			return;
		}

		if (SelectedSlot.IsSameSlot(ClickedSlot))
		{
			ClearSelection();
			CloseItemTooltip();
		}
		else
		{
			SelectSlot(ClickedSlot);
			OpenItemTooltip();
		}

		SetInteractionState(EInventoryInteractionState::Browsing);
		return;
	}

	if (MouseButton == EKeys::RightMouseButton)
	{
		PendingContextMenuViewportPosition = ViewportPosition;

		if (bIsOpenRightMenu)
		{
			CloseRightMenu();
			return;
		}

		if (!ClickedSlot.HasItem())
		{
			CloseRightMenu();
			return;
		}

		SelectSlot(ClickedSlot);
		SetContextSlot(ClickedSlot);
		OpenRightMenu();
		SetInteractionState(EInventoryInteractionState::ContextMenu);
		return;
	}

	CloseItemTooltip();
	CloseRightMenu();
	ClearSelection();
}

void UNUI_InventoryWidget::HandleAnySlotDoubleClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton)
{
	if (!Storage || MouseButton != EKeys::LeftMouseButton)
	{
		return;
	}

	if (!bIsOpenInven || bPendingInventoryAction || InteractionState == EInventoryInteractionState::UsingItem)
	{
		return;
	}

	const FInventorySlotRef ClickedSlot = MakeSlotRef(Storage, SlotIndex);
	if (!ClickedSlot.HasItem())
	{
		return;
	}

	CloseRightMenu();
	SelectSlot(ClickedSlot);

	switch (Storage->InvenType)
	{
	case ENSlotType::Inventory:
		if (TryHandleInventorySlotDoubleClick(ClickedSlot))
		{
			return;
		}
		break;

	case ENSlotType::Stash:
	case ENSlotType::ItemBox:
		if (TryLootStorageSlotToInventory(ClickedSlot))
		{
			return;
		}
		break;

	case ENSlotType::Equipment:
		if (TryUnequipSlotToInventory(ClickedSlot))
		{
			return;
		}
		break;

	default:
		break;
	}
}

void UNUI_InventoryWidget::NotifySlotDoubleClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton)
{
	HandleAnySlotDoubleClicked(Storage, SlotIndex, MouseButton);
}

void UNUI_InventoryWidget::UpdateAllPanel(UNInventoryComponent* Storage, int32 SlotIndex)
{
	if (InvenPanel)
	{
		InvenPanel->UpdateSelected(Storage, SlotIndex);
	}

	if (EquipPanel)
	{
		EquipPanel->UpdateSelected(Storage, SlotIndex);
	}

	if (ItemBoxPanel)
	{
		ItemBoxPanel->UpdateSelected(Storage, SlotIndex);
	}

	if (StashPanel)
	{
		StashPanel->UpdateSelected(Storage, SlotIndex);
	}
}

void UNUI_InventoryWidget::OpenInven()
{

	bCloseInvenPending = false;

	if (InvenCloseAnim && IsAnimationPlaying(InvenCloseAnim))
	{
	}

	CloseRightMenu();
	ClearContextSlot();

	bIsOpenInven = true;
	SetIsEnabled(bIsOpenInven);
	SetVisibility(ESlateVisibility::Visible);
	if (InvenCanvas)
	{
		InvenCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		InvenCanvas->SetRenderOpacity(1.f);
	}

	BindQuickSlotOwnerState();
	UpdateQuickSlotWidgets();
	SetInteractionState(EInventoryInteractionState::Browsing);
	EndPendingInventoryAction();
	UpdateHideoutOnlyControls();

	PlayOpenInvenAnim();

}

void UNUI_InventoryWidget::CloseInven()
{

	if (!bIsOpenInven && !(InvenCloseAnim && IsAnimationPlaying(InvenCloseAnim)))
	{
		StopAnimation(InvenOpenAnim);
	}

	CloseItemTooltip();
	CloseRightMenu();
	CancleUseItem();
	EndPendingInventoryAction();
	ResetInteractionState();
	bCloseInvenPending = true;

	PlayCloseInvenAnim();

	if (bIsOpenItemBox)
	{
		CloseItemBoxPanel();
	}

}

void UNUI_InventoryWidget::FinishCloseInven()
{

	if (!bCloseInvenPending)
	{
		return;
	}

	bIsOpenInven = false;
	bCloseInvenPending = false;
	SetIsEnabled(false);

	if (InvenCanvas)
	{
		InvenCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		InvenCanvas->SetRenderOpacity(0.f);
	}

	if (PlayerOverlay)
	{
		PlayerOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (ItemTooltip)
	{
		ItemTooltip->SetVisibility(ESlateVisibility::Collapsed);
		ItemTooltip->SetRenderOpacity(0.f);
	}
	UpdateAllPanel(nullptr, INDEX_NONE);

	CloseRightMenu();
	CloseItemBoxPanel();
	SetInteractionState(EInventoryInteractionState::Closed);

}

void UNUI_InventoryWidget::FinishCloseItemBoxPanel()
{
	if (!bCloseItemBoxPending || !ItemBoxPanel)
	{
		return;
	}

	bCloseItemBoxPending = false;
	bIsOpenItemBox = false;
	ItemBoxPanel->SetVisibility(ESlateVisibility::Collapsed);
	ItemBoxPanel->SetRenderOpacity(0.f);
	ItemBoxPanel->SetIsEnabled(false);
	ItemBoxPanel->UnBindStorage();
}

void UNUI_InventoryWidget::PlayOpenInvenAnim()
{
	//2026-04-21 인벤토리 열기 사운드 재생
	if (OpenInvenSound)
	{
		UGameplayStatics::PlaySound2D(this, OpenInvenSound);
	}

	if (InvenOpenAnim)
	{
		PlayAnimation(InvenOpenAnim);
	}
}

void UNUI_InventoryWidget::PlayCloseInvenAnim()
{
	if (InvenCloseAnim)
	{
		PlayAnimation(InvenCloseAnim);
	}
	else
	{
		FinishCloseInven();
	}
}

void UNUI_InventoryWidget::OpenItemTooltip()
{
	if (!ItemTooltip)
	{
		return;
	}

	if (SelectedSlot.HasItem())
	{
		const FItemSlot& SelectedItemSlot = SelectedSlot.Storage->Slots[SelectedSlot.SlotIndex];
		if (SelectedSlot.Storage->InvenType == ENSlotType::ItemBox && !SelectedItemSlot.bIdentified)
		{
			CloseItemTooltip();
			return;
		}

		ItemTooltip->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ItemTooltip->SetRenderOpacity(1.f);
		ItemTooltip->SetIsEnabled(true);
		ItemTooltip->UpdateItemTooltipWidget(SelectedItemSlot);
		return;
	}

	CloseItemTooltip();
}

void UNUI_InventoryWidget::CloseItemTooltip()
{
	if (ItemTooltip)
	{
		ItemTooltip->SetVisibility(ESlateVisibility::Collapsed);
		ItemTooltip->SetRenderOpacity(0.f);
		ItemTooltip->SetIsEnabled(false);
	}
}

void UNUI_InventoryWidget::UseSelectedItem()
{
	ANPlayerController* pc = GetOwningPlayer<ANPlayerController>();
	if (!pc) return;

	if (UsingSlot)
	{
		pc->Request_UseSelectedItem(UsingSlot->GetOwningStorage()->InvenType, UsingSlot->GetSlotIndex());
		SetInteractionState(EInventoryInteractionState::Browsing);
	}

	CancleUseItem();
}

void UNUI_InventoryWidget::StartUseItem()
{
	if (!UsingSlot)
	{
		return;
	}

	UsingSlot->OpenUseOverlay(useItemRate);
	bIsUseItem = true;
	nowUseItemRate = 0.f;
	SetInteractionState(EInventoryInteractionState::UsingItem);
}

void UNUI_InventoryWidget::CancleUseItem()
{
	bIsUseItem = false;
	nowUseItemRate = 0.f;
	UsingSlot = nullptr;
	if (bIsOpenInven)
	{
		SetInteractionState(EInventoryInteractionState::Browsing);
	}
}

void UNUI_InventoryWidget::OnClickUseItemButton()
{
	if (SelectedSlot.HasItem())
	{
		SetContextSlot(SelectedSlot);
		UsingSlot = GetSlotWidget(SelectedSlot.Storage->InvenType, SelectedSlot.SlotIndex);
		StartUseItem();
	}
}

void UNUI_InventoryWidget::OpenRightMenu()
{
	if (!ContextSlot.HasItem())
	{
		return;
	}

	if (!ContextMenuWidget)
	{
		return;
	}

	ContextMenuWidget->CloseSplitEntry();

	FText PrimaryLabel;
	bool bEnablePrimary = false;
	FText SecondaryLabel;
	bool bShowSecondary = false;
	bool bEnableSecondary = false;
	FText TertiaryLabel;
	bool bShowTertiary = false;
	bool bEnableTertiary = false;
	FText QuaternaryLabel;
	bool bShowQuaternary = false;
	bool bEnableQuaternary = false;
	if (!BuildContextMenuConfig(
		PrimaryLabel,
		bEnablePrimary,
		SecondaryLabel,
		bShowSecondary,
		bEnableSecondary,
		TertiaryLabel,
		bShowTertiary,
		bEnableTertiary,
		QuaternaryLabel,
		bShowQuaternary,
		bEnableQuaternary))
	{
		CloseRightMenu();
		return;
	}

	FVector2D MousePosViewport = FVector2D::ZeroVector;
	bool bHasAnchorPosition = false;
	if (!PendingContextMenuViewportPosition.IsNearlyZero())
	{
		MousePosViewport = PendingContextMenuViewportPosition;
		bHasAnchorPosition = true;
	}
	else
	{
		if (const UWorld* World = GetWorld())
		{
			MousePosViewport = UWidgetLayoutLibrary::GetMousePositionOnViewport(World);
			bHasAnchorPosition = true;
		}
	}

	if (!bHasAnchorPosition)
	{
		return;
	}

	ContextMenuWidget->ConfigureMenu(
		PrimaryLabel,
		bEnablePrimary,
		SecondaryLabel,
		bShowSecondary,
		bEnableSecondary,
		TertiaryLabel,
		bShowTertiary,
		bEnableTertiary,
		QuaternaryLabel,
		bShowQuaternary,
		bEnableQuaternary);
	ContextMenuWidget->ShowAtViewportPosition(MousePosViewport);
	bIsOpenRightMenu = true;
}

void UNUI_InventoryWidget::CloseRightMenu()
{
	bIsOpenRightMenu = false;
	PendingContextMenuViewportPosition = FVector2D::ZeroVector;

	if (ContextMenuWidget)
	{
		ContextMenuWidget->HideMenu();
	}

	ClearContextSlot();

	if (bIsOpenInven && !bIsUseItem)
	{
		SetInteractionState(EInventoryInteractionState::Browsing);
	}
}

void UNUI_InventoryWidget::OpenItemBoxPanel()
{
	if (ItemBoxPanel)
	{
		bCloseItemBoxPending = false;
		StopAnimation(ItemBoxCloseAnim);
		bIsOpenItemBox = true;
		ItemBoxPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ItemBoxPanel->SetRenderOpacity(1.f);
		ItemBoxPanel->SetIsEnabled(true);


		if (ItemBoxOpenAnim)
		{
			PlayAnimation(ItemBoxOpenAnim);
		}
	}
}

void UNUI_InventoryWidget::CloseItemBoxPanel()
{
	if (!ItemBoxPanel)
	{
		return;
	}

	if (bCloseItemBoxPending)
	{
		return;
	}

	if (!bIsOpenItemBox)
	{
		ItemBoxPanel->SetVisibility(ESlateVisibility::Collapsed);
		ItemBoxPanel->SetRenderOpacity(0.f);
		ItemBoxPanel->SetIsEnabled(false);
		ItemBoxPanel->UnBindStorage();
		return;
	}

	StopAnimation(ItemBoxOpenAnim);
	bCloseItemBoxPending = true;
	bIsOpenItemBox = false;

	if (ItemBoxCloseAnim)
	{
		ItemBoxPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ItemBoxPanel->SetIsEnabled(false);
		PlayAnimation(ItemBoxCloseAnim);
	}
	else
	{
		FinishCloseItemBoxPanel();
	}
}

void UNUI_InventoryWidget::OnClickRightMenuFirstButton()
{
	if (!ContextSlot.HasItem()) return;

	const FInventorySlotRef LocalContextSlot = ContextSlot;
	UNInventoryComponent* const ContextStorage = LocalContextSlot.Storage;
	const int32 ContextSlotIndex = LocalContextSlot.SlotIndex;
	if (!ContextStorage || !ContextStorage->IsValidSlotIndex(ContextSlotIndex))
	{
		CloseRightMenu();
		return;
	}

	FItemSlot& slot = ContextStorage->Slots[ContextSlotIndex];

	if (slot.IsEmpty())
	{
		return;
	}

	FName id = slot.GetDefId();

	UGameInstance* gi = GetWorld()->GetGameInstance();
	if (!gi) return;

	UItemDefinitionSubsystem* ids = gi->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ids) return;

	const UNItemDefinition* item = ids->FindItemDefinition(id);
	if (!item) return;

	ANPlayerState* ps = GetOwningPlayerState<ANPlayerState>();
	if (!ps) return;

	//인벤아이템 사용 처리
	if (ContextStorage->InvenType == ENSlotType::Inventory)
	{
		if (item->IsEquippable())
		{
			if (!InvenPanel || !EquipPanel || !InvenPanel->GetBoundStorage() || !EquipPanel->GetBoundStorage())
			{
				CloseRightMenu();
				return;
			}

			FItemMoveRequest src;
			src.InvenRef = InvenPanel->GetBoundStorage();
			src.Index = slot.SlotIndex;
			src.InvenOwner = ps;

			FItemMoveRequest dest;
			dest.InvenRef = EquipPanel->GetBoundStorage();
			dest.Index = EquipPanel->GetEquipSlotIndex(item->EquipSlotType);
			dest.InvenOwner = ps;

			BeginPendingInventoryAction();
			ps->Request_EquipItem(src, dest, 1);
			return;
		}

		if (item->ItemType == ENItemType::Usable)
		{
			UsingSlot = GetSlotWidget(ContextStorage->InvenType, ContextSlotIndex);
			StartUseItem();
			CloseRightMenu();
			return;
		}
	}

	if (ContextStorage->InvenType == ENSlotType::ItemBox)
	{
		if (!ps->Inventory)
		{
			CloseRightMenu();
			return;
		}

		FItemMoveRequest src;
		src.InvenOwner = ContextStorage->GetOwner();
		src.Index = ContextSlotIndex;
		src.InvenRef = ContextStorage;
		int32 quant = ContextStorage->Slots[ContextSlotIndex].GetQuantity();

		FItemMoveRequest dest;
		dest.InvenOwner = ps;
		dest.InvenRef = ps->Inventory;

		bool canMove = ps->Inventory->CheckCanAddItem(ContextStorage->Slots[ContextSlotIndex].GetDefId());
		if (!canMove)
		{
			CloseRightMenu();
			return;
		}

		dest.Index = ps->Inventory->GetFirstItemSlot(ContextStorage->Slots[ContextSlotIndex].GetDefId());
		if (dest.Index == -1)
		{
			dest.Index = ps->Inventory->GetFirstEmptySlot();
		}

		BeginPendingInventoryAction();
		ps->Request_MoveItem(src, dest, quant);
		return;
	}

	if (ContextStorage->InvenType == ENSlotType::Equipment)
	{
		if (!InvenPanel || !InvenPanel->GetBoundStorage() || !ps->Inventory)
		{
			CloseRightMenu();
			return;
		}

		FItemMoveRequest src;
		src.InvenOwner = ps;
		src.InvenRef = ContextStorage;
		src.Index = ContextSlotIndex;

		FItemMoveRequest dest;
		dest.InvenOwner = ps;
		dest.InvenRef = InvenPanel->GetBoundStorage();
		dest.Index = ps->Inventory->GetFirstItemSlot(slot.GetDefId());
		if (dest.Index == -1)
		{
			dest.Index = ps->Inventory->GetFirstEmptySlot();
		}

		if (dest.Index != INDEX_NONE)
		{
			BeginPendingInventoryAction();
			ps->Request_UnEquipItem(src, dest, 1);
			return;
		}

		ShowInventoryMessage(TEXT("Inventory is full."));
		CloseRightMenu();
		return;
	}

	if (ContextStorage->InvenType == ENSlotType::Stash)
	{
		if (!InvenPanel || !InvenPanel->GetBoundStorage() || !ps->Inventory)
		{
			CloseRightMenu();
			return;
		}

		FItemMoveRequest src;
		src.InvenOwner = ps;
		src.InvenRef = ContextStorage;
		src.Index = ContextSlotIndex;

		FItemMoveRequest dest;
		dest.InvenOwner = ps;
		dest.InvenRef = InvenPanel->GetBoundStorage();
		dest.Index = ps->Inventory->GetFirstItemSlot(slot.GetDefId());
		if (dest.Index == -1)
		{
			dest.Index = ps->Inventory->GetFirstEmptySlot();
		}

		if (dest.Index != INDEX_NONE)
		{
			BeginPendingInventoryAction();
			ps->Request_MoveItem(src, dest, slot.GetQuantity());
			return;
		}

		ShowInventoryMessage(TEXT("Inventory is full."));
		CloseRightMenu();
		return;
	}

	CloseRightMenu();
}

void UNUI_InventoryWidget::OnClickRightMenuSecondButton()
{
	if (!ContextSlot.HasItem())
	{
		return;
	}

	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState || ContextSlot.Storage->InvenType != ENSlotType::Inventory)
	{
		CloseRightMenu();
		return;
	}

	FItemSlot& ContextItemSlot = ContextSlot.Storage->Slots[ContextSlot.SlotIndex];
	if (ContextItemSlot.IsEmpty())
	{
		CloseRightMenu();
		return;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI)
	{
		CloseRightMenu();
		return;
	}

	UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!IDS)
	{
		CloseRightMenu();
		return;
	}

	const UNItemDefinition* ItemDef = IDS->FindItemDefinition(ContextItemSlot.GetDefId());
	if (!ItemDef)
	{
		CloseRightMenu();
		return;
	}

	if (!(PlayerState->HideoutStash && PlayerState->IsHideoutPhase()))
	{
		TryDropSlotToWorld(ContextSlot, ContextItemSlot.GetQuantity());
		CloseRightMenu();
		return;
	}

	FItemMoveRequest Src = PlayerState->MakeMoveRequest(ContextSlot.Storage, ContextSlot.SlotIndex);
	BeginPendingInventoryAction();
	PlayerState->Request_StoreInventoryItemToStash(Src.Index);

	CloseRightMenu();
}

void UNUI_InventoryWidget::OnClickRightMenuThirdButton()
{
	if (!ContextSlot.HasItem())
	{
		CloseRightMenu();
		return;
	}

	const FInventorySlotRef LocalContextSlot = ContextSlot;
	if (TryDropSlotToWorld(LocalContextSlot, LocalContextSlot.Storage->Slots[LocalContextSlot.SlotIndex].GetQuantity()))
	{
		CloseRightMenu();
		return;
	}

	CloseRightMenu();
}

void UNUI_InventoryWidget::OnClickRightMenuFourthButton()
{
	if (!ContextSlot.HasItem())
	{
		CloseRightMenu();
		return;
	}

	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState || !ContextSlot.Storage)
	{
		CloseRightMenu();
		return;
	}

	FItemSlot& ContextItemSlot = ContextSlot.Storage->Slots[ContextSlot.SlotIndex];
	if (ContextItemSlot.IsEmpty() || ContextItemSlot.GetQuantity() <= 1)
	{
		CloseRightMenu();
		return;
	}

	const int32 EmptySlotIndex = ContextSlot.Storage->GetFirstEmptySlot();
	if (EmptySlotIndex == INDEX_NONE)
	{
		ShowInventoryMessage(TEXT("No empty slot to split into."));
		CloseRightMenu();
		return;
	}

	if (!ContextMenuWidget)
	{
		return;
	}

	const int32 SplitQuantity = FMath::Max(1, ContextItemSlot.GetQuantity() / 2);
	ContextMenuWidget->OpenSplitEntry(SplitQuantity, ContextItemSlot.GetQuantity() - 1);
}

void UNUI_InventoryWidget::HandleContextSplitSubmitted(int32 RequestedQuantity)
{
	if (!ContextSlot.HasItem())
	{
		CloseRightMenu();
		return;
	}

	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState || !ContextSlot.Storage)
	{
		CloseRightMenu();
		return;
	}

	FItemSlot& ContextItemSlot = ContextSlot.Storage->Slots[ContextSlot.SlotIndex];
	if (ContextItemSlot.IsEmpty() || ContextItemSlot.GetQuantity() <= 1)
	{
		CloseRightMenu();
		return;
	}

	const int32 EmptySlotIndex = ContextSlot.Storage->GetFirstEmptySlot();
	if (EmptySlotIndex == INDEX_NONE)
	{
		ShowInventoryMessage(TEXT("No empty slot to split into."));
		CloseRightMenu();
		return;
	}

	const int32 SplitQuantity = FMath::Clamp(RequestedQuantity, 1, ContextItemSlot.GetQuantity() - 1);
	FItemMoveRequest Src = PlayerState->MakeMoveRequest(ContextSlot.Storage, ContextSlot.SlotIndex);
	FItemMoveRequest Dest = PlayerState->MakeMoveRequest(ContextSlot.Storage, EmptySlotIndex);
	BeginPendingInventoryAction();
	PlayerState->Request_MoveItem(Src, Dest, SplitQuantity);
	CloseRightMenu();
}

bool UNUI_InventoryWidget::HandleDropZoneDrop(UNItemDragOperation* DragOperation)
{
	if (!DragOperation)
	{
		return false;
	}

	if (DragOperation->bFromQuickSlot)
	{
		ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
		if (!PlayerState || DragOperation->SourceQuickSlotIndex == INDEX_NONE)
		{
			return false;
		}

		PlayerState->Request_SetQuickSlotIndex(DragOperation->SourceQuickSlotIndex, INDEX_NONE);
		CloseRightMenu();
		CloseItemTooltip();
		ClearSelection();
		return true;
	}

	if (!DragOperation->SourceStorage)
	{
		return false;
	}

	const FInventorySlotRef SourceSlot = MakeSlotRef(DragOperation->SourceStorage, DragOperation->SourceSlotIndex);
	const bool bDropped = TryDropSlotToWorld(SourceSlot, DragOperation->Quantity);
	if (bDropped)
	{
		CloseRightMenu();
		CloseItemTooltip();
		ClearSelection();
	}

	return bDropped;
}

bool UNUI_InventoryWidget::TryHandleInventorySlotDoubleClick(const FInventorySlotRef& ClickedSlot)
{
	if (!ClickedSlot.HasItem())
	{
		return false;
	}

	if (bIsOpenItemBox || (ItemBoxPanel && ItemBoxPanel->GetVisibility() != ESlateVisibility::Collapsed))
	{
		return TryMoveInventorySlotToOpenStorage(ClickedSlot);
	}

	const bool bStashVisible = StashPanel && StashPanel->GetVisibility() != ESlateVisibility::Collapsed;
	if (bStashVisible)
	{
		return TryMoveInventorySlotToOpenStorage(ClickedSlot);
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI)
	{
		return false;
	}

	UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!IDS)
	{
		return false;
	}

	const FItemSlot& ClickedItemSlot = ClickedSlot.Storage->Slots[ClickedSlot.SlotIndex];
	const UNItemDefinition* ItemDef = IDS->FindItemDefinition(ClickedItemSlot.GetDefId());
	if (!ItemDef)
	{
		return false;
	}

	if (ItemDef->IsEquippable())
	{
		ANPlayerState* PS = GetOwningPlayerState<ANPlayerState>();
		if (!PS || !EquipPanel || !EquipPanel->GetBoundStorage())
		{
			return false;
		}

		FItemMoveRequest Src = PS->MakeMoveRequest(ClickedSlot.Storage, ClickedSlot.SlotIndex);
		FItemMoveRequest Dest = PS->MakeMoveRequest(EquipPanel->GetBoundStorage(), EquipPanel->GetEquipSlotIndex(ItemDef->EquipSlotType));
		BeginPendingInventoryAction();
		PS->Request_EquipItem(Src, Dest, 1);
		return true;
	}

	if (ItemDef->IsUsable())
	{
		UsingSlot = GetSlotWidget(ClickedSlot.Storage->InvenType, ClickedSlot.SlotIndex);
		StartUseItem();
		return true;
	}

	return false;
}

bool UNUI_InventoryWidget::TryMoveInventorySlotToOpenStorage(const FInventorySlotRef& ClickedSlot)
{
	if (!ClickedSlot.HasItem())
	{
		return false;
	}

	ANPlayerState* PS = GetOwningPlayerState<ANPlayerState>();
	if (!PS)
	{
		return false;
	}

	if (bIsOpenItemBox || (ItemBoxPanel && ItemBoxPanel->GetVisibility() != ESlateVisibility::Collapsed))
	{
		UNInventoryComponent* ItemBoxStorage = ItemBoxPanel ? ItemBoxPanel->GetBoundStorage() : nullptr;
		if (!ItemBoxStorage)
		{
			return false;
		}

		const FItemSlot& ClickedItemSlot = ClickedSlot.Storage->Slots[ClickedSlot.SlotIndex];
		FItemMoveRequest Src = PS->MakeMoveRequest(ClickedSlot.Storage, ClickedSlot.SlotIndex);
		FItemMoveRequest Dest = PS->MakeMoveRequest(ItemBoxStorage, ItemBoxStorage->GetFirstItemSlot(ClickedItemSlot.GetDefId()));
		if (Dest.Index == INDEX_NONE || Dest.Index == -1)
		{
			Dest.Index = ItemBoxStorage->GetFirstEmptySlot();
		}

		if (Dest.Index == INDEX_NONE)
		{
			ShowInventoryMessage(TEXT("Storage is full."));
			return true;
		}

		BeginPendingInventoryAction();
		PS->Request_MoveItem(Src, Dest, ClickedItemSlot.GetQuantity());
		return true;
	}

	const bool bStashVisible = StashPanel && StashPanel->GetVisibility() != ESlateVisibility::Collapsed;
	if (bStashVisible && PS->HideoutStash && PS->IsHideoutPhase())
	{
		BeginPendingInventoryAction();
		PS->Request_StoreInventoryItemToStash(ClickedSlot.SlotIndex);
		return true;
	}

	return false;
}

bool UNUI_InventoryWidget::TryLootStorageSlotToInventory(const FInventorySlotRef& ClickedSlot)
{
	if (!ClickedSlot.HasItem())
	{
		return false;
	}

	ANPlayerState* PS = GetOwningPlayerState<ANPlayerState>();
	if (!PS || !PS->Inventory || !InvenPanel || !InvenPanel->GetBoundStorage())
	{
		return false;
	}

	const FItemSlot& ClickedItemSlot = ClickedSlot.Storage->Slots[ClickedSlot.SlotIndex];
	FItemMoveRequest Src = PS->MakeMoveRequest(ClickedSlot.Storage, ClickedSlot.SlotIndex);
	FItemMoveRequest Dest = PS->MakeMoveRequest(InvenPanel->GetBoundStorage(), PS->Inventory->GetFirstItemSlot(ClickedItemSlot.GetDefId()));
	if (Dest.Index == INDEX_NONE || Dest.Index == -1)
	{
		Dest.Index = PS->Inventory->GetFirstEmptySlot();
	}

	if (Dest.Index == INDEX_NONE)
	{
		ShowInventoryMessage(TEXT("Inventory is full."));
		return true;
	}

	BeginPendingInventoryAction();
	PS->Request_MoveItem(Src, Dest, ClickedItemSlot.GetQuantity());
	return true;
}

bool UNUI_InventoryWidget::TryUnequipSlotToInventory(const FInventorySlotRef& ClickedSlot)
{
	if (!ClickedSlot.HasItem())
	{
		return false;
	}

	ANPlayerState* PS = GetOwningPlayerState<ANPlayerState>();
	if (!PS || !PS->Inventory || !InvenPanel || !InvenPanel->GetBoundStorage())
	{
		return false;
	}

	const FItemSlot& ClickedItemSlot = ClickedSlot.Storage->Slots[ClickedSlot.SlotIndex];
	FItemMoveRequest Src = PS->MakeMoveRequest(ClickedSlot.Storage, ClickedSlot.SlotIndex);
	FItemMoveRequest Dest = PS->MakeMoveRequest(InvenPanel->GetBoundStorage(), PS->Inventory->GetFirstItemSlot(ClickedItemSlot.GetDefId()));
	if (Dest.Index == INDEX_NONE || Dest.Index == -1)
	{
		Dest.Index = PS->Inventory->GetFirstEmptySlot();
	}

	if (Dest.Index == INDEX_NONE)
	{
		ShowInventoryMessage(TEXT("Inventory is full."));
		return true;
	}

	BeginPendingInventoryAction();
	PS->Request_UnEquipItem(Src, Dest, 1);
	return true;
}

bool UNUI_InventoryWidget::TryDropSlotToWorld(const FInventorySlotRef& SlotRef, int32 Quantity)
{
	if (!bIsOpenInven || bPendingInventoryAction || !SlotRef.HasItem())
	{
		return false;
	}

	if (!SlotRef.Storage || (SlotRef.Storage->InvenType != ENSlotType::Inventory && SlotRef.Storage->InvenType != ENSlotType::Equipment))
	{
		return false;
	}

	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return false;
	}

	BeginPendingInventoryAction();
	PlayerState->Request_DropItem(PlayerState->MakeMoveRequest(SlotRef.Storage, SlotRef.SlotIndex), Quantity);
	CloseItemTooltip();
	ClearSelection();
	return true;
}

void UNUI_InventoryWidget::HandleSortButtonClicked()
{
	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	BeginPendingInventoryAction();
	PlayerState->Request_SortInventory();
	CloseRightMenu();
}

void UNUI_InventoryWidget::HandleSortStashButtonClicked()
{
	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	BeginPendingInventoryAction();
	PlayerState->Request_SortHideoutStash();
	CloseRightMenu();
}

void UNUI_InventoryWidget::HandleDepositAllButtonClicked()
{
	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	BeginPendingInventoryAction();
	PlayerState->Request_DepositAllToStash();
	CloseRightMenu();
}

UNUI_ItemSlotWidget* UNUI_InventoryWidget::GetSlotWidget(ENSlotType p_SlotType, int32 p_Index)
{
	UNUI_ItemSlotWidget* slotwidget = nullptr;

	switch (p_SlotType)
	{
	case ENSlotType::Inventory:
		slotwidget = InvenPanel ? InvenPanel->GetItemSlotWidget(p_Index) : nullptr;
		break;
	case ENSlotType::Equipment:
		slotwidget = EquipPanel ? EquipPanel->GetSlotWidget(p_Index) : nullptr;
		break;
	case ENSlotType::Stash:
		slotwidget = StashPanel ? StashPanel->GetItemSlotWidget(p_Index) : nullptr;
		break;
	case ENSlotType::ItemBox:
		slotwidget = ItemBoxPanel ? ItemBoxPanel->GetItemSlotWidget(p_Index) : nullptr;
		break;
	case ENSlotType::Tooltip:
		break;
	default:
		slotwidget = nullptr;
		break;
	}

	return slotwidget;
}

FText UNUI_InventoryWidget::ResolveTooltipTypeText(const FItemSlot& InSlot)
{
	if (InSlot.IsEmpty())
	{
		return FText::GetEmpty();
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI)
	{
		return FText::GetEmpty();
	}

	UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!IDS)
	{
		return FText::GetEmpty();
	}

	const UNItemDefinition* ItemDef = IDS->FindItemDefinition(InSlot.GetDefId());
	if (!ItemDef)
	{
		return FText::GetEmpty();
	}

	if (ItemDef->ItemType == ENItemType::Ammo)
	{
		return FText::FromString(TEXT("Ammo"));
	}

	if (ItemDef->EquipSlotType == ENEquipType::Weapon)
	{
		const EWeaponType WeaponType = GetWeaponTypeFromTooltipItemId(ItemDef->StableId);
		if (WeaponType != EWeaponType::None)
		{
			if (const UEnum* WeaponEnum = StaticEnum<EWeaponType>())
			{
				return WeaponEnum->GetDisplayNameTextByValue(static_cast<int64>(WeaponType));
			}
		}
	}

	if (const UEnum* ItemTypeEnum = StaticEnum<ENItemType>())
	{
		return ItemTypeEnum->GetDisplayNameTextByValue(static_cast<int64>(ItemDef->ItemType));
	}

	return FText::GetEmpty();
}

FText UNUI_InventoryWidget::ResolveTooltipDamageText(const FItemSlot& InSlot)
{
	if (InSlot.IsEmpty())
	{
		return FText::GetEmpty();
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI)
	{
		return FText::GetEmpty();
	}

	UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!IDS)
	{
		return FText::GetEmpty();
	}

	const UNItemDefinition* ItemDef = IDS->FindItemDefinition(InSlot.GetDefId());
	if (!ItemDef)
	{
		return FText::GetEmpty();
	}

	float DamageValue = 0.f;
	bool bHasDamage = false;

	if (ItemDef->ItemType == ENItemType::Ammo && TooltipAmmoDataAsset)
	{
		bHasDamage = TooltipAmmoDataAsset->GetAmmoDamage(ToRuntimeAmmoType(ItemDef->AmmoType), DamageValue);
	}
	else if (ItemDef->EquipSlotType == ENEquipType::Weapon && TooltipWeaponDataAsset)
	{
		bHasDamage = TooltipWeaponDataAsset->GetWeaponDamage(GetWeaponTypeFromTooltipItemId(ItemDef->StableId), DamageValue);
	}

	if (!bHasDamage)
	{
		return FText::GetEmpty();
	}

	return FText::AsNumber(FMath::RoundToInt(DamageValue));
}

FText UNUI_InventoryWidget::ResolveTooltipStackText(const FItemSlot& InSlot)
{
	if (InSlot.IsEmpty())
	{
		return FText::GetEmpty();
	}

	return FText::FromString(FString::Printf(TEXT("x%d"), InSlot.GetQuantity()));
}

void UNUI_InventoryWidget::SetInteractionState(EInventoryInteractionState NewState)
{
	InteractionState = NewState;
}

void UNUI_InventoryWidget::SelectSlot(const FInventorySlotRef& SlotRef)
{
	SelectedSlot = SlotRef;
	UpdateAllPanel(SlotRef.Storage, SlotRef.SlotIndex);
}

void UNUI_InventoryWidget::ClearSelection()
{
	SelectedSlot.Reset();
	UpdateAllPanel(nullptr, INDEX_NONE);
}

void UNUI_InventoryWidget::SetContextSlot(const FInventorySlotRef& SlotRef)
{
	ContextSlot = SlotRef;
}

void UNUI_InventoryWidget::ClearContextSlot()
{
	ContextSlot.Reset();
}

void UNUI_InventoryWidget::ResetInteractionState()
{
	ClearSelection();
	ClearContextSlot();
	SetInteractionState(EInventoryInteractionState::Closed);
}

void UNUI_InventoryWidget::UpdateHideoutOnlyControls()
{
	bool bIsHideout = false;
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNCoopSubsystem* CoopSubsystem = GameInstance->GetSubsystem<UNCoopSubsystem>())
		{
			bIsHideout = CoopSubsystem->GetGamePhase() == ENGamePhase::Hideout;
		}
	}

	if (StashPanel)
	{
		StashPanel->SetVisibility(bIsHideout ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (SortStashButton)
	{
		SortStashButton->SetVisibility(bIsHideout ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (DepositAllButton)
	{
		DepositAllButton->SetVisibility(bIsHideout ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UNUI_InventoryWidget::BeginPendingInventoryAction()
{
	bPendingInventoryAction = true;
	PendingInventoryActionElapsed = 0.f;
	CloseRightMenu();
}

void UNUI_InventoryWidget::EndPendingInventoryAction()
{
	if (bPendingInventoryAction)
	{
		bPendingInventoryAction = false;
		PendingInventoryActionElapsed = 0.f;
	}
}

void UNUI_InventoryWidget::BindObservedStorage(UNInventoryComponent* Storage, TObjectPtr<UNInventoryComponent>& CurrentStorage, FDelegateHandle& CurrentHandle)
{
	if (CurrentStorage && CurrentHandle.IsValid())
	{
		CurrentStorage->OnUpdateInvenUI.Remove(CurrentHandle);
		CurrentHandle.Reset();
	}
	CurrentStorage = Storage;
	if (CurrentStorage)
	{
		CurrentHandle = CurrentStorage->OnUpdateInvenUI.AddUObject(this, &UNUI_InventoryWidget::HandleObservedStorageUpdated);
	}
}

void UNUI_InventoryWidget::HandleObservedStorageUpdated()
{
	EndPendingInventoryAction();
	UpdateQuickSlotWidgets();
}

void UNUI_InventoryWidget::HandleInventoryStorageBound(UNInventoryComponent* Storage)
{
	BindObservedStorage(Storage, ObservedInventoryStorage, ObservedInventoryHandle);
	UpdateQuickSlotWidgets();
}

void UNUI_InventoryWidget::HandleEquipmentStorageBound(UNInventoryComponent* Storage)
{
	BindObservedStorage(Storage, ObservedEquipmentStorage, ObservedEquipmentHandle);
}

void UNUI_InventoryWidget::HandleStashStorageBound(UNInventoryComponent* Storage)
{
	BindObservedStorage(Storage, ObservedStashStorage, ObservedStashHandle);
}

void UNUI_InventoryWidget::HandleItemBoxStorageBound(UNInventoryComponent* Storage)
{
	BindObservedStorage(Storage, ObservedItemBoxStorage, ObservedItemBoxHandle);
}

void UNUI_InventoryWidget::HandleInventoryActionMessage(const FString& InMessage)
{
	if (ANPlayerController* OwningPC = GetOwningPlayer<ANPlayerController>())
	{
		OwningPC->ShowGlobalMessage(InMessage);
	}
}

void UNUI_InventoryWidget::HandleInventoryMessageAnimationFinished()
{
	bInventoryMessageAnimationPlaying = false;
	InventoryMessageRemainingTime = 0.0f;

	if (InventoryMessageText)
	{
		InventoryMessageText->SetVisibility(ESlateVisibility::Collapsed);
		InventoryMessageText->SetText(FText::GetEmpty());
	}
}

void UNUI_InventoryWidget::BindQuickSlotOwnerState()
{
	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (QuickSlotOwnerState == PlayerState)
	{
		return;
	}

	if (QuickSlotOwnerState)
	{
		QuickSlotOwnerState->OnQuickSlotChanged.RemoveAll(this);
	}

	QuickSlotOwnerState = PlayerState;
	if (QuickSlotOwnerState)
	{
		QuickSlotOwnerState->OnQuickSlotChanged.AddUObject(this, &UNUI_InventoryWidget::HandleQuickSlotsChanged);
	}
}

void UNUI_InventoryWidget::HandleQuickSlotsChanged(const TArray<int32>& QuickSlotInventoryIndices)
{
}

void UNUI_InventoryWidget::ShowInventoryMessage(const FString& InMessage)
{
	if (ANPlayerController* OwningPC = GetOwningPlayer<ANPlayerController>())
	{
		OwningPC->ShowGlobalMessage(InMessage);
	}
}

void UNUI_InventoryWidget::UpdateQuickSlotWidgets()
{
	UpdateQuickSlotWidget(QuickSlot4Widget, 0);
	UpdateQuickSlotWidget(QuickSlot5Widget, 1);
	UpdateQuickSlotWidget(QuickSlot6Widget, 2);
	UpdateQuickSlotWidget(QuickSlot7Widget, 3);
}

void UNUI_InventoryWidget::UpdateQuickSlotWidget(UNUI_ItemSlotWidget* QuickSlotWidget, int32 QuickSlotIndex)
{
	if (!QuickSlotWidget)
	{
		return;
	}

	BindQuickSlotOwnerState();
	FItemSlot DisplaySlot;
	DisplaySlot.Clear();
	DisplaySlot.SlotIndex = QuickSlotIndex;

	const ANPlayerState* PlayerState = QuickSlotOwnerState;
	if (!PlayerState)
	{
		QuickSlotWidget->UpdateItemSlotWidget(DisplaySlot);
		QuickSlotWidget->SetRenderOpacity(0.35f);
		return;
	}

	const int32 RegisteredInventoryIndex = PlayerState->GetQuickSlotInventoryIndex(QuickSlotIndex);
	if (!PlayerState->Inventory || !PlayerState->Inventory->IsValidSlotIndex(RegisteredInventoryIndex))
	{
		QuickSlotWidget->UpdateItemSlotWidget(DisplaySlot);
		QuickSlotWidget->SetRenderOpacity(0.35f);
		return;
	}

	const FItemSlot& RegisteredSlot = PlayerState->Inventory->Slots[RegisteredInventoryIndex];
	if (!RegisteredSlot.IsEmpty())
	{
		DisplaySlot = RegisteredSlot;
		DisplaySlot.SlotIndex = QuickSlotIndex;
		QuickSlotWidget->SetRenderOpacity(1.f);
	}
	else
	{
		QuickSlotWidget->SetRenderOpacity(0.35f);
	}

	QuickSlotWidget->UpdateItemSlotWidget(DisplaySlot);
}

bool UNUI_InventoryWidget::TryRegisterSelectedItemToQuickSlot(int32 QuickSlotIndex)
{
	if (!SelectedSlot.HasItem() || !SelectedSlot.Storage || SelectedSlot.Storage->InvenType != ENSlotType::Inventory)
	{
		return false;
	}

	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return false;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI)
	{
		return false;
	}

	UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!IDS)
	{
		return false;
	}

	const FItemSlot& SelectedItemSlot = SelectedSlot.Storage->Slots[SelectedSlot.SlotIndex];
	const UNItemDefinition* ItemDef = IDS->FindItemDefinition(SelectedItemSlot.GetDefId());
	if (!ItemDef || !ItemDef->IsUsable())
	{
		return false;
	}

	PlayerState->Request_SetQuickSlotIndex(QuickSlotIndex, SelectedSlot.SlotIndex);
	UpdateQuickSlotWidgets();
	return true;
}


FInventorySlotRef UNUI_InventoryWidget::MakeSlotRef(UNInventoryComponent* Storage, int32 SlotIndex) const
{
	FInventorySlotRef SlotRef;
	SlotRef.Storage = Storage;
	SlotRef.SlotIndex = SlotIndex;
	return SlotRef;
}

bool UNUI_InventoryWidget::BuildContextMenuConfig(
	FText& OutPrimaryLabel,
	bool& bOutEnablePrimary,
	FText& OutSecondaryLabel,
	bool& bOutShowSecondary,
	bool& bOutEnableSecondary,
	FText& OutTertiaryLabel,
	bool& bOutShowTertiary,
	bool& bOutEnableTertiary,
	FText& OutQuaternaryLabel,
	bool& bOutShowQuaternary,
	bool& bOutEnableQuaternary) const
{
	OutPrimaryLabel = FText::GetEmpty();
	bOutEnablePrimary = false;
	OutSecondaryLabel = FText::GetEmpty();
	bOutShowSecondary = false;
	bOutEnableSecondary = false;
	OutTertiaryLabel = FText::GetEmpty();
	bOutShowTertiary = false;
	bOutEnableTertiary = false;
	OutQuaternaryLabel = FText::GetEmpty();
	bOutShowQuaternary = false;
	bOutEnableQuaternary = false;

	if (!ContextSlot.HasItem())
	{
		return false;
	}

	const FItemSlot& ContextItemSlot = ContextSlot.Storage->Slots[ContextSlot.SlotIndex];
	const FName ItemId = ContextItemSlot.GetDefId();
	const bool bCanSplitStack = ContextItemSlot.GetQuantity() > 1
		&& ContextSlot.Storage
		&& ContextSlot.Storage->GetFirstEmptySlot() != INDEX_NONE;

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GI)
	{
		return false;
	}

	UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!IDS)
	{
		return false;
	}

	const UNItemDefinition* Item = IDS->FindItemDefinition(ItemId);
	if (!Item)
	{
		return false;
	}

	switch (ContextSlot.Storage->InvenType)
	{
	case ENSlotType::Inventory:
		OutTertiaryLabel = FText::FromString(TEXT("Drop"));
		bOutShowTertiary = true;
		bOutEnableTertiary = true;
		OutQuaternaryLabel = FText::FromString(TEXT("Split"));
		bOutShowQuaternary = bCanSplitStack;
		bOutEnableQuaternary = bCanSplitStack;

		if (const ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>())
		{
			if (PlayerState->HideoutStash && PlayerState->IsHideoutPhase())
			{
				OutSecondaryLabel = FText::FromString(TEXT("Store"));
				bOutShowSecondary = true;
				bOutEnableSecondary = true;
			}
			else
			{
				OutSecondaryLabel = FText::GetEmpty();
				bOutShowSecondary = false;
				bOutEnableSecondary = false;
			}
		}

		if (Item->IsEquippable())
		{
			OutPrimaryLabel = FText::FromString(TEXT("Equip"));
			bOutEnablePrimary = true;
			return true;
		}

		if (Item->IsUsable())
		{
			OutPrimaryLabel = FText::FromString(TEXT("Use"));
			bOutEnablePrimary = true;
			return true;
		}
		return bOutShowSecondary || bOutShowTertiary;

	case ENSlotType::Equipment:
		OutPrimaryLabel = FText::FromString(TEXT("Unequip"));
		bOutEnablePrimary = true;
		OutTertiaryLabel = FText::FromString(TEXT("Drop"));
		bOutShowTertiary = true;
		bOutEnableTertiary = true;
		return true;

	case ENSlotType::Stash:
		OutPrimaryLabel = FText::FromString(TEXT("Take"));
		bOutEnablePrimary = true;
		OutQuaternaryLabel = FText::FromString(TEXT("Split"));
		bOutShowQuaternary = bCanSplitStack;
		bOutEnableQuaternary = bCanSplitStack;
		return true;

	case ENSlotType::ItemBox:
		OutPrimaryLabel = FText::FromString(TEXT("Loot"));
		bOutEnablePrimary = true;
		return true;

	default:
		return false;
	}
}
