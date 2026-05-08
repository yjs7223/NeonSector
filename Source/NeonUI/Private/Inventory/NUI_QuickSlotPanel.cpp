#include "Inventory/NUI_QuickSlotPanel.h"

#include "Inventory/NItemDragOperation.h"
#include "Inventory/NUI_ItemSlotWidget.h"
#include "NInventoryComponent.h"
#include "NPlayerState.h"
#include "PlayerController/NPlayerController.h"
#include "System/ItemDefinitionSubsystem.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UNUI_QuickSlotPanel::NativeConstruct()
{
	Super::NativeConstruct();

	CachedPlayerController = GetOwningPlayer<ANPlayerController>();
	if (CachedPlayerController)
	{
		CachedPlayerController->OnBindInvenComp.AddUObject(this, &UNUI_QuickSlotPanel::HandleInventoryStorageBound);
		CachedPlayerController->OnOpenInven.AddUObject(this, &UNUI_QuickSlotPanel::HandleInventoryOpened);
		CachedPlayerController->OnCloseInven.AddUObject(this, &UNUI_QuickSlotPanel::HandleInventoryClosed);
		CachedPlayerController->OnOpenMenuRootTab.AddUObject(this, &UNUI_QuickSlotPanel::HandleMenuRootOpened);
		CachedPlayerController->OnCloseMenuRoot.AddUObject(this, &UNUI_QuickSlotPanel::HandleMenuRootClosed);
		CachedPlayerController->OnQuickSlotUseRequested.BindUObject(this, &UNUI_QuickSlotPanel::HandleQuickSlotUseRequested);
	}

	BindPlayerState();
	if (CachedPlayerState)
	{
		BindInventory(CachedPlayerState->Inventory);
	}

	TArray<UNUI_ItemSlotWidget*> QuickSlotWidgets = { QuickSlot4Widget, QuickSlot5Widget, QuickSlot6Widget, QuickSlot7Widget };
	for (UNUI_ItemSlotWidget* QuickSlotWidget : QuickSlotWidgets)
	{
		if (!QuickSlotWidget)
		{
			continue;
		}

		QuickSlotWidget->OnCustomDrop.BindUObject(this, &UNUI_QuickSlotPanel::HandleQuickSlotWidgetDrop);
		QuickSlotWidget->SetIsEnabled(true);
		QuickSlotWidget->SetVisibility(ESlateVisibility::Visible);
	}

	ApplyQuickSlotStyle();
	UpdateQuickSlots();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UpdatePanelVisibility();
}

void UNUI_QuickSlotPanel::NativeDestruct()
{
	if (BoundInventory && InventoryUpdatedHandle.IsValid())
	{
		BoundInventory->OnUpdateInvenUI.Remove(InventoryUpdatedHandle);
		InventoryUpdatedHandle.Reset();
	}

	if (CachedPlayerState)
	{
		CachedPlayerState->OnQuickSlotChanged.RemoveAll(this);
	}

	if (CachedPlayerController)
	{
		CachedPlayerController->OnQuickSlotUseRequested.Unbind();
	}

	if (GetWorld())
	{
		CancelPendingQuickSlotUse();
	}

	TArray<UNUI_ItemSlotWidget*> QuickSlotWidgets = { QuickSlot4Widget, QuickSlot5Widget, QuickSlot6Widget, QuickSlot7Widget };
	for (UNUI_ItemSlotWidget* QuickSlotWidget : QuickSlotWidgets)
	{
		if (QuickSlotWidget)
		{
			QuickSlotWidget->OnCustomDrop.Unbind();
		}
	}

	Super::NativeDestruct();
}

void UNUI_QuickSlotPanel::BindPlayerState()
{
	ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
	if (CachedPlayerState == PlayerState)
	{
		return;
	}

	if (CachedPlayerState)
	{
		CachedPlayerState->OnQuickSlotChanged.RemoveAll(this);
	}

	CachedPlayerState = PlayerState;
	if (CachedPlayerState)
	{
		CachedPlayerState->OnQuickSlotChanged.AddUObject(this, &UNUI_QuickSlotPanel::HandleQuickSlotsChanged);
	}
}

void UNUI_QuickSlotPanel::BindInventory(UNInventoryComponent* Storage)
{
	if (BoundInventory && InventoryUpdatedHandle.IsValid())
	{
		BoundInventory->OnUpdateInvenUI.Remove(InventoryUpdatedHandle);
		InventoryUpdatedHandle.Reset();
	}

	BoundInventory = Storage;
	if (BoundInventory)
	{
		InventoryUpdatedHandle = BoundInventory->OnUpdateInvenUI.AddUObject(this, &UNUI_QuickSlotPanel::HandleInventoryUpdated);
	}

	UpdateQuickSlots();
}

void UNUI_QuickSlotPanel::UpdateQuickSlots()
{
	UpdateQuickSlotWidget(QuickSlot4Widget, 0);
	UpdateQuickSlotWidget(QuickSlot5Widget, 1);
	UpdateQuickSlotWidget(QuickSlot6Widget, 2);
	UpdateQuickSlotWidget(QuickSlot7Widget, 3);
}

void UNUI_QuickSlotPanel::UpdateQuickSlotWidget(UNUI_ItemSlotWidget* QuickSlotWidget, int32 QuickSlotIndex)
{
	if (!QuickSlotWidget)
	{
		return;
	}

	FItemSlot DisplaySlot;
	DisplaySlot.Clear();
	DisplaySlot.SlotIndex = QuickSlotIndex;

	if (!CachedPlayerState || !BoundInventory)
	{
		QuickSlotWidget->ClearDragSourceOverride();
		QuickSlotWidget->UpdateItemSlotWidget(DisplaySlot);
		QuickSlotWidget->SetRenderOpacity(0.35f);
		UpdateQuickSlotLabelColor(QuickSlotIndex, DisplaySlot);
		return;
	}

	const int32 RegisteredInventoryIndex = CachedPlayerState->GetQuickSlotInventoryIndex(QuickSlotIndex);
	if (!BoundInventory->IsValidSlotIndex(RegisteredInventoryIndex))
	{
		QuickSlotWidget->ClearDragSourceOverride();
		QuickSlotWidget->UpdateItemSlotWidget(DisplaySlot);
		QuickSlotWidget->SetRenderOpacity(0.35f);
		UpdateQuickSlotLabelColor(QuickSlotIndex, DisplaySlot);
		return;
	}

	const FItemSlot& RegisteredSlot = BoundInventory->Slots[RegisteredInventoryIndex];
	if (!RegisteredSlot.IsEmpty())
	{
		DisplaySlot = RegisteredSlot;
		DisplaySlot.SlotIndex = QuickSlotIndex;
		QuickSlotWidget->SetDragSourceOverride(BoundInventory, RegisteredInventoryIndex, true, QuickSlotIndex);
		QuickSlotWidget->SetRenderOpacity(1.f);
	}
	else
	{
		QuickSlotWidget->ClearDragSourceOverride();
		QuickSlotWidget->SetRenderOpacity(0.35f);
	}

	QuickSlotWidget->UpdateItemSlotWidget(DisplaySlot);
	UpdateQuickSlotLabelColor(QuickSlotIndex, DisplaySlot);
}

void UNUI_QuickSlotPanel::UpdatePanelVisibility()
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	const bool bShouldHideForMenuTab = bMenuRootOpen && CurrentMenuRootTab != 0;
	SetRenderOpacity(bShouldHideForMenuTab ? 0.f : 1.f);

	const ESlateVisibility BorderVisibility = bShouldHideForMenuTab
		? ESlateVisibility::Collapsed
		: ESlateVisibility::HitTestInvisible;

	TArray<UBorder*> QuickSlotBorders = { Border1, Border2, Border3, Border4 };
	for (UBorder* QuickSlotBorder : QuickSlotBorders)
	{
		if (QuickSlotBorder)
		{
			QuickSlotBorder->SetVisibility(BorderVisibility);
			QuickSlotBorder->SetRenderOpacity(bShouldHideForMenuTab ? 0.f : 1.f);
		}
	}
}

void UNUI_QuickSlotPanel::HandleInventoryStorageBound(UNInventoryComponent* Storage)
{
	BindPlayerState();
	BindInventory(Storage);
}

void UNUI_QuickSlotPanel::HandleInventoryUpdated()
{
	UpdateQuickSlots();
}

void UNUI_QuickSlotPanel::HandleQuickSlotsChanged(const TArray<int32>& QuickSlotInventoryIndices)
{
	UpdateQuickSlots();
}

void UNUI_QuickSlotPanel::HandleInventoryOpened()
{
	bInventoryOpen = true;
}

void UNUI_QuickSlotPanel::HandleInventoryClosed()
{
	bInventoryOpen = false;
}

void UNUI_QuickSlotPanel::HandleMenuRootOpened(int32 TabIndex)
{
	bMenuRootOpen = true;
	CurrentMenuRootTab = TabIndex;
	UpdatePanelVisibility();
}

void UNUI_QuickSlotPanel::HandleMenuRootClosed()
{
	bMenuRootOpen = false;
	UpdatePanelVisibility();
}

bool UNUI_QuickSlotPanel::HandleQuickSlotUseRequested(int32 QuickSlotIndex)
{
	if (!CachedPlayerController || !CachedPlayerState || !BoundInventory)
	{
		return false;
	}

	if (bQuickSlotUsePending)
	{
		if (PendingQuickSlotIndex == QuickSlotIndex)
		{
			CancelPendingQuickSlotUse();
			return true;
		}

		return true;
	}

	const int32 RegisteredInventoryIndex = CachedPlayerState->GetQuickSlotInventoryIndex(QuickSlotIndex);
	if (!BoundInventory->IsValidSlotIndex(RegisteredInventoryIndex))
	{
		return false;
	}

	const FItemSlot& RegisteredSlot = BoundInventory->Slots[RegisteredInventoryIndex];
	if (RegisteredSlot.IsEmpty())
	{
		return false;
	}

	UNUI_ItemSlotWidget* QuickSlotWidget = GetQuickSlotWidgetByIndex(QuickSlotIndex);
	if (!QuickSlotWidget)
	{
		return false;
	}

	bQuickSlotUsePending = true;
	PendingQuickSlotIndex = QuickSlotIndex;
	QuickSlotWidget->OpenUseOverlay(QuickSlotUseDelay);

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(
			QuickSlotUseTimerHandle,
			this,
			&UNUI_QuickSlotPanel::FinishQuickSlotUse,
			QuickSlotUseDelay,
			false);
	}

	return true;
}

void UNUI_QuickSlotPanel::CancelPendingQuickSlotUse()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(QuickSlotUseTimerHandle);
	}

	if (UNUI_ItemSlotWidget* QuickSlotWidget = GetQuickSlotWidgetByIndex(PendingQuickSlotIndex))
	{
		QuickSlotWidget->CloseUseOverlay();
	}

	bQuickSlotUsePending = false;
	PendingQuickSlotIndex = INDEX_NONE;
}

void UNUI_QuickSlotPanel::FinishQuickSlotUse()
{
	const int32 QuickSlotIndex = PendingQuickSlotIndex;
	CancelPendingQuickSlotUse();

	if (CachedPlayerController)
	{
		CachedPlayerController->Request_UseQuickSlot(QuickSlotIndex);
	}
}

UNUI_ItemSlotWidget* UNUI_QuickSlotPanel::GetQuickSlotWidgetByIndex(int32 QuickSlotIndex) const
{
	switch (QuickSlotIndex)
	{
	case 0:
		return QuickSlot4Widget;
	case 1:
		return QuickSlot5Widget;
	case 2:
		return QuickSlot6Widget;
	case 3:
		return QuickSlot7Widget;
	default:
		return nullptr;
	}
}

UTextBlock* UNUI_QuickSlotPanel::GetQuickSlotLabelByIndex(int32 QuickSlotIndex) const
{
	switch (QuickSlotIndex)
	{
	case 0:
		return D;
	case 1:
		return D2;
	case 2:
		return D3;
	case 3:
		return D4;
	default:
		return nullptr;
	}
}

UBorder* UNUI_QuickSlotPanel::GetQuickSlotBorderByIndex(int32 QuickSlotIndex) const
{
	switch (QuickSlotIndex)
	{
	case 0:
		return Border1;
	case 1:
		return Border2;
	case 2:
		return Border3;
	case 3:
		return Border4;
	default:
		return nullptr;
	}
}

FLinearColor UNUI_QuickSlotPanel::ResolveQuickSlotLabelColor(const FItemSlot& ItemSlot) const
{
	if (ItemSlot.IsEmpty())
	{
		return DefaultLabelColor;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return DefaultLabelColor;
	}

	UItemDefinitionSubsystem* ItemDefinitionSubsystem = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefinitionSubsystem)
	{
		return DefaultLabelColor;
	}

	const UNItemDefinition* ItemDef = ItemDefinitionSubsystem->FindItemDefinition(ItemSlot.GetDefId());
	if (!ItemDef)
	{
		return DefaultLabelColor;
	}

	switch (ItemDef->ItemRarity)
	{
	case ENItemRarity::Common:
		return CommonLabelColor;
	case ENItemRarity::Rare:
		return RareLabelColor;
	case ENItemRarity::Unique:
		return UniqueLabelColor;
	case ENItemRarity::Epic:
		return EpicLabelColor;
	default:
		return DefaultLabelColor;
	}
}

void UNUI_QuickSlotPanel::UpdateQuickSlotLabelColor(int32 QuickSlotIndex, const FItemSlot& ItemSlot)
{
	const FLinearColor RarityColor = ResolveQuickSlotLabelColor(ItemSlot);

	UTextBlock* QuickSlotLabel = GetQuickSlotLabelByIndex(QuickSlotIndex);
	if (QuickSlotLabel)
	{
		QuickSlotLabel->SetColorAndOpacity(FSlateColor(RarityColor));
	}

	UpdateQuickSlotBorderColor(QuickSlotIndex, RarityColor);
}

void UNUI_QuickSlotPanel::UpdateQuickSlotBorderColor(int32 QuickSlotIndex, const FLinearColor& BorderColor)
{
	UBorder* QuickSlotBorder = GetQuickSlotBorderByIndex(QuickSlotIndex);
	if (!QuickSlotBorder)
	{
		return;
	}

	FSlateBrush Brush = QuickSlotBorder->Background;
	Brush.OutlineSettings.Color = BorderColor.ToFColor(true);
	QuickSlotBorder->SetBrush(Brush);
}

void UNUI_QuickSlotPanel::ApplyQuickSlotStyle()
{
	if (!QuickSlotEmptyFrameTexture && !QuickSlotHoverFrameTexture)
	{
		return;
	}

	TArray<UNUI_ItemSlotWidget*> QuickSlotWidgets = { QuickSlot4Widget, QuickSlot5Widget, QuickSlot6Widget, QuickSlot7Widget };
	for (UNUI_ItemSlotWidget* QuickSlotWidget : QuickSlotWidgets)
	{
		if (QuickSlotWidget)
		{
			QuickSlotWidget->SetEmptySlotFrameTexture(QuickSlotEmptyFrameTexture);
			QuickSlotWidget->SetHoverFrameTexture(QuickSlotHoverFrameTexture);
		}
	}
}

bool UNUI_QuickSlotPanel::HandleQuickSlotWidgetDrop(UNUI_ItemSlotWidget* TargetWidget, UNItemDragOperation* DragOperation)
{
	if (!bInventoryOpen || !TargetWidget || !DragOperation || !CachedPlayerState || !BoundInventory)
	{
		return false;
	}

	if (DragOperation->SourceStorage != BoundInventory || !BoundInventory->IsValidSlotIndex(DragOperation->SourceSlotIndex))
	{
		return false;
	}

	const FItemSlot& SourceSlot = BoundInventory->Slots[DragOperation->SourceSlotIndex];
	if (SourceSlot.IsEmpty())
	{
		return false;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return false;
	}

	UItemDefinitionSubsystem* ItemDefinitionSubsystem = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefinitionSubsystem)
	{
		return false;
	}

	const UNItemDefinition* ItemDef = ItemDefinitionSubsystem->FindItemDefinition(SourceSlot.GetDefId());
	if (!ItemDef || !ItemDef->IsUsable())
	{
		return false;
	}

	int32 QuickSlotIndex = INDEX_NONE;
	if (TargetWidget == QuickSlot4Widget) QuickSlotIndex = 0;
	else if (TargetWidget == QuickSlot5Widget) QuickSlotIndex = 1;
	else if (TargetWidget == QuickSlot6Widget) QuickSlotIndex = 2;
	else if (TargetWidget == QuickSlot7Widget) QuickSlotIndex = 3;

	if (QuickSlotIndex == INDEX_NONE)
	{
		return false;
	}

	CachedPlayerState->Request_SetQuickSlotIndex(QuickSlotIndex, DragOperation->SourceSlotIndex);

	if (DragOperation->bFromQuickSlot
		&& DragOperation->SourceQuickSlotIndex != INDEX_NONE
		&& DragOperation->SourceQuickSlotIndex != QuickSlotIndex)
	{
		CachedPlayerState->Request_SetQuickSlotIndex(DragOperation->SourceQuickSlotIndex, INDEX_NONE);
	}

	return true;
}
