// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NGameState.h"
#include "NeonCoreTypes.h"
#include "NGameState_Hideout.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API ANGameState_Hideout : public ANGameState
{
	GENERATED_BODY()
	
public:
	ANGameState_Hideout();

protected:
	virtual void BeginPlay() override;
	
public:
	void PlayerUIUpdate();

};
