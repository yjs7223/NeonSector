// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NeonCoreTypes.h"
#include "NUI_RaidDebugHUD.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_RaidDebugHUD : public UUserWidget
{
	GENERATED_BODY()
	
protected:
    virtual void NativeConstruct() override;
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void SetPlayerNameText(FString p_PlayerNeme);

    UFUNCTION()
    void UpdateGamePhaseText(ENGamePhase p_NewPhase);

    UFUNCTION()
    void UpdateRaidPhaseText(ENRaidPhase p_RaidPhase);

    void SetRaidTimeText(float p_RaidTime);
    void UpdateLocalRaidTime(float p_DeltaTime);

    void UpdateNetworkText();

    void UpdateDebugText();

    bool InitDebugWidget();

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> GamePhaseText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> RaidPhaseText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> PlayerNameText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> RaidTimeText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> NetworkText;
	
    ENGamePhase localGamePhase = ENGamePhase::None;

    ENRaidPhase localRaidPhase = ENRaidPhase::Waiting;

    float localRaidTime = 0.f;

    FTimerHandle raidTimeHandle;

    float networkUpdateInter = 0.5f;
    ENetMode localNetmode = ENetMode::NM_MAX;

    bool bCompleteInit = false;
};
