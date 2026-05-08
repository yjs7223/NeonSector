// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "NeonCoreTypes.h"
#include "NHideoutLocalPlayerSubsystem.generated.h"

class ANPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHideoutSnapshotChanged, const TArray<FPlayerProfileData>&, Snapshot);
/**
 * 
 */
UCLASS()
class PROJECT_N_API UNHideoutLocalPlayerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()
	
};
