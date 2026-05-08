// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_CursorDistanceWidget.generated.h"

/**
 * 
 */
class UTextBlock;
class UImage;
class UTexture2D;

UCLASS()
class NEONUI_API UNUI_CursorDistanceWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void UpdateDistance_UIOnly();

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_Distance;

	void SetDistance(float InDistance);
	void SetDistanceVisualState(bool bOutOfRange);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance")
	float MaxRange = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance")
	FLinearColor ColorInRange = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance")
	FLinearColor ColorOutOfRange = FLinearColor(1.f, 0.5f, 0.f, 1.f);

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Img_Distance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance|Image")
	TObjectPtr<UTexture2D> ImageInRange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance|Image")
	TObjectPtr<UTexture2D> ImageOutOfRange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance|Image")
	FVector2D ImageSize = FVector2D(32.f, 32.f);

	bool bCachedOutOfRange = false;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Distance")
	void SetMaxRange(float NewRangeCm) { MaxRange = NewRangeCm; }

};
