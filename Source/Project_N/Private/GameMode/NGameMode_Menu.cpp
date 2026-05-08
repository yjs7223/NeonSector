// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/NGameMode_Menu.h"
#include "PlayerController/NPlayerController_Menu.h"

ANGameMode_Menu::ANGameMode_Menu()
{
    PlayerControllerClass = ANPlayerController_Menu::StaticClass();
}



