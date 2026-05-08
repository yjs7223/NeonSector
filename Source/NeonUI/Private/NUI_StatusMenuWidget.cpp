// Fill out your copyright notice in the Description page of Project Settings.

#include "NUI_StatusMenuWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "PlayerCharacter.h"

void UNUI_StatusMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetIsFocusable(true);

    APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn());
    if (!Player) return;

    // ── 델리게이트 바인딩 ──────────────────────────────
    Player->OnCurHPStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnCurHPChanged);
    Player->OnMaxHPStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnMaxHPChanged);
    Player->OnShieldStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnShieldChanged);
    Player->OnMaxShieldStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnMaxShieldChanged);
    Player->OnStaminaStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnStaminaChanged);
    Player->OnMaxStaminaStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnMaxStaminaChanged);
    Player->OnShieldRegenPerSecStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnShieldRegenChanged);
    Player->OnStaminaRegenPerSecStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnStaminaRegenChanged);
    Player->OnXPStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnXPChanged);
    Player->OnMaxXPStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnMaxXPChanged);
    Player->OnCritRateStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnCritRateChanged);
    Player->OnLevelStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnLevelChanged);
    Player->OnDefenseStat.AddDynamic(this, &UNUI_StatusMenuWidget::OnDefenseChanged);

    // ── 초기값 세팅 ────────────────────────────────────
    OnCurHPChanged(Player->CurHP);
    OnMaxHPChanged(Player->MaxHP);
    OnShieldChanged(Player->Shield);
    OnMaxShieldChanged(Player->MaxShield);
    OnStaminaChanged(Player->Stamina);
    OnMaxStaminaChanged(Player->MaxStamina);
    OnShieldRegenChanged(Player->ShieldRegenPerSec);
    OnStaminaRegenChanged(Player->StaminaRegenPerSec);
    OnMaxXPChanged(Player->ExpToNextLevel);
    OnXPChanged(Player->CurrentExp);
    OnCritRateChanged(Player->CriticalChance);
    OnLevelChanged(Player->Level);
    OnDefenseChanged(Player->Defense);
}

void UNUI_StatusMenuWidget::OnCurHPChanged(float Value)
{
    if (ProgressBar_HP)
        ProgressBar_HP->SetPercent(CachedMaxHP > 0.f ? Value / CachedMaxHP : 0.f);
    if (Text_HP)
        Text_HP->SetText(FText::FromString(
            FString::Printf(TEXT("%.0f / %.0f"), Value, CachedMaxHP)));
}

void UNUI_StatusMenuWidget::OnMaxHPChanged(float Value)
{
    CachedMaxHP = FMath::Max(Value, 1.f);

    if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
    {
        OnCurHPChanged(Player->CurHP);
    }
}

void UNUI_StatusMenuWidget::OnShieldChanged(float Value)
{
    if (ProgressBar_Shield)
        ProgressBar_Shield->SetPercent(CachedMaxShield > 0.f ? Value / CachedMaxShield : 0.f);
    if (Text_Shield)
        Text_Shield->SetText(FText::FromString(
            FString::Printf(TEXT("%.0f / %.0f"), Value, CachedMaxShield)));
}

void UNUI_StatusMenuWidget::OnMaxShieldChanged(float Value)
{
    CachedMaxShield = FMath::Max(Value, 1.f);

    if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
    {
        OnShieldChanged(Player->Shield);
    }
}

void UNUI_StatusMenuWidget::OnStaminaChanged(float Value)
{
    if (ProgressBar_Stamina)
        ProgressBar_Stamina->SetPercent(CachedMaxStamina > 0.f ? Value / CachedMaxStamina : 0.f);
    if (Text_Stamina)
        Text_Stamina->SetText(FText::FromString(
            FString::Printf(TEXT("%.0f / %.0f"), Value, CachedMaxStamina)));
}

void UNUI_StatusMenuWidget::OnMaxStaminaChanged(float Value)
{
    CachedMaxStamina = FMath::Max(Value, 1.f);

    if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
    {
        OnStaminaChanged(Player->Stamina);
    }
}

void UNUI_StatusMenuWidget::OnShieldRegenChanged(float Value)
{
    if (Text_ShieldRegen)
        Text_ShieldRegen->SetText(FText::FromString(
            FString::Printf(TEXT("%.1f / sec"), Value)));
}

void UNUI_StatusMenuWidget::OnStaminaRegenChanged(float Value)
{
    if (Text_StaminaRegen)
        Text_StaminaRegen->SetText(FText::FromString(
            FString::Printf(TEXT("%.1f / sec"), Value)));
}

void UNUI_StatusMenuWidget::OnMaxXPChanged(float Value)
{
    CachedMaxXP = FMath::Max(Value, 1.f);

    if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
    {
        OnXPChanged(Player->CurrentExp);
    }
}

void UNUI_StatusMenuWidget::OnXPChanged(float Value)
{
    const float Percent = CachedMaxXP > 0.f ? Value / CachedMaxXP : 0.f;
    if (ProgressBar_XP)
        ProgressBar_XP->SetPercent(Percent);
    if (Text_XP)
        Text_XP->SetText(FText::FromString(
            FString::Printf(TEXT("%.1f%%"), Percent * 100.f)));
}

void UNUI_StatusMenuWidget::OnCritRateChanged(float Value)
{
    if (Text_CritRate)
        Text_CritRate->SetText(FText::FromString(
            FString::Printf(TEXT("%.1f%%"), Value * 100.f)));
}

void UNUI_StatusMenuWidget::OnLevelChanged(float Value)
{
    if (Text_Level)
        Text_Level->SetText(FText::FromString(
            FString::Printf(TEXT("Lv.%d"), static_cast<int32>(Value))));
}

void UNUI_StatusMenuWidget::OnDefenseChanged(float Value)
{
    if (Text_Defense)
        Text_Defense->SetText(FText::AsNumber(FMath::RoundToInt(Value)));
}
