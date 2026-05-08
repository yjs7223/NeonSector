
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemStructures.h"
#include "NItemDefinition.h"
#include "System/ItemManagementSubsystem.h"
#include "NUI_ItemSlotWidget.generated.h"

class UTextBlock;
class UImage;
class USizeBox;
class UBorder;
class UOverlay;
class UProgressBar;
class UTexture2D;
class UNInventoryComponent;
class UNUI_ItemDragVisualWidget;
class ANPlayerState;
class UNItemDragOperation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FOnItemSlotClicked,
	UNInventoryComponent*, Storage,
	int32, SlotIndex,
	FKey, MouseButton,
	FVector2D, ViewportPosition
);

DECLARE_MULTICAST_DELEGATE(FOnItemDragDetect)
DECLARE_MULTICAST_DELEGATE(FOnItemDrop)
DECLARE_DELEGATE_RetVal_TwoParams(bool, FOnItemSlotCustomDrop, UNUI_ItemSlotWidget*, UNItemDragOperation*)

/**
 *
 */
UCLASS()
class NEONUI_API UNUI_ItemSlotWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual FReply NativeOnMouseButtonDown(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	virtual FReply NativeOnPreviewMouseButtonDown(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	virtual FReply NativeOnMouseButtonUp(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	virtual FReply NativeOnMouseButtonDoubleClick(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	virtual void NativeOnMouseEnter(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	virtual void NativeOnMouseLeave(
		const FPointerEvent& InMouseEvent
	) override;

	virtual void NativeOnDragDetected(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent,
		UDragDropOperation*& OutOperation
	) override;

	virtual bool NativeOnDrop(
		const FGeometry& InGeometry,
		const FDragDropEvent& InDragDropEvent,
		UDragDropOperation* InOperation
	) override;

public:
	void SetItemSizeBox(float p_Width, float p_Height);

	void InitSlot(UNInventoryComponent* p_Storage, int32 p_Index);

	void UpdateItemSlotWidget(const FItemSlot& p_Slot);

	void SetItemIcon(TSoftObjectPtr<UTexture2D> p_Texture);
	void SetEquipBackgroundImage(UTexture2D* InTexture);
	void SetEquipBackgroundVisibility(bool bVisible);
	void SetEmptySlotFrameTexture(UTexture2D* InTexture);
	void SetHoverFrameTexture(UTexture2D* InTexture);

	void SetItemQuantity(int32 p_Quantity);

	void SetItemName(FText p_DisplayName);

	void SetItemRarityColor(ENItemRarity p_Rarity);

	void SetCachedSlot(const FItemSlot& p_Slot);

	FItemSlot getCachedSlot()
	{
		return CachedSlot;
	}

	UNInventoryComponent* GetOwningStorage()
	{
		return OwningStorage;
	}

	void SetSlotIndex(int32 p_Index)
	{
		SlotWidgetIndex = p_Index;
	}

	int32 GetSlotIndex()
	{
		return SlotWidgetIndex;
	}

	void SetDragSourceOverride(UNInventoryComponent* InStorage, int32 InSlotIndex, bool bInFromQuickSlot = false, int32 InQuickSlotIndex = INDEX_NONE)
	{
		DragSourceStorageOverride = InStorage;
		DragSourceSlotIndexOverride = InSlotIndex;
		bDragSourceFromQuickSlot = bInFromQuickSlot;
		DragSourceQuickSlotIndex = InQuickSlotIndex;
	}

	void ClearDragSourceOverride()
	{
		DragSourceStorageOverride = nullptr;
		DragSourceSlotIndexOverride = INDEX_NONE;
		bDragSourceFromQuickSlot = false;
		DragSourceQuickSlotIndex = INDEX_NONE;
	}

	void SelectedSlot();
	void DeselectedSlot();

	void OpenUseOverlay(float p_OpenRate);
	void CloseUseOverlay();

	void OpenGenOverlay(float p_GenRate);
	void CloseGenOverlay();

	const UNItemDefinition* GetCachedSlotItem() const;

protected:
	bool HasInteractiveSource() const;
	UNInventoryComponent* GetInteractionStorage() const;
	int32 GetInteractionSlotIndex() const;
	bool TryGetOwningPlayerState(ANPlayerState*& OutPlayerState) const;
	bool TryBuildMoveRequest(FItemMoveRequest& OutRequest) const;
	bool IsHiddenUnidentifiedItemBoxSlot() const;
	bool CanShowHoverFeedback() const;
	UTexture2D* ResolveRarityFrameTexture(ENItemRarity Rarity) const;
	UTexture2D* ResolveSelectedFrameTexture() const;
	UTexture2D* ResolveHoverFrameTexture() const;
	void ApplyPendingGenerationFrameTexture();
	void ApplySelectedFrameTexture();
	void ApplyHoverFrameTexture();
	void ApplySlotBorderStyle(const FLinearColor& BorderColor, float BorderWidth);
	void RefreshSlotVisualState();

	void HandleMoveRequest(class UNUI_ItemSlotWidget* SourceSlotWidget, int32 Quantity = -1);
	void HandleEquipRequest(class UNUI_ItemSlotWidget* SourceSlotWidget, int32 Quantity = -1);
	void HandleUnEquipRequest(class UNUI_ItemSlotWidget* SourceSlotWidget, int32 Quantity = -1);

protected:
	FItemSlot CachedSlot;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> OwningStorage = nullptr;

	UPROPERTY()
	int32 SlotWidgetIndex = INDEX_NONE;

	UPROPERTY()
	TObjectPtr<UNInventoryComponent> DragSourceStorageOverride = nullptr;

	UPROPERTY()
	int32 DragSourceSlotIndexOverride = INDEX_NONE;

	UPROPERTY()
	bool bDragSourceFromQuickSlot = false;

	UPROPERTY()
	int32 DragSourceQuickSlotIndex = INDEX_NONE;

	UPROPERTY()
	bool bHasSelected = false;

	UPROPERTY()
	bool bIsHovered = false;

	UPROPERTY()
	TObjectPtr<UTexture2D> EquipBackgroundTexture = nullptr;

	bool bPressed = false;
	bool bWasDragged = false;
	FKey PressedMouseButton;

	bool bisOpenUseOverlay = false;
	bool bisOpenGenOverlay = false;

	float nowUseRate = 0.f;
	float UseRate = 1.f;

	float nowGenRate = 0.f;
	float GenRate = 1.f;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UNUI_ItemDragVisualWidget> ItemDragWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle")
	FLinearColor PendingGenerationIndicatorColor = FLinearColor(1.0f, 0.45f, 0.05f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle", meta = (ClampMin = "0.0"))
	float PendingGenerationIndicatorWidth = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle")
	FLinearColor SelectedIndicatorColor = FLinearColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle", meta = (ClampMin = "0.0"))
	float SelectedIndicatorWidth = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle")
	FLinearColor DefaultIndicatorColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle", meta = (ClampMin = "0.0"))
	float DefaultIndicatorWidth = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> CommonRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> RareRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> UniqueRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> EpicRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> DefaultRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> EmptySlotFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RarityFrameOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|SelectedFrame")
	TObjectPtr<UTexture2D> EmptySelectedFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|SelectedFrame")
	TObjectPtr<UTexture2D> CommonSelectedFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|SelectedFrame")
	TObjectPtr<UTexture2D> RareSelectedFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|SelectedFrame")
	TObjectPtr<UTexture2D> UniqueSelectedFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|SelectedFrame")
	TObjectPtr<UTexture2D> EpicSelectedFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|SelectedFrame")
	TObjectPtr<UTexture2D> DefaultSelectedFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|HoverFrame")
	TObjectPtr<UTexture2D> EmptyHoverFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|HoverFrame")
	TObjectPtr<UTexture2D> CommonHoverFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|HoverFrame")
	TObjectPtr<UTexture2D> RareHoverFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|HoverFrame")
	TObjectPtr<UTexture2D> UniqueHoverFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|HoverFrame")
	TObjectPtr<UTexture2D> EpicHoverFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|HoverFrame")
	TObjectPtr<UTexture2D> DefaultHoverFrameTexture = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> HoverFrameTextureOverride = nullptr;

public:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> Item_SizeBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Item_Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Item_RarityColor;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Item_EquipPlaceholder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Quantity_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemName_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> ItemSlotBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> ItemUseOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ItemUseRateBar;

	UPROPERTY(BlueprintAssignable)
	FOnItemSlotClicked OnItemSlotClicked;

	FOnItemDragDetect OnItemDragDetect;
	FOnItemDrop OnItemDrop;
	FOnItemSlotCustomDrop OnCustomDrop;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> ItemGenOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ItemGenRateBar;
};
