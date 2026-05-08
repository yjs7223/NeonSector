// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AICharacterBase.h"
#include "GameFramework/Character.h"
#include "NAICharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(NAICharacter, Log, All);

UCLASS()
class PROJECT_N_API ANAICharacter : public AAICharacterBase
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ANAICharacter();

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
	float LoseTargetDistance = 1500.f;

	// 위 거리를 몇 초 이상 유지하면 타겟 해제할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float LoseTargetTime = 6.0f;

	// 현재 멀어짐 상태가 얼마나 유지됐는지 누적 시간
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	float OutOfRangeAccumulatedTime = 0.f;

	// 타겟을 잃어버리는 타이머 핸들
	FTimerHandle LoseSightTimerHandle;

	// 몇 초 동안 못 보면 타겟 해제할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float LoseSightTime = 4.f;

	void ResetLoseSightTimer();

	UFUNCTION()
	void HandleLoseSight();

	// 총 발사위치 지정 메시
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UStaticMeshComponent* GunFireMesh;

	// AI 총 발사 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* AIChrFireMontage = nullptr;

	// 총 발사 몽타주
	UPROPERTY(EditAnywhere)
	UAnimMontage* AIGunFireMontage = nullptr;

	UFUNCTION(Server, Reliable)
	void Server_AIFireMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_AIFireMontage();

public:
	// 근접 감지용 스피어
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	class USphereComponent* DetectSphere = nullptr;

	// 근접 감지 반경
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float DetectRadius = 700.f;

	UFUNCTION()
	void OnDetectSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	// 무기 스켈레탈 메시
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class USkeletalMeshComponent* GunMesh;

	UPROPERTY(EditAnywhere, Category = "AI")
	TSubclassOf<AActor> AIAmmoClass;

	//2026-03-13 죽었을때 상자 스폰
	UPROPERTY(EditAnywhere, Category = "Loot")
	TSubclassOf<class ANInteractCrate> LootCrateClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* FireSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* FootStepSound1 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* FootStepSound2 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* DeathSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundAttenuation* SoundAttenuation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float SoundVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float SoundPitch = 1.f;

	void PlayFootStepSound(class USoundCue* FootStepSound);

	UFUNCTION(Server, Reliable)
	void Server_FireAtTarget(AActor* TargetActor);

	void FireAtTarget(AActor* TargetActor);

public:
	UFUNCTION(Server, Reliable)
	void Server_DieMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_DieMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayDeathSound();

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
