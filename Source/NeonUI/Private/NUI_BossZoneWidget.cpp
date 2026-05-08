#include "NUI_BossZoneWidget.h"

#include "NExtractZone.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"

namespace BossZoneWidgetColors
{
    const FLinearColor BossTitle = FLinearColor(FColor::FromHex(TEXT("#FF1A6B")));
    const FLinearColor BossSub = FLinearColor(FColor::FromHex(TEXT("#B44FFF")));
    const FLinearColor BossLabel = FLinearColor(FColor::FromHex(TEXT("#3A2060")));
    const FLinearColor BossLocked = FLinearColor(FColor::FromHex(TEXT("#2A1A3A")));
    const FLinearColor ExtractTitle = FLinearColor(FColor::FromHex(TEXT("#00FFC8")));
    const FLinearColor ExtractSub = FLinearColor(FColor::FromHex(TEXT("#00B890")));
    const FLinearColor ExtractLabel = FLinearColor(FColor::FromHex(TEXT("#0A3A2A")));
}

void UNUI_BossZoneWidget::NativeConstruct()
{
    Super::NativeConstruct();

    SetVisibility(ESlateVisibility::HitTestInvisible);
    SetRenderOpacity(0.f);

    if (Text_ZoneName)
    {
        Text_ZoneName->SetText(ZoneName);
    }

    if (ProgressBar_CountDown)
    {
        ProgressBar_CountDown->SetPercent(0.f);
    }
}

void UNUI_BossZoneWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (bIsCounting && TotalHoldTime > 0.f)
    {
        RemainingTime = FMath::Max(0.f, RemainingTime - InDeltaTime);
        UpdateCountdownVisuals();

        if (RemainingTime <= 0.f)
        {
            bIsCounting = false;
            bBlinkPrimaryImage = false;
            UpdatePrimaryImageBlink();
        }
    }

    if (bBlinkPrimaryImage)
    {
        BlinkElapsed += InDeltaTime;
        UpdatePrimaryImageBlink();
    }
}

void UNUI_BossZoneWidget::NativeDestruct()
{
    for (ANExtractZone* Zone : BoundExtractZones)
    {
        if (Zone)
        {
            Zone->OnExtractStateChanged.RemoveDynamic(this, &UNUI_BossZoneWidget::OnExtractStateChanged);
        }
    }

    BoundExtractZones.Empty();
    Super::NativeDestruct();
}

void UNUI_BossZoneWidget::BindToExtractZone(ANExtractZone* InZone)
{
    if (!InZone || BoundExtractZones.Contains(InZone))
    {
        return;
    }

    BoundExtractZones.Add(InZone);
    InZone->OnExtractStateChanged.AddDynamic(this, &UNUI_BossZoneWidget::OnExtractStateChanged);
}

void UNUI_BossZoneWidget::OnBossZoneStateChanged(float HoldTime, int32 PlayerCount, EBossZoneType ZoneType)
{

    const EBossZoneDisplayMode PreviousMode = CurrentMode;
    CachedPlayerCount = PlayerCount;
    CurrentMode = (ZoneType == EBossZoneType::Exit)
        ? EBossZoneDisplayMode::Extract
        : EBossZoneDisplayMode::BossEnter;
    CachedRequiredCount = PlayerCount;
    const float DefaultTime = CurrentMode == EBossZoneDisplayMode::Extract ? DefaultExtractTime : DefaultBossEnterTime;
    if (PreviousMode != CurrentMode || TotalHoldTime <= 0.f)
    {
        TotalHoldTime = DefaultTime;
    }

    if (HoldTime <= -2.f || HoldTime == -3.f)
    {
        bIsCounting = false;
        bBlinkPrimaryImage = false;
        RemainingTime = 0.f;
        UpdatePrimaryImageBlink();
        SetRenderOpacity(0.f);
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    SetVisibility(ESlateVisibility::HitTestInvisible);
    SetRenderOpacity(1.f);
    ApplyModeImages();
    UpdatePlayerCount(PlayerCount);

    if (HoldTime > 0.f)
    {
        TotalHoldTime = HoldTime;
        RemainingTime = HoldTime;
        bIsCounting = true;
        bBlinkPrimaryImage = false;
        BlinkElapsed = 0.f;
        if (CurrentMode == EBossZoneDisplayMode::Extract)
        {
            ApplyExtractState(true);
        }
        else
        {
            ApplyBossCountingState();
        }
        return;
    }

    bIsCounting = false;
    RemainingTime = TotalHoldTime > 0.f ? TotalHoldTime : DefaultTime;
    BlinkElapsed = 0.f;

    if (CurrentMode == EBossZoneDisplayMode::Extract)
    {
        ApplyExtractState(false);
    }
    else
    {
        bBlinkPrimaryImage = true;
        ApplyBossLockedState();
    }
}

void UNUI_BossZoneWidget::OnExtractStateChanged(float HoldTime, int32 PlayerCount, int32 RequiredCount)
{
    const EBossZoneDisplayMode PreviousMode = CurrentMode;
    CachedPlayerCount = PlayerCount;
    CachedRequiredCount = RequiredCount;
    CurrentMode = EBossZoneDisplayMode::Extract;
    if (PreviousMode != EBossZoneDisplayMode::Extract || TotalHoldTime <= 0.f)
    {
        TotalHoldTime = DefaultExtractTime;
    }

    if (HoldTime <= -2.f)
    {
        bIsCounting = false;
        bBlinkPrimaryImage = false;
        RemainingTime = 0.f;
        UpdatePrimaryImageBlink();
        SetRenderOpacity(0.f);
        return;
    }

    SetRenderOpacity(1.f);
    ApplyModeImages();
    UpdatePlayerCount(PlayerCount);

    if (HoldTime > 0.f)
    {
        TotalHoldTime = HoldTime;
        RemainingTime = HoldTime;
        bIsCounting = true;
        ApplyExtractState(true);
        return;
    }

    bIsCounting = false;
    RemainingTime = TotalHoldTime > 0.f ? TotalHoldTime : DefaultExtractTime;
    ApplyExtractState(false);
}

void UNUI_BossZoneWidget::SetStatusMessage(const FString& Message)
{
    if (Text_StatusMessage)
    {
        Text_StatusMessage->SetText(FText::FromString(Message));
    }
}

void UNUI_BossZoneWidget::ApplyBossLockedState()
{
    SetTextSafe(Txt_PrimaryHeadline, TEXT("BOSS ZONE DETECTED"));
    SetTextSafe(Txt_SecondaryMessage, TEXT("Need More Person"));
    SetTextSafe(Txt_CountdownLabel, TEXT("ENTRY IN"));
    SetTextSafe(Txt_StateLabel, TEXT("✕ LOCKED"));

    SetTextColorSafe(Txt_PrimaryHeadline, BossZoneWidgetColors::BossTitle);
    SetTextColorSafe(Txt_SecondaryMessage, BossZoneWidgetColors::BossSub);
    SetTextColorSafe(Txt_CountdownLabel, BossZoneWidgetColors::BossLabel);
    SetTextColorSafe(Txt_CountdownTime, BossZoneWidgetColors::BossLocked);
    SetTextColorSafe(Txt_StateLabel, BossZoneWidgetColors::BossLocked);

    UpdateCountdownVisuals();
    UpdatePrimaryImageBlink();
}

void UNUI_BossZoneWidget::ApplyBossCountingState()
{
    SetTextSafe(Txt_PrimaryHeadline, TEXT("BOSS ZONE DETECTED"));
    SetTextSafe(Txt_SecondaryMessage, TEXT("BOSS COMBAT ENCOUNTER IMMINENT - STAND BY"));
    SetTextSafe(Txt_CountdownLabel, TEXT("ENTRY IN"));
    SetTextSafe(Txt_StateLabel, TEXT("▶ COUNTING"));

    SetTextColorSafe(Txt_PrimaryHeadline, BossZoneWidgetColors::BossTitle);
    SetTextColorSafe(Txt_SecondaryMessage, BossZoneWidgetColors::BossSub);
    SetTextColorSafe(Txt_CountdownLabel, BossZoneWidgetColors::BossLabel);
    SetTextColorSafe(Txt_CountdownTime, BossZoneWidgetColors::BossSub);
    SetTextColorSafe(Txt_StateLabel, BossZoneWidgetColors::BossSub);

    UpdateCountdownVisuals();
    UpdatePrimaryImageBlink();
}

void UNUI_BossZoneWidget::ApplyExtractState(bool bUseCountdown)
{
    bBlinkPrimaryImage = false;
    BlinkElapsed = 0.f;

    SetTextSafe(Txt_PrimaryHeadline, TEXT("TARGET ELIMINATED"));
    SetTextSafe(Txt_SecondaryMessage, TEXT("BOSS NEUTRALIZED - RETURNING TO BASE"));
    SetTextSafe(Txt_CountdownLabel, TEXT("EXTRACT IN"));
    SetTextSafe(Txt_StateLabel, TEXT("▶ EVACUATING"));

    SetTextColorSafe(Txt_PrimaryHeadline, BossZoneWidgetColors::ExtractTitle);
    SetTextColorSafe(Txt_SecondaryMessage, BossZoneWidgetColors::ExtractSub);
    SetTextColorSafe(Txt_CountdownLabel, BossZoneWidgetColors::ExtractLabel);
    SetTextColorSafe(Txt_CountdownTime, BossZoneWidgetColors::ExtractTitle);
    SetTextColorSafe(Txt_StateLabel, BossZoneWidgetColors::ExtractTitle);

    if (!bUseCountdown)
    {
        RemainingTime = TotalHoldTime > 0.f ? TotalHoldTime : DefaultExtractTime;
    }

    UpdateCountdownVisuals();
    UpdatePrimaryImageBlink();
}

void UNUI_BossZoneWidget::UpdateCountdownVisuals()
{
    if (Txt_CountdownTime)
    {
        const FString TimeString = RemainingTime < 10.f
            ? FString::Printf(TEXT("0%.1fs"), RemainingTime)
            : FString::Printf(TEXT("%.1fs"), RemainingTime);
        Txt_CountdownTime->SetText(FText::FromString(TimeString));
    }

    if (ProgressBar_CountDown)
    {
        const float SafeTotalTime = TotalHoldTime > 0.f ? TotalHoldTime : 1.f;
        const float Percent = FMath::Clamp(RemainingTime / SafeTotalTime, 0.f, 1.f);
        ProgressBar_CountDown->SetPercent(Percent);
    }
}

void UNUI_BossZoneWidget::UpdatePrimaryImageBlink()
{
    if (!Img_PrimaryState)
    {
        return;
    }

    if (!bBlinkPrimaryImage)
    {
        Img_PrimaryState->SetRenderOpacity(1.f);
        return;
    }

    const float Alpha = 0.65f + 0.35f * FMath::Sin(BlinkElapsed * PI * 2.f);
    Img_PrimaryState->SetRenderOpacity(FMath::Clamp(Alpha, 0.3f, 1.f));
}

void UNUI_BossZoneWidget::ApplyModeImages()
{
    if (CurrentMode == EBossZoneDisplayMode::BossEnter)
    {
        SetImageTextureSafe(Img_PrimaryState, BossEnterPrimaryImage);
        SetImageTextureSafe(Img_SecondaryState, BossEnterSecondaryImage);
    }
    else if (CurrentMode == EBossZoneDisplayMode::Extract)
    {
        SetImageTextureSafe(Img_PrimaryState, ExtractPrimaryImage);
        SetImageTextureSafe(Img_SecondaryState, ExtractSecondaryImage);
    }
}

void UNUI_BossZoneWidget::UpdatePlayerCount(int32 Current)
{
    if (Text_PlayerCount)
    {
        const FString CountStr = CachedRequiredCount > 0
            ? FString::Printf(TEXT("%d / %d"), Current, CachedRequiredCount)
            : FString::Printf(TEXT("%d"), Current);
        Text_PlayerCount->SetText(FText::FromString(CountStr));
    }
}

void UNUI_BossZoneWidget::SetTextSafe(UTextBlock* TargetText, const FString& InText) const
{
    if (TargetText)
    {
        TargetText->SetText(FText::FromString(InText));
    }
}

void UNUI_BossZoneWidget::SetTextColorSafe(UTextBlock* TargetText, const FLinearColor& InColor) const
{
    if (TargetText)
    {
        TargetText->SetColorAndOpacity(FSlateColor(InColor));
    }
}

void UNUI_BossZoneWidget::SetImageTextureSafe(UImage* TargetImage, UTexture2D* InTexture) const
{
    if (!TargetImage || !InTexture)
    {
        return;
    }

    FSlateBrush Brush = TargetImage->GetBrush();
    Brush.SetResourceObject(InTexture);
    TargetImage->SetBrush(Brush);
}
