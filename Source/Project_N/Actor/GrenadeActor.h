#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrenadeActor.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogGrenadeActor, Log, All);

UCLASS()
class PROJECT_N_API AGrenadeActor : public AActor
{
	GENERATED_BODY()

public:
	AGrenadeActor();

protected:
	virtual void BeginPlay() override;

	// 수류탄 메시
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade")
	class UStaticMeshComponent* GrenadeMesh;

	// 충돌 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade")
	class USphereComponent* CollisionSphere;

	// 포물선 이동을 위한 ProjectileMovement
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade")
	class UProjectileMovementComponent* ProjectileMovement;

	// 폭발 반경
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Damage")
	float ExplosionRadius;

	// 기본 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Damage")
	float ExplosionDamage;

	// 폭발까지 걸리는 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Timer")
	float FuseTime;

	// 수류탄이 날아가는 동안 계속 보일 연기 이펙트 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade|Effect")
	class UNiagaraComponent* TrailNiagaraComponent;

	// 비행 중 사용할 연기 나이아가라 에셋
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Effect")
	class UNiagaraSystem* TrailNiagara;

	// 폭발 이펙트
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Effect")
	class UParticleSystem* ExplosionEffect;

	// 폭발 사운드
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Effect")
	class USoundCue* ExplosionSoundCue;

	// 폭발 사운드 거리 감쇠
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade|Effect")
	class USoundAttenuation* ExplosionSoundAttenuation;

	// 이미 폭발했는지 체크
	UPROPERTY(Replicated)
	bool bExploded;

	// 던진 플레이어를 기록해 자기 자신 무시 등에 사용
	UPROPERTY()
	APawn* OwnerPawn;

	FTimerHandle FuseTimerHandle;

	// 일정 시간 후 호출되는 폭발 함수
	UFUNCTION()
	void Explode();

	// 충돌 이벤트
	UFUNCTION()
	void OnGrenadeHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// 모든 클라이언트에게 폭발 이펙트 재생
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayExplosionEffect();

public:
	// 수류탄을 던진 사람 저장
	void SetOwnerPawn(APawn* InOwnerPawn);

	// 등급 계산까지 반영된 최종 폭발 데미지 설정
	void SetExplosionDamage(float InExplosionDamage);

	// 이동 방향 설정
	void ThrowInDirection(const FVector& ThrowVelocity);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
