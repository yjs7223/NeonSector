// Fill out your copyright notice in the Description page of Project Settings.

#include "Inventory/NUI_ItemSlotWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/ProgressBar.h"
#include "System/ItemDefinitionSubsystem.h"
#include "NInventoryComponent.h"
#include "Inventory/NItemDragOperation.h"
#include "Inventory/NUI_ItemDragVisualWidget.h"
#include "Inventory/NUI_InventoryWidget.h"
#include "NPlayerState.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

namespace
{
	static const TCHAR* BoolToText(bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}

	FVector2D GetViewportPositionFromMouseEvent(const UWidget* Widget, const FPointerEvent& MouseEvent)
	{
		if (!Widget)
		{
			return MouseEvent.GetScreenSpacePosition();
		}

		if (const UWorld* World = Widget->GetWorld())
		{
			return UWidgetLayoutLibrary::GetMousePositionOnViewport(World);
		}

		return MouseEvent.GetScreenSpacePosition();
	}
}

void UNUI_ItemSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CachedSlot.Clear();
	if (ItemUseOverlay)
	{
		ItemUseOverlay->SetVisibility(ESlateVisibility::Collapsed);
		ItemUseOverlay->SetRenderOpacity(0.f);
		ItemUseOverlay->SetIsEnabled(false);
	}

	if (ItemGenOverlay)
	{
		ItemGenOverlay->SetVisibility(ESlateVisibility::Collapsed);
		ItemGenOverlay->SetRenderOpacity(0.f);
		ItemGenOverlay->SetIsEnabled(false);
	}

	CloseGenOverlay();
	CloseUseOverlay();
	SetEquipBackgroundVisibility(CachedSlot.IsEmpty());
	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bisOpenUseOverlay)
	{
		nowUseRate += InDeltaTime;
		if (ItemUseRateBar)
		{
			const float Per = nowUseRate / UseRate;
			ItemUseRateBar->SetPercent(Per);
		}

		if (nowUseRate >= UseRate)
		{
			CloseUseOverlay();
		}
	}
	else
	{
		nowUseRate = 0.f;
		if (ItemUseRateBar)
		{
			ItemUseRateBar->SetPercent(0.f);
		}
	}

	if (bisOpenGenOverlay)
	{
		nowGenRate += InDeltaTime;
		if (ItemGenRateBar)
		{
			const float Per = nowGenRate / GenRate;
			ItemGenRateBar->SetPercent(Per);
		}

		if (nowGenRate >= GenRate)
		{
			CloseGenOverlay();
		}
	}
	else
	{
		nowGenRate = 0.f;
		if (ItemGenRateBar)
		{
			ItemGenRateBar->SetPercent(0.f);
		}
	}
}

FReply UNUI_ItemSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FString ParentWidgetName = GetParent() ? GetParent()->GetName() : TEXT("None");

	if (!HasInteractiveSource())
	{
		return FReply::Unhandled();
	}

	if (IsHiddenUnidentifiedItemBoxSlot())
	{
		return FReply::Handled();
	}

	const FKey PressedKey = InMouseEvent.GetEffectingButton();

	if (PressedKey == EKeys::LeftMouseButton)
	{
		bPressed = true;
		bWasDragged = false;
		PressedMouseButton = PressedKey;

		return UWidgetBlueprintLibrary::DetectDragIfPressed(
			InMouseEvent,
			this,
			EKeys::LeftMouseButton
		).NativeReply;
	}

	if (PressedKey == EKeys::RightMouseButton)
	{
		OnItemSlotClicked.Broadcast(GetInteractionStorage(), GetInteractionSlotIndex(), PressedKey, GetViewportPositionFromMouseEvent(this, InMouseEvent));


		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_ItemSlotWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_ItemSlotWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bPressed && PressedMouseButton == InMouseEvent.GetEffectingButton())
	{
		const FVector2D LocalReleasePosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		bPressed = false;

		if (bWasDragged)
		{
			bWasDragged = false;
			return FReply::Unhandled();
		}

		if (!bWasDragged)
		{
			OnItemSlotClicked.Broadcast(GetInteractionStorage(), GetInteractionSlotIndex(), PressedMouseButton, GetViewportPositionFromMouseEvent(this, InMouseEvent));
		}

		bWasDragged = false;
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UNUI_ItemSlotWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FKey PressedKey = InMouseEvent.GetEffectingButton();
	if (PressedKey != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
	}

	if (!HasInteractiveSource() || IsHiddenUnidentifiedItemBoxSlot())
	{
		return FReply::Unhandled();
	}

	if (UNUI_InventoryWidget* InventoryWidget = GetTypedOuter<UNUI_InventoryWidget>())
	{
		InventoryWidget->CloseRightMenu();
		InventoryWidget->NotifySlotDoubleClicked(GetInteractionStorage(), GetInteractionSlotIndex(), PressedKey);
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

void UNUI_ItemSlotWidget::NativeOnDragDetected(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent,
	UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if (UNUI_InventoryWidget* InventoryWidget = GetTypedOuter<UNUI_InventoryWidget>())
	{
		InventoryWidget->CloseRightMenu();
	}

	if (!HasInteractiveSource())
	{
		return;
	}

	if (IsHiddenUnidentifiedItemBoxSlot())
	{
		return;
	}

	if (CachedSlot.IsEmpty())
	{
		return;
	}

	bWasDragged = true;
	OnItemDragDetect.Broadcast();

	UNItemDragOperation* DragOp = NewObject<UNItemDragOperation>();
	if (!DragOp)
	{
		return;
	}

	DragOp->SourceStorage = GetInteractionStorage();
	DragOp->SourceSlotIndex = GetInteractionSlotIndex();
	DragOp->Quantity = CachedSlot.GetQuantity();
	DragOp->SourceSlotWidget = this;
	DragOp->Payload = this;

	if (DragSourceStorageOverride && DragSourceSlotIndexOverride != INDEX_NONE)
	{
		DragOp->SourceStorage = DragSourceStorageOverride;
		DragOp->SourceSlotIndex = DragSourceSlotIndexOverride;
		DragOp->bFromQuickSlot = bDragSourceFromQuickSlot;
		DragOp->SourceQuickSlotIndex = DragSourceQuickSlotIndex;
	}

	const UNItemDefinition* Item = GetCachedSlotItem();
	if (!Item)
	{
		return;
	}

	if (!ItemDragWidgetClass)
	{
		return;
	}

	UNUI_ItemDragVisualWidget* DragVisual = CreateWidget<UNUI_ItemDragVisualWidget>(this, ItemDragWidgetClass);
	if (!DragVisual)
	{
		return;
	}

	DragVisual->SetItemIcon(Item->Icon);
	DragVisual->SetItemRarityColor(Item->ItemRarity);
	DragVisual->SetItemQuantity(DragOp->Quantity);
	DragVisual->SetDragOverlayOpacity(1.f);

	DragOp->DefaultDragVisual = DragVisual;
	DragOp->Pivot = EDragPivot::CenterCenter;

	OutOperation = DragOp;
}

bool UNUI_ItemSlotWidget::NativeOnDrop(
	const FGeometry& InGeometry,
	const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

	UNItemDragOperation* DragOp = Cast<UNItemDragOperation>(InOperation);
	if (!DragOp)
	{
		return false;
	}

	if (!DragOp->SourceStorage || DragOp->SourceSlotIndex == INDEX_NONE)
	{
		return false;
	}

	// Quick slot widgets do not own a real storage slot, so they must get a
	// chance to consume the drop before the generic inventory move path runs.
	if (OnCustomDrop.IsBound() && OnCustomDrop.Execute(this, DragOp))
	{
		return true;
	}

	if (DragOp->bFromQuickSlot)
	{
		return false;
	}

	UNUI_ItemSlotWidget* SourceSlotWidget = DragOp->SourceSlotWidget.Get();
	if (!SourceSlotWidget)
	{
		return false;
	}

	const bool bSourceEquip = DragOp->SourceStorage
		&& DragOp->SourceStorage->InvenType == ENSlotType::Equipment;
	const bool bDestEquip = OwningStorage
		&& OwningStorage->InvenType == ENSlotType::Equipment;

	if (bSourceEquip && !bDestEquip)
	{
		HandleUnEquipRequest(SourceSlotWidget, DragOp->Quantity);
		return true;
	}

	if (!bSourceEquip && bDestEquip)
	{
		HandleEquipRequest(SourceSlotWidget, DragOp->Quantity);
		return true;
	}

	HandleMoveRequest(SourceSlotWidget, DragOp->Quantity);
	return true;
}

void UNUI_ItemSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	bIsHovered = true;
	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	bIsHovered = false;
	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::SetItemSizeBox(float p_Width, float p_Height)
{
	if (!Item_SizeBox)
	{
		return;
	}

	Item_SizeBox->SetWidthOverride(p_Width);
	Item_SizeBox->SetHeightOverride(p_Height);
}

void UNUI_ItemSlotWidget::InitSlot(UNInventoryComponent* p_Storage, int32 p_Index)
{
	OwningStorage = p_Storage;
	SlotWidgetIndex = p_Index;
}

bool UNUI_ItemSlotWidget::HasInteractiveSource() const
{
	return GetInteractionStorage() != nullptr && GetInteractionSlotIndex() != INDEX_NONE;
}

UNInventoryComponent* UNUI_ItemSlotWidget::GetInteractionStorage() const
{
	if (DragSourceStorageOverride && DragSourceSlotIndexOverride != INDEX_NONE)
	{
		return DragSourceStorageOverride;
	}

	return OwningStorage;
}

int32 UNUI_ItemSlotWidget::GetInteractionSlotIndex() const
{
	if (DragSourceStorageOverride && DragSourceSlotIndexOverride != INDEX_NONE)
	{
		return DragSourceSlotIndexOverride;
	}

	return SlotWidgetIndex;
}

void UNUI_ItemSlotWidget::UpdateItemSlotWidget(const FItemSlot& p_Slot)
{
	CachedSlot = p_Slot;

	if (IsHiddenUnidentifiedItemBoxSlot())
	{
		SetItemIcon(nullptr);
		SetItemQuantity(0);
		SetItemName(FText::GetEmpty());
		ApplyPendingGenerationFrameTexture();
		RefreshSlotVisualState();
		return;
	}

	const UNItemDefinition* Item = GetCachedSlotItem();
	if (Item)
	{

		SetItemIcon(Item->Icon);
		SetItemQuantity(CachedSlot.GetQuantity());
		SetItemName(Item->DisplayName);
		SetItemRarityColor(Item->ItemRarity);
	}
	else
	{
		SetItemIcon(nullptr);
		SetItemQuantity(0);
		SetItemName(FText::GetEmpty());
		SetItemRarityColor(ENItemRarity::Max);
	}

	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::SetItemIcon(TSoftObjectPtr<UTexture2D> p_Texture)
{
	if (!Item_Icon)
	{
		return;
	}

	if (!p_Texture.IsNull())
	{
		Item_Icon->SetRenderOpacity(1.f);
		Item_Icon->SetBrushFromSoftTexture(p_Texture);
	}
	else
	{
		Item_Icon->SetRenderOpacity(0.f);
	}
}

void UNUI_ItemSlotWidget::SetEquipBackgroundImage(UTexture2D* InTexture)
{
	EquipBackgroundTexture = InTexture;

	if (!Item_EquipPlaceholder)
	{
		return;
	}

	Item_EquipPlaceholder->SetBrushFromTexture(EquipBackgroundTexture, true);
	SetEquipBackgroundVisibility(CachedSlot.IsEmpty());
}

void UNUI_ItemSlotWidget::SetEquipBackgroundVisibility(bool bVisible)
{
	if (!Item_EquipPlaceholder)
	{
		return;
	}

	const bool bHasBackgroundTexture = EquipBackgroundTexture != nullptr;
	Item_EquipPlaceholder->SetVisibility((bVisible && bHasBackgroundTexture)
		? ESlateVisibility::HitTestInvisible
		: ESlateVisibility::Collapsed);
}

void UNUI_ItemSlotWidget::SetEmptySlotFrameTexture(UTexture2D* InTexture)
{
	EmptySlotFrameTexture = InTexture;

	if (CachedSlot.IsEmpty())
	{
		RefreshSlotVisualState();
	}
}

void UNUI_ItemSlotWidget::SetHoverFrameTexture(UTexture2D* InTexture)
{
	HoverFrameTextureOverride = InTexture;

	if (bIsHovered)
	{
		RefreshSlotVisualState();
	}
}

void UNUI_ItemSlotWidget::SetItemQuantity(int32 p_Quantity)
{
	if (!Quantity_Text)
	{
		return;
	}

	if (p_Quantity <= 1)
	{
		Quantity_Text->SetRenderOpacity(0.f);
		return;
	}

	Quantity_Text->SetRenderOpacity(1.f);
	Quantity_Text->SetText(FText::FromString(FString::FromInt(p_Quantity)));
}

void UNUI_ItemSlotWidget::SetItemName(FText p_DisplayName)
{
	if (!ItemName_Text)
	{
		return;
	}

	if (p_DisplayName.IsEmpty())
	{
		ItemName_Text->SetRenderOpacity(0.f);
		ItemName_Text->SetText(FText::GetEmpty());
		return;
	}

	ItemName_Text->SetRenderOpacity(1.f);

	FString Name = p_DisplayName.ToString();
	if (Name.Len() > 10)
	{
		Name = Name.Left(9);
		Name.Append(TEXT(".."));
		ItemName_Text->SetText(FText::FromString(Name));
	}
	else
	{
		ItemName_Text->SetText(p_DisplayName);
	}
}

void UNUI_ItemSlotWidget::SetItemRarityColor(ENItemRarity p_Rarity)
{
	if (!Item_RarityColor)
	{
		return;
	}

	if (CachedSlot.IsEmpty())
	{
		if (UTexture2D* DefaultFrameTexture = EmptySlotFrameTexture ? EmptySlotFrameTexture : DefaultRarityFrameTexture)
		{
			Item_RarityColor->SetBrushFromTexture(DefaultFrameTexture, true);
			Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
			Item_RarityColor->SetRenderOpacity(RarityFrameOpacity);
		}
		else
		{
			Item_RarityColor->SetRenderOpacity(0.f);
		}
		return;
	}

	if (UTexture2D* RarityFrameTexture = ResolveRarityFrameTexture(p_Rarity))
	{
		Item_RarityColor->SetBrushFromTexture(RarityFrameTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
	}
	else if (UTexture2D* DefaultFrameTexture = DefaultRarityFrameTexture)
	{
		Item_RarityColor->SetBrushFromTexture(DefaultFrameTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
	}
	else
	{
		FSlateBrush Brush;
		switch (p_Rarity)
		{
		case ENItemRarity::Common:
			Brush.TintColor = FColor::Green;
			break;
		case ENItemRarity::Rare:
			Brush.TintColor = FColor::Blue;
			break;
		case ENItemRarity::Unique:
			Brush.TintColor = FColor::Yellow;
			break;
		case ENItemRarity::Epic:
			Brush.TintColor = FColor::Red;
			break;
		default:
			Brush.TintColor = FColor::White;
			break;
		}

		Item_RarityColor->SetBrush(Brush);
	}

	Item_RarityColor->SetRenderOpacity(RarityFrameOpacity);
}

void UNUI_ItemSlotWidget::SetCachedSlot(const FItemSlot& p_Slot)
{
	CachedSlot = p_Slot;
}

void UNUI_ItemSlotWidget::SelectedSlot()
{
	bHasSelected = true;
	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::DeselectedSlot()
{
	bHasSelected = false;
	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::OpenUseOverlay(float p_OpenRate)
{
	if (!ItemUseOverlay)
	{
		return;
	}

	UseRate = p_OpenRate;
	bisOpenUseOverlay = true;
	ItemUseOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	ItemUseOverlay->SetRenderOpacity(1.f);
	ItemUseOverlay->SetIsEnabled(bisOpenUseOverlay);
}

void UNUI_ItemSlotWidget::CloseUseOverlay()
{
	if (!ItemUseOverlay)
	{
		return;
	}

	bisOpenUseOverlay = false;
	nowUseRate = 0.f;
	ItemUseOverlay->SetVisibility(ESlateVisibility::Collapsed);
	ItemUseOverlay->SetRenderOpacity(0.f);
	ItemUseOverlay->SetIsEnabled(bisOpenUseOverlay);
}

void UNUI_ItemSlotWidget::OpenGenOverlay(float p_GenRate)
{
	if (!ItemGenOverlay)
	{
		return;
	}

	GenRate = p_GenRate;
	bisOpenGenOverlay = true;
	ItemGenOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	ItemGenOverlay->SetRenderOpacity(1.f);
	ItemGenOverlay->SetIsEnabled(bisOpenGenOverlay);
	RefreshSlotVisualState();
}

void UNUI_ItemSlotWidget::CloseGenOverlay()
{
	if (!ItemGenOverlay)
	{
		return;
	}

	bisOpenGenOverlay = false;
	nowGenRate = 0.f;
	ItemGenOverlay->SetVisibility(ESlateVisibility::Collapsed);
	ItemGenOverlay->SetRenderOpacity(0.f);

	if (OwningStorage && OwningStorage->Slots.IsValidIndex(SlotWidgetIndex))
	{
		UpdateItemSlotWidget(OwningStorage->Slots[SlotWidgetIndex]);
	}
	ItemGenOverlay->SetIsEnabled(bisOpenGenOverlay);
}

const UNItemDefinition* UNUI_ItemSlotWidget::GetCachedSlotItem() const
{
	if (CachedSlot.IsEmpty())
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return nullptr;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return nullptr;
	}

	return ItemDefSys->FindItemDefinition(CachedSlot.GetDefId());
}

bool UNUI_ItemSlotWidget::TryGetOwningPlayerState(ANPlayerState*& OutPlayerState) const
{
	OutPlayerState = GetOwningPlayerState<ANPlayerState>();
	return OutPlayerState != nullptr;
}

bool UNUI_ItemSlotWidget::TryBuildMoveRequest(FItemMoveRequest& OutRequest) const
{
	OutRequest = FItemMoveRequest();

	if (!OwningStorage || SlotWidgetIndex == INDEX_NONE || IsHiddenUnidentifiedItemBoxSlot())
	{
		return false;
	}

	ANPlayerState* PS = nullptr;
	if (!TryGetOwningPlayerState(PS))
	{
		return false;
	}

	OutRequest = PS->MakeMoveRequest(OwningStorage, SlotWidgetIndex);
	return OutRequest.IsValidRequest();
}

bool UNUI_ItemSlotWidget::IsHiddenUnidentifiedItemBoxSlot() const
{
	if (!OwningStorage || OwningStorage->InvenType != ENSlotType::ItemBox)
	{
		return false;
	}

	const FItemSlot* SourceSlot = &CachedSlot;
	if (OwningStorage->Slots.IsValidIndex(SlotWidgetIndex))
	{
		SourceSlot = &OwningStorage->Slots[SlotWidgetIndex];
	}

	return SourceSlot && !SourceSlot->IsEmpty() && !SourceSlot->bIdentified;
}

bool UNUI_ItemSlotWidget::CanShowHoverFeedback() const
{
	return !bisOpenGenOverlay && !IsHiddenUnidentifiedItemBoxSlot();
}

UTexture2D* UNUI_ItemSlotWidget::ResolveRarityFrameTexture(ENItemRarity Rarity) const
{
	switch (Rarity)
	{
	case ENItemRarity::Common:
		return CommonRarityFrameTexture;
	case ENItemRarity::Rare:
		return RareRarityFrameTexture;
	case ENItemRarity::Unique:
		return UniqueRarityFrameTexture;
	case ENItemRarity::Epic:
		return EpicRarityFrameTexture;
	default:
		return DefaultRarityFrameTexture;
	}
}

UTexture2D* UNUI_ItemSlotWidget::ResolveSelectedFrameTexture() const
{
	if (CachedSlot.IsEmpty() || IsHiddenUnidentifiedItemBoxSlot())
	{
		return EmptySelectedFrameTexture ? EmptySelectedFrameTexture : DefaultSelectedFrameTexture;
	}

	const UNItemDefinition* Item = GetCachedSlotItem();
	if (!Item)
	{
		return DefaultSelectedFrameTexture;
	}

	switch (Item->ItemRarity)
	{
	case ENItemRarity::Common:
		return CommonSelectedFrameTexture ? CommonSelectedFrameTexture : DefaultSelectedFrameTexture;
	case ENItemRarity::Rare:
		return RareSelectedFrameTexture ? RareSelectedFrameTexture : DefaultSelectedFrameTexture;
	case ENItemRarity::Unique:
		return UniqueSelectedFrameTexture ? UniqueSelectedFrameTexture : DefaultSelectedFrameTexture;
	case ENItemRarity::Epic:
		return EpicSelectedFrameTexture ? EpicSelectedFrameTexture : DefaultSelectedFrameTexture;
	default:
		return DefaultSelectedFrameTexture;
	}
}

UTexture2D* UNUI_ItemSlotWidget::ResolveHoverFrameTexture() const
{
	if (!CanShowHoverFeedback())
	{
		return nullptr;
	}

	if (HoverFrameTextureOverride)
	{
		return HoverFrameTextureOverride;
	}

	if (CachedSlot.IsEmpty() || IsHiddenUnidentifiedItemBoxSlot())
	{
		return EmptyHoverFrameTexture ? EmptyHoverFrameTexture : DefaultHoverFrameTexture;
	}

	const UNItemDefinition* Item = GetCachedSlotItem();
	if (!Item)
	{
		return DefaultHoverFrameTexture;
	}

	switch (Item->ItemRarity)
	{
	case ENItemRarity::Common:
		return CommonHoverFrameTexture ? CommonHoverFrameTexture : DefaultHoverFrameTexture;
	case ENItemRarity::Rare:
		return RareHoverFrameTexture ? RareHoverFrameTexture : DefaultHoverFrameTexture;
	case ENItemRarity::Unique:
		return UniqueHoverFrameTexture ? UniqueHoverFrameTexture : DefaultHoverFrameTexture;
	case ENItemRarity::Epic:
		return EpicHoverFrameTexture ? EpicHoverFrameTexture : DefaultHoverFrameTexture;
	default:
		return DefaultHoverFrameTexture;
	}
}

void UNUI_ItemSlotWidget::ApplyPendingGenerationFrameTexture()
{
	if (!Item_RarityColor)
	{
		return;
	}

	if (UTexture2D* PendingFrameTexture = DefaultRarityFrameTexture ? DefaultRarityFrameTexture : EmptySlotFrameTexture)
	{
		Item_RarityColor->SetBrushFromTexture(PendingFrameTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
		Item_RarityColor->SetRenderOpacity(RarityFrameOpacity);
		return;
	}

	FSlateBrush Brush;
	Brush.TintColor = FSlateColor(PendingGenerationIndicatorColor);
	Item_RarityColor->SetBrush(Brush);
	Item_RarityColor->SetRenderOpacity(1.f);
}

void UNUI_ItemSlotWidget::ApplySelectedFrameTexture()
{
	if (!Item_RarityColor)
	{
		return;
	}

	if (UTexture2D* SelectedFrameTexture = ResolveSelectedFrameTexture())
	{
		Item_RarityColor->SetBrushFromTexture(SelectedFrameTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
		Item_RarityColor->SetRenderOpacity(RarityFrameOpacity);
	}
}

void UNUI_ItemSlotWidget::ApplyHoverFrameTexture()
{
	if (!Item_RarityColor)
	{
		return;
	}

	if (UTexture2D* HoverTexture = ResolveHoverFrameTexture())
	{
		Item_RarityColor->SetBrushFromTexture(HoverTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
		Item_RarityColor->SetRenderOpacity(RarityFrameOpacity);
	}
}

void UNUI_ItemSlotWidget::ApplySlotBorderStyle(const FLinearColor& BorderColor, float BorderWidth)
{
	if (!ItemSlotBorder)
	{
		return;
	}

	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.f));

	FSlateBrushOutlineSettings Outline;
	Outline.CornerRadii = FVector4(5.f, 5.f, 5.f, 5.f);
	Outline.Width = BorderWidth;
	Outline.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Outline.bUseBrushTransparency = true;
	Outline.Color = BorderColor.ToFColor(true);

	Brush.OutlineSettings = Outline;
	ItemSlotBorder->SetBrush(Brush);
}

void UNUI_ItemSlotWidget::RefreshSlotVisualState()
{
	SetEquipBackgroundVisibility(CachedSlot.IsEmpty() && !IsHiddenUnidentifiedItemBoxSlot());

	if (IsHiddenUnidentifiedItemBoxSlot())
	{
		ApplyPendingGenerationFrameTexture();
		ApplySlotBorderStyle(PendingGenerationIndicatorColor, PendingGenerationIndicatorWidth);
		return;
	}

	if (bHasSelected)
	{
		ApplySelectedFrameTexture();
		ApplySlotBorderStyle(SelectedIndicatorColor, SelectedIndicatorWidth);
		return;
	}

	if (bIsHovered && CanShowHoverFeedback() && ResolveHoverFrameTexture())
	{
		ApplyHoverFrameTexture();
		ApplySlotBorderStyle(DefaultIndicatorColor, DefaultIndicatorWidth);
		return;
	}

	if (const UNItemDefinition* Item = GetCachedSlotItem())
	{
		SetItemRarityColor(Item->ItemRarity);
	}
	else
	{
		SetItemRarityColor(ENItemRarity::Max);
	}

	ApplySlotBorderStyle(DefaultIndicatorColor, DefaultIndicatorWidth);
}

void UNUI_ItemSlotWidget::HandleMoveRequest(UNUI_ItemSlotWidget* SourceSlotWidget, int32 Quantity)
{
	if (!SourceSlotWidget)
	{
		return;
	}

	FItemMoveRequest SrcRequest;
	FItemMoveRequest DestRequest;

	if (!SourceSlotWidget->TryBuildMoveRequest(SrcRequest))
	{
		return;
	}

	if (!TryBuildMoveRequest(DestRequest))
	{
		return;
	}

	ANPlayerState* PS = nullptr;
	if (!TryGetOwningPlayerState(PS))
	{
		return;
	}

	PS->Request_MoveItem(SrcRequest, DestRequest, Quantity);
}

void UNUI_ItemSlotWidget::HandleEquipRequest(UNUI_ItemSlotWidget* SourceSlotWidget, int32 Quantity)
{
	if (!SourceSlotWidget)
	{
		return;
	}

	FItemMoveRequest SrcRequest;
	FItemMoveRequest DestRequest;

	if (!SourceSlotWidget->TryBuildMoveRequest(SrcRequest))
	{
		return;
	}

	if (!TryBuildMoveRequest(DestRequest))
	{
		return;
	}

	ANPlayerState* PS = nullptr;
	if (!TryGetOwningPlayerState(PS))
	{
		return;
	}

	PS->Request_EquipItem(SrcRequest, DestRequest, Quantity);
}

void UNUI_ItemSlotWidget::HandleUnEquipRequest(UNUI_ItemSlotWidget* SourceSlotWidget, int32 Quantity)
{
	if (!SourceSlotWidget)
	{
		return;
	}

	FItemMoveRequest SrcRequest;
	FItemMoveRequest DestRequest;

	if (!SourceSlotWidget->TryBuildMoveRequest(SrcRequest))
	{
		return;
	}

	if (!TryBuildMoveRequest(DestRequest))
	{
		return;
	}

	ANPlayerState* PS = nullptr;
	if (!TryGetOwningPlayerState(PS))
	{
		return;
	}

	PS->Request_UnEquipItem(SrcRequest, DestRequest, Quantity);
}
