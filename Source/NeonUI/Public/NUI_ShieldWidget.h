// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_ShieldWidget.generated.h"


class UProgressBar;
class UTextBlock;
/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_ShieldWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 쉴드 바 + 텍스트 업데이트 (NUI_StaminaWidget과 동일한 구조)
	UFUNCTION(BlueprintCallable)
	void SetShield(float Current, float Max);

protected:
	// 블루프린트에서 BindWidget으로 연결할 위젯들
	// 블루프린트에서 이름 동일하게 맞춰야 함
	UPROPERTY(meta = (BindWidgetOptional))
	UProgressBar* ShieldBar;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ShieldText;
};
