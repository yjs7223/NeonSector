// File: Source/Project_N/Private/NGameState_Raid.cpp

#include "NGameState_Raid.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "System/NCoopSubsystem.h"
#include "PlayerController/NPlayerController_Raid.h"

ANGameState_Raid::ANGameState_Raid()
{
    bReplicates = true;
}

void ANGameState_Raid::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ANGameState_Raid, CurrentRaidPhase);
    DOREPLIFETIME(ANGameState_Raid, RaidEndServerTime);
    DOREPLIFETIME(ANGameState_Raid, RaidStartServerTime);
}

void ANGameState_Raid::BeginPlay()
{
    Super::BeginPlay();

    if (UGameInstance* GI = GetGameInstance())
    {
        UNCoopSubsystem* SS = GI ? GI->GetSubsystem<UNCoopSubsystem>() : nullptr;
        if (!SS) return;

        //SS->RequestChangeGamePhase(ENGamePhase::Raid);
    }
}

void ANGameState_Raid::StartRaidTime_ServerAuth(float DurationSeconds)
{
    if (!HasAuthority()) return;

    const float NowServerTime = GetServerWorldTimeSeconds();
    RaidStartServerTime = NowServerTime;
    RaidEndServerTime = NowServerTime + FMath::Max(0.f, DurationSeconds);

    
    HandleRaidEndServerTimeChanged();
}

float ANGameState_Raid::GetRaidEndServerTime() const
{
    if (RaidEndServerTime <= 0.f) return 0.f;

    // 서버에서도, 클라에서도 GameState가 제공하는 "서버 월드 시간" 기반으로 계산 가능
    const float NowServerTime = GetServerWorldTimeSeconds();
    return FMath::Max(0.f, RaidEndServerTime - NowServerTime);
}

float ANGameState_Raid::GetRaidElapsedServerTime() const
{
    if (RaidStartServerTime <= 0.f)
    {
        return 0.f;
    }

    const float NowServerTime = GetServerWorldTimeSeconds();
    return FMath::Max(0.f, NowServerTime - RaidStartServerTime);
}

void ANGameState_Raid::ChangeRaidPhase(ENRaidPhase p_RaidPhase)
{
    CurrentRaidPhase = p_RaidPhase;

    OnRep_RaidPhase();
}

void ANGameState_Raid::OnRep_RaidPhase()
{
    OnUpdateRaidPhase.Broadcast(CurrentRaidPhase);

}

void ANGameState_Raid::OnRep_RaidEndServerTime()
{
    HandleRaidEndServerTimeChanged();
}

void ANGameState_Raid::HandleRaidEndServerTimeChanged()
{
    //호스트는 위젯이 생기고 게임스테이트 비긴플레이 실행 클라는 반대
    /*UE_LOG(LogTemp, Warning, TEXT("[GS] RaidEndServerTime=%.3f Remaining=%.3f (NetMode=%d Auth=%d)"),
        RaidEndServerTime,
        GetRaidEndServerTime(),
        GetWorld() ? (int32)GetWorld()->GetNetMode() : -1,
        HasAuthority() ? 1 : 0);*/

    OnRaidTimerChangedNative.Broadcast(GetRaidEndServerTime());
}
