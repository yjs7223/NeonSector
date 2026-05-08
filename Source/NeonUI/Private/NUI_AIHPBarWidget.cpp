#include "NUI_AIHPBarWidget.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "Animation/WidgetAnimation.h"

void UNUI_AIHPBarWidget::NativeConstruct()
{
    Super::NativeConstruct();
    // HUD에서 생성·바인딩하므로 여기서는 초기 숨김만
    SetVisibility(ESlateVisibility::Hidden);
    if (SlashLine) SlashLine->SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_AIHPBarWidget::OnHPChanged(float CurrentHP, float MaxHP)
{
    if (MaxHP <= 0.f) return;
    CachedMaxHP = MaxHP;
    const float PreviousHPRatio = TargetHPRatio;
    TargetHPRatio = FMath::Clamp(CurrentHP / MaxHP, 0.f, 1.f);
    if (HPBar) HPBar->SetPercent(TargetHPRatio);

    if (TargetHPRatio < PreviousHPRatio)
    {
        SlashHPRatio = PreviousHPRatio;
        SlashTimer = 0.f;
        bSlashActive = true;
        bNeedsTick = true;

        if (SlashLine)
        {
            SlashLine->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
    }

    // HP 변경 시 표시
    SetVisibility(ESlateVisibility::HitTestInvisible);

    // 2초 후 숨기기
    GetWorld()->GetTimerManager().ClearTimer(HideTimer);
    GetWorld()->GetTimerManager().SetTimer(HideTimer, [this]()
        {
            SetVisibility(ESlateVisibility::Hidden);
        }, HideDuration, false);
}

void UNUI_AIHPBarWidget::OnDamaged(float DamageAmount, FVector WorldLocation, bool bCritical)
{
    if (FlashAnim)
    {
        StopAnimation(FlashAnim);
        PlayAnimation(FlashAnim);
    }
}

void UNUI_AIHPBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 고스트바
    if (GhostBar && GhostHPRatio > TargetHPRatio)
    {
        GhostHPRatio = FMath::FInterpTo(GhostHPRatio, TargetHPRatio, InDeltaTime, GhostDecaySpeed);
        GhostBar->SetPercent(GhostHPRatio);
    }

    // 슬래시
    if (bNeedsTick && bSlashActive && SlashLine)
    {
        if (BarWidth <= 0.f && HPBar)
            BarWidth = HPBar->GetCachedGeometry().GetLocalSize().X;
        if (BarWidth <= 0.f) return;

        SlashTimer += InDeltaTime;
        const float T = FMath::Clamp(SlashTimer / SlashDuration, 0.f, 1.f);
        const float ScaleY = FMath::Sin(T * PI) * SlashMaxScale;
        const float PosX = BarWidth * SlashHPRatio - 1.f;

        FWidgetTransform Tr;
        Tr.Translation = FVector2D(PosX, 0.f);
        Tr.Scale = FVector2D(1.f, FMath::Max(ScaleY, 0.f));
        SlashLine->SetRenderTransform(Tr);

        if (T >= 1.f)
        {
            bSlashActive = false;
            bNeedsTick = false;
            SlashLine->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}
