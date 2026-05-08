// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "NeonCoreTypes.h"
#include "NGameState.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnRaidTimerChangedNative, float);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnUpdateGamePhase, ENGamePhase);
/**
 * 
 */
UCLASS()
class PROJECT_N_API ANGameState : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	ANGameState();

	FOnRaidTimerChangedNative OnRaidTimerChangedNative;
	FOnUpdateGamePhase OnUpdateGamePhase;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:

	//serverRPC 컨트롤러로 옮기기
	UFUNCTION()
	void ChangeGamePhase_ServerAuth(ENGamePhase p_Phase);

	UFUNCTION()
	void OnRep_GamePhase();


	void TestFunc();

	ENGamePhase GetGamePhase() const { return CurrentGamePhase; }

protected:
	UPROPERTY(ReplicatedUsing = OnRep_GamePhase)
	ENGamePhase CurrentGamePhase = ENGamePhase::None;

};
