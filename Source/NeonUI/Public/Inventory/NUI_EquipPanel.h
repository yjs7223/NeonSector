#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemStructures.h"
#include "NUI_EquipPanel.generated.h"

class UNUI_ItemSlotWidget;
class UNInventoryComponent;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FOnEquipmentPanelSlotClicked,
	UNInventoryComponent*, Storage,
	int32, SlotIndex,
	FKey, MouseButton,
	FVector2D, ViewportPosition
);

UCLASS()
class NEONUI_API UNUI_EquipPanel : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION()
	void HandleESlotClicked(UNInventoryComponent* Storage, int32 SlotIndex, FKey MouseButton, FVector2D ViewportPosition);

public:
	void BindStorage(UNInventoryComponent* p_BoundStorage);

	void BuildSlots();

	void RefreshAllSlots();

	UNUI_ItemSlotWidget* GetSlotWidget(int32 p_SlotIndex);

	void UpdateSelected(UNInventoryComponent* Storage, int32 SlotIndex);

	UNInventoryComponent* GetBoundStorage();

	int32 GetSelectedSlotIndex();

	int32 GetEquipSlotIndex(ENEquipType p_EquipType);


protected:
	void InitFixedEquipSlots();
	void ConfigureEquipSlotVisual(UNUI_ItemSlotWidget* SlotWidget, int32 SlotIndex, ENEquipType EquipType);

protected:
	UPROPERTY()
	UNInventoryComponent* BoundStorage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InvenWidget")
	int32 SelectedSlotIndex = INDEX_NONE;

	bool bSlotsInitialized = false;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipPanel|Placeholder")
	TObjectPtr<UTexture2D> WeaponSlotPlaceholderTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipPanel|Placeholder")
	TObjectPtr<UTexture2D> HeadSlotPlaceholderTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipPanel|Placeholder")
	TObjectPtr<UTexture2D> ChestSlotPlaceholderTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipPanel|Placeholder")
	TObjectPtr<UTexture2D> BackpackSlotPlaceholderTexture;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> HeadSlot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> ChestSlot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> BackpackSlot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> WeaponPrimarySlot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_ItemSlotWidget> WeaponSecondarySlot;

	UPROPERTY(BlueprintAssignable, Category = "Equipment")
	FOnEquipmentPanelSlotClicked OnPanelSlotClicked;
};
