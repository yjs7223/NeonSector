#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NeonCoreTypes.h"
#include "Fonts/SlateFontInfo.h"
#include "NUI_MenuRootWidget.generated.h"

class UWidgetSwitcher;
class UTextBlock;
class UButton;
class UImage;
class UWidgetAnimation;
class UTexture2D;
class UNUI_FullMapWidget;
class APlayerCharacter;
class UNUI_InventoryWidget;
class UNUI_StatusMenuWidget;
class UNUI_QuestWidget;
class UNUI_SettingWidget;


UENUM(BlueprintType)
enum class EMenuTab : uint8
{
	Inventory  UMETA(DisplayName = "Inventory"),
	Map        UMETA(DisplayName = "Map"),
	Character  UMETA(DisplayName = "Charictor"),
	Quest      UMETA(DisplayName = "Quest"),
	Settings   UMETA(DisplayName = "Setting"),
};

UCLASS()
class NEONUI_API UNUI_MenuRootWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

public:
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void OpenMenu(EMenuTab Tab);

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void CloseMenu();

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void SwitchTab(int32 Direction);

	UFUNCTION()
	void TryBindDelegates();

	void OnOpenMap();
	void OnCloseMap();

	void OnOpenCharacter();
	void OnCloseCharacter();

	void HandleOpenMenuTab(int32 TabIndex);
	void HandleCloseMenuRoot();
	ENGamePhase ResolveCurrentGamePhase() const;
	void UpdateFullMapForCurrentPhase();

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	UWidgetAnimation* Anim_OpenMenu;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	UWidgetAnimation* Anim_CloseMenu;

	FTimerHandle CloseTimerHandle;

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidgetSwitcher> MenuSwitcher;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TabTitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Level;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Name;

	// WBP에서 Map 탭 안에 배치한 FullMapWidget
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_FullMapWidget> FullMapWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_StatusMenuWidget> StatusMenuWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_QuestWidget> QuestWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_InventoryWidget> InventoryWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_SettingWidget> SettingWidget;

	// ── 탭 버튼 ──────────────────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Inventory;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Map;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Character;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Quest;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Settings;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Left;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Right;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Left;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Right;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Inventory;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Map;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Character;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Quest;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Settings;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Glow_Inventory;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Glow_Map;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Glow_Character;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Glow_Quest;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Glow_Settings;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Accent_Inventory;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Accent_Map;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Accent_Character;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Accent_Quest;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Accent_Settings;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header")
	TObjectPtr<UTexture2D> InventoryHeaderIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header")
	TObjectPtr<UTexture2D> MapHeaderIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header")
	TObjectPtr<UTexture2D> StatusHeaderIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header")
	TObjectPtr<UTexture2D> QuestHeaderIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float HeaderIconWidth = 96.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float HeaderIconHeight = 96.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header")
	FSlateFontInfo HeaderTextFont;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu|Header", meta = (ClampMin = "1", UIMin = "1"))
	int32 HeaderTextSize = 28;

private:
	EMenuTab CurrentTab = EMenuTab::Inventory;
	bool bDelegateBound = false;
	bool bIsMenuOpen = false;
	double LastMenuOpenedTime = -1.0;

	UFUNCTION()
	void OnCloseAnimFinished();

	void ApplyTab(EMenuTab Tab);
	void UpdateTabButtonStyles(EMenuTab ActiveTab);
	void UpdateSingleTabVisuals(UButton* Button, UTextBlock* Label, UImage* GlowImage, UImage* AccentImage, EMenuTab Tab, EMenuTab ActiveTab);
	void HandleTabHovered(EMenuTab Tab);
	void HandleTabUnhovered(EMenuTab Tab);
	void UpdateLevelText(int32 LevelValue);
	void UpdateHeaderContent(EMenuTab Tab);
	void ApplyHeaderStyle();
	FText GetTabName(EMenuTab Tab) const;
	UTexture2D* GetHeaderIconForTab(EMenuTab Tab) const;
	FText GetHeaderLabelForTab(EMenuTab Tab) const;

	// 탭 버튼 OnClicked 콜백
	UFUNCTION() void OnClickedInventory();
	UFUNCTION() void OnClickedMap();
	UFUNCTION() void OnClickedCharacter();
	UFUNCTION() void OnClickedQuest();
	UFUNCTION() void OnClickedSettings();
	UFUNCTION() void OnClickedLeft();
	UFUNCTION() void OnClickedRight();
	UFUNCTION() void OnHoveredLeft();
	UFUNCTION() void OnHoveredRight();
	UFUNCTION() void OnUnhoveredLeft();
	UFUNCTION() void OnUnhoveredRight();
	UFUNCTION() void OnPressedLeft();
	UFUNCTION() void OnPressedRight();
	UFUNCTION() void OnReleasedLeft();
	UFUNCTION() void OnReleasedRight();
	UFUNCTION() void OnHoveredInventory();
	UFUNCTION() void OnHoveredMap();
	UFUNCTION() void OnHoveredCharacter();
	UFUNCTION() void OnHoveredQuest();
	UFUNCTION() void OnHoveredSettings();
	UFUNCTION() void OnUnhoveredInventory();
	UFUNCTION() void OnUnhoveredMap();
	UFUNCTION() void OnUnhoveredCharacter();
	UFUNCTION() void OnUnhoveredQuest();
	UFUNCTION() void OnUnhoveredSettings();
	UFUNCTION() void OnPressedInventory();
	UFUNCTION() void OnPressedMap();
	UFUNCTION() void OnPressedCharacter();
	UFUNCTION() void OnPressedQuest();
	UFUNCTION() void OnPressedSettings();
	UFUNCTION() void OnReleasedInventory();
	UFUNCTION() void OnReleasedMap();
	UFUNCTION() void OnReleasedCharacter();
	UFUNCTION() void OnReleasedQuest();
	UFUNCTION() void OnReleasedSettings();

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void OnCooldownEnd();

	UFUNCTION()
	void OnLevelChanged(float Value);

	void OpenMenuInternal(EMenuTab Tab);
	void CloseMenuInternal();

	bool bIsClosing = false;
	bool bCanOpen = true;
	FTimerHandle CooldownHandle;
	bool bHasAppliedPhaseMapTexture = false;
	bool bUsingHideoutMapTexture = false;
	TOptional<EMenuTab> HoveredTab;
	TObjectPtr<APlayerCharacter> BoundPlayerCharacter;
};
