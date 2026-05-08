// Fill out your copyright notice in the Description page of Project Settings.


#include "NUI_ShieldWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UNUI_ShieldWidget::SetShield(float Current, float Max)
{
	if (ShieldBar)
	{
		const float Percent = (Max > 0.f) ? Current / Max : 0.f;
		ShieldBar->SetPercent(Percent);
	}

	if (ShieldText)
	{
		const int32 CurInt = FMath::RoundToInt(Current);
		const int32 MaxInt = FMath::RoundToInt(Max);

		ShieldText->SetText(
			FText::FromString(
				FString::Printf(TEXT("%d / %d"), CurInt, MaxInt)
			)
		);
	}
}
