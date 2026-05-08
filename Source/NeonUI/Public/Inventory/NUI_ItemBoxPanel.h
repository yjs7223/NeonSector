// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "NUI_ItemBoxPanel.generated.h"

class UNUI_ItemSlotWidget;
class UNInventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FOnItemBoxPanelSlotClicked,
	UNInventoryComponent*, Storage,
	int32, SlotIndex,
	FKey, MouseButton,
	FVector2D, ViewportPosition
);

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_ItemBoxPanel : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION()
	void HandleSlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition);

	void UpdateItemBoxNameText();

public:
	void BindStorage(UNInventoryComponent* p_BoundStorage);

	void UnBindStorage();

	void BuildSlots();

	void ClearSlotWidgets();

	void RefreshAllSlots();

	UNUI_ItemSlotWidget* GetItemSlotWidget(int32 p_SlotIndex);

	UNInventoryComponent* GetBoundStorage();

	int32 GetSelectedSlotIndex();

	void UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex);

	void StartGenItem(float p_GenRate, int32 p_SlotIndex);

protected:
	UNInventoryComponent* BoundStorage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenPanel")
	TSubclassOf<UNUI_ItemSlotWidget> SlotWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenPanel")
	TArray<UNUI_ItemSlotWidget*> SlotWidgets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	int32 SelectedSlotIndex = INDEX_NONE;

	FDelegateHandle StorageUpdatedHandle;
public:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UWrapBox> ItemBox_WrapBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UTextBlock> ItemBoxNameText;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnItemBoxPanelSlotClicked OnPanelSlotClicked;

	float Refreshinterval = 0.f;
};
