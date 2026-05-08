// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/NGameMode_Raid.h"

#include "NGameState_Raid.h"
#include "PlayerController/NPlayerController_Raid.h"
#include "PlayerCharacter.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "System/NCoopSubsystem.h"
#include "NPlayerState.h"
#include "System/NGameInstance_Neon.h"
#include "System/NTravelSaveSubsystem.h"
#include "NExtractZone.h"
#include "NBossZone.h"

ANGameMode_Raid::ANGameMode_Raid()
{
	PlayerControllerClass = ANPlayerController_Raid::StaticClass();
	DefaultPawnClass = APlayerCharacter::StaticClass();
    GameStateClass = ANGameState_Raid::StaticClass();
    PlayerStateClass = ANPlayerState::StaticClass();
    bUseSeamlessTravel = true;

}

void ANGameMode_Raid::BeginPlay()
{
    Super::BeginPlay();

    if (UNTravelSaveSubsystem* TravelSys = GetGameInstance()->GetSubsystem<UNTravelSaveSubsystem>())
    {
        TravelSys->BeginLoadPhase(GetWorld());
    }

    if (ANGameState_Raid* GS = GetGameState<ANGameState_Raid>())
    {
        GS->ChangeGamePhase_ServerAuth(ENGamePhase::Raid);

        if (!bRaidTimerStarted)
        {
            bRaidTimerStarted = true;
            StartRaidTimer(10.f);
        }
    }

    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        GI->RefreshOnlineSessionMetadataFromWorld();
    }
    
}

void ANGameMode_Raid::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

    if (!ErrorMessage.IsEmpty())
    {
        return;
    }

    ErrorMessage = TEXT("RaidInProgress");
    UE_LOG(LogTemp, Warning, TEXT("[RaidSession] PreLogin rejected during raid. Address=%s"), *Address);
}

void ANGameMode_Raid::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (UNTravelSaveSubsystem* TravelSys = GetGameInstance()->GetSubsystem<UNTravelSaveSubsystem>())
    {
        TravelSys->BeginLoadPhase(GetWorld());
    }
}

void ANGameMode_Raid::RestartPlayerAtPlayerStart(AController* NewPlayer, AActor* StartSpot)
{
    Super::RestartPlayerAtPlayerStart(NewPlayer, StartSpot);

    // GameMode가 실제로 선택한 PlayerStart를 기준으로 활성화할 레이드 존을 결정
    const FName SpawnTag = FindSpawnTagFromStartSpot(StartSpot);
    if (SpawnTag.IsNone())
    {
        UE_LOG(LogTemp, Warning, TEXT("[RaidSpawn] StartSpot has no Spawn* tag. StartSpot=%s"), *GetNameSafe(StartSpot));
        return;
    }

    if (CurrentRaidSpawnTag != SpawnTag)
    {
        CurrentRaidSpawnTag = SpawnTag;
        ApplySpawnTagToZones(CurrentRaidSpawnTag);
    }
}

FName ANGameMode_Raid::FindSpawnTagFromStartSpot(AActor* StartSpot) const
{
    // Tags[1]을 고정으로 믿지 않고 태그를 검색해서, Details 패널 순서가 바뀌어도 안전하게 처리
    if (!StartSpot)
    {
        return NAME_None;
    }

    for (const FName& Tag : StartSpot->Tags)
    {
        if (Tag.ToString().StartsWith(TEXT("Spawn"), ESearchCase::IgnoreCase))
        {
            return Tag;
        }
    }

    return NAME_None;
}

void ANGameMode_Raid::ApplySpawnTagToZones(FName SpawnTag)
{
    // 플레이어 스폰 지점의 SpawnTag와 일치하는 탈출구/보스존만 활성화
    if (!HasAuthority())
    {
        return;
    }

    TArray<AActor*> FoundExtractZones;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANExtractZone::StaticClass(), FoundExtractZones);
    for (AActor* Actor : FoundExtractZones)
    {
        ANExtractZone* Zone = Cast<ANExtractZone>(Actor);
        if (!Zone)
        {
            continue;
        }

        if (Zone->GetSpawnTag() == SpawnTag)
        {
            Zone->ActivateEscapePoint();
        }
        else
        {
            Zone->DeActivateEscapePoint();
        }
    }

    TArray<AActor*> FoundBossZones;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANBossZone::StaticClass(), FoundBossZones);
    for (AActor* Actor : FoundBossZones)
    {
        ANBossZone* Zone = Cast<ANBossZone>(Actor);
        if (!Zone)
        {
            continue;
        }

        // 보스존은 스폰 위치와 관계없이 항상 활성화
        Zone->ActivateBossZone();
    }

    UE_LOG(LogTemp, Log, TEXT("[RaidSpawn] Applied SpawnTag=%s to extract zones. Boss zones are always active."), *SpawnTag.ToString());
}

void ANGameMode_Raid::StartRaidTimer(float RaidTimeSeconds)
{
    ANGameState_Raid* GS = GetGameState<ANGameState_Raid>();
    if (!GS) return;

    UE_LOG(LogTemp, Warning, 
        TEXT("[GM] RaidTimer Start : RaidEndServerTime=%.3f (NetMode=%d Auth=%d)"),
        RaidTimeSeconds,
        GetWorld() ? (int32)GetWorld()->GetNetMode() : -1,
        HasAuthority() ? 1 : 0);

    GS->StartRaidTime_ServerAuth(RaidTimeSeconds);
    
    // 서버에서 “끝났을 때 진행”을 책임지는 타이머
    GetWorld()->GetTimerManager().SetTimer(
        RaidFinishHandle,
        this,
        &ANGameMode_Raid::HandleRaidTimerFinished,
        RaidTimeSeconds,
        false
    );
}

void ANGameMode_Raid::HandleRaidTimerFinished()
{
    UE_LOG(LogTemp, Warning, TEXT("[GM] RaidTime finished"));
    GetWorld()->GetTimerManager().ClearTimer(RaidFinishHandle);

    ANGameState_Raid* GS = GetGameState<ANGameState_Raid>();
    if (!GS) return;

    GS->ChangeRaidPhase(ENRaidPhase::InRaid);

}
