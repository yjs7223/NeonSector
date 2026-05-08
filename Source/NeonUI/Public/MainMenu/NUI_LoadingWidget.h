// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "System/NLoadingScreenWidgetBase.h"
#include "NUI_LoadingWidget.generated.h"

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_LoadingWidget : public UNLoadingScreenWidgetBase
{
	GENERATED_BODY()

public:
	virtual void OpenWidget(ENLoadingScreenType InLoadingType) override;

	virtual void CloseWidget() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// UMG에서 이름 맞춰서 배치
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Background;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Spinner;

	// 블루프린트 Details에서 텍스처 할당
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TObjectPtr<UTexture2D> Tex_MenuToHideout;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TObjectPtr<UTexture2D> Tex_HideoutToRaid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TObjectPtr<UTexture2D> Tex_HideoutToRaid_Alt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TObjectPtr<UTexture2D> Tex_RaidToHideout;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TObjectPtr<UTexture2D> Tex_Default;

	UPROPERTY(EditDefaultsOnly, Category = "Loading")
	float SpinSpeed = 180.f;

private:
	void ApplyLoadingScreenType(ENLoadingScreenType InLoadingType);
	UTexture2D* ResolveBackgroundTexture(ENLoadingScreenType InLoadingType) const;

	float CurrentAngle = 0.f;
	
};
