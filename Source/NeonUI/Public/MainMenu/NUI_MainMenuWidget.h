// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_MainMenuWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UNUI_MenuFlowWidget;
//class UNGameInstance_Neon;
/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_MainMenuWidget : public UUserWidget
{
	GENERATED_BODY()
	

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;

    UPROPERTY(EditDefaultsOnly, Category = "Menu")
    TSubclassOf<UNUI_MenuFlowWidget> MenuFlowWidgetClass;

    UPROPERTY(meta = (BindWidgetOptional)) 
    TObjectPtr<UButton> BtnHostOnline;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BtnHostLan;

    UPROPERTY(meta = (BindWidgetOptional)) 
    TObjectPtr<UButton> BtnJoin;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BtnJoinLan;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Btn_Back;

    UPROPERTY(meta = (BindWidgetOptional)) 
    TObjectPtr<UEditableTextBox> TxtIP;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UEditableTextBox> TextId;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> IPText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> IDText;

    UPROPERTY(meta = (BindWidgetOptional)) 
    TObjectPtr<UTextBlock> TxtStatus;

    UFUNCTION(BlueprintCallable) 
    void OnHostOnlineClicked();

    UFUNCTION(BlueprintCallable)
    void OnHostLanClicked();

    UFUNCTION(BlueprintCallable)
    void OnJoinClicked();

    UFUNCTION(BlueprintCallable)
    void OnJoinLanClicked();

    UFUNCTION(BlueprintCallable)
    void OnBackClicked();

    void HandleSessionStateChanged(int32 NewState);

private:
    void SetStatus(const FString& Msg);
    void ApplyInputLabelFont(UTextBlock* TargetText) const;

};
