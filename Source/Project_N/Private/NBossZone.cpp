// Fill out your copyright notice in the Description page of Project Settings.


#include "NBossZone.h"
#include "Components/BoxComponent.h"
#include "NiagaraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PlayerCharacter.h"
#include "GameMode/NGameMode_Raid.h"

// Sets default values
ANBossZone::ANBossZone()
{
	PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    bAlwaysRelevant = true;

    Box = CreateDefaultSubobject<UBoxComponent>(TEXT("BossZoneBox"));
    SetRootComponent(Box);

    Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    NiagaraFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Niagara"));
    NiagaraFX->SetupAttachment(Box);
    NiagaraFX->SetIsReplicated(true);
    NiagaraFX->bAutoActivate = false;
}

// Called when the game starts or when spawned
void ANBossZone::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        Box->OnComponentBeginOverlap.AddDynamic(this, &ANBossZone::OnBoxBegin);
        Box->OnComponentEndOverlap.AddDynamic(this, &ANBossZone::OnBoxEnd);

        GetWorldTimerManager().SetTimer(
            BossZoneCheckTimerHandle,
            this,
            &ANBossZone::CheckBossEnterCondition,
            0.5f,
            true
        );
    }

    OnRep_BossZoneActive();
}

// Called every frame
void ANBossZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANBossZone::OnBoxBegin(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    if (!HasAuthority()) return;
    if (!bBossZoneActive) return;

    APlayerCharacter* Players = Cast<APlayerCharacter>(OtherActor);
    if (!Players)
        return;

    EnteredPlayers.AddUnique(Players);

    UE_LOG(LogTemp, Log, TEXT("[BossZone] OnBoxBegin / Player=%s / Entered=%d / Alive=%d / IsDead=%d"),
        *GetNameSafe(Players), EnteredPlayers.Num(), GetAlivePlayerCount(), Players->bIsDead ? 1 : 0);

    UE_LOG(LogTemp, Log, TEXT("[BossZone] Enter: %s"), *Players->GetName());

    Multicast_OnBossZoneStateChanged(0.f, EnteredPlayers.Num(), ZoneType);

    CheckBossEnterCondition();
}

void ANBossZone::OnBoxEnd(UPrimitiveComponent*, AActor* OtherActor,
    UPrimitiveComponent*, int32)
{
    //서버에서 실행
    if (!HasAuthority())
        return;

    APlayerCharacter* Players = Cast<APlayerCharacter>(OtherActor);
    if (!Players)
        return;

    UE_LOG(LogTemp, Log, TEXT("[BossZone] OnBoxEnd BEFORE Remove / Player=%s / Entered=%d / Alive=%d / IsDead=%d"),
        *GetNameSafe(Players), EnteredPlayers.Num(), GetAlivePlayerCount(), Players->bIsDead ? 1 : 0);

    EnteredPlayers.Remove(Players);
    UE_LOG(LogTemp, Log, TEXT("[BossZone] OnBoxEnd AFTER Remove / Player=%s / Entered=%d"),
        *GetNameSafe(Players), EnteredPlayers.Num());

    UE_LOG(LogTemp, Log, TEXT("[BossZone] Exit: %s"), *Players->GetName());

    if (EnteredPlayers.Num() == 0)
    {
        UE_LOG(LogTemp, Log, TEXT("[BossZone] OnBoxEnd -> Hide(-2)"));
        Multicast_OnBossZoneStateChanged(-2.f, 0, ZoneType);
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[BossZone] OnBoxEnd -> Cancel(-1) / Remaining=%d"), EnteredPlayers.Num());
        Multicast_OnBossZoneStateChanged(-1.f, EnteredPlayers.Num(), ZoneType);
    }

    CheckBossEnterCondition();
    
}

//보스방 진입
void ANBossZone::StartBossEnter()
{
    if (!HasAuthority()) 
        return;
    if (!bBossZoneActive)
        return;

    //이미 시작 중이면 무시 (중복 방지)
    if (bIsTransition) 
        return;

    bIsTransition = true;

    //보스방 진입 카운트 시작
    GetWorldTimerManager().SetTimer(
        BossEnterTimerHandle,
        this,
        &ANBossZone::CompleteBossEnter,
        BossEnterTime,
        false
    );

    UE_LOG(LogTemp, Log, TEXT("[BossZone] Start"));
    // ── 모든 클라이언트에 Start 신호 ─────────────────────────
    Multicast_OnBossZoneStateChanged(BossEnterTime, EnteredPlayers.Num(), ZoneType);
}

//보스방 진입 취소
void ANBossZone::CancelBossEnter()
{
    if (!HasAuthority())
        return;

    if (!bIsTransition) 
        return; 

    //보스방 진입 카운트 리셋
    GetWorldTimerManager().ClearTimer(BossEnterTimerHandle);

    bIsTransition = false;

    UE_LOG(LogTemp, Warning, TEXT("[BossZone] Cancel"));
    // OnBoxEnd에서 이미 올바른 신호를 브로드캐스트하므로 여기서 중복 전송하지 않음
}

//보스존 입장
void ANBossZone::CompleteBossEnter()
{
    if (!HasAuthority()) 
        return;

    UE_LOG(LogTemp, Log, TEXT("[BossZone] COMPLETE"));

    // 보스맵 로드 (반드시 Block)
    UGameplayStatics::LoadStreamLevel(
        this,
        BossLevelName,
        true,
        true, //로딩 끝날 때까지 대기
        FLatentActionInfo()
    );

 
    //플레이어 수 계산
    int32 TotalPlayers = EnteredPlayers.Num();

    if (TotalPlayers <= 0)
        return;

    //플레이어 순서
    int32 Index = 0;

    //원형 형식(반지름)
    float Radius = 200.f;

    // 보스존 안에 들어온 플레이어만 이동
    for (ACharacter* Character : EnteredPlayers)
    {
        if (!Character) 
            continue;

        APlayerCharacter* Player = Cast<APlayerCharacter>(Character);
        if (!Player) 
            continue;

        //원형 배치 (각도 계산)
        float Angle = (360.f / TotalPlayers) * Index;
        float Rad = FMath::DegreesToRadians(Angle);

        //위치 계산
        FVector Offset = FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.f) * Radius;
        FVector SpawnLoc = BossSpawnLocation + Offset;
        
        //보스 쪽 바라보는 회전 방향
        FRotator LookAtRot = (BossSpawnLocation - SpawnLoc).Rotation();

        //플레이어 해당 좌표로 이동
        Player->TeleportTo(SpawnLoc, LookAtRot);

        Index++;
    }

    // 상태 초기화
    EnteredPlayers.Empty();
    bIsTransition = false;

    if (ZoneType == EBossZoneType::Exit)
    {
        Multicast_OnBossZoneStateChanged(-3.f, 0, ZoneType);
    }
}

// ─────────────────────────────────────────────────────────────────
//  Multicast RPC 구현
// ─────────────────────────────────────────────────────────────────
void ANBossZone::Multicast_OnBossZoneStateChanged_Implementation(float HoldTime, int32 PlayerCount, EBossZoneType InZoneType)
{
    // ListenServer / 싱글플레이어도 UI 표시해야 하므로 HasAuthority 체크 제거
    // DedicatedServer면 UI 위젯 자체가 없으므로 Broadcast해도 무해함
    UE_LOG(LogTemp, Log, TEXT("[BossZone] Multicast / HoldTime=%.1f / PlayerCount=%d / ZoneType=%d"),
        HoldTime, PlayerCount, static_cast<int32>(InZoneType));
    OnBossZoneStateChanged.Broadcast(HoldTime, PlayerCount, InZoneType);
}


void ANBossZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ANBossZone, bIsTransition);
    DOREPLIFETIME(ANBossZone, bBossZoneActive);
}

void ANBossZone::OnRep_Transition()
{
    UE_LOG(LogTemp, Log, TEXT("[BossZone] Transition State Changed: %d"), bIsTransition);

    // 여기서 UI 표시
}

void ANBossZone::ActivateBossZone()
{
    // 활성 상태는 서버가 관리하고, 클라이언트는 OnRep_BossZoneActive로 전달받음
    if (!HasAuthority())
        return;

    bBossZoneActive = true;
    OnRep_BossZoneActive();
}

void ANBossZone::DeActivateBossZone()
{
    // 비활성 보스존이 대기 중이던 전환을 완료하지 않도록 상태를 초기화
    if (!HasAuthority())
        return;

    GetWorldTimerManager().ClearTimer(BossEnterTimerHandle);
    EnteredPlayers.Empty();
    bIsTransition = false;
    bBossZoneActive = false;
    OnRep_BossZoneActive();
}

void ANBossZone::OnRep_BossZoneActive()
{
    // 활성 보스존은 플레이어 오버랩과 나이아가라 표시를 허용하고, 비활성 존은 숨김
    if (Box)
    {
        Box->SetCollisionEnabled(bBossZoneActive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    }

    if (NiagaraFX)
    {
        if (bBossZoneActive)
        {
            NiagaraFX->Activate(true);
        }
        else
        {
            NiagaraFX->Deactivate();
        }
    }
}

int32 ANBossZone::GetAlivePlayerCount() const
{
    int32 AliveCount = 0;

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

    return AliveCount;
}

void ANBossZone::RefreshEnteredPlayers()
{
    TArray<TObjectPtr<ACharacter>> ValidPlayers;

    for (ACharacter* Character : EnteredPlayers)
    {
        APlayerCharacter* Player = Cast<APlayerCharacter>(Character);
        if (!Player)
            continue;

        //플레이어가 죽으면
        if (Player->bIsDead)
            continue;

        ValidPlayers.Add(Player);
    }

    EnteredPlayers = ValidPlayers;
}

void ANBossZone::CheckBossEnterCondition()
{
    if (!HasAuthority())
        return;
    if (!bBossZoneActive)
        return;

    RefreshEnteredPlayers();

    const int32 AlivePlayers = GetAlivePlayerCount();
    const int32 CurrentPlayers = EnteredPlayers.Num();

	if (AlivePlayers <= 0)
	{
        CancelBossEnter();
        return;
    }

    if (CurrentPlayers >= AlivePlayers)
    {
        if (!bIsTransition)
        {
            StartBossEnter();
        }
    }
    else
    {
        if (bIsTransition)
        {
            CancelBossEnter();
            if (CurrentPlayers == 0)
            {
                Multicast_OnBossZoneStateChanged(-2.f, 0, ZoneType);
            }
            else
            {
                Multicast_OnBossZoneStateChanged(-1.f, CurrentPlayers, ZoneType);
            }
        }
    }
}
