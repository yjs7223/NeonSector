// Fill out your copyright notice in the Description page of Project Settings.

#include "NExtractZone.h"

#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameModeBase.h"
#include "System/QuestManagementSubsystem.h"
#include "GameMode/NGameMode_Raid.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerState.h"
#include "System/NGameInstance_Neon.h"
#include "PlayerCharacter.h"
#include "PlayerController/NPlayerController_Raid.h"

ANExtractZone::ANExtractZone()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    bAlwaysRelevant = true;

    Box = CreateDefaultSubobject<UBoxComponent>(TEXT("ExtractBox"));
    SetRootComponent(Box);

    NiagaraFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Niagara"));
    NiagaraFX->SetupAttachment(Box);
    NiagaraFX->SetIsReplicated(true);

    Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Box->SetGenerateOverlapEvents(true);
    NiagaraFX->bAutoActivate = false;
}

void ANExtractZone::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        Box->OnComponentBeginOverlap.AddDynamic(this, &ANExtractZone::OnBoxBegin);
        Box->OnComponentEndOverlap.AddDynamic(this, &ANExtractZone::OnBoxEnd);

        //탈출 필수 인원 update
        GetWorldTimerManager().SetTimer(
            EscapeCountTimerHandle,
            this,
            &ANExtractZone::UpdateRequiredEscapeCount,
            3.0f,
            false);
    }
}

void ANExtractZone::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

//PostLogin 시 현재 인원을 파악하여 필수 탈출 인원(RequiredEscapeCount)에 넣는 함수
void ANExtractZone::UpdateRequiredEscapeCount()
{
    if (!HasAuthority())
        return;

    int32 AliveCount = 0;
    TArray<TObjectPtr<ACharacter>> ValidEscapingPlayers;

    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* PC = It->Get();
        if (!PC)
            continue;

        APlayerCharacter* Player = Cast<APlayerCharacter>(PC->GetPawn());
        if (!Player)
            continue;

        //플레이어가 죽으면
        if (Player->bIsDead)
            continue;

        ++AliveCount;
    }

    for (ACharacter* Character : EscapingPlayers)
    {
        APlayerCharacter* Player = Cast<APlayerCharacter>(Character);
        if (!Player)
            continue;

        //플레이어가 죽으면
        if (Player->bIsDead)
            continue;

        ValidEscapingPlayers.Add(Player);
    }

    EscapingPlayers = ValidEscapingPlayers;
    RequiredEscapeCount = AliveCount;

}

//탈출구 활성화
void ANExtractZone::ActivateEscapePoint()
{

    if (!HasAuthority())
        return;

    bExtractActive = true;
    OnRep_ExtractActive();
}

//OnRep 함수 실행
void ANExtractZone::OnRep_ExtractActive()
{
    // 복제된 활성 플래그를 기준으로 충돌, 나이아가라, 맵 마커 상태를 맞춤
    if (!bExtractActive)
    {
        if (Box)
        {
            Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }

        if (NiagaraFX)
        {
            NiagaraFX->Deactivate();
        }

        return;
    }

    if (Box)
    {
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    }

    if (NiagaraFX)
    {
        NiagaraFX->Activate(true);
    }
}

//탈출구 비활성화
void ANExtractZone::DeActivateEscapePoint()
{
    // 활성 상태는 서버가 관리하고, 클라이언트는 OnRep_ExtractActive로 전달받음
    if (!HasAuthority())
        return;

    bExtractActive = false;
    OnRep_ExtractActive();
}

//탈출구 안에 들어오면 실행
void ANExtractZone::OnBoxBegin(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    if (!HasAuthority()) return;

    //2026-03-28 플레이어만 작동하게 행변환
    APlayerCharacter* Players = Cast<APlayerCharacter>(OtherActor);
    if (!Players) return;

    UpdateRequiredEscapeCount();
    /*FString Msg = FString::Printf(TEXT("현재 들어온 이름: %s"), *Players->GetName());
    UKismetSystemLibrary::PrintString(this, Msg, true, true, FLinearColor::Green, 3.0f);*/

    EscapingPlayers.AddUnique(Players);

    // 1명이라도 들어오면 바로 UI 표시 (Show 신호 = 0.f)
    Multicast_OnExtractStateChanged(0.f, EscapingPlayers.Num(), RequiredEscapeCount);

    //탈출 인원 체크하는 함수
    CheckEscapePlayer();
}

//탈출 인원 체크
void ANExtractZone::CheckEscapePlayer()
{
    if (!HasAuthority())
        return;

    //인원 다시 체크
    UpdateRequiredEscapeCount();

    //탈출 인원이 0명이하면 return
    if (RequiredEscapeCount <= 0)
        return;

    //현재 탈출 인원 파악
    const int32 CurrentCount = EscapingPlayers.Num();

    // 필수인원(RequiredEscapeCount)과 탈출구 안에 있는 인원(EscapingPlayers)이 같은가?
    if (CurrentCount >= RequiredEscapeCount && !bIsEscaping)
    {
        //그러면 탈출 시작
        StartExtract();
    }
}

//탈출구 안에 들어온 후 도중 나가면 해당 인원 제외시킴
void ANExtractZone::OnBoxEnd(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent*, int32)
{
    if (!HasAuthority())
        return;

    //2026-03-28 플레이어만 작동하게 행변환
    APlayerCharacter* Players = Cast<APlayerCharacter>(OtherActor);
    if (!Players)
        return;

    EscapingPlayers.Remove(Players);

    if (EscapingPlayers.Num() == 0)
    {
        // 아무도 없으면 UI 숨김 (Hide 신호 = -2.f)
        Multicast_OnExtractStateChanged(-2.f, 0, RequiredEscapeCount);
    }
    else
    {
        // 일부만 남으면 카운트 초기화 + 인원 업데이트 (Cancel 신호 = -1.f)
        Multicast_OnExtractStateChanged(-1.f, EscapingPlayers.Num(), RequiredEscapeCount);
    }

    //탈출 취소 함수
    CancelExtract();
}

//탈출 시작 (카운트)
void ANExtractZone::StartExtract()
{
    if (!HasAuthority())
        return;

    if (bIsEscaping)
        return;

    bIsEscaping = true;

    GetWorldTimerManager().SetTimer(
        EscapeTimerHandle,
        this,
        &ANExtractZone::CompleteExtract,
        ExtractHoldTime,
        false);

    // ── 모든 클라이언트에 Start 신호 ─────────────────────────
    Multicast_OnExtractStateChanged(ExtractHoldTime, EscapingPlayers.Num(), RequiredEscapeCount);
}

//탈출 취소
void ANExtractZone::CancelExtract()
{
    if (!HasAuthority())
        return;

    GetWorldTimerManager().ClearTimer(EscapeTimerHandle);
    bIsEscaping = false;

    // ── 모든 클라이언트에 Cancel 신호 (-1 = Cancel) ──────────
    Multicast_OnExtractStateChanged(-1.f, EscapingPlayers.Num(), RequiredEscapeCount);
}

//탈출 완료, 나중에 결과창 띄우는 것과 얻었던 아이템들 저장시켜야 함.
void ANExtractZone::CompleteExtract()
{
    if (!HasAuthority())
        return;

    GetWorldTimerManager().ClearTimer(EscapeTimerHandle);

    TArray<TObjectPtr<ACharacter>> EscapedPlayers = EscapingPlayers;
    TArray<TObjectPtr<APlayerState>> EscapedPlayerStates;
    EscapingPlayers.Empty();
    bIsEscaping = false;

    //퀘스트 서브 시스템 가져오기
    UQuestManagementSubsystem* QS =
        GetGameInstance() ? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>() : nullptr;

    for (ACharacter* EscapedCharacter : EscapedPlayers)
    {
        APlayerCharacter* EscapedPlayerCharacter = Cast<APlayerCharacter>(EscapedCharacter);
        if (!EscapedPlayerCharacter)
        {
            continue;
        }

        //퀘스트가 존재한다면 퀘스트 달성
        APlayerState* PS = EscapedPlayerCharacter->GetPlayerState();
        if (QS && PS)
        {
            QS->HandleExtract(PS);
        }

        if (PS)
        {
            EscapedPlayerStates.AddUnique(PS);
            UE_LOG(LogTemp, Log,
                TEXT("[Extract]CompleteExtract: EscapedCharacter=%s PlayerState=%s"),
                *GetNameSafe(EscapedPlayerCharacter),
                *GetNameSafe(PS));
        }
    }

    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        ANPlayerController_Raid* RaidPC = Cast<ANPlayerController_Raid>(It->Get());
        if (!RaidPC)
        {
            continue;
        }

        APlayerState* ControllerPlayerState = RaidPC->PlayerState;
        const bool bEscaped = ControllerPlayerState && EscapedPlayerStates.Contains(ControllerPlayerState);

        UE_LOG(LogTemp, Log,
            TEXT("[Extract]CompleteExtract Result: Controller=%s Pawn=%s PlayerState=%s Escaped=%d"),
            *GetNameSafe(RaidPC),
            *GetNameSafe(RaidPC->GetPawn()),
            *GetNameSafe(ControllerPlayerState),
            bEscaped ? 1 : 0);

        RaidPC->Client_ShowRaidResult(bEscaped);
    }
}

// ─────────────────────────────────────────────────────────────────
//  Multicast RPC 구현
// ─────────────────────────────────────────────────────────────────
void ANExtractZone::Multicast_OnExtractStateChanged_Implementation(float HoldTime, int32 PlayerCount, int32 InRequiredCount)
{
    // ListenServer / 싱글플레이어도 UI 표시해야 하므로 HasAuthority 체크 제거
    // DedicatedServer면 UI 위젯 자체가 없으므로 Broadcast해도 무해함
    OnExtractStateChanged.Broadcast(HoldTime, PlayerCount, InRequiredCount);
}

void ANExtractZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ANExtractZone, bIsEscaping);
    DOREPLIFETIME(ANExtractZone, bExtractActive);
}
