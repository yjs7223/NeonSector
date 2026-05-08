// Fill out your copyright notice in the Description page of Project Settings.


#include "NUI_StaminaWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UNUI_StaminaWidget::NativeConstruct()
{
	Super::NativeConstruct();


}





void UNUI_StaminaWidget::SetStamina(float Current, float Max)
{
    if (StaminaBar)
    {
        float Percent = (Max > 0.f) ? Current / Max : 0.f;
        StaminaBar->SetPercent(Percent);
    }

    if (StaminaText)
    {
        const int32 CurInt = FMath::RoundToInt(Current);
        const int32 MaxInt = FMath::RoundToInt(Max);

        StaminaText->SetText(
            FText::FromString(
                FString::Printf(TEXT("%d / %d"), CurInt, MaxInt)
            )
        );
    }
}
