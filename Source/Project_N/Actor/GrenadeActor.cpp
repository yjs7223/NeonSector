#include "GrenadeActor.h"

#include "NiagaraComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundCue.h"

DEFINE_LOG_CATEGORY(LogGrenadeActor)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(LogGrenadeActor, Warning, TEXT(FMT), ##__VA_ARGS__);

AGrenadeActor::AGrenadeActor()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	SetReplicateMovement(true);

	bExploded = false;

	// 충돌 컴포넌트 생성
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);

	// 충돌 반경 설정
	CollisionSphere->InitSphereRadius(15.f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->SetNotifyRigidBodyCollision(true);

	// 메시 생성
	GrenadeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMesh"));
	GrenadeMesh->SetupAttachment(CollisionSphere);
	GrenadeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 포물선 이동 컴포넌트 생성
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 1500.f;
	ProjectileMovement->MaxSpeed = 1500.f;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.4f;
	ProjectileMovement->Friction = 0.2f;

	// 연기 이펙트 컴포넌트
	TrailNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailNiagaraComponent"));
	TrailNiagaraComponent->SetupAttachment(RootComponent);
	TrailNiagaraComponent->bAutoActivate = true;
	TrailNiagaraComponent->SetRelativeLocation(FVector(0.f, 0.f, 10.f));
	TrailNiagaraComponent->SetRelativeScale3D(FVector(2.f, 2.f, 2.f));

	// 기본값
	ExplosionRadius = 400.f;
	ExplosionDamage = 100.f;
	FuseTime = 2.5f;

	OwnerPawn = nullptr;
}

void AGrenadeActor::BeginPlay()
{
	Super::BeginPlay();

	// 충돌 이벤트 바인딩
	if (CollisionSphere)
	{
		CollisionSphere->OnComponentHit.AddDynamic(this, &AGrenadeActor::OnGrenadeHit);
	}

	// 폭발 타이머는 서버에서만 설정
	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(FuseTimerHandle, this, &AGrenadeActor::Explode, FuseTime, false);
	}
}

void AGrenadeActor::SetOwnerPawn(APawn* InOwnerPawn)
{
	OwnerPawn = InOwnerPawn;
	SetOwner(InOwnerPawn);
}

void AGrenadeActor::SetExplosionDamage(float InExplosionDamage)
{
	ExplosionDamage = FMath::Max(0.f, InExplosionDamage);
}

void AGrenadeActor::ThrowInDirection(const FVector& ThrowVelocity)
{
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = ThrowVelocity;
	}
}

void AGrenadeActor::OnGrenadeHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// 지금은 충돌 즉시 폭발하지 않고, 타이머형 수류탄으로 둔다.
	// 나중에 충돌 즉시 폭발형으로 바꾸고 싶으면 여기서 Explode() 호출
}

void AGrenadeActor::Explode()
{
	// 서버에서만 폭발 처리
	if (!HasAuthority())
	{
		return;
	}

	// 중복 폭발 방지
	if (bExploded)
	{
		return;
	}

	bExploded = true;

	// 폭발 범위 디버그 스피어
	//DrawDebugSphere(
	//	GetWorld(),
	//	GetActorLocation(),
	//	ExplosionRadius,
	//	24,
	//	FColor::Red,
	//	false,
	//	2.0f,
	//	0,
	//	2.0f
	//);

	// 폭발 직전에 비행 중 연기 이펙트 끄기
	if (TrailNiagaraComponent)
	{
		TrailNiagaraComponent->Deactivate();
	}

	// 폭발 이펙트/사운드를 모든 클라이언트에 재생
	Multicast_PlayExplosionEffect();

	// 무시할 액터 목록
	TArray<AActor*> IgnoredActors;

	// 던진 자기 자신에게 맞지 않게 OwnerPawn 무시
	//if (OwnerPawn)
	//{
	//	IgnoredActors.Add(OwnerPawn);
	//}

	// 범위 데미지 적용
	UGameplayStatics::ApplyRadialDamage(
		this,
		ExplosionDamage,
		GetActorLocation(),
		ExplosionRadius,
		UDamageType::StaticClass(),
		IgnoredActors,
		this,
		OwnerPawn ? OwnerPawn->GetController() : nullptr,
		true
	);

	//CUSTOM_LOG("Grenade Exploded: Damage=%.1f Radius=%.1f", ExplosionDamage, ExplosionRadius);

	Destroy();
}

void AGrenadeActor::Multicast_PlayExplosionEffect_Implementation()
{
	// 나이아가라 이펙트 재생
	if (ExplosionEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(),
			ExplosionEffect,
			GetActorLocation(),
			FRotator::ZeroRotator,
			FVector(1.f),
			true
		);
	}

	// 폭발 사운드 재생
	if (ExplosionSoundCue)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			ExplosionSoundCue,
			GetActorLocation(),
			1.f,
			1.f,
			0.f,
			ExplosionSoundAttenuation
		);
	}
}

void AGrenadeActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGrenadeActor, bExploded);
}
