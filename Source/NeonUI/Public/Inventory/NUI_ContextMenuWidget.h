#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_ContextMenuWidget.generated.h"

class UButton;
class UEditableTextBox;
class USizeBox;
class UTextBlock;
class UVerticalBox;

DECLARE_MULTICAST_DELEGATE(FOnContextMenuPrimaryClicked);
DECLARE_MULTICAST_DELEGATE(FOnContextMenuSecondaryClicked);
DECLARE_MULTICAST_DELEGATE(FOnContextMenuTertiaryClicked);
DECLARE_MULTICAST_DELEGATE(FOnContextMenuQuaternaryClicked);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnContextMenuSplitSubmitted, int32);

UCLASS()
class NEONUI_API UNUI_ContextMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	void ConfigureMenu(
		const FText& PrimaryLabel,
		bool bEnablePrimary,
		const FText& SecondaryLabel,
		bool bShowSecondary,
		bool bEnableSecondary,
		const FText& TertiaryLabel,
		bool bShowTertiary,
		bool bEnableTertiary,
		const FText& QuaternaryLabel,
		bool bShowQuaternary,
		bool bEnableQuaternary);
	void ShowAtViewportPosition(const FVector2D& ViewportPosition);
	void HideMenu();
	void OpenSplitEntry(int32 DefaultQuantity, int32 MaxQuantity);
	void CloseSplitEntry();
	bool IsSplitEntryOpen() const;

	FOnContextMenuPrimaryClicked OnPrimaryClicked;
	FOnContextMenuSecondaryClicked OnSecondaryClicked;
	FOnContextMenuTertiaryClicked OnTertiaryClicked;
	FOnContextMenuQuaternaryClicked OnQuaternaryClicked;
	FOnContextMenuSplitSubmitted OnSplitSubmitted;

protected:
	UFUNCTION()
	void HandlePrimaryClicked();

	UFUNCTION()
	void HandleSecondaryClicked();

	UFUNCTION()
	void HandleTertiaryClicked();

	UFUNCTION()
	void HandleQuaternaryClicked();

	UFUNCTION()
	void HandleSplitConfirmClicked();

private:
	void EnsureWidgetTreeBuilt();
	void RefreshViewportPlacement();

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> RootSizeBox = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RootBox = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> PrimaryButton = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SecondaryButton = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PrimaryText = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SecondaryText = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> TertiaryButton = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TertiaryText = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuaternaryButton = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuaternaryText = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> SplitQuantityTextBox = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SplitConfirmButton = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SplitConfirmText = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "ContextMenu")
	FVector2D FallbackMenuSize = FVector2D(180.f, 180.f);

	UPROPERTY()
	FVector2D LastViewportPosition = FVector2D::ZeroVector;

	UPROPERTY()
	int32 SplitQuantityMax = 0;
};
