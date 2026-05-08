// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../Data/AmmoDataAsset.h"
#include "AmmoActor.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(AmmoActor, Log, All);

UCLASS()
class PROJECT_N_API AAmmoActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AAmmoActor();

	// 총알 모형
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	class UStaticMeshComponent* AmmoMesh;

	// 총알 능력치
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	FAmmoInfo AmmoStatData;

	// 데이터 에셋
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UAmmoDataAsset> AmmoDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo")
	EAmmoType AmmoType = EAmmoType::None;

	// 충돌 콜리전
	UPROPERTY(VisibleAnywhere)
	class USphereComponent* CollisionSphere = nullptr;

	// 총알 이펙트
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	class UStaticMeshComponent* AmmoMeshVFX;

public:
	UFUNCTION()
	void ApplyAmmoData(EAmmoType NewType);

	// 발사체의 이동을 담당할 컴포넌트
	UPROPERTY(VisibleAnywhere, Category = "Movement")
	class UProjectileMovementComponent* MovementComp;

	// 총알 제거 함수
	void Die();

	void Fire(const FVector& ShootDir);
	void AddIgnoredActor(AActor* ActorToIgnore);

	// 피격 판정 시 발사자 발사 순간 위치를 참조하기 위한 값
	UFUNCTION(BlueprintCallable)
	FVector GetShotOrigin() const { return ShotOrigin; }

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float OverrideDamage = -1.f;

	UFUNCTION(BlueprintCallable)
	void SetOverrideDamage(float InDamage);

	void ConfigureDelayedVisualReveal(float InRevealTravelDistance);

	bool bPendingCritical = false;

	UFUNCTION()
	void OnRep_RevealTravelDistance();

protected:
	// 총알이 실제로 발사된 순간의 월드 좌표
	UPROPERTY(VisibleAnywhere, Category = "Ammo")
	FVector ShotOrigin = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category = "Ammo")
	FVector LastTraceLocation = FVector::ZeroVector;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> ExtraIgnoredActors;

	bool bHasProcessedHit = false;

	UPROPERTY(ReplicatedUsing = OnRep_RevealTravelDistance)
	float RevealTravelDistance = 0.f;

	bool bVisualRevealPending = false;
	FVector HiddenVisualStartLocation = FVector::ZeroVector;

	bool ShouldIgnoreHitActor(const AActor* OtherActor) const;
	bool CanDamageActor(const AActor* OtherActor) const;
	void AddShooterIgnoredActors(FCollisionQueryParams& QueryParams) const;
	void AddShooterMoveIgnoredActors();
	bool ProcessAmmoHit(AActor* OtherActor);
	void TraceMovementSegment();
	void SetAmmoVisualHidden(bool bHidden);
	void UpdateDelayedVisualReveal();

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnAmmoBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnAmmoHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
};
