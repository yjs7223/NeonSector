// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_InfoWidget.generated.h"

class UWidget;
class UBorder;

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_InfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Info")
	void ToggleControllerText();

	UFUNCTION(BlueprintCallable, Category = "Info")
	void SetControllerTextVisible(bool bVisible);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Text_Controller;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TextBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Border_Background;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	bool bControllerTextVisible = true;
};
