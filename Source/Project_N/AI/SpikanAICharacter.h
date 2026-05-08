// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AICharacterBase.h"
#include "GameFramework/Character.h"
#include "SpikanAICharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(SpikanAICharacter, Log, All);

UCLASS()
class PROJECT_N_API ASpikanAICharacter : public AAICharacterBase
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ASpikanAICharacter();

	// 폰 센싱 컴포넌트
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	class UPawnSensingComponent* PSensingComp;

	// 시야 감지 시 호출해줄 함수
	UFUNCTION()
	void OnSeePawn(APawn* SeenPawn);

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "AI")
	bool IsDie = false;

	// 타겟을 잃어버리는 기준 거리
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float LoseTargetDistance = 1200.f;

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
	float LoseSightTime = 15.f;

	void ResetLoseSightTimer();

	UFUNCTION()
	void HandleLoseSight();

	bool IsValidCombatTarget(AActor* TargetActor) const;
	bool SetCombatTarget(class UBlackboardComponent* BlackBoard, AActor* NewTarget);

	//2026-03-13 죽었을때 상자 스폰
	UPROPERTY(EditAnywhere, Category = "Loot")
	TSubclassOf<class ANInteractCrate> LootCrateClass;

public:
	// 브레스 나이아가라 에셋
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breath")
	class UNiagaraSystem* BreathEffectAsset;

	// 캐릭터에 미리 붙여둘 나이아가라 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Breath")
	class UNiagaraComponent* BreathNiagaraComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* BreathMontage = nullptr;

	// 공격 애니메이션 호출
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "AI")
	void Server_PlayRandomAttack();

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "AI")
	void Multicast_PlayRandomAttack();

	// 브레스 시작
	UFUNCTION(BlueprintCallable, Category = "Breath")
	void StartBreathEffect();

	// 브레스 종료
	UFUNCTION(BlueprintCallable, Category = "Breath")
	void StopBreathEffect();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* AttackSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* DeathSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundAttenuation* SoundAttenuation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float SoundVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float SoundPitch = 1.f;

	void PlayAttackSound();

	void FaceTargetActor(AActor* TargetActor);
	void UpdateAttackFacing(float DeltaTime);
	void ScheduleClearAttackFocus();

	UFUNCTION()
	void ClearAttackFocus();

	UFUNCTION()
	void StopAttackFacing();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Attack")
	float AttackFocusClearDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Attack")
	float AttackTurnInterpSpeed = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Attack")
	float PostAttackFacingDuration = 0.8f;

	UPROPERTY()
	AActor* AttackFacingTarget = nullptr;

	bool bAttackFacingActive = false;

	FTimerHandle AttackFocusClearTimerHandle;
	FTimerHandle StopAttackFacingTimerHandle;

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
