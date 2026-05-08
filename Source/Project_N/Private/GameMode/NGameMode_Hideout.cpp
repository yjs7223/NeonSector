// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/NGameMode_Hideout.h"

#include "NGameState_Hideout.h"
#include "PlayerController/NPlayerController_Hideout.h"
#include "PlayerCharacter.h"
#include "System/NCoopSubsystem.h"
#include "System/NHideoutLocalPlayerSubsystem.h"
#include "NPlayerState.h"
#include "System/NGameInstance_Neon.h"
#include "System/NTravelSaveSubsystem.h"

ANGameMode_Hideout::ANGameMode_Hideout()
{
	PlayerControllerClass = ANPlayerController_Hideout::StaticClass();
	DefaultPawnClass = APlayerCharacter::StaticClass();
	GameStateClass = ANGameState_Hideout::StaticClass();
    PlayerStateClass = ANPlayerState::StaticClass();
    bUseSeamlessTravel = true;
}

void ANGameMode_Hideout::BeginPlay()
{
    Super::BeginPlay();

    if (UNTravelSaveSubsystem* TravelSys = GetGameInstance()->GetSubsystem<UNTravelSaveSubsystem>())
    {
        TravelSys->BeginLoadPhase(GetWorld());
    }

    if (ANGameState_Hideout* GS = GetGameState<ANGameState_Hideout>())
    {
        GS->ChangeGamePhase_ServerAuth(ENGamePhase::Hideout);
    }

    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        GI->RefreshOnlineSessionMetadataFromWorld();
    }

}

void ANGameMode_Hideout::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (UNTravelSaveSubsystem* TravelSys = GetGameInstance()->GetSubsystem<UNTravelSaveSubsystem>())
    {
        TravelSys->BeginLoadPhase(GetWorld());
    }

    ANGameState_Hideout* gs = GetGameState<ANGameState_Hideout>();
    for (auto ps : gs->PlayerArray)
    {
        ANPlayerController_Hideout* pc = 
            Cast<ANPlayerController_Hideout>(ps->GetPlayerController());

        if (!pc) return;
        //pc->SetInitTimer();
    }

}
