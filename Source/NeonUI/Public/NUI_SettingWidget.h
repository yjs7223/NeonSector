// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_SettingWidget.generated.h"

class UButton;
class UTextBlock;
class UWidget;
class UWidgetSwitcher;
class UNUI_MenuRootWidget;
class ANPlayerState;
class UNSaveManagementSubsystem;
class UUNUI_SettingsContentWidget;
enum class EMenuFocusTarget : uint8;

UCLASS()
class NEONUI_API UNUI_SettingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetMenuRootWidget(UNUI_MenuRootWidget* InMenuRoot);
	void OpenSettingsPanel();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidgetSwitcher> MenuSwitcher;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel_EscMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CanvasPanel_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UUNUI_SettingsContentWidget> SettingsContentWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Continue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_MainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Quit;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Title;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Continue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Quit;

	UFUNCTION()
	void OnClickedContinue();

	UFUNCTION()
	void OnClickedSettings();

	UFUNCTION()
	void OnClickedMainMenu();

	UFUNCTION()
	void OnClickedQuit();

	UFUNCTION()
	void HandleSettingsContentClosed();

	void QuitGameNow();
	void ReturnToMainMenuNow();
	void BeginMainMenuAfterHideoutSave();
	void BeginQuitAfterHideoutSave();
	void HandleQuitSaveFinished(const FString& InPlayerId, bool bSuccess);
	void HandleMainMenuSaveFinished(const FString& InPlayerId, bool bSuccess);

	UFUNCTION()
	void HandleQuitSaveTimeout();

	UFUNCTION()
	void HandleMainMenuSaveTimeout();

private:
	UPROPERTY()
	TObjectPtr<UNUI_MenuRootWidget> CachedMenuRoot;

	UPROPERTY()
	TObjectPtr<ANPlayerState> PendingQuitSavePlayerState;

	UPROPERTY()
	TObjectPtr<UNSaveManagementSubsystem> PendingQuitSaveSubsystem;

	bool bPendingQuitAfterSave = false;
	bool bPendingMainMenuAfterSave = false;
	FTimerHandle QuitSaveTimeoutHandle;
	FTimerHandle MainMenuSaveTimeoutHandle;

	void ApplyRequestedFocus(EMenuFocusTarget FocusTarget);
	void FocusEscMenuButton();
	void FocusSettingsPanelButton();
	UNUI_MenuRootWidget* ResolveMenuRoot() const;
	void ApplyDefaultLabels();
	void BindEscMenuEvents();
	void BindSettingsContentEvents();
	void ShowEscMenu();
	void ShowSettingsPanel();
};
