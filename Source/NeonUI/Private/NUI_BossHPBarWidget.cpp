#include "NUI_BossHPBarWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"

// ── 색상 상수 ──────────────────────────────────────────────
const UNUI_BossHPBarWidget::FPhaseColor UNUI_BossHPBarWidget::ColorP1 = {
    FLinearColor(0.227f, 0.431f, 0.290f),  // Fill   #3A6E4A (녹색)
    FLinearColor(0.5f, 0.8f, 0.6f),        // Ghost  #80CC99 (밝은 녹색) ★
    FLinearColor(0.541f, 0.620f, 0.510f),  // Name   #8A9E82
    FLinearColor(0.290f, 0.416f, 0.329f),  // Sub    #4a6a54
    TEXT("STRUCTURAL INTEGRITY")
};

const UNUI_BossHPBarWidget::FPhaseColor UNUI_BossHPBarWidget::ColorP2 = {
    FLinearColor(1.0f, 0.0f, 0.0f),        // Fill   #FF0000 (순 빨간색)
    FLinearColor(1.0f, 0.4f, 0.4f),        // Ghost  #FF6666 (밝은 빨간색) ★
    FLinearColor(0.784f, 0.478f, 0.353f),  // Name   #C87A5A
    FLinearColor(0.478f, 0.290f, 0.227f),  // Sub    #7A4A3A
    TEXT("CORE TEMPERATURE")
};

const UNUI_BossHPBarWidget::FPhaseColor UNUI_BossHPBarWidget::ColorTrans = {
    FLinearColor(0.784f, 0.627f, 0.125f),  // Fill   #C8A020 (황색)
    FLinearColor(0.541f, 0.439f, 0.063f),  // Ghost  #8A7010
    FLinearColor(0.910f, 0.753f, 0.251f),  // Name   #E8C040
    FLinearColor(0.659f, 0.502f, 0.188f),  // Sub    #A88030
    TEXT("REINITIALIZATION...")
};

// ──────────────────────────────────────────────────────────
void UNUI_BossHPBarWidget::NativeConstruct()
{
    Super::NativeConstruct();

    Phase = 1;
    CurHP = MaxHP;
    GhostHP = MaxHP;
    bTransitioning = false;

    // ★ Phase 1 시작: MaxHP 범위 설정 (6000→4000 = 2000)
    PhaseMaxHP = 2000.f;

    ApplyColor(ColorP1);
    HidePhaseMsg();
    SetVisibility(ESlateVisibility::Collapsed); // ShowHPBar() 전까지 숨김
}

void UNUI_BossHPBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // ── 전환 중 HP 충전 + 색 변화 ───────────────────────────────
    if (bTransitioning)
    {
        TransFill = FMath::Min(TransFill + TransFillRate * InDeltaTime, 100.f);
        const float Pct = TransFill / 100.f;

        if (PB_HP)    PB_HP->SetPercent(Pct);
        if (PB_Ghost) PB_Ghost->SetPercent(Pct);
        if (Txt_Percent)
            Txt_Percent->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(TransFill))));

        // ★ 프로그레스 진행에 따라 색 서서히 변화 (녹색 → 황색 → 빨간색)
        UpdateTransitionColors(Pct);

        if (TransFill >= 100.f)
        {
            // 충전 완료 → 2페이즈 전환
            ShowPhaseMsg(TEXT("PHASE 2 ACTIVATED — CORE OVERRIDE ENGAGED"),
                FLinearColor(0.910f, 0.753f, 0.251f)); // 앰버

            // 1.2초 후 2페이즈 색 적용 + 문구 숨김
            FTimerHandle T;
            GetWorld()->GetTimerManager().SetTimer(T, [this]()
                {
                    Phase = 2;
                    CurHP = MaxHP;
                    GhostHP = MaxHP;

                    // ★ Phase 2 시작: MaxHP 범위 설정 (4000→0 = 4000)
                    PhaseMaxHP = 4000.f;

                    ApplyColor(ColorP2);

                    FTimerHandle T2;
                    GetWorld()->GetTimerManager().SetTimer(T2, [this]() { HidePhaseMsg(); }, 1.8f, false);

                    bTransitioning = false;
                }, 1.2f, false);
        }
        return;
    }

    // ── 고스트바 디케이 ───────────────────────────────────
    if (bGhostDecaying)
    {
        GhostDecayDelay -= InDeltaTime;
        if (GhostDecayDelay <= 0.f)
        {
            GhostHP = FMath::Max(CurHP, GhostHP - GhostDecayRate * InDeltaTime);
            if (PB_Ghost) PB_Ghost->SetPercent(GhostHP / PhaseMaxHP);
            if (GhostHP <= CurHP) bGhostDecaying = false;
        }
    }
}

void UNUI_BossHPBarWidget::SetBossHP(float InCurrentHP, float InMaxHP)
{
    if (bTransitioning) return;

    // ★ Phase 1일 때: MaxHP 기준 조정 (6000 범위 → 2000 범위로 정규화)
    if (Phase == 1)
    {
        const float Phase1RangeMin = 4000.f;  // Phase 1 끝 = 4000
        const float Phase1RangeMax = 6000.f;  // Phase 1 시작 = 6000

        // 6000~4000 범위를 0~1로 매핑
        float NormalizedHP = (InCurrentHP - Phase1RangeMin) / (Phase1RangeMax - Phase1RangeMin);
        NormalizedHP = FMath::Clamp(NormalizedHP, 0.f, 1.f);

        CurHP = NormalizedHP * PhaseMaxHP;

        if (PB_HP) PB_HP->SetPercent(NormalizedHP);
        if (Txt_Percent)
            Txt_Percent->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(NormalizedHP * 100.f))));
    }
    else if (Phase == 2)
    {
        // ★ Phase 2: MaxHP = 4000 (4000→0)
        CurHP = FMath::Clamp(InCurrentHP, 0.f, InMaxHP);
        float NewPercent = CurHP / PhaseMaxHP;

        if (PB_HP) PB_HP->SetPercent(NewPercent);
        if (Txt_Percent)
            Txt_Percent->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(NewPercent * 100.f))));
    }

    // 고스트바 딜레이 리셋 (메인바와 별도로 천천히 따라옴)
    GhostDecayDelay = GhostDelayTime;
    bGhostDecaying = true;
}

void UNUI_BossHPBarWidget::ShowHPBar()
{
    SetVisibility(ESlateVisibility::Visible);
    if (Anim_SlideIn) PlayAnimation(Anim_SlideIn);
}

void UNUI_BossHPBarWidget::HideHPBar()
{
    SetVisibility(ESlateVisibility::Collapsed);
}

// ── 내부 ──────────────────────────────────────────────────
void UNUI_BossHPBarWidget::ApplyColor(const FPhaseColor& C)
{
    if (PB_HP)    PB_HP->SetFillColorAndOpacity(C.Fill);
    if (PB_Ghost) PB_Ghost->SetFillColorAndOpacity(C.Ghost);
    if (Txt_BossName) Txt_BossName->SetColorAndOpacity(FSlateColor(C.NameText));
    if (Txt_Sub)
    {
        Txt_Sub->SetColorAndOpacity(FSlateColor(C.SubText));
        Txt_Sub->SetText(FText::FromString(C.SubLabel));
    }
    if (Txt_Percent) Txt_Percent->SetColorAndOpacity(FSlateColor(C.SubText));
}

void UNUI_BossHPBarWidget::UpdateTransitionColors(float TransitionPct)
{
    // ★ 그로기 중 색 변화: 녹색(P1) → 황색(Trans) → 빨간색(P2)
    // 0.0 ~ 0.5: 녹색 → 황색
    // 0.5 ~ 1.0: 황색 → 빨간색

    FLinearColor CurrentFillColor;
    FLinearColor CurrentGhostColor;
    FLinearColor CurrentSubColor;

    if (TransitionPct < 0.5f)
    {
        // 전반부: P1(녹색) → Trans(황색)
        float LocalPct = TransitionPct * 2.0f;  // 0.0 ~ 1.0
        CurrentFillColor = FLinearColor(
            FMath::Lerp(ColorP1.Fill.R, ColorTrans.Fill.R, LocalPct),
            FMath::Lerp(ColorP1.Fill.G, ColorTrans.Fill.G, LocalPct),
            FMath::Lerp(ColorP1.Fill.B, ColorTrans.Fill.B, LocalPct),
            1.0f
        );
        CurrentGhostColor = FLinearColor(
            FMath::Lerp(ColorP1.Ghost.R, ColorTrans.Ghost.R, LocalPct),
            FMath::Lerp(ColorP1.Ghost.G, ColorTrans.Ghost.G, LocalPct),
            FMath::Lerp(ColorP1.Ghost.B, ColorTrans.Ghost.B, LocalPct),
            1.0f
        );
        CurrentSubColor = FLinearColor(
            FMath::Lerp(ColorP1.SubText.R, ColorTrans.SubText.R, LocalPct),
            FMath::Lerp(ColorP1.SubText.G, ColorTrans.SubText.G, LocalPct),
            FMath::Lerp(ColorP1.SubText.B, ColorTrans.SubText.B, LocalPct),
            1.0f
        );
    }
    else
    {
        // 후반부: Trans(황색) → P2(빨간색)
        float LocalPct = (TransitionPct - 0.5f) * 2.0f;  // 0.0 ~ 1.0
        CurrentFillColor = FLinearColor(
            FMath::Lerp(ColorTrans.Fill.R, ColorP2.Fill.R, LocalPct),
            FMath::Lerp(ColorTrans.Fill.G, ColorP2.Fill.G, LocalPct),
            FMath::Lerp(ColorTrans.Fill.B, ColorP2.Fill.B, LocalPct),
            1.0f
        );
        CurrentGhostColor = FLinearColor(
            FMath::Lerp(ColorTrans.Ghost.R, ColorP2.Ghost.R, LocalPct),
            FMath::Lerp(ColorTrans.Ghost.G, ColorP2.Ghost.G, LocalPct),
            FMath::Lerp(ColorTrans.Ghost.B, ColorP2.Ghost.B, LocalPct),
            1.0f
        );
        CurrentSubColor = FLinearColor(
            FMath::Lerp(ColorTrans.SubText.R, ColorP2.SubText.R, LocalPct),
            FMath::Lerp(ColorTrans.SubText.G, ColorP2.SubText.G, LocalPct),
            FMath::Lerp(ColorTrans.SubText.B, ColorP2.SubText.B, LocalPct),
            1.0f
        );
    }

    if (PB_HP)    PB_HP->SetFillColorAndOpacity(CurrentFillColor);
    if (PB_Ghost) PB_Ghost->SetFillColorAndOpacity(CurrentGhostColor);
    if (Txt_Percent) Txt_Percent->SetColorAndOpacity(FSlateColor(CurrentSubColor));
}

void UNUI_BossHPBarWidget::ShowPhaseMsg(const FString& Msg, FLinearColor Color)
{
    if (Txt_PhaseMsg)
    {
        Txt_PhaseMsg->SetText(FText::FromString(Msg));
        Txt_PhaseMsg->SetColorAndOpacity(FSlateColor(Color));
    }
    if (W_PhaseMsg) W_PhaseMsg->SetVisibility(ESlateVisibility::Visible);
}

void UNUI_BossHPBarWidget::HidePhaseMsg()
{
    if (W_PhaseMsg) W_PhaseMsg->SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_BossHPBarWidget::StartPhaseTransition()
{
    bTransitioning = true;
    TransFill = 0.f;
    GhostHP = 0.f;
    bGhostDecaying = false;

    // ★ 그로기 7초 동안 천천히 채우기: 100% / 7초 ≈ 14.3 %/s
    TransFillRate = 100.f / 7.0f;

    ApplyColor(ColorTrans);
    if (PB_HP)    PB_HP->SetPercent(0.f);
    if (PB_Ghost) PB_Ghost->SetPercent(0.f);

    ShowPhaseMsg(TEXT("WARNING: CRITICAL DAMAGE — REINITIALIZING CORE..."),
        FLinearColor(0.784f, 0.627f, 0.125f)); // #C8A020
}