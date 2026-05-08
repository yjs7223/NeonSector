// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerController/NPlayerController_Menu.h"
#include "Blueprint/UserWidget.h"

ANPlayerController_Menu::ANPlayerController_Menu()
{
    bShowMouseCursor = true;
}

void ANPlayerController_Menu::BeginPlay()
{
    Super::BeginPlay();
    
    if (!IsLocalController()) 
    {
        return;
    }

    if (MainMenuWidgetClass)
    {
        MainMenuWidget = CreateWidget<UUserWidget>(this, MainMenuWidgetClass);
        if (MainMenuWidget)
        {
            MainMenuWidget->AddToViewport();
        }
    }
}


