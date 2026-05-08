// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NGameState.h"
#include "NeonCoreTypes.h"
#include "NGameState_Raid.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnUpdateRaidPhase, ENRaidPhase);
/**
 * 
 */
UCLASS()
class PROJECT_N_API ANGameState_Raid : public ANGameState
{
	GENERATED_BODY()

public:
    ANGameState_Raid();

    FOnUpdateRaidPhase OnUpdateRaidPhase;

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    virtual void BeginPlay() override;

public:
    void StartRaidTime_ServerAuth(float DurationSeconds);


    UFUNCTION(BlueprintCallable)
    float GetRaidEndServerTime() const;

    UFUNCTION(BlueprintCallable)
    float GetRaidElapsedServerTime() const;

    UFUNCTION(BlueprintCallable)
    bool IsRaidPhaseTimeActive() const { return RaidStartServerTime > 0.f && RaidEndServerTime > 0.f; }

    void ChangeRaidPhase(ENRaidPhase p_RaidPhase);

    ENRaidPhase GetRaidPhase() {
        return CurrentRaidPhase;
    }

protected:
    UPROPERTY(ReplicatedUsing = OnRep_RaidPhase)
    ENRaidPhase CurrentRaidPhase = ENRaidPhase::Waiting;

    UFUNCTION()
    void OnRep_RaidPhase();

    UPROPERTY(ReplicatedUsing = OnRep_RaidEndServerTime)
    float RaidEndServerTime = 0.f;

    UPROPERTY(Replicated)
    float RaidStartServerTime = 0.f;

    UFUNCTION()
    void OnRep_RaidEndServerTime();

    void HandleRaidEndServerTimeChanged();
};
