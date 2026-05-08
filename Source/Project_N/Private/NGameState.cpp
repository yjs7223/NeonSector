// Fill out your copyright notice in the Description page of Project Settings.


#include "NGameState.h"

#include "PlayerController/NPlayerController.h"
#include "System/NCoopSubsystem.h"
#include "Net/UnrealNetwork.h"

ANGameState::ANGameState()
{
	bReplicates = true;
}

void ANGameState::BeginPlay()
{
	Super::BeginPlay();


}

void ANGameState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANGameState, CurrentGamePhase);
}

void ANGameState::ChangeGamePhase_ServerAuth(ENGamePhase p_Phase)
{
	if (!HasAuthority()) return;

	CurrentGamePhase = p_Phase;
	
	OnRep_GamePhase();
}

void ANGameState::OnRep_GamePhase()
{
	//localPlayercontroller의 UIdelegate 호출
	//UI갱신 안되면 이쪽에서 SetTimer
	UWorld* World = GetWorld();
	if (!World) return;

	ANPlayerController* PC = 
		Cast<ANPlayerController>(World->GetFirstPlayerController());
	if (!PC) return;

	ENGamePhase gp = CurrentGamePhase;

	UNCoopSubsystem* coss = GetGameInstance()->GetSubsystem<UNCoopSubsystem>();
	if (coss)
	{
		coss->SetGamePhase(CurrentGamePhase);
	}
}

void ANGameState::TestFunc()
{
	//로컬 requestFunc 호출 -> 서버 RPC 호출 -> 서버의 replicate변수 수정 ->
	// -> onRep_Func 함수 호출 -> UI갱신(호스트는 rpc호출타이밍에 UI갱신) 
	bool hasAuth = HasAuthority();
	UE_LOG(LogTemp, Warning, 
		TEXT("ANGameState::TestFunc GS=%s HasAuthority=%d NetMode=%d"),
		*GetNameSafe(this),hasAuth? 1 : 0, (int32)GetWorld()->GetNetMode());
}
