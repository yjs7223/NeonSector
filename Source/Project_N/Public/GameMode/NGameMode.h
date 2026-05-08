// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NeonCoreTypes.h"
#include "NGameMode.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API ANGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	ANGameMode();

protected:
	virtual void BeginPlay() override;

	virtual void PostLogin(APlayerController* NewPlayer) override;
	

};
