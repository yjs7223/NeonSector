// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_MenuFlowWidget.generated.h"

class UWidgetSwitcher;
class UButton;
class UWidgetAnimation;
class UEditableTextBox;
class UTextBlock;
class UUNUI_SettingsContentWidget;
class UNUI_CreditWidget;
enum class EMenuFocusTarget : uint8;

UCLASS()
class NEONUI_API UNUI_MenuFlowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 게임시작 버튼 눌렀을 때 열릴 위젯 클래스 (BP에서 지정)
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSubclassOf<UUNUI_SettingsContentWidget> SettingsContentWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	int32 SettingsPageIndex = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	int32 CreditsPageIndex = 4;

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ShowMainMenuPage();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// ── 위젯 바인딩 ──
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WidgetSwitcher;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_StartGame;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Settings;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Credits;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Quit;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> TextId;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtStatus;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IDText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UUNUI_SettingsContentWidget> SettingsContentWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNUI_CreditWidget> CreditWidget;

	// ── 애니메이션 바인딩 (WBP 애니 이름과 반드시 일치) ──
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_IntroFade;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_TitleIn;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_ContinueBlink;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_MenuIn;

private:
	void OnIntroFinished();
	void ApplyRequestedFocus(EMenuFocusTarget FocusTarget);
	void FocusMainMenuButton();
	void SetStatus(const FString& Msg);
	void ApplyInputLabelFont(UTextBlock* TargetText) const;
	void HandleSessionStateChanged(int32 NewState);

	UFUNCTION()
	void OnStartGameClicked();

	UFUNCTION()
	void OnSettingsClicked();

	UFUNCTION()
	void OnSettingsContentClosed();

	UFUNCTION()
	void OnCreditsClicked();

	UFUNCTION()
	void OnCreditBackClicked();

	UFUNCTION()
	void OnQuitClicked();

	void HandleReturnToMainMenuRequested();

	FTimerHandle IntroTimerHandle;
};
