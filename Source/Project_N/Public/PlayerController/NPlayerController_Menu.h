// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NPlayerController_Menu.generated.h"

class UUserWidget;
/**
 * 
 */
UCLASS()
class PROJECT_N_API ANPlayerController_Menu : public APlayerController
{
	GENERATED_BODY()
	
public:
	ANPlayerController_Menu();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|UI")
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> MainMenuWidget;
	
	
};
