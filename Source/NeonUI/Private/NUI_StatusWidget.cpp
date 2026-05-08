#include "NUI_StatusWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/HorizontalBox.h"
#include "Animation/WidgetAnimation.h"
#include "Engine/Texture2D.h"
#include "TimerManager.h"

void UNUI_StatusWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 고스트 바 초기값 100% — 색은 WBP에서 지정
    if (GhostBar)
        GhostBar->SetPercent(1.f);

    // 실드 고스트 바 초기값 100% — 색은 WBP에서 지정
    if (ShieldGhostBar)
        ShieldGhostBar->SetPercent(1.f);

    // 슬래시 라인 초기 숨김
    if (SlashLine)
        SlashLine->SetVisibility(ESlateVisibility::Collapsed);

    if (Shield_Icon)
    {
        Shield_Icon->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (ShieldTimer)
    {
        ShieldTimer->SetVisibility(ESlateVisibility::Collapsed);
        ShieldTimer->SetText(FText::GetEmpty());
    }

    if (StaminaTimer)
    {
        StaminaTimer->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (Text_StaminaTimer)
    {
        Text_StaminaTimer->SetVisibility(ESlateVisibility::Collapsed);
        Text_StaminaTimer->SetText(FText::GetEmpty());
    }

    ResetHPIconToNormal();
}

void UNUI_StatusWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 고스트/슬래시 진행 중이 아니면 틱 전체 스킵
    if (!bNeedsTick) return;

    TickGhost(InDeltaTime);
    TickShieldGhost(InDeltaTime);
    TickStaminaGhost(InDeltaTime);
    TickSlash(InDeltaTime);

    // 전부 완료됐으면 틱 끄기
    TryStopTick();
}

// ─────────────────────────────────────────
//  HP 고스트 바 — 딜레이 후 easeOut으로 감소
// ─────────────────────────────────────────
void UNUI_StatusWidget::TickGhost(float DeltaTime)
{
    if (!GhostBar) return;
    // 고스트가 이미 HP에 따라잡혔으면 할 일 없음
    if (GhostPercent <= CachedHPPercent) return;

    // 딜레이 중이면 카운트다운만
    if (GhostDelayTimer > 0.f)
    {
        GhostDelayTimer -= DeltaTime;
        return;
    }

    // 차이에 비례한 속도로 easeOut 감소
    const float Diff = GhostPercent - CachedHPPercent;
    const float Speed = FMath::Max(Diff * GhostDecaySpeed, 0.005f);
    GhostPercent = FMath::Max(CachedHPPercent, GhostPercent - Speed * DeltaTime);
    GhostBar->SetPercent(GhostPercent);
}

// ─────────────────────────────────────────
//  실드 고스트 바 — 구조는 HP 고스트와 동일
// ─────────────────────────────────────────
void UNUI_StatusWidget::TickShieldGhost(float DeltaTime)
{
    if (!ShieldGhostBar) return;
    // 고스트가 이미 실드에 따라잡혔으면 할 일 없음
    if (ShieldGhostPercent <= CachedShieldPercent) return;

    // 딜레이 중이면 카운트다운만
    if (ShieldGhostDelayTimer > 0.f)
    {
        ShieldGhostDelayTimer -= DeltaTime;
        return;
    }

    // 차이에 비례한 속도로 easeOut 감소
    const float Diff = ShieldGhostPercent - CachedShieldPercent;
    const float Speed = FMath::Max(Diff * GhostDecaySpeed, 0.005f);
    ShieldGhostPercent = FMath::Max(CachedShieldPercent, ShieldGhostPercent - Speed * DeltaTime);
    ShieldGhostBar->SetPercent(ShieldGhostPercent);
}

// ─────────────────────────────────────────
//  스태미나 고스트 — 구조는 HP 고스트와 동일
// ─────────────────────────────────────────
void UNUI_StatusWidget::TickStaminaGhost(float DeltaTime)
{
    if (!StaminaBar) return;
    if (StaminaGhostPercent <= CachedStaminaPercent) return;

    if (StaminaGhostDelayTimer > 0.f)
    {
        StaminaGhostDelayTimer -= DeltaTime;
        return;
    }

    const float Diff = StaminaGhostPercent - CachedStaminaPercent;
    const float Speed = FMath::Max(Diff * StaminaGhostDecaySpeed, 0.005f);
    StaminaGhostPercent = FMath::Max(CachedStaminaPercent, StaminaGhostPercent - Speed * DeltaTime);
}

// ─────────────────────────────────────────
//  슬래시 펄스 — HP바 끝에서 sin 커브로 ScaleY 팽창 후 소멸
// ─────────────────────────────────────────
void UNUI_StatusWidget::TickSlash(float DeltaTime)
{
    if (!bSlashActive || !SlashLine) return;

    // HP바 픽셀 너비 첫 프레임에 한 번 캐싱
    if (BarWidth <= 0.f && HPBar)
        BarWidth = HPBar->GetCachedGeometry().GetLocalSize().X;

    SlashTimer += DeltaTime;
    const float T = FMath::Clamp(SlashTimer / SlashDuration, 0.f, 1.f);

    // sin 커브로 0→Peak→0 자연스럽게
    const float ScaleY = FMath::Sin(T * PI) * SlashMaxScale;

    // 항상 현재 HP바 끝 위치에 붙어있음
    const float PosX = BarWidth * CachedHPPercent - 1.f;

    FWidgetTransform Transform;
    Transform.Translation = FVector2D(PosX, 0.f);
    Transform.Scale = FVector2D(1.f, FMath::Max(ScaleY, 0.f));
    SlashLine->SetRenderTransform(Transform);

    // 펄스 완료 시 숨김
    if (T >= 1.f)
    {
        bSlashActive = false;
        SlashLine->SetVisibility(ESlateVisibility::Collapsed);
    }
}

// ─────────────────────────────────────────
//  모든 틱이 완료됐는지 확인 후 틱 끄기
// ─────────────────────────────────────────
void UNUI_StatusWidget::TryStopTick()
{
    const bool bGhostDone = (GhostPercent <= CachedHPPercent && GhostDelayTimer <= 0.f);
    const bool bShieldGhostDone = (ShieldGhostPercent <= CachedShieldPercent && ShieldGhostDelayTimer <= 0.f);
    const bool bStaminaDone = (StaminaGhostPercent <= CachedStaminaPercent && StaminaGhostDelayTimer <= 0.f);
    const bool bSlashDone = !bSlashActive;

    if (bGhostDone && bShieldGhostDone && bStaminaDone && bSlashDone)
        bNeedsTick = false;
}

// ─────────────────────────────────────────
//  HP 업데이트
// ─────────────────────────────────────────
void UNUI_StatusWidget::ApplyHPIconTexture(UTexture2D* Texture)
{
    if (HP_Icon)
    {
        if (Texture)
        {
            HP_Icon->SetBrushFromTexture(Texture, true);
        }

        HP_Icon->SetDesiredSizeOverride(HP_Icon_Size);
    }
}

void UNUI_StatusWidget::ResetHPIconToNormal()
{
    ApplyHPIconTexture(HP_Icon_Normal.Get());
}

void UNUI_StatusWidget::SetHP(float CurrentHP, float MaxHP)
{
    const float PrevHP = Chr_HP;
    Chr_HP = CurrentHP;
    Chr_HPMax = MaxHP;

    const float Clamped = FMath::Clamp(CurrentHP, 0.f, MaxHP);
    CachedHPPercent = (MaxHP > 0.f) ? Clamped / MaxHP : 0.f;

    if (HPBar) HPBar->SetPercent(CachedHPPercent);
    UE_LOG(LogTemp, Log, TEXT("[UNUI_StatusWidget] Chr_HP = %f, Chr_HPMax = %f"), Chr_HP, Chr_HPMax);

    

    if (CurrentHP < PrevHP)
    {
        // 피격 — 고스트 딜레이 리셋, 슬래시 펄스 시작, 틱 ON
        GhostDelayTimer = GhostDelay;
        SlashTimer = 0.f;
        bSlashActive = true;
        bNeedsTick = true;

        if (SlashLine)
            SlashLine->SetVisibility(ESlateVisibility::HitTestInvisible);

        if (FlashAnim)
        {
            StopAnimation(FlashAnim);
            PlayAnimation(FlashAnim);
        }

        if (HP_Icon_Damaged)
        {
            ApplyHPIconTexture(HP_Icon_Damaged.Get());

            if (UWorld* World = GetWorld())
            {
                World->GetTimerManager().ClearTimer(HP_Icon_ResetTimerHandle);
                World->GetTimerManager().SetTimer(
                    HP_Icon_ResetTimerHandle,
                    this,
                    &UNUI_StatusWidget::ResetHPIconToNormal,
                    HP_Icon_DamagedDuration,
                    false);
            }
        }
    }
    else if (CurrentHP >= PrevHP)
    {
        // 회복 — 고스트 즉시 따라올림
        GhostPercent = CachedHPPercent;
        if (GhostBar) GhostBar->SetPercent(GhostPercent);
    }

    if (HPText)
    {
        HPText->SetText(FText::FromString(
            FString::Printf(TEXT("%d"), FMath::RoundToInt(Clamped))));
    }
}

// ─────────────────────────────────────────
//  실드 업데이트
// ─────────────────────────────────────────
void UNUI_StatusWidget::SetLevel(int32 CurrentLevel)
{
    if (Level_number)
    {
        Level_number->SetText(FText::FromString(FString::Printf(TEXT("LV. %d"), FMath::Max(1, CurrentLevel))));
    }
}

void UNUI_StatusWidget::SetShieldRegenDelayDuration(float InShieldRegenDelayDuration)
{
    ShieldRegenDelayDuration = FMath::Max(0.01f, InShieldRegenDelayDuration);
}

void UNUI_StatusWidget::SetStaminaRegenDelayDuration(float InStaminaRegenDelayDuration)
{
    StaminaRegenDelayDuration = FMath::Max(0.01f, InStaminaRegenDelayDuration);
}

void UNUI_StatusWidget::SetShield(float CurrentShield, float MaxShield)
{
    const float PrevShield = Chr_Shield;
    Chr_Shield = CurrentShield;
    Chr_ShieldMax = MaxShield;

    const float Clamped = FMath::Clamp(CurrentShield, 0.f, MaxShield);
    CachedShieldPercent = (MaxShield > 0.f) ? Clamped / MaxShield : 0.f;
    const bool bIsShieldFull = MaxShield <= 0.f || FMath::IsNearlyEqual(Clamped, MaxShield, KINDA_SMALL_NUMBER);
    bShieldWaitingForRegen = !bIsShieldFull;

    if (ShieldBar) ShieldBar->SetPercent(CachedShieldPercent);

    if (CurrentShield < PrevShield)
    {
        // 실드 피격 — 고스트 딜레이 리셋, 틱 ON
        ShieldGhostDelayTimer = GhostDelay;
        bNeedsTick = true;
    }
    else if (CurrentShield > PrevShield)
    {
        // 실드 회복 — 고스트 즉시 따라올림
        ShieldGhostPercent = CachedShieldPercent;
        if (ShieldGhostBar) ShieldGhostBar->SetPercent(ShieldGhostPercent);
    }

    if (ShieldText)
    {
        ShieldText->SetText(FText::FromString(
            FString::Printf(TEXT("%d"), FMath::RoundToInt(CurrentShield))));
    }

    if (!bShieldWaitingForRegen)
    {
        if (Shield_Icon)
        {
            Shield_Icon->SetVisibility(ESlateVisibility::Collapsed);
        }

        if (ShieldTimer)
        {
            ShieldTimer->SetVisibility(ESlateVisibility::Collapsed);
            ShieldTimer->SetText(FText::GetEmpty());
        }
    }
}

void UNUI_StatusWidget::SetShieldRegenProgress(float Progress)
{
    if (!ShieldTimer)
    {
        return;
    }

    const float ClampedProgress = FMath::Clamp(Progress, 0.f, 1.f);
    const bool bIsShieldFull = Chr_ShieldMax <= 0.f || FMath::IsNearlyEqual(FMath::Clamp(Chr_Shield, 0.f, Chr_ShieldMax), Chr_ShieldMax, KINDA_SMALL_NUMBER);
    const bool bShouldShowTimer = bShieldWaitingForRegen && !bIsShieldFull && ClampedProgress > 0.f && ClampedProgress < 1.f;

    if (!bShouldShowTimer)
    {
        if (Shield_Icon)
        {
            Shield_Icon->SetVisibility(ESlateVisibility::Collapsed);
        }

        ShieldTimer->SetVisibility(ESlateVisibility::Collapsed);
        ShieldTimer->SetText(FText::GetEmpty());
    }
    else
    {
        const float RemainingSeconds = FMath::Max(0.f, (1.f - ClampedProgress) * ShieldRegenDelayDuration);
        if (Shield_Icon)
        {
            Shield_Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
        }

        ShieldTimer->SetVisibility(ESlateVisibility::HitTestInvisible);
        ShieldTimer->SetText(FText::FromString(FString::Printf(TEXT("%.1fs"), RemainingSeconds)));
    }
}

// ─────────────────────────────────────────
//  스태미나 업데이트
// ─────────────────────────────────────────
void UNUI_StatusWidget::SetStamina(float CurrentStamina, float MaxStamina)
{
    const float PrevStamina = Chr_Stamina;
    Chr_Stamina = CurrentStamina;
    Chr_StaminaMax = MaxStamina;

    const float Clamped = FMath::Clamp(CurrentStamina, 0.f, MaxStamina);
    CachedStaminaPercent = (MaxStamina > 0.f) ? Clamped / MaxStamina : 0.f;
    const bool bIsStaminaFull = MaxStamina <= 0.f || FMath::IsNearlyEqual(Clamped, MaxStamina, KINDA_SMALL_NUMBER);
    bStaminaWaitingForRegen = !bIsStaminaFull;

    if (StaminaBar) StaminaBar->SetPercent(CachedStaminaPercent);

    if (CurrentStamina < PrevStamina)
    {
        // 스태미나 소모 — 고스트 딜레이 리셋, 틱 ON
        StaminaGhostDelayTimer = StaminaGhostDelay;
        bNeedsTick = true;
    }
    else if (CurrentStamina > PrevStamina)
    {
        // 스태미나 회복 — 고스트 즉시 따라올림
        StaminaGhostPercent = CachedStaminaPercent;
    }

    if (StaminaText)
    {
        StaminaText->SetText(FText::FromString(
            FString::Printf(TEXT("%d / %d"),
                FMath::RoundToInt(Clamped),
                FMath::RoundToInt(MaxStamina))));
    }

    if (!bStaminaWaitingForRegen)
    {
        if (StaminaTimer)
        {
            StaminaTimer->SetVisibility(ESlateVisibility::Collapsed);
        }

        if (Text_StaminaTimer)
        {
            Text_StaminaTimer->SetVisibility(ESlateVisibility::Collapsed);
            Text_StaminaTimer->SetText(FText::GetEmpty());
        }
    }
}

void UNUI_StatusWidget::SetStaminaRegenProgress(float Progress)
{
    if (!Text_StaminaTimer && !StaminaTimer)
    {
        return;
    }

    const float ClampedProgress = FMath::Clamp(Progress, 0.f, 1.f);
    const bool bIsStaminaFull = Chr_StaminaMax <= 0.f || FMath::IsNearlyEqual(FMath::Clamp(Chr_Stamina, 0.f, Chr_StaminaMax), Chr_StaminaMax, KINDA_SMALL_NUMBER);
    const bool bShouldShowTimer = bStaminaWaitingForRegen && !bIsStaminaFull && ClampedProgress > 0.f && ClampedProgress < 1.f;

    if (!bShouldShowTimer)
    {
        if (StaminaTimer)
        {
            StaminaTimer->SetVisibility(ESlateVisibility::Collapsed);
        }

        if (Text_StaminaTimer)
        {
            Text_StaminaTimer->SetVisibility(ESlateVisibility::Collapsed);
            Text_StaminaTimer->SetText(FText::GetEmpty());
        }
        return;
    }

    const float RemainingSeconds = FMath::Max(0.f, (1.f - ClampedProgress) * StaminaRegenDelayDuration);

    if (StaminaTimer)
    {
        StaminaTimer->SetVisibility(ESlateVisibility::HitTestInvisible);
    }

    if (Text_StaminaTimer)
    {
        Text_StaminaTimer->SetVisibility(ESlateVisibility::HitTestInvisible);
        Text_StaminaTimer->SetText(FText::FromString(FString::Printf(TEXT("%.1fs"), RemainingSeconds)));
    }
}
