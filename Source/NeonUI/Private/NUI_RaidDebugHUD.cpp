// Fill out your copyright notice in the Description page of Project Settings.


#include "NUI_RaidDebugHUD.h"

#include "Components/TextBlock.h"
#include "System/NCoopSubsystem.h"
#include "NPlayerState.h"
#include "NGameState_Raid.h"
#include "PlayerController/NPlayerController_Raid.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

static FText RaidPhaseToText(ENRaidPhase Phase)
{
    switch (Phase)
    {
    case ENRaidPhase::Waiting:
        return FText::FromString("RaidPhase : Waiting");
    case ENRaidPhase::InRaid:
        return FText::FromString("RaidPhase : InRaid");
    case ENRaidPhase::Extracting:
        return FText::FromString("RaidPhase : Extracting");
    case ENRaidPhase::TimeOut:
        return FText::FromString("RaidPhase : TimeOut");
    case ENRaidPhase::Result:
        return FText::FromString("RaidPhase : Result");
    default:
        return FText::FromString("RaidPhase : None");
    }
}
static FText GamePhaseToText(ENGamePhase Phase)
{
    switch (Phase)
    {
    case ENGamePhase::Hideout:
        return FText::FromString("GamePhase : Hideout");
    case ENGamePhase::Raid:
        return FText::FromString("GamePhase : Raid");
    case ENGamePhase::RaidResult:
        return FText::FromString("GamePhase : RaidResult");
    default:
        return FText::FromString("GamePhase : None");
    }
}

void UNUI_RaidDebugHUD::NativeConstruct()
{
    Super::NativeConstruct();

    // 디버그 HUD는 마우스 이벤트를 아래 위젯으로 통과시켜야 함
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UNUI_RaidDebugHUD::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    
}

void UNUI_RaidDebugHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (!bCompleteInit)
    {
        bCompleteInit = InitDebugWidget();
        return;
    }

    UpdateLocalRaidTime(InDeltaTime);

    networkUpdateInter -= InDeltaTime;

    if (networkUpdateInter <= 0.f)
    {
        UpdateNetworkText();
        networkUpdateInter = 0.5f;
    }
}

void UNUI_RaidDebugHUD::SetPlayerNameText(FString p_PlayerNeme)
{
    FText t = FText::FromString("Name : " + p_PlayerNeme);
    if (PlayerNameText)
    {
        PlayerNameText->SetText(t);
    }
}

void UNUI_RaidDebugHUD::UpdateGamePhaseText(ENGamePhase p_NewPhase)
{
    localGamePhase = p_NewPhase;
    if (GamePhaseText)
    {
        GamePhaseText->SetText(GamePhaseToText(p_NewPhase));
    }
}

void UNUI_RaidDebugHUD::UpdateRaidPhaseText(ENRaidPhase p_RaidPhase)
{
    localRaidPhase = p_RaidPhase;
    if (RaidPhaseText)
    {
        RaidPhaseText->SetText(RaidPhaseToText(localRaidPhase));
    }
}

void UNUI_RaidDebugHUD::SetRaidTimeText(float p_RaidTime)
{
    if (RaidTimeText)
    {
        RaidTimeText->SetText(FText::FromString(
            FString::Printf(TEXT("RaidTime : %f"), FMath::Max(0, p_RaidTime))));
    }
}

void UNUI_RaidDebugHUD::UpdateLocalRaidTime(float p_DeltaTime)
{
    UWorld* world = GetWorld();
    if (!world) return;

    ANGameState_Raid* gsr = world->GetGameState<ANGameState_Raid>();
    if (!gsr) return;

    localRaidTime = gsr->GetRaidEndServerTime();

    SetRaidTimeText(localRaidTime);
}

void UNUI_RaidDebugHUD::UpdateNetworkText()
{
    FText t;
    FString ns = "OSS : ";
    IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
    if (!OSS)
    {
        ns += "None";
    }
    else
    {
        ns += OSS->GetSubsystemName().ToString();
    }

    /*switch (localNetmode)
    {
    case NM_Standalone:
        ns += "Standalone";
        break;
    case NM_DedicatedServer:
        ns += "DedicatedServer";
        break;
    case NM_ListenServer:
        ns += "ListenServer";
        break;
    case NM_Client:
        ns += "Client";
        break;
    case NM_MAX:
        ns += "None";
        break;
    default:
        ns += "None";
        break;
    }*/

    FString ps = "Ping : ";
    
    APlayerState* playerSate = GetOwningPlayer()->GetPlayerState<APlayerState>();
    if (playerSate)
    {
        int32 ping = (int32)playerSate->GetPingInMilliseconds();
        
        ps += FString::FromInt(ping) + "ms";
    }
    else
    {
        ps += "0ms";
    }

    t = FText::FromString(ns + " / " + ps);

    if (NetworkText)
    {
        NetworkText->SetText(t);
    }
}

void UNUI_RaidDebugHUD::UpdateDebugText()
{
    
}

bool UNUI_RaidDebugHUD::InitDebugWidget()
{
    APlayerController* pc = GetOwningPlayer();
    if (pc)
    {
        ANPlayerState* ps = pc->GetPlayerState<ANPlayerState>();
        if (ps)
        {
            ps->OnUpdatePlayerName.BindUObject(this, &UNUI_RaidDebugHUD::SetPlayerNameText);
            SetPlayerNameText(ps->GetPlayerData().DisplayName);
        }
        else 
        {
            return false;
        }
    }
    else
    {
        return false;
    }

    ANGameState* gs = GetWorld()->GetGameState<ANGameState>();
    if (gs)
    {
        gs->OnRaidTimerChangedNative.AddUObject(this, &UNUI_RaidDebugHUD::SetRaidTimeText);
        gs->OnUpdateGamePhase.AddUObject(this, &UNUI_RaidDebugHUD::UpdateGamePhaseText);
        UpdateGamePhaseText(gs->GetGamePhase());
        localNetmode = gs->GetNetMode();
        UpdateNetworkText();

        ANGameState_Raid* gsr = Cast<ANGameState_Raid>(gs);
        if (gsr)
        {
            SetRaidTimeText(gsr->GetRaidEndServerTime());

            gsr->OnUpdateRaidPhase.AddUObject(this, &UNUI_RaidDebugHUD::UpdateRaidPhaseText);
            UpdateRaidPhaseText(gsr->GetRaidPhase());
        }
    }
    else
    {
        return false;
    }

    return true;
}
