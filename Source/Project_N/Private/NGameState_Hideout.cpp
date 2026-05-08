// Fill out your copyright notice in the Description page of Project Settings.


#include "NGameState_Hideout.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "System/NCoopSubsystem.h"
#include "Kismet/GameplayStatics.h"

ANGameState_Hideout::ANGameState_Hideout()
{
	bReplicates = true;
}

void ANGameState_Hideout::BeginPlay()
{
    Super::BeginPlay();

}

