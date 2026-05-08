// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AICharacterBase.h"
#include "GameFramework/Character.h"
#include "DroneAICharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(DroneAICharacter, Log, All);

UCLASS()
class PROJECT_N_API ADroneAICharacter : public AAICharacterBase
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ADroneAICharacter();

	// 폰 센싱 컴포넌트
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	class UPawnSensingComponent* PSensingComp;

	// 시야 감지 시 호출해줄 함수
	UFUNCTION()
	void OnSeePawn(APawn* SeenPawn);

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "AI")
	bool IsDie = false;

public:
	// 폭발 나이아가라 에셋
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boom")
	class UNiagaraSystem* BoomEffectAsset;

	// 캐릭터에 미리 붙여둘 나이아가라 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boom")
	class UNiagaraComponent* BoomNiagaraComp;

	UFUNCTION(BlueprintCallable)
	void SetTargetEffectActive(bool bActive);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SetTargetEffectActive(bool bActive);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone|Sound")
	class USoundCue* TargetFoundSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone|Sound")
	class USoundCue* ExplosionSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone|Sound")
	class USoundAttenuation* SoundAttenuation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone|Sound")
	float SoundVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone|Sound")
	float SoundPitch = 1.f;

	UPROPERTY()
	class UAudioComponent* TargetFoundAudioComponent = nullptr;

	void PlayTargetFoundSound();
	void StopDroneSounds();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_StopDroneSounds();

public:
	// 타겟을 잡았을 때 자폭 카운트 시작
	void StartSelfDestructTimer();

	// 실제 자폭 처리
	void ExplodeAndDestroy();

	UFUNCTION()
	void DestroyDroneActor();

	void HideDroneAfterDeath();

	// 폭발 이펙트 멀티캐스트 
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayExplosionEffectAt(FVector_NetQuantize EffectLocation, FRotator EffectRotation);

	// 자폭 타이머 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Explosion")
	float SelfDestructDelay = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Explosion")
	float ExplosionRadius = 250.0f;

	// 폭발용 나이아가라 에셋
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Explosion")
	class UNiagaraSystem* ExplosionEffectAsset;

	// 자폭 타이머가 이미 시작됐는지`
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Explosion")
	bool bSelfDestructStarted = false;

	// 자폭 타이머 핸들
	FTimerHandle SelfDestructTimerHandle;

	FTimerHandle DestroyAfterDeathTimerHandle;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIDieMontage = nullptr;

	UFUNCTION(Server, Reliable)
	void Server_DieMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_DieMontage();

	void DisableAllCollisionsOnDeath();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_DisableAllCollisionsOnDeath();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
};
