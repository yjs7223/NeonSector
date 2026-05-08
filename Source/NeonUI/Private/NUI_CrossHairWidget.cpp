// Fill out your copyright notice in the Description page of Project Settings.

#include "NUI_CrossHairWidget.h"
#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "TimerManager.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"

static const float DIAG = 0.7071f;

// ─────────────────────────────────────────
//  초기화
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::NativeConstruct()
{
    Super::NativeConstruct();

    NormalPos_Up = FVector2D(0.f, -NormalCircleRadius);
    NormalPos_Down = FVector2D(0.f, NormalCircleRadius);
    NormalPos_Left = FVector2D(-NormalCircleRadius, 0.f);
    NormalPos_Right = FVector2D(NormalCircleRadius, 0.f);

    CurrentSpread = IdleSpread;
    TargetSpread = IdleSpread;
    CurrentColor = IdleColor;
    TargetColor = IdleColor;

    BasePosition = FVector2D::ZeroVector;
    TargetKickOffset = FVector2D::ZeroVector;
    CurrentKickOffset = FVector2D::ZeroVector;

    ApplyColorToImages(CurrentColor);
    ApplySpreadToSlots(CurrentSpread); // ApplyADSRotation(false) 대체
}

// ─────────────────────────────────────────
//  상태 변경
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::SetCrosshairState(ECrosshairState NewState)
{
    if (CurrentState == NewState) return;

    CurrentState = NewState;

    switch (NewState)
    {
    case ECrosshairState::Idle:
        SetTargetSpread(IdleSpread);
        SetTargetColor(IdleColor);
        break;
    case ECrosshairState::Walk:
        SetTargetSpread(WalkSpread);
        SetTargetColor(WalkColor);
        break;
    case ECrosshairState::Sprint:
        SetTargetSpread(SprintSpread);
        SetTargetColor(SprintColor);
        break;
    case ECrosshairState::ADS:
        SetTargetSpread(ADSSpread);
        SetTargetColor(ADSColor);
        CurrentSpread = ADSSpread;
        
        break;
    }

    // ApplyADSRotation 제거
    // 상태 전환 시 현재 Spread로 즉시 반영 (위치 + 각도 동시에)
    ApplySpreadToSlots(CurrentSpread + GunSpreadOffset);

    StartSpreadTimerIfNeeded();
}

// ─────────────────────────────────────────
//  발사 킥
//
//  덕코프 스타일:
//   - 수직(위쪽) 반동 누적, MaxVerticalKick에서 클램프
//   - 수평 랜덤 흔들림 (수직의 HorizontalKickRatio 비율)
//   - ADS 중엔 ADSKickMultiplier 배율 적용
//   - 손을 떼면(TargetKickOffset이 Zero로 수렴) 자동 복귀
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::AddShootKick(float KickAmount)
{
    // 마우스 커서 자체가 반동으로 이동하므로
    // 크로스헤어는 커서만 따라가면 됨 — 별도 킥 오프셋 불필요
}

// ─────────────────────────────────────────
//  기준 위치 설정
//  BasePosition만 갱신 — 실제 슬롯 위치는 ApplyKickToPosition에서만 처리
//  마우스 이동 시 킥 오프셋이 날아가지 않도록 직접 SetPosition 제거
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::SetCrosshairPosition(FVector2D NewPos)
{
    BasePosition = NewPos;
    // 킥 오프셋 없이 커서 위치 그대로 반영
    if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Slot))
        S->SetPosition(BasePosition);
}

// ─────────────────────────────────────────
//  내부 헬퍼
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::SetTargetSpread(float InSpread)
{
    TargetSpread = InSpread;
    StartSpreadTimerIfNeeded();
}

void UNUI_CrossHairWidget::SetTargetColor(FLinearColor InColor)
{
    TargetColor = InColor;
    StartSpreadTimerIfNeeded();
}

// ─────────────────────────────────────────
//  킥 오프셋 → 위젯 슬롯 위치 반영
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::ApplyKickToPosition()
{
    if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Slot))
        S->SetPosition(BasePosition + CurrentKickOffset);
}


void UNUI_CrossHairWidget::ApplySlotTransform(UImage* Img, FVector2D Pos, FVector2D Size)
{
    if (!Img) return;
    if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Img->Slot))
    {
        S->SetPosition(Pos);
        S->SetSize(Size);
    }
}

// ─────────────────────────────────────────
//  Spread 반영
//
//  ※ Spread는 크로스헤어 날개 간격(벌어짐)을 제어함
//     킥 오프셋(위치 이동)과는 별개로 동작
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::ApplySpreadToSlots(float Spread)
{
    if (CurrentState == ECrosshairState::ADS)
    {
        const float D = (NormalCircleRadius * AdsCircleScale + ADSDiagOffset)
            + FMath::Max(0.f, Spread);

        ApplySlotTransform(Img_Up, FVector2D(-D, -D), NormalSize_V);
        ApplySlotTransform(Img_Down, FVector2D(D, D), NormalSize_V);
        ApplySlotTransform(Img_Left, FVector2D(-D, D), NormalSize_H);
        ApplySlotTransform(Img_Right, FVector2D(D, -D), NormalSize_H);

        if (Img_Up)    Img_Up->SetRenderTransformAngle(-45.f);
        if (Img_Down)  Img_Down->SetRenderTransformAngle(-45.f);
        if (Img_Left)  Img_Left->SetRenderTransformAngle(-45.f);
        if (Img_Right) Img_Right->SetRenderTransformAngle(-45.f);
    }
    else
    {
        ApplySlotTransform(Img_Up,
            NormalPos_Up + FVector2D(0.f, -Spread), NormalSize_V);
        ApplySlotTransform(Img_Down,
            NormalPos_Down + FVector2D(0.f, Spread), NormalSize_V);
        ApplySlotTransform(Img_Left,
            NormalPos_Left + FVector2D(-Spread, 0.f), NormalSize_H);
        ApplySlotTransform(Img_Right,
            NormalPos_Right + FVector2D(Spread, 0.f), NormalSize_H);

        if (Img_Up)    Img_Up->SetRenderTransformAngle(0.f);
        if (Img_Down)  Img_Down->SetRenderTransformAngle(0.f);
        if (Img_Left)  Img_Left->SetRenderTransformAngle(0.f);
        if (Img_Right) Img_Right->SetRenderTransformAngle(0.f);
    }
}

// ─────────────────────────────────────────
//  색상 반영
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::ApplyColorToImages(FLinearColor Color)
{
    if (Img_Up)    Img_Up->SetColorAndOpacity(Color);
    if (Img_Down)  Img_Down->SetColorAndOpacity(Color);
    if (Img_Left)  Img_Left->SetColorAndOpacity(Color);
    if (Img_Right) Img_Right->SetColorAndOpacity(Color);
}

// ─────────────────────────────────────────
//  타이머
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::StartSpreadTimerIfNeeded()
{
    if (!GetWorld()) return;
    if (GetWorld()->GetTimerManager().IsTimerActive(SpreadTimerHandle)) return;
    GetWorld()->GetTimerManager().SetTimer(
        SpreadTimerHandle, this,
        &UNUI_CrossHairWidget::UpdateSpreadTimer,
        UpdateInterval, true);
}

void UNUI_CrossHairWidget::StopSpreadTimer()
{
    if (!GetWorld()) return;
    GetWorld()->GetTimerManager().ClearTimer(SpreadTimerHandle);
}

void UNUI_CrossHairWidget::UpdateSpreadTimer()
{
    if (!GetWorld()) { StopSpreadTimer(); return; }

    const float Dt = UpdateInterval;
    bool bSpreadDone = false;
    bool bColorDone = false;
    bool bKickDone = false;

    // ── Spread 보간 ──
    CurrentSpread = FMath::FInterpTo(CurrentSpread, TargetSpread, Dt, InterpSpeed);
    ApplySpreadToSlots(CurrentSpread + GunSpreadOffset);
    if (FMath::Abs(CurrentSpread - TargetSpread) <= StopTolerance)
    {
        CurrentSpread = TargetSpread;
        ApplySpreadToSlots(CurrentSpread + GunSpreadOffset);
        bSpreadDone = true;
    }

    // ── 색상 보간 ──
    CurrentColor = FMath::CInterpTo(CurrentColor, TargetColor, Dt, ColorInterpSpeed);
    ApplyColorToImages(CurrentColor);
    if (CurrentColor.Equals(TargetColor, 0.01f))
    {
        CurrentColor = TargetColor;
        ApplyColorToImages(CurrentColor);
        bColorDone = true;
    }

    // ── 반동 킥 보간 ──
    // 발사 중엔 TargetKickOffset 복귀 차단 — 킥이 누적만 됨
    // 발사 종료 후에만 Zero로 복귀
    CurrentKickOffset = FMath::Vector2DInterpTo(
        CurrentKickOffset, TargetKickOffset, Dt, KickRecoverySpeed * 1.5f);

    if (!bIsFiring)
    {
        TargetKickOffset = FMath::Vector2DInterpTo(
            TargetKickOffset, FVector2D::ZeroVector, Dt, KickRecoverySpeed * 0.3f);
    }

    ApplyKickToPosition();

    // 허용 오차를 0.5f로 타이트하게 잡아서 확실히 복귀 후 완료 처리
    const float KickTolerance = 0.5f;
    if (FMath::Abs(CurrentKickOffset.X) <= KickTolerance &&
        FMath::Abs(CurrentKickOffset.Y) <= KickTolerance &&
        FMath::Abs(TargetKickOffset.X) <= KickTolerance &&
        FMath::Abs(TargetKickOffset.Y) <= KickTolerance)
    {
        CurrentKickOffset = FVector2D::ZeroVector;
        TargetKickOffset = FVector2D::ZeroVector;
        ApplyKickToPosition();
        bKickDone = true;
    }

    if (bSpreadDone && bColorDone && bKickDone)
        StopSpreadTimer();
}

// ─────────────────────────────────────────
//  재장전 링 — progress 수신
// ─────────────────────────────────────────
void UNUI_CrossHairWidget::SetReloadProgress(float Progress)
{
    CurrentReloadProgress = FMath::Clamp(Progress, 0.f, 1.f);

    if (Progress >= 1.f)
    {
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().ClearTimer(ReloadHideTimerHandle);
            GetWorld()->GetTimerManager().SetTimer(
                ReloadHideTimerHandle,
                FTimerDelegate::CreateLambda([this]()
                    {
                        CurrentReloadProgress = -1.f;
                    }),
                0.3f, false);
        }
    }
}

// ─────────────────────────────────────────
//  재장전 링 — NativePaint 드로우
// ─────────────────────────────────────────
int32 UNUI_CrossHairWidget::NativePaint(
    const FPaintArgs& Args,
    const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect,
    FSlateWindowElementList& OutDrawElements,
    int32 LayerId,
    const FWidgetStyle& InWidgetStyle,
    bool bParentEnabled) const
{
    int32 Layer = Super::NativePaint(
        Args, AllottedGeometry, MyCullingRect,
        OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

    if (CurrentReloadProgress < 0.f)
        return Layer;

    const FVector2D WidgetSize = AllottedGeometry.GetLocalSize();
    const FVector2D Center = WidgetSize * 0.5f;
    const float     R = ReloadRingRadius;
    const float     Thick = ReloadRingThickness;
    const int32     Segs = FMath::Max(8, ReloadRingSegments);

    // ── 1. 배경 트랙 ──
    {
        TArray<FVector2D> TrackPoints;
        TrackPoints.Reserve(Segs + 1);
        for (int32 i = 0; i <= Segs; i++)
        {
            const float Angle = (static_cast<float>(i) / static_cast<float>(Segs))
                * 2.f * PI - PI * 0.5f;
            TrackPoints.Add(Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * R);
        }
        FSlateDrawElement::MakeLines(OutDrawElements, Layer + 1,
            AllottedGeometry.ToPaintGeometry(), TrackPoints,
            ESlateDrawEffect::None, ReloadRingTrackColor, true, Thick);
    }

    // ── 2. 진행 호 ──
    if (CurrentReloadProgress > 0.f)
    {
        const FLinearColor ArcColor = (CurrentReloadProgress >= 1.f)
            ? ReloadRingCompleteColor : ReloadRingColor;

        const int32 ArcSegs = FMath::Max(1,
            FMath::CeilToInt(static_cast<float>(Segs) * CurrentReloadProgress));

        TArray<FVector2D> ArcPoints;
        ArcPoints.Reserve(ArcSegs + 1);
        for (int32 i = 0; i <= ArcSegs; i++)
        {
            const float T = FMath::Min(
                static_cast<float>(i) / static_cast<float>(Segs),
                CurrentReloadProgress);
            const float Angle = T * 2.f * PI - PI * 0.5f;
            ArcPoints.Add(Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * R);
        }
        FSlateDrawElement::MakeLines(OutDrawElements, Layer + 2,
            AllottedGeometry.ToPaintGeometry(), ArcPoints,
            ESlateDrawEffect::None, ArcColor, true, Thick);

        // ── 3. 헤드 포인트 ──
        if (CurrentReloadProgress < 1.f && ArcPoints.Num() > 0)
        {
            const FVector2D HeadPos = ArcPoints.Last();
            const float     HeadR = Thick * 1.4f;

            TArray<FVector2D> HeadPoints;
            HeadPoints.Reserve(9);
            for (int32 k = 0; k <= 8; k++)
            {
                const float A = static_cast<float>(k) / 8.f * 2.f * PI;
                HeadPoints.Add(HeadPos + FVector2D(FMath::Cos(A), FMath::Sin(A)) * HeadR);
            }
            FSlateDrawElement::MakeLines(OutDrawElements, Layer + 3,
                AllottedGeometry.ToPaintGeometry(), HeadPoints,
                ESlateDrawEffect::None,
                FLinearColor::White.CopyWithNewOpacity(0.9f), true, Thick * 0.6f);
        }
    }

    return Layer + 3;
}

void UNUI_CrossHairWidget::SetGunSpread(float SpreadPixels)
{
    GunSpreadOffset = SpreadPixels;
   
    StartSpreadTimerIfNeeded();
}

void UNUI_CrossHairWidget::SetIsFiring(bool bFiring)
{
    bIsFiring = bFiring;
    StartSpreadTimerIfNeeded();
}