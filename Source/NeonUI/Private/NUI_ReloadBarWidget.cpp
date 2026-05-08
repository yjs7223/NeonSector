#include "NUI_ReloadBarWidget.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UNUI_ReloadBarWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 시 숨김
    SetVisibility(ESlateVisibility::Hidden);
    ResetReloadVisual();
}

void UNUI_ReloadBarWidget::SetReloadProgress(float Progress)
{
    const float Clamped = FMath::Clamp(Progress, 0.f, 1.f);

    if (ReloadProgressBar)
    {
        ReloadProgressBar->SetPercent(Clamped);
    }

    UpdateReloadDotFrame(Clamped);

    if (Clamped > 0.f && Clamped < 1.f)
    {
        if (TxtReloading)
        {
            TxtReloading->SetText(FText::FromString(TEXT("Reloading")));
        }

        // 장전 중 — 표시
        SetVisibility(ESlateVisibility::HitTestInvisible);

        // 혹시 이전 숨김 타이머 있으면 취소
        if (GetWorld())
            GetWorld()->GetTimerManager().ClearTimer(HideTimerHandle);
    }
    else if (Clamped >= 1.f)
    {
        if (TxtReloading)
        {
            TxtReloading->SetText(FText::FromString(TEXT("Complete")));
        }

        // 완료 — 0.3초 후 숨김 (크로스헤어 링과 타이밍 맞춤)
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().ClearTimer(HideTimerHandle);
            GetWorld()->GetTimerManager().SetTimer(
                HideTimerHandle,
                FTimerDelegate::CreateLambda([this]()
                    {
                        SetVisibility(ESlateVisibility::Hidden);
                        ResetReloadVisual();
                    }),
                0.3f, false);
        }
    }
}

void UNUI_ReloadBarWidget::UpdateReloadDotFrame(float Progress)
{
    if (!ReloadDotImage || ReloadDotFrames.Num() <= 0)
    {
        return;
    }

    const int32 MaxFrameIndex = ReloadDotFrames.Num() - 1;
    int32 FrameIndex = 0;

    if (Progress >= 1.f)
    {
        FrameIndex = MaxFrameIndex;
    }
    else if (Progress > 0.f)
    {
        FrameIndex = FMath::CeilToInt(Progress * MaxFrameIndex);
    }

    FrameIndex = FMath::Clamp(FrameIndex, 0, MaxFrameIndex);
    if (UTexture2D* FrameTexture = ReloadDotFrames[FrameIndex].Get())
    {
        ReloadDotImage->SetBrushFromTexture(FrameTexture, true);
    }
}

void UNUI_ReloadBarWidget::ResetReloadVisual()
{
    if (ReloadProgressBar)
    {
        ReloadProgressBar->SetPercent(0.f);
    }

    if (TxtReloading)
    {
        TxtReloading->SetText(FText::FromString(TEXT("Reloading")));
    }

    UpdateReloadDotFrame(0.f);
}
