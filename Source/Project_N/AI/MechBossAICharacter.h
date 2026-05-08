// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AICharacterBase.h"
#include "PlayerCharacter.h"
#include "GameFramework/Character.h"
#include "MechBossAICharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(MechBossAICharacter, Log, All);


// HP 변경 (CurrentHP, MaxHP)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossHPChanged, float, CurrentHP, float, MaxHP);

// 페이즈 전환 시작 — 넉 진입 시점 (HP=4000, 변신 시작)
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossPhaseTransitionStarted);

// 페이즈 2 활성화 완료 — Roar 끝난 시점
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossPhase2Activated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossIntroFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossDied);

UCLASS()
class PROJECT_N_API AMechBossAICharacter : public AAICharacterBase
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AMechBossAICharacter();

	// 폰 센싱 컴포넌트
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	class UPawnSensingComponent* PSensingComp;

	// 시야 감지 시 호출해줄 함수
	UFUNCTION()
	void OnSeePawn(APawn* SeenPawn);

public:
	// 근접 감지용 스피어
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	class USphereComponent* DetectSphere = nullptr;

	// 근접 감지 반경
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float DetectRadius = 1200.f;

	UFUNCTION()
	void OnDetectSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "AI")
	bool IsDie = false;

	// 타겟을 잃어버리는 기준 거리
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float LoseTargetDistance = 1500.f;

	// 위 거리를 몇 초 이상 유지하면 타겟 해제할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float LoseTargetTime = 10.0f;

	// 현재 멀어짐 상태가 얼마나 유지됐는지 누적 시간
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	float OutOfRangeAccumulatedTime = 0.f;

	// 타겟을 잃어버리는 타이머 핸들
	FTimerHandle LoseSightTimerHandle;

	// 몇 초 동안 못 보면 타겟 해제할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float LoseSightTime = 10.f;

	void ResetLoseSightTimer();

	UFUNCTION()
	void HandleLoseSight();

public:
	// AI 공격 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrAttackMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrAttackMontage2 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrAttackMontage3 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrAttackMontage4 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrAttackMontage5 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrAttackMontage6 = nullptr;

	// 공격 애니메이션 호출
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "AI")
	void Server_PlayDefaultAttack();

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "AI")
	void Multicast_PlayDefaultAttack(int32 AttackIndex);

	// 총 발사위치 지정 메시
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UStaticMeshComponent* GunFireMesh;

	UPROPERTY(EditAnywhere, Category = "AI")
	TSubclassOf<AActor> AIAmmoClass;

	// 죽었을때 상자 스폰
	UPROPERTY(EditAnywhere, Category = "Loot")
	TSubclassOf<class ANInteractCrate> LootCrateClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* FootStepSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* AttackSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* LightningSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* FireSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* ReloadSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* KnockSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* RoarSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* DeathSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundCue* ExplosionSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	class USoundAttenuation* SoundAttenuation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	float SoundVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Sound")
	float SoundPitch = 1.f;

	void PlayFootStepSound();
	void PlayAttackSound();
	void PlayReloadSound();
	void PlayKnockSound();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayLightningSound(FVector SoundLocation);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayFireSound(FVector SoundLocation);

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIHitMontage = nullptr;

	UFUNCTION(Server, Reliable)
	void Server_HitMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_HitMontage();

	UFUNCTION(Server, Reliable)
	void Server_DieMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_DieMontage();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIDieMontage = nullptr;

	void DisableAllCollisionsOnDeath();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_DisableAllCollisionsOnDeath();

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Knock")
	UAnimMontage* KnockMontage;

	UPROPERTY(Replicated)
	bool bIsKnocked = false;

	UPROPERTY(ReplicatedUsing = OnRep_KnockAt4000)
	bool bHasTriggeredKnockAt4000 = false;

	UFUNCTION()
	void OnRep_KnockAt4000();

	// 마지막 그로기 이후 생성되는 보호막
	UPROPERTY(ReplicatedUsing = OnRep_Shield, VisibleAnywhere, BlueprintReadOnly, Category = "Boss")
	float Shield = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss")
	float MaxShield = 1000.f;

	UFUNCTION()
	void OnRep_Shield();

	virtual void OnRep_HP() override;

	// 1000 체력 구간에서 최종 그로기 + 보호막 생성 여부
	UPROPERTY(ReplicatedUsing = OnRep_FinalShieldPhase, VisibleAnywhere, BlueprintReadOnly, Category = "Boss")
	bool bHasActivatedFinalShieldPhase = false;

	UFUNCTION()
	void OnRep_FinalShieldPhase();

	// 현재 그로기가 최종 그로기인지 체크
	UPROPERTY(Replicated)
	bool bIsFinalKnockState = false;

	// 최종 보호막 제한시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|FinalShield")
	float FinalShieldDuration = 30.f;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Boss|FinalShield")
	bool bFinalShieldBrokenInTime = false;

	UPROPERTY(ReplicatedUsing = OnRep_FinalShieldTimerActive, VisibleAnywhere, BlueprintReadOnly, Category = "Boss|FinalShield")
	bool bFinalShieldTimerActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|FinalShield")
	bool bFinalShieldFailed = false;

	UFUNCTION()
	void OnRep_FinalShieldTimerActive();

	FTimerHandle FinalShieldFailTimerHandle;
	FTimerHandle FinalShieldDestroyTimerHandle;

	// 최종 보호막 성공/실패 처리
	UFUNCTION()
	void HandleFinalShieldFail();

	UFUNCTION()
	void HandleFinalShieldBreakSuccess();

	UFUNCTION()
	void DestroyBossAfterRoar();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_StopBossAndPlayRoar();

	UFUNCTION()
	void EndFinalKnockState();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayFinalKnockRecover();

	// 나이아가라 에셋
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FinalKnock")
	class UNiagaraSystem* FinalKnockEffectAsset;

	// 캐릭터에 미리 붙여둘 나이아가라 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FinalKnock")
	class UNiagaraComponent* FinalKnockNiagaraComp;

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_FinalKnockEffectActive(bool bActive);

	// 폭발용 나이아가라 에셋
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	class UNiagaraSystem* ExplosionEffectAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	float ExplosionRadius = 6000.0f;

	// 폭발 이펙트 멀티캐스트 
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayExplosionEffect();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|UI")
	class UWidgetComponent* ShieldBarWidgetComponent;

	UPROPERTY()
	class UProgressBar* ShieldProgressBar;

	void InitShieldBarWidget();
	void UpdateShieldBar();
	void SetShieldBarVisible(bool bVisible);

	FTimerHandle KnockEndTimerHandle;

	UFUNCTION(Server, Reliable)
	void Server_PlayKnockMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayKnockMontage();

	void StopMovementForKnockState();
	void RestoreMovementAfterKnockState();
	void EndKnockState();

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Roar")
	UAnimMontage* RoarMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Material")
	UMaterialInterface* ChangedMaterial0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Material")
	UMaterialInterface* ChangedMaterial1;

	// 변경할 머티리얼 슬롯 인덱스
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Material")
	int32 MaterialElementIndex0 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Material")
	int32 MaterialElementIndex1 = 1;

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayRoarAndChangeMaterial();

	FTimerHandle RoarEndTimerHandle;

	void FinishRoarState();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Boss")
	bool bIsPhase2 = false;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2")
	TSubclassOf<class AMechBossDamageActor> Phase2DamageZoneClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2")
	int32 Attack4ZoneSpawnCount = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2")
	float Attack4SpawnMinRadius = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2")
	float Attack4SpawnMaxRadius = 1000.f;

	UFUNCTION(Server, Reliable)
	void Server_SpawnAttack4DamageZones();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2|Attack3")
	float Attack3LightningInterval = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2|Attack3")
	int32 Attack3LightningSpawnCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2|Attack3")
	float Attack3LightningStartDistance = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase2|Attack3")
	float Attack3LightningStepDistance = 250.f;

	FTimerHandle Attack3LightningTimerHandle;

	int32 CurrentAttack3LightningIndex = 0;

	void SpawnNextAttackLightning();

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Phase2|Lightning")
	int32 CurrentLightningPatternIndex = 3;

	void StartLightningPattern(int32 InPatternIndex);

	UFUNCTION(Server, Reliable)
	void Server_StartLightningPattern(int32 InPatternIndex);

	UFUNCTION(Server, Reliable)
	void Server_BeginAttack6Mode();

	UFUNCTION(Server, Reliable)
	void Server_EndAttack6Mode();

	void ApplyAttack6Mode();
	void RestoreDefaultAttackMode();

	FTimerHandle AutoFireTimerHandle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Attack6")
	float Attack6FireInterval = 0.3f;

	UFUNCTION(Server, Reliable)
	void Server_StartAutoFire();

	UFUNCTION(Server, Reliable)
	void Server_StopAutoFire();

	void HandleAutoFire();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Attack")
	float DefaultAttackRange = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Attack")
	float DefaultMoveToDistance = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Attack")
	float Attack6AttackRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Attack")
	float Attack6MoveToDistance = 1000.f;

	// 2초 뒤 자동 사격을 종료하는 타이머
	FTimerHandle AutoFireForceStopTimerHandle;

	// 종료 처리 함수
	UFUNCTION()
	void ForceStopAutoFire();

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadOnly, Category = "Intro")
	bool bIntroFinished = false;

	UFUNCTION(BlueprintCallable, Category = "Intro")
	void SetIntroFinished(bool bNewIntroFinished);

	UFUNCTION()
	void ChangeTargetAfterAttack();

	APlayerCharacter* FindNextTargetActor() const;

	void EnsureBossCombatState(class AAIController* AIController, class UBlackboardComponent* Blackboard);

public:

	UPROPERTY(BlueprintAssignable, Category = "Boss|Delegates")
	FOnBossHPChanged OnBossHPChanged;

	UPROPERTY(BlueprintAssignable, Category = "Boss|Delegates")
	FOnBossPhaseTransitionStarted OnBossPhaseTransitionStarted;

	UPROPERTY(BlueprintAssignable, Category = "Boss|Delegates")
	FOnBossPhase2Activated OnBossPhase2Activated;

	UPROPERTY(BlueprintAssignable, Category = "Boss|Delegates")
	FOnBossIntroFinished OnBossIntroFinished;

	UPROPERTY(BlueprintAssignable, Category = "Boss|Delegates")
	FOnBossDied OnBossDied;


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
};
