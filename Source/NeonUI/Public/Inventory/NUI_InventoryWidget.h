// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemStructures.h"
#include "NItemDefinition.h"
#include "NInventoryComponent.h"
#include "NUI_InventoryWidget.generated.h"

class UOverlay;
class UTextBlock;
class UCanvasPanel;
class UButton;
class UWidgetAnimation;
class UNInventoryComponent;
class UNUI_InvenPanel;
class UNUI_EquipPanel;
class UNUI_StashPanel;
class UNUI_ItemBoxPanel;
class UNUI_ContextMenuWidget;
class UNUI_ItemTooltipWidget;
class UNUI_ItemSlotWidget;
class UNUI_DropZoneWidget;
class UNItemDragOperation;
class ANPlayerState;
class UWeaponDataAsset;
class UAmmoDataAsset;

UENUM(BlueprintType)
enum class EInventoryInteractionState : uint8
{
	Closed,
	Browsing,
	ContextMenu,
	UsingItem
};

USTRUCT(BlueprintType)
struct FInventorySlotRef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TObjectPtr<UNInventoryComponent> Storage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 SlotIndex = INDEX_NONE;

	bool IsValid() const
	{
		return Storage && Storage->IsValidSlotIndex(SlotIndex);
	}

	bool HasItem() const
	{
		return IsValid() && !Storage->Slots[SlotIndex].IsEmpty();
	}

	bool IsSameSlot(const FInventorySlotRef& Other) const
	{
		return Storage == Other.Storage && SlotIndex == Other.SlotIndex;
	}

	void Reset()
	{
		Storage = nullptr;
		SlotIndex = INDEX_NONE;
	}
};
/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_InventoryWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION()
	void HandleAnySlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition);

	void HandleAnySlotDoubleClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton);

	UFUNCTION()
	void UpdateAllPanel(UNInventoryComponent* Storage, int32 SlotIndex);

	void SetInteractionState(EInventoryInteractionState NewState);
	void SelectSlot(const FInventorySlotRef& SlotRef);
	void ClearSelection();
	void SetContextSlot(const FInventorySlotRef& SlotRef);
	void ClearContextSlot();
	void ResetInteractionState();
	FInventorySlotRef MakeSlotRef(UNInventoryComponent* Storage, int32 SlotIndex) const;
	bool BuildContextMenuConfig(FText& OutPrimaryLabel, bool& bOutEnablePrimary, FText& OutSecondaryLabel, bool& bOutShowSecondary, bool& bOutEnableSecondary) const;
	bool BuildContextMenuConfig(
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
		bool& bOutEnableQuaternary) const;
	void BeginPendingInventoryAction();
	void EndPendingInventoryAction();
	void BindObservedStorage(UNInventoryComponent* Storage, TObjectPtr<UNInventoryComponent>& CurrentStorage, FDelegateHandle& CurrentHandle);
	void HandleObservedStorageUpdated();
	void HandleInventoryStorageBound(UNInventoryComponent* Storage);
	void HandleEquipmentStorageBound(UNInventoryComponent* Storage);
	void HandleStashStorageBound(UNInventoryComponent* Storage);
	void HandleItemBoxStorageBound(UNInventoryComponent* Storage);
	void HandleInventoryActionMessage(const FString& InMessage);
	UFUNCTION()
	void HandleInventoryMessageAnimationFinished();
	void BindQuickSlotOwnerState();
	void HandleQuickSlotsChanged(const TArray<int32>& QuickSlotInventoryIndices);
	void UpdateQuickSlotWidgets();
	void UpdateQuickSlotWidget(class UNUI_ItemSlotWidget* QuickSlotWidget, int32 QuickSlotIndex);
	bool TryRegisterSelectedItemToQuickSlot(int32 QuickSlotIndex);
	bool HandleDropZoneDrop(UNItemDragOperation* DragOperation);
	bool TryDropSlotToWorld(const FInventorySlotRef& SlotRef, int32 Quantity = -1);
	bool TryHandleInventorySlotDoubleClick(const FInventorySlotRef& ClickedSlot);
	bool TryMoveInventorySlotToOpenStorage(const FInventorySlotRef& ClickedSlot);
	bool TryLootStorageSlotToInventory(const FInventorySlotRef& ClickedSlot);
	bool TryUnequipSlotToInventory(const FInventorySlotRef& ClickedSlot);
	void ShowInventoryMessage(const FString& InMessage);

public:
	void NotifySlotDoubleClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton);

	void OpenInven();

	void CloseInven();

	UFUNCTION()
	void FinishCloseInven();

	UFUNCTION()
	void FinishCloseItemBoxPanel();

	void PlayOpenInvenAnim();

	void PlayCloseInvenAnim();

	void OpenItemTooltip();

	void CloseItemTooltip();

	void UseSelectedItem();

	void StartUseItem();

	void CancleUseItem();

	void OnClickUseItemButton();

	void OpenRightMenu();
	void CloseRightMenu();

	void OpenItemBoxPanel();
	void CloseItemBoxPanel();

	UFUNCTION()
	void OnClickRightMenuFirstButton();

	UFUNCTION()
	void OnClickRightMenuSecondButton();

	UFUNCTION()
	void OnClickRightMenuThirdButton();

	UFUNCTION()
	void OnClickRightMenuFourthButton();

	void HandleContextSplitSubmitted(int32 RequestedQuantity);

	UFUNCTION()
	void HandleSortButtonClicked();

	UFUNCTION()
	void HandleSortStashButtonClicked();

	UFUNCTION()
	void HandleDepositAllButtonClicked();

	void UpdateHideoutOnlyControls();

	UNUI_ItemSlotWidget* GetSlotWidget(ENSlotType p_SlotType, int32 p_Index);
	FText ResolveTooltipTypeText(const FItemSlot& InSlot);
	FText ResolveTooltipDamageText(const FItemSlot& InSlot);
	FText ResolveTooltipStackText(const FItemSlot& InSlot);

protected:
	UPROPERTY()
	bool bIsOpenInven = false;

	UPROPERTY()
	bool bCloseInvenPending = false;

	UPROPERTY()
	bool bCloseItemBoxPending = false;

	UPROPERTY()
	bool bIsOpenItemBox= false;

	UPROPERTY()
	bool bIsUseItem = false;

	float useItemRate = 1.0f;

	float nowUseItemRate = 0.0f;

	UPROPERTY()
	EInventoryInteractionState InteractionState = EInventoryInteractionState::Closed;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> InvenOpenAnim;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> InvenCloseAnim;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> ItemBoxOpenAnim;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> ItemBoxCloseAnim;

public:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> InvenCanvas;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SortButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SortStashButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DepositAllButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> PlayerOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_InvenPanel> InvenPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_EquipPanel> EquipPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_StashPanel> StashPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemBoxPanel> ItemBoxPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemTooltipWidget> ItemTooltip;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_DropZoneWidget> DropZoneWidget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	TObjectPtr<UWeaponDataAsset> TooltipWeaponDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	TObjectPtr<UAmmoDataAsset> TooltipAmmoDataAsset;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InventoryMessageText;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> InventoryMessageAnim;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot4Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot5Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot6Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot7Widget;

	UPROPERTY(EditDefaultsOnly, Category = "InvenWidget")
	TSubclassOf<UNUI_ContextMenuWidget> ContextMenuWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UNUI_ContextMenuWidget> ContextMenuWidget;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	FInventorySlotRef SelectedSlot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	FInventorySlotRef ContextSlot;

	UNUI_ItemSlotWidget* UsingSlot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	bool bIsOpenRightMenu = false;

	UPROPERTY()
	FVector2D PendingContextMenuViewportPosition = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	bool bPendingInventoryAction = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	float PendingInventoryActionElapsed = 0.f;

	//2026-04-21 인벤토리 열고 닫는 사운드 추가
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	TObjectPtr<USoundBase> OpenInvenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	TObjectPtr<USoundBase> CloseInvenSound;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> ObservedInventoryStorage;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> ObservedEquipmentStorage;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> ObservedStashStorage;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> ObservedItemBoxStorage;

	UPROPERTY()
	TObjectPtr<ANPlayerState> QuickSlotOwnerState = nullptr;

	FDelegateHandle ObservedInventoryHandle;
	FDelegateHandle ObservedEquipmentHandle;
	FDelegateHandle ObservedStashHandle;
	FDelegateHandle ObservedItemBoxHandle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InventoryMessage")
	float InventoryMessageDuration = 2.0f;

	UPROPERTY()
	float InventoryMessageRemainingTime = 0.0f;

	UPROPERTY()
	bool bInventoryMessageAnimationPlaying = false;
};
