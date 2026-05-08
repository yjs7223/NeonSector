// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NeonCoreTypes.h"
#include "NCoopSubsystem.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API UNCoopSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;



    ENGamePhase GetGamePhase() const { return CurrentGamePhase; }

    void SetGamePhase(ENGamePhase NewPhase);

    ENRaidPhase GetRaidPhase() const { return CurrentRaidPhase; }

    void SetRaidPhase(ENRaidPhase NewPhase);

    void AddPlayerProfile(FPlayerProfileData p_PlayerData);

    UFUNCTION(BlueprintCallable)
    void GetplayerData(FString p_PlayerKey, FPlayerProfileData& p_HideoutData);

    UFUNCTION(BlueprintCallable)
    TArray<FPlayerProfileData> GetAllPlayerDatas();

    bool ValidatePlayerData(FString p_PlayerKey);

    void SetReady(FString p_PlayerKey, bool p_bReady);

    bool CheckAllReady();

    void SetLocalPlayerProfile(FPlayerProfileData p_Profile);
    FPlayerProfileData GetLocalPlayerProfile() const;

    FString GetLocalPlayerKey();

    UFUNCTION(BlueprintCallable)
    void CheckSteamOSS();
private:
    static bool IsServerWorld(const UWorld* World);

    class ANPlayerController* GetLocalPC() const;

    UPROPERTY()
    ENGamePhase CurrentGamePhase = ENGamePhase::None;

    UPROPERTY()
    ENRaidPhase CurrentRaidPhase = ENRaidPhase::None;

protected:
    //서버에서 가지는 전체 플레이어 프로필 데이터
    UPROPERTY(BlueprintReadOnly)
    TArray<FPlayerProfileData> PlayerProfileList;
    
    //로그인 단계를 위한 로컬 데이터
    UPROPERTY(BlueprintReadOnly)
    FPlayerProfileData LocalPlayerProfile;
};
