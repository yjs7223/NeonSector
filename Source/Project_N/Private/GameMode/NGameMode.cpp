// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/NGameMode.h"

#include "PlayerController/NPlayerController.h"
#include "PlayerCharacter.h"
#include "System/NCoopSubsystem.h"
#include "System/NHideoutLocalPlayerSubsystem.h"
#include "NPlayerState.h"
#include "NGameState.h"
#include "NInventoryComponent.h"

ANGameMode::ANGameMode()
{
    PlayerControllerClass = ANPlayerController::StaticClass();
    DefaultPawnClass = APlayerCharacter::StaticClass();
    PlayerStateClass = ANPlayerState::StaticClass();
    GameStateClass = ANGameState::StaticClass();
    bUseSeamlessTravel = true;
}

void ANGameMode::BeginPlay()
{
    Super::BeginPlay();
}

void ANGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    //세이브게임으로 첫로그인 판단 할 예정
    //ANPlayerController* pc = Cast<ANPlayerController>(NewPlayer);

    //ANPlayerState* ps = NewPlayer->GetPlayerState<ANPlayerState>();
    //if (!ps) return;

    //if (ps->PlayerId != NONE_PLAYERKEY)
    //{
    //    return;
    //}

    //FPlayerProfileData data;
    //int pcNum = GetNumPlayers();
    //data.PlayerId = ps->GetPlayerName();
    //data.DisplayName = ps->GetPlayerName();
    //ps->InitHideoutData(data);
    //ps->PlayerId = data.PlayerId;

    //ps->Inventory->InitializeSlot();
    //ps->Equipment->InitializeSlot();

    //UGameInstance* gi = GetGameInstance();
    //if (!gi) return;

    //UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
    //if (!cs) return;

    ////서버 서브시스템에 데이터 등록
    //cs->AddPlayerProfile(data);

    //UE_LOG(LogTemp, Log, TEXT("[GM]PostLogin : InitData"));
}
