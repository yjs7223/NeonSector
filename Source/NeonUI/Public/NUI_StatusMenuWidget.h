// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_StatusMenuWidget.generated.h"

class UProgressBar;
class UTextBlock;
class APlayerCharacter;

UCLASS()
class NEONUI_API UNUI_StatusMenuWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    // ── 델리게이트 콜백 함수들 ──────────────────────────
    UFUNCTION()
    void OnCurHPChanged(float Value);

    UFUNCTION()
    void OnMaxHPChanged(float Value);

    UFUNCTION()
    void OnShieldChanged(float Value);

    UFUNCTION()
    void OnMaxShieldChanged(float Value);

    UFUNCTION()
    void OnStaminaChanged(float Value);

    UFUNCTION()
    void OnMaxStaminaChanged(float Value);

    UFUNCTION()
    void OnShieldRegenChanged(float Value);

    UFUNCTION()
    void OnStaminaRegenChanged(float Value);

    UFUNCTION()
    void OnXPChanged(float Value);

    UFUNCTION()
    void OnMaxXPChanged(float Value);

    UFUNCTION()
    void OnCritRateChanged(float Value);

    UFUNCTION()
    void OnLevelChanged(float Value);

    UFUNCTION()
    void OnDefenseChanged(float Value);

    // ── Max값 캐시 (Percent 계산용) ────────────────────
    float CachedMaxHP = 1.f;
    float CachedMaxShield = 1.f;
    float CachedMaxStamina = 1.f;
    float CachedMaxXP = 1.f;

    // ── BP에서 배치할 위젯들 (BindWidget) ──────────────
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ProgressBar_HP;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ProgressBar_Shield;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ProgressBar_Stamina;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_HP;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_Shield;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_Stamina;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_ShieldRegen;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_StaminaRegen;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ProgressBar_XP;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_XP;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_CritRate;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_Level;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_Defense;
};