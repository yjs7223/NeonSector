// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_StaminaWidget.generated.h"

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_StaminaWidget : public UUserWidget
{
	GENERATED_BODY()


protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UProgressBar* StaminaBar;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* StaminaText;

public:
	UFUNCTION(BlueprintCallable)
	void SetStamina(float Current, float Max);

	
};
