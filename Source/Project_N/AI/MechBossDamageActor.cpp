// Fill out your copyright notice in the Description page of Project Settings.


#include "MechBossDamageActor.h"

#include "NiagaraComponent.h"
#include "PlayerCharacter.h"
#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AMechBossDamageActor::AMechBossDamageActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = RootComp;

	DamageSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DamageSphere"));
	DamageSphere->SetupAttachment(RootComponent);
	DamageSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DamageSphere->SetCollisionObjectType(ECC_WorldDynamic);
	DamageSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	DamageSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	NiagaraComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComp"));
	NiagaraComp->SetupAttachment(RootComponent);

	DamageRadius = 100.f;
	DamageSphere->SetSphereRadius(DamageRadius);
}

void AMechBossDamageActor::ApplyTickDamage()
{
	if (!HasAuthority())
	{
		return;
	}

	TArray<AActor*> OverlapActors;
	DamageSphere->GetOverlappingActors(OverlapActors, APlayerCharacter::StaticClass());

	for (AActor* HitActor : OverlapActors)
	{
		APlayerCharacter* Player = Cast<APlayerCharacter>(HitActor);
		if (!Player)
		{
			continue;
		}

		UE_LOG(LogTemp, Warning, TEXT("DamageZone Hit Player: %s"), *Player->GetName());

		UGameplayStatics::ApplyDamage(
			Player,
			DamagePerTick,
			GetInstigatorController(),
			this,
			UDamageType::StaticClass()
		);
	}
}

void AMechBossDamageActor::StartDamageTick()
{
	GetWorldTimerManager().SetTimer(
		DamageTickTimerHandle,
		this,
		&AMechBossDamageActor::ApplyTickDamage,
		TickInterval,
		true
	);
}

// Called when the game starts or when spawned
void AMechBossDamageActor::BeginPlay()
{
	Super::BeginPlay();
	
	DamageSphere->SetSphereRadius(DamageRadius);

	// 디버그 스피어 표시
	//DrawDebugSphere(
	//	GetWorld(),
	//	GetActorLocation(),   // 중심 위치
	//	DamageRadius,         // 반지름
	//	24,                   // 선 분할 개수
	//	FColor::Red,          // 색상
	//	false,                // persistent lines 여부
	//	ZoneLifetime,                 // 유지 시간
	//	0,
	//	3.0f                  // 선 두께
	//);

	// 장판 액터는 일정 시간 후 제거
	SetLifeSpan(ZoneLifetime);

	// 데미지는 서버에서만 처리
	if (HasAuthority())
	{
		StartDamageTick();
	}
}

// Called every frame
void AMechBossDamageActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

