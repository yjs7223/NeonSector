#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_BossHPBarWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UWidget;
class UPanelWidget;

UCLASS()
class NEONUI_API UNUI_BossHPBarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    // 외부에서 호출 — HP 갱신
    UFUNCTION(BlueprintCallable)
    void SetBossHP(float CurrentHP, float MaxHP);

    // 위젯 슬라이드인 (인트로 끝난 시점에 호출)
    UFUNCTION(BlueprintCallable)
    void ShowHPBar();

    UFUNCTION(BlueprintCallable)
    void HideHPBar();

    void StartPhaseTransition();

protected:
    // ── 바인딩 ────────────────────────────────────────────
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> PB_HP;          // 메인 HP바

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> PB_Ghost;       // 고스트바

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_BossName;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_Sub;          // "STRUCTURAL INTEGRITY" 등 하단 라벨

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_Percent;      // HP 퍼센트

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> W_PhaseMsg;          // 페이즈 전환 문구 패널

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_PhaseMsg;     // 전환 문구 텍스트

    // ── 애니메이션 ────────────────────────────────────────
    UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
    TObjectPtr<UWidgetAnimation> Anim_SlideIn;

private:
    // ── 색상 정의 ─────────────────────────────────────────
    struct FPhaseColor
    {
        FLinearColor Fill;
        FLinearColor Ghost;
        FLinearColor NameText;
        FLinearColor SubText;
        FString      SubLabel;
    };

    static const FPhaseColor ColorP1;    // 녹색
    static const FPhaseColor ColorP2;    // 빨간색
    static const FPhaseColor ColorTrans; // 황색 (전환 중)

    void ApplyColor(const FPhaseColor& C);
    void UpdateTransitionColors(float TransitionPct);
    void ShowPhaseMsg(const FString& Msg, FLinearColor Color);
    void HidePhaseMsg();


    // ── 상태 ─────────────────────────────────────────────
    float CurHP = 100.f;
    float MaxHP = 100.f;
    float PhaseMaxHP = 2000.f;     // Phase별 최대 범위 (Phase1=2000, Phase2=4000)
    float GhostHP = 100.f;         // 고스트바 현재값
    float TransFill = 0.f;         // 전환 중 충전값
    int32 Phase = 1;

    bool  bTransitioning = false;
    bool  bGhostDecaying = false;
    float GhostDecayDelay = 0.f;   // 피격 후 고스트 대기 시간

    static constexpr float GhostDelayTime = 0.25f;
    static constexpr float GhostDecayRate = 400.f;
    float TransFillRate = 120.f;   // 런타임 변경 가능
};
