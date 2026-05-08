// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NGameMode.h"
#include "NGameMode_Hideout.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API ANGameMode_Hideout : public ANGameMode
{
	GENERATED_BODY()
	
public:
	ANGameMode_Hideout();

protected:
	virtual void BeginPlay() override;

	virtual void PostLogin(APlayerController * NewPlayer) override;

};
