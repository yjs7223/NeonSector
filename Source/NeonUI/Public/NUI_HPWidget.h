// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_HPWidget.generated.h"

UCLASS()
class NEONUI_API UNUI_HPWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 실제 HP 바
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UProgressBar* HPBar;

	// 고스트 바 (HPBar 와 같은 이미지 사용, 투명도만 낮춤)
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UProgressBar* GhostBar;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* HPText;

	// ★ 플래시 애니메이션 (UMG 타임라인 이름 "FlashAnim" 과 일치)
	UPROPERTY(meta = (BindWidgetAnim), Transient)
	class UWidgetAnimation* FlashAnim;

	// 피격 후 고스트 바가 줄어들기 시작까지 대기 시간 (초)
	UPROPERTY(EditAnywhere, Category = "GhostBar")
	float GhostDelay = 0.8f;

	// 고스트 바 줄어드는 속도 (0.5 = 1초에 50% 감소)
	UPROPERTY(EditAnywhere, Category = "GhostBar")
	float GhostDecaySpeed = 0.5f;

	// ★ 고스트 바 투명도 (0~1, 기본 0.4)
	UPROPERTY(EditAnywhere, Category = "GhostBar", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GhostOpacity = 0.4f;

	// ★ 캐싱된 RealPercent — Tick 에서 매 프레임 나눗셈 방지
	float CachedRealPercent = 1.f;

	float GhostPercent = 1.f;
	float GhostDelayTimer = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float Chr_HP = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float Chr_HPMax = 0.f;

public:
	UFUNCTION(BlueprintCallable)
	void SetHPPercent(float CurrentHP, float MaxHP);
};