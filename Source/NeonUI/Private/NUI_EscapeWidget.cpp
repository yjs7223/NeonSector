#include "NUI_EscapeWidget.h"
#include "NExtractZone.h"

#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"

// ── 컬러 상수 ────────────────────────────────────────────────────
const FLinearColor UNUI_EscapeWidget::Color_Amber = FLinearColor(0.960f, 0.651f, 0.137f, 1.0f);
const FLinearColor UNUI_EscapeWidget::Color_AmberLabel = FLinearColor(0.769f, 0.482f, 0.035f, 1.0f);
const FLinearColor UNUI_EscapeWidget::Color_AmberSub = FLinearColor(0.604f, 0.376f, 0.063f, 1.0f);
const FLinearColor UNUI_EscapeWidget::Color_AmberDivider = FLinearColor(0.831f, 0.510f, 0.039f, 0.25f);
const FLinearColor UNUI_EscapeWidget::Color_Red = FLinearColor(0.906f, 0.298f, 0.235f, 1.0f);
const FLinearColor UNUI_EscapeWidget::Color_RedLabel = FLinearColor(0.753f, 0.224f, 0.169f, 1.0f);
const FLinearColor UNUI_EscapeWidget::Color_RedSub = FLinearColor(0.604f, 0.188f, 0.125f, 1.0f);

// ─────────────────────────────────────────────────────────────────
void UNUI_EscapeWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 시 숨김 — HUDWidget에서 BindToExtractZone 호출 후 표시됨
    SetVisibility(ESlateVisibility::Collapsed);
    ApplyNormalState();
}

void UNUI_EscapeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 카운트다운 진행 중일 때 매 틱 타이머 감소
    if (!bCounting) return;

    RemainingTime -= InDeltaTime;
    RemainingTime = FMath::Max(RemainingTime, 0.f);

    UpdateTimerText(RemainingTime);
    UpdatePips(RemainingTime);
}

void UNUI_EscapeWidget::NativeDestruct()
{
    for (ANExtractZone* Zone : BoundZones)
    {
        if (Zone)
            Zone->OnExtractStateChanged.RemoveDynamic(this, &UNUI_EscapeWidget::OnExtractStateChanged);
    }
    BoundZones.Empty();

    Super::NativeDestruct();
}

// ─────────────────────────────────────────────────────────────────
//  바인딩 — NUI_HUDWidget의 NativeTick에서 ExtractZone 찾아서 호출
// ─────────────────────────────────────────────────────────────────
void UNUI_EscapeWidget::BindToExtractZone(ANExtractZone* InZone)
{
    if (!InZone) return;

    // 이미 바인딩된 Zone이면 스킵
    if (BoundZones.Contains(InZone)) return;

    BoundZones.Add(InZone);
    InZone->OnExtractStateChanged.AddDynamic(this, &UNUI_EscapeWidget::OnExtractStateChanged);
}

// ─────────────────────────────────────────────────────────────────
//  델리게이트 콜백 (1개로 통합)
// ─────────────────────────────────────────────────────────────────
void UNUI_EscapeWidget::OnExtractStateChanged(float HoldTime, int32 PlayerCount, int32 InRequiredCount)
{
    RequiredCount = FMath::Max(InRequiredCount, 1);

    // Hide — 아무도 없음, UI 숨김
    if (HoldTime <= -2.f)
    {
        bCounting = false;
        bIsReset = false;
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    // Cancel — 카운트 초기화, UI 유지
    if (HoldTime < 0.f)
    {
        bCounting = false;
        bIsReset = true;
        RemainingTime = TotalTime;

        UpdateDots(PlayerCount);
        UpdatePlayerCountText(PlayerCount);
        ApplyResetState();
        UpdateTimerText(TotalTime);
        UpdatePips(TotalTime);
        return;
    }

    // Show — 1명 이상 진입, UI 표시만 (카운트 아직 시작 안 함)
    if (HoldTime == 0.f)
    {
        bIsReset = false;

        UpdateDots(PlayerCount);
        UpdatePlayerCountText(PlayerCount);
        ApplyNormalState();
        UpdateTimerText(TotalTime > 0.f ? TotalTime : 5.0f);
        UpdatePips(TotalTime > 0.f ? TotalTime : 5.0f); // pip 전부 비움
        SetVisibility(ESlateVisibility::HitTestInvisible);
        return;
    }

    // Start — all players present, begin countdown
    TotalTime = HoldTime;
    RemainingTime = HoldTime;
    bCounting = true;
    bIsReset = false;

    UpdateDots(PlayerCount);
    UpdatePlayerCountText(PlayerCount);
    ApplyNormalState();
    UpdateTimerText(RemainingTime);
    UpdatePips(RemainingTime);
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

// ─────────────────────────────────────────────────────────────────
//  상태 전환 (Normal ↔ Reset)
// ─────────────────────────────────────────────────────────────────
void UNUI_EscapeWidget::ApplyNormalState()
{
    if (Txt_Label)        Txt_Label->SetColorAndOpacity(FSlateColor(Color_AmberLabel));
    if (Txt_Timer)        Txt_Timer->SetColorAndOpacity(FSlateColor(Color_Amber));
    if (Txt_PlayerCount)  Txt_PlayerCount->SetColorAndOpacity(FSlateColor(Color_AmberSub));
    if (Border_Divider)   Border_Divider->SetBrushColor(Color_AmberDivider);
    if (Txt_ResetMsg)     Txt_ResetMsg->SetVisibility(ESlateVisibility::Collapsed);

    if (Img_PanelBG && T_Panel_BG_Normal)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(T_Panel_BG_Normal);
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Img_PanelBG->SetBrush(Brush);
    }

    if (Img_Icon && T_EscapeIcon_Warning)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(T_EscapeIcon_Warning);
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Img_Icon->SetBrush(Brush);
    }
}

void UNUI_EscapeWidget::ApplyResetState()
{
    if (Txt_Label)        Txt_Label->SetColorAndOpacity(FSlateColor(Color_RedLabel));
    if (Txt_Timer)        Txt_Timer->SetColorAndOpacity(FSlateColor(Color_Red));
    if (Txt_PlayerCount)  Txt_PlayerCount->SetColorAndOpacity(FSlateColor(Color_RedSub));
    if (Border_Divider)   Border_Divider->SetBrushColor(
        FLinearColor(Color_RedLabel.R, Color_RedLabel.G, Color_RedLabel.B, 0.3f));
    if (Txt_ResetMsg)     Txt_ResetMsg->SetVisibility(ESlateVisibility::HitTestInvisible);

    if (Img_PanelBG && T_Panel_BG_Reset)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(T_Panel_BG_Reset);
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Img_PanelBG->SetBrush(Brush);
    }

    if (Img_Icon && T_EscapeIcon_Reset)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(T_EscapeIcon_Reset);
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Img_Icon->SetBrush(Brush);
    }
}

// ─────────────────────────────────────────────────────────────────
//  UI 업데이트 내부 함수들
// ─────────────────────────────────────────────────────────────────
void UNUI_EscapeWidget::UpdateTimerText(float InTime)
{
    if (Txt_Timer)
        Txt_Timer->SetText(FText::FromString(FString::Printf(TEXT("%.1fs"), InTime)));
}

void UNUI_EscapeWidget::UpdatePlayerCountText(int32 InCount)
{
    if (!Txt_PlayerCount) return;

    FString Msg = (InCount >= RequiredCount)
        ? TEXT("All players in zone")
        : FString::Printf(TEXT("%d/%d players in zone"), InCount, RequiredCount);

    Txt_PlayerCount->SetText(FText::FromString(Msg));
}

void UNUI_EscapeWidget::UpdatePips(float InTime)
{
    // 경과시간이 클수록 pip 더 많이 채워짐
    const float Elapsed = TotalTime - InTime;
    const int32 Filled = FMath::Clamp(FMath::RoundToInt(Elapsed / TotalTime * 5.f), 0, 5);

    UImage* Pips[5] = { Img_Pip_1, Img_Pip_2, Img_Pip_3, Img_Pip_4, Img_Pip_5 };
    for (int32 i = 0; i < 5; ++i)
    {
        if (Pips[i]) SetPipTexture(Pips[i], i < Filled);
    }
}

void UNUI_EscapeWidget::UpdateDots(int32 InCount)
{
    UImage* Dots[2] = { Img_Dot_1, Img_Dot_2 };
    for (int32 i = 0; i < 2; ++i)
    {
        if (!Dots[i]) continue;

        if (i < RequiredCount)
        {
            Dots[i]->SetVisibility(ESlateVisibility::HitTestInvisible);
            SetDotTexture(Dots[i], i < InCount);
        }
        else
        {
            Dots[i]->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

void UNUI_EscapeWidget::SetDotTexture(UImage* Dot, bool bActive)
{
    UTexture2D* Tex = bActive ? T_PlayerDot_Active : T_PlayerDot_Inactive;
    if (!Tex) return;

    FSlateBrush Brush;
    Brush.SetResourceObject(Tex);
    Brush.DrawAs = ESlateBrushDrawType::Image;
    Brush.ImageSize = FVector2D(14.f, 14.f);
    Dot->SetBrush(Brush);
}

void UNUI_EscapeWidget::SetPipTexture(UImage* Pip, bool bActive)
{
    UTexture2D* Tex = bActive ? T_PipBar_Active : T_PipBar_Inactive;
    if (!Tex) return;

    FSlateBrush Brush;
    Brush.SetResourceObject(Tex);
    Brush.DrawAs = ESlateBrushDrawType::Image;
    Brush.ImageSize = FVector2D(1.f, 6.f); // Fill이라 X는 자동 늘어남
    Pip->SetBrush(Brush);
}