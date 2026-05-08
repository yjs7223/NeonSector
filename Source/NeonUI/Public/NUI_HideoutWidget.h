// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NeonCoreTypes.h"
#include "NUI_HideoutWidget.generated.h"

class UEditableTextBox;
class UButton;
class UTextBlock;
class UNHideoutLocalPlayerSubsystem;
/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_HideoutWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION()
	void UpdateReadyText(const TArray<FPlayerProfileData>& p_RaedyArray);


	UFUNCTION()
	void OnClicked_Ready();

	UFUNCTION()
	void OnClicked_Start();

	UFUNCTION()
	bool InitHideoutWidget();

	void HandleMenuRootOpened(int32 TabIndex);
	void HandleMenuRootClosed();
	void HandleInviteStatusChanged(const FString& InMessage);


private:
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Button_Ready;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Button_Invite;

    UPROPERTY(meta = (BindWidgetOptional))
    UButton* Button_StartRaid;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Host_ReadyText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Client_ReadyText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Invite_StatusText;

	TArray<UTextBlock*> ReadyTextArray;

	bool bIsLocalReady = false;
	bool bCanSendInvite = false;

	bool bCompleteInit = false;
	bool bMenuRootInputSuppressed = false;
	bool bCachedInteractiveEnabled = true;
	float CachedInteractiveOpacity = 1.f;
	ESlateVisibility CachedInteractiveVisibility = ESlateVisibility::SelfHitTestInvisible;

	void UpdateInviteWidgetState();
	void SetInviteStatus(const FString& InMessage);
};
