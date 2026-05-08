// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NGameMode.h"
#include "NGameMode_Raid.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API ANGameMode_Raid : public ANGameMode
{
	GENERATED_BODY()
	
public:
	ANGameMode_Raid();

protected:
	virtual void BeginPlay() override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void RestartPlayerAtPlayerStart(AController* NewPlayer, AActor* StartSpot) override;

private:
	bool bRaidTimerStarted = false;
	FName CurrentRaidSpawnTag = NAME_None;

	void StartRaidTimer(float RaidTimeSeconds);
	void HandleRaidTimerFinished();
	FName FindSpawnTagFromStartSpot(AActor* StartSpot) const;
	void ApplySpawnTagToZones(FName SpawnTag);

	FTimerHandle RaidFinishHandle;

};
