// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_CreditWidget.generated.h"

class UButton;
class UOverlay;
class USizeBox;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNCreditSimpleEvent);

/**
 *
 */
UCLASS()
class NEONUI_API UNUI_CreditWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Credit")
	FNCreditSimpleEvent OnBackClicked;

	UFUNCTION(BlueprintCallable, Category = "Credit|Scroll")
	void StartCreditScroll();

	UFUNCTION(BlueprintCallable, Category = "Credit|Scroll")
	void ResetCreditScroll();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Back2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Credit|Scroll")
	float CreditScrollSpeed = 36.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Credit|Scroll")
	float CreditStartPadding = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Credit|Scroll")
	float CreditEndPadding = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Credit|Scroll")
	bool bAutoStartCreditScroll = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Credit|Scroll")
	bool bLoopCreditScroll = false;

private:
	UFUNCTION()
	void OnBtn_Back2Clicked();

	bool PrepareCreditScroll();
	UTextBlock* FindCreditTextBlock() const;
	void ApplyCreditScrollOffset(float InOffsetY);
	float GetCreditMaskHeight() const;
	float GetCreditContentHeight() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CreditTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> RuntimeCreditMaskBox;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> RuntimeCreditContent;

	bool bCreditScrollPrepared = false;
	bool bCreditScrollActive = false;
	float CreditScrollOffset = 0.0f;
	float CreditScrollEndOffset = 0.0f;
};
