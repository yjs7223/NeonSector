// Fill out your copyright notice in the Description page of Project Settings.

#include "NUI_HPWidget.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Animation/WidgetAnimation.h"

void UNUI_HPWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (GhostBar)
	{
		// ★ 노란색 제거 → 원본 이미지 색 그대로 + 투명도만 낮춤
		// White(1,1,1) = 이미지 원본 색 유지, Alpha = GhostOpacity
		GhostBar->SetFillColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, GhostOpacity));
		GhostBar->SetPercent(1.f);
	}

}

void UNUI_HPWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!GhostBar) return;

	if (GhostPercent > CachedRealPercent)
	{
		if (GhostDelayTimer > 0.f)
		{
			// 딜레이 소진 중
			GhostDelayTimer -= InDeltaTime;
		}
		else
		{
			// 딜레이 끝 → 서서히 줄임
			GhostPercent = FMath::Max(
				CachedRealPercent,
				GhostPercent - GhostDecaySpeed * InDeltaTime
			);
			GhostBar->SetPercent(GhostPercent);
		}
	}
}

void UNUI_HPWidget::SetHPPercent(float CurrentHP, float MaxHP)
{
	const float PrevHP = Chr_HP;
	Chr_HP = CurrentHP;
	Chr_HPMax = MaxHP;

	const float ClampedHP = FMath::Clamp(CurrentHP, 0.f, MaxHP);

	// ★ Percent 캐싱 — Tick 에서 재계산 없이 이 값 그대로 사용
	CachedRealPercent = (MaxHP > 0.f) ? ClampedHP / MaxHP : 0.f;

	// 실제 HP 바 즉시 반영
	if (HPBar)
	{
		HPBar->SetPercent(CachedRealPercent);
	}

	if (CurrentHP < PrevHP)
	{
		// HP 감소 → 딜레이 리셋
		GhostDelayTimer = GhostDelay;

		// 플래시 애니메이션 재생
		if (FlashAnim)
		{
			StopAnimation(FlashAnim);
			PlayAnimation(FlashAnim);
		}
	}
	else if (CurrentHP > PrevHP)
	{
		// 회복 → 고스트 즉시 따라올림
		GhostPercent = CachedRealPercent;
		if (GhostBar) GhostBar->SetPercent(GhostPercent);
	}

	// 텍스트 업데이트
	if (HPText)
	{
		HPText->SetText(
			FText::FromString(
				FString::Printf(TEXT("%d / %d"),
					FMath::RoundToInt(ClampedHP),
					FMath::RoundToInt(MaxHP))
			)
		);
	}
}