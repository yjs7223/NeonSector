#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AICharacterBase.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(AIBase, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAIHPChanged, float, CurrentHP, float, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAIDamaged, float, DamageAmount, FVector, WorldLocation, bool, bCritical);

UCLASS()
class PROJECT_N_API AAICharacterBase : public ACharacter
{
    GENERATED_BODY()
public:
    AAICharacterBase();

    UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "AI|Stats")
    float MaxHP = 100.f;

    UPROPERTY(ReplicatedUsing = OnRep_HP, EditAnywhere, BlueprintReadWrite, Category = "AI|Stats")
    float HP = 100.f;

    UFUNCTION()
    virtual void OnRep_HP();

    UPROPERTY(BlueprintAssignable)
    FOnAIHPChanged OnAIHPChanged;

    UPROPERTY(BlueprintAssignable)
    FOnAIDamaged OnAIDamaged;

    UFUNCTION(NetMulticast, Reliable)
    void Multicast_OnDamaged(float DamageAmount, FVector WorldLocation, bool bCritical);

    void UpdateHPBar();

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
    FName QuestTargetId;   // 특정 적 처치할때 사용 - 예)근접 적 Enemy_Melee

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
    FName QuestCategory;   // 모든 적 처치할때 사용 - 예) Enemy

    // 2인 플레이 시 체력 배율
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Stats")
    float TwoPlayerHPMultiplier = 1.8f;

    // 중복 배율 적용 방지
    bool bHasAppliedPlayerCountScale = false;

    virtual void BeginPlay() override;

    // 현재 살아있는 플레이어 수 확인
    int32 GetPlayerCount() const;

    // 플레이어 수에 맞춰 체력 적용
    void ApplyHPScaleByPlayerCount();

public:
    virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;
};