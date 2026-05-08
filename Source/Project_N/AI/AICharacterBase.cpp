#include "AICharacterBase.h"

#include "EngineUtils.h"
#include "PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "../Actor/AmmoActor.h"

DEFINE_LOG_CATEGORY(AIBase)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(AIBase, Warning, TEXT(FMT), ##__VA_ARGS__);

AAICharacterBase::AAICharacterBase()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AAICharacterBase::BeginPlay()
{
    Super::BeginPlay();

    // 서버에서만 최종 체력 보정
    if (HasAuthority())
    {
        ApplyHPScaleByPlayerCount();
    }

    UpdateHPBar();
}

int32 AAICharacterBase::GetPlayerCount() const
{
    int32 PlayerCount = 0;
    UWorld* World = GetWorld();

    if (!IsValid(World))
    {
        return 0;
    }

    for (TActorIterator<APlayerCharacter> It(World); It; ++It)
    {
        APlayerCharacter* PlayerChr = *It;
        if (!IsValid(PlayerChr))
        {
            continue;
        }

        ++PlayerCount;
    }

    return PlayerCount;
}

void AAICharacterBase::ApplyHPScaleByPlayerCount()
{
    if (bHasAppliedPlayerCountScale)
    {
        return;
    }

    bHasAppliedPlayerCountScale = true;

    const int32 PlayerCount = GetPlayerCount();

    // 자식 AI가 생성자에서 넣은 MaxHP를 기준으로 2명 이상이면 1.8배
    if (PlayerCount >= 2)
    {
        MaxHP *= TwoPlayerHPMultiplier;
    }

    // 시작 HP를 최종 MaxHP에 맞춤
    HP = MaxHP;

    //CUSTOM_LOG("[%s] PlayerCount=%d, MaxHP=%.1f, HP=%.1f", *GetName(), PlayerCount, MaxHP, HP);
}

void AAICharacterBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAICharacterBase, MaxHP);
    DOREPLIFETIME(AAICharacterBase, HP);
}

float AAICharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (HP <= 0.f || DamageAmount <= 0.f)
    {
        return 0.f;
    }

    Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

    UpdateHPBar();

    bool bCritical = false;
    if (AAmmoActor* Ammo = Cast<AAmmoActor>(DamageCauser))
    {
        bCritical = Ammo->bPendingCritical;
    }
    const FVector HeadLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f);
    Multicast_OnDamaged(DamageAmount, HeadLocation, bCritical);

    return DamageAmount;
}

void AAICharacterBase::OnRep_HP()
{
    OnAIHPChanged.Broadcast(HP, MaxHP);
}

void AAICharacterBase::UpdateHPBar()
{
    OnAIHPChanged.Broadcast(HP, MaxHP);
}

void AAICharacterBase::Multicast_OnDamaged_Implementation(float DamageAmount, FVector WorldLocation, bool bCritical)
{
    OnAIHPChanged.Broadcast(HP, MaxHP);
    OnAIDamaged.Broadcast(DamageAmount, WorldLocation, bCritical);
}
