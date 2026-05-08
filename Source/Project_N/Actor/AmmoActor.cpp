// Fill out your copyright notice in the Description page of Project Settings.

#include "AmmoActor.h"

#include "NiagaraComponent.h"
#include "PlayerCharacter.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NInteractCrate.h"
#include "Project_N/AI/AICharacterBase.h"
#include "Project_N/AI/AISpawnerActor.h"

DEFINE_LOG_CATEGORY(AmmoActor)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(AmmoActor, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
AAmmoActor::AAmmoActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	SetReplicateMovement(true);

	// 충돌 컴포넌트
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->SetSphereRadius(30.f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionSphere->SetGenerateOverlapEvents(true);
	CollisionSphere->SetNotifyRigidBodyCollision(true);

	// 총알 메쉬
	AmmoMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AmmoMesh"));
	AmmoMesh->SetIsReplicated(true);
	AmmoMesh->SetupAttachment(RootComponent);
	AmmoMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	AmmoMesh->SetRelativeScale3D(FVector(5.f, 5.f, 5.f));
	AmmoMesh->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));

	// 발사체 컴포넌트
	MovementComp = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("MovementComp"));
	MovementComp->UpdatedComponent = CollisionSphere;
	
	// 중력 X
	MovementComp->ProjectileGravityScale = 0.f;
	MovementComp->bSweepCollision = true;
	MovementComp->bForceSubStepping = true;
	MovementComp->MaxSimulationTimeStep = 0.016f;
	MovementComp->MaxSimulationIterations = 8;

	AmmoMeshVFX = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AmmoMeshVFX"));
	AmmoMeshVFX->SetIsReplicated(true);
	AmmoMeshVFX->SetupAttachment(RootComponent);
}

void AAmmoActor::ApplyAmmoData(EAmmoType NewType)
{
	AmmoStatData.AmmoType = NewType;

	if (!AmmoDataAsset)
	{
		//CUSTOM_LOG("AmmoDataAsset is Null")
	}

	// 메쉬
	if (AmmoMesh && NewType != EAmmoType::None)
	{
		if (UStaticMesh* Mesh = AmmoDataAsset->GetAmmoMesh(NewType))
		{
			AmmoMesh->SetStaticMesh(Mesh);
		}
	}

	// 데미지
	float Damage = 0.f;
	if (AmmoDataAsset->GetAmmoDamage(NewType, Damage))
	{
		AmmoStatData.Damage = Damage;
	}

	// 관통력
	int32 Penetration = 0;
	if (AmmoDataAsset->GetAmmoPenetratingPower(NewType, Penetration))
	{
		AmmoStatData.PenetratingPower = Penetration;
	}

	// 총알 속도
	float Speed = 0.f;
	if (AmmoDataAsset->GetAmmoBulletSpeed(NewType, Speed))
	{
		AmmoStatData.BulletSpeed = Speed;
	}

	if (MovementComp)
	{
		MovementComp->InitialSpeed = AmmoStatData.BulletSpeed;
		MovementComp->MaxSpeed = AmmoStatData.BulletSpeed;

		// 이미 발사 방향이 세팅된 뒤 ApplyAmmoData를 호출하는 경우도 있으니 현재 방향 유지하면서 크기만 Speed로 맞춰줌
		const FVector CurrentDir = MovementComp->Velocity.GetSafeNormal();
		if (!CurrentDir.IsNearlyZero())
		{
			MovementComp->Velocity = CurrentDir * AmmoStatData.BulletSpeed;
		}
	}
}

void AAmmoActor::Die()
{
	Destroy();
}

void AAmmoActor::AddIgnoredActor(AActor* ActorToIgnore)
{
	if (!IsValid(ActorToIgnore))
	{
		return;
	}

	ExtraIgnoredActors.AddUnique(ActorToIgnore);

	if (IsValid(CollisionSphere))
	{
		CollisionSphere->IgnoreActorWhenMoving(ActorToIgnore, true);
	}
}

void AAmmoActor::Fire(const FVector& ShootDir)
{
	if (!MovementComp)
	{
		return;
	}

	// 방향 정규화
	const FVector Dir = ShootDir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		return;
	}

	// ApplyAmmoData에서 채운 스피드 사용
	const float Speed = AmmoStatData.BulletSpeed;
	if (Speed > 0.f)
	{
		MovementComp->InitialSpeed = Speed;
		MovementComp->MaxSpeed = Speed;
	}

	// 피격 로그에서 사용하기 위해 발사 시점 위치를 고정 저장
	ShotOrigin = GetActorLocation();
	LastTraceLocation = ShotOrigin;

	// 실제 발사
	MovementComp->Velocity = Dir * MovementComp->InitialSpeed;
}

void AAmmoActor::ConfigureDelayedVisualReveal(float InRevealTravelDistance)
{
	RevealTravelDistance = FMath::Max(0.f, InRevealTravelDistance);
	HiddenVisualStartLocation = GetActorLocation();
	bVisualRevealPending = RevealTravelDistance > KINDA_SMALL_NUMBER;
	SetAmmoVisualHidden(bVisualRevealPending);
}

void AAmmoActor::OnRep_RevealTravelDistance()
{
	HiddenVisualStartLocation = GetActorLocation();
	bVisualRevealPending = RevealTravelDistance > KINDA_SMALL_NUMBER;
	SetAmmoVisualHidden(bVisualRevealPending);
}

void AAmmoActor::SetOverrideDamage(float InDamage)
{
	OverrideDamage = InDamage;
}

// Called when the game starts or when spawned
void AAmmoActor::BeginPlay()
{
	Super::BeginPlay();

	// Overlap 이벤트 받을 수 있게 설정
	if (!AmmoMesh)
	{
		return;
	}

	// BP에서 Preset 쓰더라도 Hit 이벤트는 켜줘야 함
	//AmmoMesh->SetNotifyRigidBodyCollision(true);
	//AmmoMesh->OnComponentHit.AddDynamic(this, &AAmmoActor::OnAmmoHit);

	//// 오버랩(캐릭터 데미지)
	//AmmoMesh->SetGenerateOverlapEvents(true);
	//AmmoMesh->OnComponentBeginOverlap.AddDynamic(this, &AAmmoActor::OnAmmoBeginOverlap);

	CollisionSphere->OnComponentHit.AddDynamic(this, &AAmmoActor::OnAmmoHit);
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AAmmoActor::OnAmmoBeginOverlap);
	AddShooterMoveIgnoredActors();
	LastTraceLocation = GetActorLocation();
	HiddenVisualStartLocation = GetActorLocation();

	if (RevealTravelDistance > KINDA_SMALL_NUMBER)
	{
		bVisualRevealPending = true;
		SetAmmoVisualHidden(true);
	}

	FTimerHandle DeathTimer;
	GetWorld()->GetTimerManager().SetTimer(DeathTimer, this, &AAmmoActor::Die, 2.0f, false);
}

// Called every frame
void AAmmoActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateDelayedVisualReveal();

	if (HasAuthority())
	{
		TraceMovementSegment();
	}
}

void AAmmoActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAmmoActor, RevealTravelDistance);
}

void AAmmoActor::OnAmmoBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 서버에서만 데미지 적용
	if (!HasAuthority())
	{
		return;
	}

	if (!IsValid(OtherActor) || !OtherActor->IsA(APawn::StaticClass()))
	{
		return;
	}

	ProcessAmmoHit(OtherActor);
}

void AAmmoActor::OnAmmoHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// 서버에서만 파괴
	if (!HasAuthority())
	{
		return;
	}

	if (ShouldIgnoreHitActor(OtherActor))
	{
		return;
	}

	// Pawn은 Overlap/Sweep에서 데미지 처리
	if (OtherActor->IsA(APawn::StaticClass()))
	{
		ProcessAmmoHit(OtherActor);
		return;
	}

	bHasProcessedHit = true;
	Destroy();
}

bool AAmmoActor::ShouldIgnoreHitActor(const AActor* OtherActor) const
{
	const AActor* MyOwner = GetOwner();
	const APawn* MyInstigator = GetInstigator();
	bool bIsExtraIgnoredActor = false;
	for (const TObjectPtr<AActor>& IgnoredActor : ExtraIgnoredActors)
	{
		if (IgnoredActor.Get() == OtherActor)
		{
			bIsExtraIgnoredActor = true;
			break;
		}
	}

	return !IsValid(OtherActor)
		|| OtherActor == this
		|| OtherActor == MyOwner
		|| OtherActor == MyInstigator
		|| OtherActor->IsA(AAISpawnerActor::StaticClass())
		|| OtherActor->IsA(ANInteractCrate::StaticClass())
		|| bIsExtraIgnoredActor
		|| OtherActor->GetOwner() == MyOwner
		|| OtherActor->GetOwner() == MyInstigator
		|| OtherActor->GetInstigator() == MyInstigator
		|| bHasProcessedHit;
}

bool AAmmoActor::CanDamageActor(const AActor* OtherActor) const
{
	if (!IsValid(OtherActor) || !OtherActor->IsA(APawn::StaticClass()))
	{
		return false;
	}

	if (const AAICharacterBase* AICharacter = Cast<AAICharacterBase>(OtherActor))
	{
		if (AICharacter->HP <= 0.f)
		{
			return false;
		}
	}

	// 플레이어가 쏜 총알은 기존처럼 AI/Pawn을 맞출 수 있다.
	if (Cast<APlayerCharacter>(GetInstigator()))
	{
		return true;
	}

	// AI가 쏜 총알은 플레이어만 맞춘다. AI끼리 서로 맞는 것을 막는다.
	return OtherActor->IsA(APlayerCharacter::StaticClass());
}

void AAmmoActor::AddShooterIgnoredActors(FCollisionQueryParams& QueryParams) const
{
	QueryParams.AddIgnoredActor(this);
	for (const TObjectPtr<AActor>& IgnoredActor : ExtraIgnoredActors)
	{
		QueryParams.AddIgnoredActor(IgnoredActor.Get());
	}

	if (AActor* MyOwner = GetOwner())
	{
		QueryParams.AddIgnoredActor(MyOwner);

		TArray<AActor*> OwnedActors;
		MyOwner->GetAttachedActors(OwnedActors, true, true);
		for (AActor* OwnedActor : OwnedActors)
		{
			QueryParams.AddIgnoredActor(OwnedActor);
		}
	}

	if (APawn* MyInstigator = GetInstigator())
	{
		QueryParams.AddIgnoredActor(MyInstigator);

		TArray<AActor*> InstigatorAttachedActors;
		MyInstigator->GetAttachedActors(InstigatorAttachedActors, true, true);
		for (AActor* AttachedActor : InstigatorAttachedActors)
		{
			QueryParams.AddIgnoredActor(AttachedActor);
		}
	}
}

void AAmmoActor::AddShooterMoveIgnoredActors()
{
	if (!IsValid(CollisionSphere))
	{
		return;
	}

	if (AActor* MyOwner = GetOwner())
	{
		CollisionSphere->IgnoreActorWhenMoving(MyOwner, true);

		TArray<AActor*> OwnerAttachedActors;
		MyOwner->GetAttachedActors(OwnerAttachedActors, true, true);
		for (AActor* AttachedActor : OwnerAttachedActors)
		{
			CollisionSphere->IgnoreActorWhenMoving(AttachedActor, true);
		}
	}

	if (APawn* MyInstigator = GetInstigator())
	{
		CollisionSphere->IgnoreActorWhenMoving(MyInstigator, true);

		TArray<AActor*> InstigatorAttachedActors;
		MyInstigator->GetAttachedActors(InstigatorAttachedActors, true, true);
		for (AActor* AttachedActor : InstigatorAttachedActors)
		{
			CollisionSphere->IgnoreActorWhenMoving(AttachedActor, true);
		}
	}
}

bool AAmmoActor::ProcessAmmoHit(AActor* OtherActor)
{
	if (ShouldIgnoreHitActor(OtherActor) || !CanDamageActor(OtherActor))
	{
		return false;
	}

	bHasProcessedHit = true;

	float Damage = 0.f;

	// AI가 넣어준 데미지가 있으면 그걸 우선 사용
	if (OverrideDamage > 0.f)
	{
		Damage = OverrideDamage;
	}
	else
	{
		// 아니면 기존 플레이어용 데이터 에셋 데미지 사용
		Damage = AmmoStatData.Damage;
	}

	if (Damage <= 0.f)
	{
		Destroy();
		return true;
	}

	APawn* InstigatorPawn = GetInstigator();
	AController* InstigatorController = InstigatorPawn ? InstigatorPawn->GetController() : nullptr;

	// 플레이어 발사 총알이면 크리티컬 판정
	APlayerCharacter* InstigatorPlayer = Cast<APlayerCharacter>(InstigatorPawn);

	bool bIsCritical = false;
	float FinalDamage = Damage;

	if (InstigatorPlayer)
	{
		const float CritChance = InstigatorPlayer->GetCriticalChance();
		const float CritMultiplier = InstigatorPlayer->GetCriticalDamageMultiplier();

		if (FMath::FRand() <= CritChance)
		{
			bIsCritical = true;
			FinalDamage *= CritMultiplier;
		}
	}

	bPendingCritical = bIsCritical;

	UGameplayStatics::ApplyDamage(
		OtherActor,
		FinalDamage,
		InstigatorController,
		this,
		UDamageType::StaticClass()
	);

	if (bIsCritical)
	{
		//CUSTOM_LOG("Critical Hit! Damage : %.1f", FinalDamage);
	}

	Destroy(); // 일단 1회 맞으면 파괴
	return true;
}

void AAmmoActor::TraceMovementSegment()
{
	if (bHasProcessedHit || !IsValid(CollisionSphere))
	{
		return;
	}

	const FVector CurrentLocation = GetActorLocation();
	if (LastTraceLocation.Equals(CurrentLocation, KINDA_SMALL_NUMBER))
	{
		return;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AmmoMovementSweep), false, this);
	AddShooterIgnoredActors(QueryParams);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FHitResult> HitResults;
	const FCollisionShape SweepShape = FCollisionShape::MakeSphere(CollisionSphere->GetScaledSphereRadius());
	const bool bHit = GetWorld()->SweepMultiByObjectType(
		HitResults,
		LastTraceLocation,
		CurrentLocation,
		FQuat::Identity,
		ObjectParams,
		SweepShape,
		QueryParams
	);

	LastTraceLocation = CurrentLocation;

	if (!bHit)
	{
		return;
	}

	HitResults.Sort([](const FHitResult& A, const FHitResult& B)
	{
		return A.Distance < B.Distance;
	});

	for (const FHitResult& Hit : HitResults)
	{
		AActor* HitActor = Hit.GetActor();
		if (ShouldIgnoreHitActor(HitActor))
		{
			continue;
		}

		if (HitActor->IsA(APawn::StaticClass()))
		{
			if (ProcessAmmoHit(HitActor))
			{
				return;
			}

			continue;
		}

		if (!Hit.bBlockingHit)
		{
			continue;
		}

		bHasProcessedHit = true;
		Destroy();
		return;
	}
}

void AAmmoActor::SetAmmoVisualHidden(bool bShouldHide)
{
	if (IsValid(AmmoMesh))
	{
		AmmoMesh->SetHiddenInGame(bShouldHide, true);
		AmmoMesh->SetVisibility(!bShouldHide, true);
	}

	if (IsValid(AmmoMeshVFX))
	{
		AmmoMeshVFX->SetHiddenInGame(bShouldHide, true);
		AmmoMeshVFX->SetVisibility(!bShouldHide, true);
	}
}

void AAmmoActor::UpdateDelayedVisualReveal()
{
	if (!bVisualRevealPending)
	{
		return;
	}

	const float TraveledDistance = FVector::Dist(HiddenVisualStartLocation, GetActorLocation());
	if (TraveledDistance < RevealTravelDistance)
	{
		return;
	}

	bVisualRevealPending = false;
	SetAmmoVisualHidden(false);
}

