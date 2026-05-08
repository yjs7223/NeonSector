#include "NUI_DamageNumberWidget.h"
#include "Components/TextBlock.h"

void UNUI_DamageNumberWidget::Play(float Damage, FVector2D ScreenPos, FVector2D Velocity, float InFontSize, bool bCritical)
{
    if (TxtDamage)
    {
        TxtDamage->SetText(FText::FromString(FString::Printf(TEXT("%.0f"), Damage)));

        const FLinearColor Col = bCritical
            ? FLinearColor(CritColor[0], CritColor[1], CritColor[2])
            : FLinearColor(NormColor[0], NormColor[1], NormColor[2]);
        TxtDamage->SetColorAndOpacity(FSlateColor(Col));

        TxtDamage->SetShadowOffset(bCritical ? FVector2D(1.5f, 1.5f) : FVector2D(0.f, 0.f));
        TxtDamage->SetShadowColorAndOpacity(bCritical ? FLinearColor(0.f, 0.f, 0.f, 0.6f) : FLinearColor::Transparent);

        FSlateFontInfo FontInfo = TxtDamage->GetFont();
        FontInfo.Size = FMath::RoundToInt(InFontSize);
        TxtDamage->SetFont(FontInfo);
    }

    CurrentPos = ScreenPos;
    Vel = Velocity;
    ElapsedTime = 0.f;
    PunchScale = bCritical ? 2.2f : 1.5f;
    bActive = true;

    SetPositionInViewport(CurrentPos, false);
    SetRenderOpacity(1.f);
}

void UNUI_DamageNumberWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    if (!bActive) return;

    ElapsedTime += InDeltaTime;
    const float T = FMath::Clamp(ElapsedTime / Duration, 0.f, 1.f);
    if (T >= 1.f) { RemoveFromParent(); return; }

    // 포물선: X 선형, Y 중력 가속
    CurrentPos.X += Vel.X * InDeltaTime;
    CurrentPos.Y += Vel.Y * InDeltaTime + GravityY * InDeltaTime * ElapsedTime;
    SetPositionInViewport(CurrentPos, false);

    // 스케일 펀치
    const float Punch = FMath::Clamp(T / PunchEnd, 0.f, 1.f);
    FWidgetTransform Xform;
    Xform.Scale = FVector2D(FMath::Lerp(PunchScale, 1.0f, Punch));
    SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    SetRenderTransform(Xform);

    // 페이드
    if (T > FadeStart)
        SetRenderOpacity(1.f - (T - FadeStart) / (1.f - FadeStart));
}