#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemStructures.h"
#include "NUI_QuickSlotPanel.generated.h"

class ANPlayerController;
class ANPlayerState;
class UNInventoryComponent;
class UNUI_ItemSlotWidget;
class UNItemDragOperation;
class UTexture2D;
class UTextBlock;
class UBorder;

UCLASS()
class NEONUI_API UNUI_QuickSlotPanel : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	void BindPlayerState();
	void BindInventory(UNInventoryComponent* Storage);
	void UpdateQuickSlots();
	void UpdateQuickSlotWidget(UNUI_ItemSlotWidget* QuickSlotWidget, int32 QuickSlotIndex);
	void UpdatePanelVisibility();
	void HandleInventoryStorageBound(UNInventoryComponent* Storage);
	void HandleInventoryUpdated();
	void HandleQuickSlotsChanged(const TArray<int32>& QuickSlotInventoryIndices);
	void HandleInventoryOpened();
	void HandleInventoryClosed();
	void HandleMenuRootOpened(int32 TabIndex);
	void HandleMenuRootClosed();
	bool HandleQuickSlotWidgetDrop(UNUI_ItemSlotWidget* TargetWidget, UNItemDragOperation* DragOperation);
	bool HandleQuickSlotUseRequested(int32 QuickSlotIndex);
	void CancelPendingQuickSlotUse();
	void FinishQuickSlotUse();
	UNUI_ItemSlotWidget* GetQuickSlotWidgetByIndex(int32 QuickSlotIndex) const;
	UTextBlock* GetQuickSlotLabelByIndex(int32 QuickSlotIndex) const;
	UBorder* GetQuickSlotBorderByIndex(int32 QuickSlotIndex) const;
	FLinearColor ResolveQuickSlotLabelColor(const FItemSlot& ItemSlot) const;
	void UpdateQuickSlotLabelColor(int32 QuickSlotIndex, const FItemSlot& ItemSlot);
	void UpdateQuickSlotBorderColor(int32 QuickSlotIndex, const FLinearColor& BorderColor);
	void ApplyQuickSlotStyle();

protected:
	UPROPERTY()
	TObjectPtr<ANPlayerController> CachedPlayerController;

	UPROPERTY()
	TObjectPtr<ANPlayerState> CachedPlayerState;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> BoundInventory;

	FDelegateHandle InventoryUpdatedHandle;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot4Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot5Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot6Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> QuickSlot7Widget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> D;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> D2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> D3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> D4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Border1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Border2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Border3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Border4;

	bool bInventoryOpen = false;
	bool bMenuRootOpen = false;
	int32 CurrentMenuRootTab = 0;
	bool bQuickSlotUsePending = false;
	int32 PendingQuickSlotIndex = INDEX_NONE;
	FTimerHandle QuickSlotUseTimerHandle;

	UPROPERTY(EditDefaultsOnly, Category = "QuickSlot")
	float QuickSlotUseDelay = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style")
	TObjectPtr<UTexture2D> QuickSlotEmptyFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style")
	TObjectPtr<UTexture2D> QuickSlotHoverFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style|Label")
	FLinearColor CommonLabelColor = FLinearColor(0.287f, 0.815f, 0.423f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style|Label")
	FLinearColor RareLabelColor = FLinearColor(0.114f, 0.25f, 0.644f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style|Label")
	FLinearColor UniqueLabelColor = FLinearColor(0.521f, 0.156f, 0.047f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style|Label")
	FLinearColor EpicLabelColor = FLinearColor(0.462f, 0.098f, 0.839f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot|Style|Label")
	FLinearColor DefaultLabelColor = FLinearColor::White;
};
