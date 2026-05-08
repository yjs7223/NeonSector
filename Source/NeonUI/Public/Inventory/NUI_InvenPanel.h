// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "NUI_InvenPanel.generated.h"

class UNUI_ItemSlotWidget;
class UNInventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FOnInventoryPanelSlotClicked,
	UNInventoryComponent*, Storage,
	int32, SlotIndex,
	FKey, MouseButton,
	FVector2D, ViewportPosition
);

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_InvenPanel : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION()
	void HandleSlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition);

public:
	void BindStorage(UNInventoryComponent* p_BoundStorage);

	void BuildSlots();
	void ClearSlotWidgets();

	void RefreshAllSlots();

	void RefreshSlot(int32 SlotIndex);

	UNUI_ItemSlotWidget* GetItemSlotWidget(int32 p_SlotIndex);

	UNInventoryComponent* GetBoundStorage();

	int32 GetSelectedSlotIndex();

	void UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex);

protected:
	UNInventoryComponent* BoundStorage;
	FDelegateHandle StorageUpdatedHandle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenPanel")
	TSubclassOf<UNUI_ItemSlotWidget> SlotWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenPanel")
	TArray<UNUI_ItemSlotWidget*> SlotWidgets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	int32 SelectedSlotIndex = INDEX_NONE;

public:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UWrapBox> Inven_WrapBox;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryPanelSlotClicked OnPanelSlotClicked;
};
