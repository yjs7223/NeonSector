// Fill out your copyright notice in the Description page of Project Settings.


#include "System/NCoopSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "PlayerController/NPlayerController_Raid.h"
#include "Engine/World.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"

bool UNCoopSubsystem::IsServerWorld(const UWorld* World)
{
    if (!World) return false;
    const ENetMode Mode = World->GetNetMode();
    return (Mode == NM_Standalone) || (Mode == NM_ListenServer) || (Mode == NM_DedicatedServer);
}

ANPlayerController* UNCoopSubsystem::GetLocalPC() const
{
    UWorld* World = GetWorld();
    if (!World) return nullptr;

    ANPlayerController* PC =
        Cast<ANPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
    return (PC && PC->IsLocalController()) ? PC : nullptr;
}

void UNCoopSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    //CheckSteamOSS();

    /*UWorld* World = GetWorld();
    if (!World)
    {
        CSNetMode = ENetMode::NM_Standalone;
    }

    CSNetMode = World->GetNetMode();*/
}

void UNCoopSubsystem::SetGamePhase(ENGamePhase NewPhase)
{
    CurrentGamePhase = NewPhase;
}

void UNCoopSubsystem::SetRaidPhase(ENRaidPhase NewPhase)
{
    CurrentRaidPhase = NewPhase;
}

void UNCoopSubsystem::AddPlayerProfile(FPlayerProfileData p_PlayerData)
{
    //중복확인 처리 추가
    for (int i = 0; i < PlayerProfileList.Num(); i++)
    {
        if (PlayerProfileList[i].PlayerId == p_PlayerData.PlayerId)
        {
            return;
        }
    }

    PlayerProfileList.Add(p_PlayerData);
    ANPlayerController* pc = GetLocalPC();
    if (pc)
    {
        pc->OnUpdateReadyChanged.Broadcast(PlayerProfileList);
    }

    //UE_LOG(LogTemp, Warning, TEXT("[CoopGSS]AddPlayerProfile: PlayerId = %s"), *p_PlayerData.PlayerId);
}

void UNCoopSubsystem::GetplayerData(FString p_PlayerKey, FPlayerProfileData& p_HideoutData)
{
    for (int i = 0; i < PlayerProfileList.Num(); i++)
    {
        if (PlayerProfileList[i].PlayerId == p_PlayerKey)
        {
            p_HideoutData = PlayerProfileList[i];
        }
    }
}

TArray<FPlayerProfileData> UNCoopSubsystem::GetAllPlayerDatas()
{
    TArray<FPlayerProfileData> HideoutDatas = PlayerProfileList;

    return HideoutDatas;
}

bool UNCoopSubsystem::ValidatePlayerData(FString p_PlayerKey)
{
    for (int i = 0; i < PlayerProfileList.Num(); i++)
    {
        if (PlayerProfileList[i].PlayerId == p_PlayerKey)
        {
            return true;
        }
    }
    return false;
}

void UNCoopSubsystem::SetReady(FString p_PlayerKey, bool p_bReady)
{
    for (int i = 0; i < PlayerProfileList.Num(); i++)
    {
        if (PlayerProfileList[i].PlayerId == p_PlayerKey)
        {
            PlayerProfileList[i].bIsReady = p_bReady;
        }
    }
}

bool UNCoopSubsystem::CheckAllReady()
{
    for (auto data : PlayerProfileList)
    {
        if (!data.bIsReady)
        {
            return false;
        }
    }

    return true;
}

void UNCoopSubsystem::SetLocalPlayerProfile(FPlayerProfileData p_Profile)
{
    LocalPlayerProfile = p_Profile;
}

FPlayerProfileData UNCoopSubsystem::GetLocalPlayerProfile() const
{
    return LocalPlayerProfile;
}

FString UNCoopSubsystem::GetLocalPlayerKey()
{
    return LocalPlayerProfile.PlayerId;
}

void UNCoopSubsystem::CheckSteamOSS()
{
    IOnlineSubsystem* OSS = IOnlineSubsystem::Get(TEXT("STEAM"));
    if (!OSS)
    {
        UE_LOG(LogTemp, Warning, TEXT("STEAM OSS NOT available"));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("STEAM OSS available. Name=%s"), *OSS->GetSubsystemName().ToString());

    IOnlineIdentityPtr Identity = OSS->GetIdentityInterface();
    if (!Identity.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("STEAM IdentityInterface invalid"));
        return;
    }

    const int32 LocalUserNum = 0;
    TSharedPtr<const FUniqueNetId> Id = Identity->GetUniquePlayerId(LocalUserNum);
    UE_LOG(LogTemp, Log, TEXT("UniqueNetId valid=%d, Id=%s"),
        Id.IsValid() ? 1 : 0,
        Id.IsValid() ? *Id->ToString() : TEXT("None"));
}


