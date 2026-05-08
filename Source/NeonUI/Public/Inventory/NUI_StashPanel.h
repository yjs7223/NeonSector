// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "NUI_StashPanel.generated.h"

class UNUI_ItemSlotWidget;
class UNInventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FOnStashPanelSlotClicked,
	UNInventoryComponent*, Storage,
	int32, SlotIndex,
	FKey, MouseButton,
	FVector2D, ViewportPosition
);

UCLASS()
class NEONUI_API UNUI_StashPanel : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION()
	void HandleSlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition);

public:
	void BindStorage(UNInventoryComponent* InBoundStorage);
	void BuildSlots();
	void ClearSlotWidgets();
	void RefreshAllSlots();
	void UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex);
	UNUI_ItemSlotWidget* GetItemSlotWidget(int32 SlotIndex);
	UNInventoryComponent* GetBoundStorage();

protected:
	UNInventoryComponent* BoundStorage = nullptr;
	FDelegateHandle StorageUpdatedHandle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StashPanel")
	TSubclassOf<UNUI_ItemSlotWidget> SlotWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StashPanel")
	TArray<UNUI_ItemSlotWidget*> SlotWidgets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StashPanel")
	int32 SelectedSlotIndex = INDEX_NONE;

public:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UWrapBox> Stash_WrapBox;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnStashPanelSlotClicked OnPanelSlotClicked;
};
