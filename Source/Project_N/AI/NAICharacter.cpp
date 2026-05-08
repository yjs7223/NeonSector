// Fill out your copyright notice in the Description page of Project Settings.


#include "NAICharacter.h"

#include "NAIController.h"
#include "PlayerCharacter.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"
#include "Perception/PawnSensingComponent.h"
#include "Project_N/Actor/AmmoActor.h"
#include "Project_N/Actor/GunActor.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundCue.h"
#include "System/QuestManagementSubsystem.h"

DEFINE_LOG_CATEGORY(NAICharacter)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(NAICharacter, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
ANAICharacter::ANAICharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MaxHP = 90.f;
	HP = MaxHP;

	// AI폰이 사용할 AI컨트롤러 지정
	AIControllerClass = ANAIController::StaticClass();
	// 월드에 배치되어있든, 동적으로 스폰시키든 위에 설정한 컨트롤러 클래스로 빙의된다.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 폰 센싱(탐지) 컴포넌트 생성
	PSensingComp = CreateDefaultSubobject<UPawnSensingComponent>("PawnSensingComp");

	// AI가 감지할 시야각
	// 20도면 총 40도를 감지
	PSensingComp->SetPeripheralVisionAngle(60.f);

	// 감지 간격
	PSensingComp->SensingInterval = 0.1f;

	// AI가 감지할 시야 거리
	PSensingComp->SightRadius = 1500.f;

	PSensingComp->OnSeePawn.AddDynamic(this, &ANAICharacter::OnSeePawn);

	/*
	// 근접 감지 스피어 생성
	DetectSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectSphere"));
	DetectSphere->SetupAttachment(RootComponent);

	// 반경 설정
	DetectSphere->SetSphereRadius(DetectRadius);

	// 오버랩만 사용
	DetectSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectSphere->SetCollisionObjectType(ECC_WorldDynamic);
	DetectSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 캐릭터 본체 콜리전과 겹치지 않게
	DetectSphere->SetGenerateOverlapEvents(true);

	// BeginOverlap
	DetectSphere->OnComponentBeginOverlap.AddDynamic(this, &ANAICharacter::OnDetectSphereBeginOverlap);
	*/

	// 몽타주 가져오기
	// /Script/Engine.AnimMontage'/Game/AI/RE_Death_2_Montage.RE_Death_2_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AIDie(TEXT("AnimMontage'/Game/AI/RE_Death_2_Montage.RE_Death_2_Montage'"));

	if (AIDie.Succeeded())
	{
		AIDieMontage = AIDie.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/RE_MM_Rifle_Fire_Montage.RE_MM_Rifle_Fire_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AIChrFire(TEXT("AnimMontage'/Game/AI/RE_MM_Rifle_Fire_Montage.RE_MM_Rifle_Fire_Montage'"));

	if (AIChrFire.Succeeded())
	{
		AIChrFireMontage = AIChrFire.Object;
	}

	// /Script/Engine.AnimMontage'/Game/Charactor/Anim/A_Rifle_Shoot01_Montage.A_Rifle_Shoot01_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AIGunFire(TEXT("AnimMontage'/Game/Charactor/Anim/A_Rifle_Shoot01_Montage.A_Rifle_Shoot01_Montage'"));

	if (AIGunFire.Succeeded())
	{
		AIGunFireMontage = AIGunFire.Object;
	}

	// 총 메시
	GunMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));

	// /Script/Engine.SkeletalMesh'/Game/Asset/FPS_Assault_Pack/Meshes/Rifle/SK_Rifle.SK_Rifle'
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> GunAsset(TEXT("SkeletalMesh'/Game/Asset/FPS_Assault_Pack/Meshes/Rifle/SK_Rifle.SK_Rifle'"));

	if (GunAsset.Succeeded())
	{
		GunMesh->SetSkeletalMesh(GunAsset.Object);
	}

	GunMesh->SetupAttachment(GetMesh(), TEXT("R_GunSocket"));
	GunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GunMesh->SetCollisionResponseToAllChannels(ECR_Ignore);

	// 총 발사 위치 메시
	GunFireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunFireMesh"));
	GunFireMesh->SetupAttachment(GetMesh());
	GunFireMesh->SetRelativeLocation(FVector(-10.f, 90.f, 140.f));
	GunFireMesh->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	GunFireMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GunFireMesh->SetCollisionResponseToAllChannels(ECR_Ignore);

	if (GetCharacterMovement())
	{
		// RVO 회피 활성화
		GetCharacterMovement()->bUseRVOAvoidance = true;
		GetCharacterMovement()->AvoidanceConsiderationRadius = 300.f;
		GetCharacterMovement()->AvoidanceWeight = 0.5f;

		// 물리 상호작용 비활성화
		GetCharacterMovement()->bEnablePhysicsInteraction = false;
		GetCharacterMovement()->PushForceFactor = 0.f;
		GetCharacterMovement()->InitialPushForceFactor = 0.f;
		GetCharacterMovement()->RepulsionForce = 0.f;
	}
}

void ANAICharacter::OnSeePawn(APawn* SeenPawn)
{
	if (IsDie)
	{
		return;
	}

	//CUSTOM_LOG("Target On (OnSeePawn)");
	// AI 시야에 무언가 들어오면 호출
	// 캐릭터를 조종하는 친구가 AI 컨트롤러
	AAIController* AIController = Cast<AAIController>(GetController());

	if (AIController)
	{
		// SeenPawn이 PlayerCharacter니?
		APlayerCharacter* Character = Cast<APlayerCharacter>(SeenPawn);

		if (Character)
		{
			UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent();

			if (BlackBoard)
			{
				// 중간에 타겟이 변경 될거니? 지금은 변경 X 코드
				UObject* RefObj = BlackBoard->GetValueAsObject(FName("TargetActor"));
				const float DistanceToSeenPawn = FVector::Dist(GetActorLocation(), Character->GetActorLocation());
				if (DistanceToSeenPawn > LoseTargetDistance)
				{
					return;
				}

				if (RefObj == nullptr)
				{
					// 데이터가 들어간다. 타겟 설정
					BlackBoard->SetValueAsObject(FName("TargetActor"), Character);
				}

				OutOfRangeAccumulatedTime = 0.f;
				ResetLoseSightTimer();
			}
		}
	}
}

void ANAICharacter::ResetLoseSightTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(LoseSightTimerHandle);
	World->GetTimerManager().SetTimer(LoseSightTimerHandle, this, &ANAICharacter::HandleLoseSight, LoseSightTime, false);
}

void ANAICharacter::HandleLoseSight()
{
	if (IsDie)
	{
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		return;
	}

	UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent();
	if (!BlackBoard)
	{
		return;
	}

	AActor* TargetActor = Cast<AActor>(BlackBoard->GetValueAsObject(FName("TargetActor")));
	if (!TargetActor)
	{
		return;
	}

	//CUSTOM_LOG("Target Lost: Not seen for %.1f seconds", LoseSightTime);

	BlackBoard->SetValueAsObject(FName("TargetActor"), nullptr);
	AIController->StopMovement();
	AIController->ClearFocus(EAIFocusPriority::Gameplay);
	OutOfRangeAccumulatedTime = 0.f;
}

float ANAICharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	if (IsDie || HP <= 0.f)
	{
		return 0.f;
	}

	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// 아직 죽지 않았고, 현재 타겟이 없으면
	// 나를 공격한 대상을 TargetActor로 설정
	if (!IsDie)
	{
		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent();
			if (BlackBoard)
			{
				AActor* CurrentTarget = Cast<AActor>(BlackBoard->GetValueAsObject(FName("TargetActor")));

				// 현재 타겟이 없을 때만 공격자를 타겟으로 삼는다
				if (!CurrentTarget)
				{
					APawn* AttackerPawn = nullptr;

					// 1순위: EventInstigator에서 공격자 찾기
					if (EventInstigator)
					{
						AttackerPawn = EventInstigator->GetPawn();
					}

					// 2순위: DamageCauser에서 찾기
					if (!AttackerPawn && DamageCauser)
					{
						AttackerPawn = Cast<APawn>(DamageCauser);

						// 총알/무기 같은 액터라면 Owner를 통해 찾기
						if (!AttackerPawn)
						{
							AActor* DamageOwner = DamageCauser->GetOwner();
							AttackerPawn = Cast<APawn>(DamageOwner);
						}
					}

					APlayerCharacter* AttackerPlayer = Cast<APlayerCharacter>(AttackerPawn);
					if (AttackerPlayer && !AttackerPlayer->bIsDead)
					{
						BlackBoard->SetValueAsObject(FName("TargetActor"), AttackerPlayer);
						OutOfRangeAccumulatedTime = 0.f;
					}
				}
			}
		}
	}

	HP -= DamageAmount;

	UpdateHPBar();

	if (HP <= 0.f && !IsDie)
	{
		HP = 0.f;
		IsDie = true;
		Multicast_PlayDeathSound();

		//2026-04-08 퀘스트 관련 킬 카운트
		if (HasAuthority())
		{
			APlayerController* PC = Cast<APlayerController>(EventInstigator);
			if (PC)
			{
				APlayerState* PS = PC->PlayerState;

				if (PS)
				{
					if (UQuestManagementSubsystem* QS =
						GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>())
					{
						if (!QuestTargetId.IsNone()) // ⭐ 통합된 ID
						{
							QS->HandleKill(PS, QuestTargetId, QuestCategory);

							UE_LOG(LogTemp, Warning, TEXT("Kill Quest Triggered: %s"),
								*QuestTargetId.ToString());
						}
					}
				}
			}
		}

		//2026-03-13 죽을때 상자 스폰
		if (HasAuthority() && LootCrateClass)
		{
			FVector SpawnLoc = GetActorLocation() + FVector(0, 0, -70.f);
			FRotator SpawnRot = FRotator(0.f, 180.f, 0.f);


			GetWorld()->SpawnActor<ANInteractCrate>(
				LootCrateClass,
				SpawnLoc,
				SpawnRot
			);
		}

		APlayerCharacter* KillerPlayer = EventInstigator ? Cast<APlayerCharacter>(EventInstigator->GetPawn()) : nullptr;
		if (KillerPlayer)
		{
			KillerPlayer->Server_AddExp(10);

			UE_LOG(LogTemp, Warning, TEXT("[BossXP] KillerPlayer=%s"), *GetNameSafe(KillerPlayer));
		}

		// BT 중지
		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController && AIController->BrainComponent)
		{
			UBehaviorTreeComponent* BT = Cast<UBehaviorTreeComponent>(AIController->BrainComponent);
			if (BT)
			{
				BT->StopTree();
			}

			AIController->StopMovement();
			AIController->ClearFocus(EAIFocusPriority::Gameplay);
		}

		// 죽었을 때 전체 콜리전 제거
		Multicast_DisableAllCollisionsOnDeath();

		// 죽은 애니메이션 몽타주 실행
		Server_DieMontage();

		// 몇 초 뒤 삭제
		SetLifeSpan(5.f);
	}

	//CUSTOM_LOG("HP : %f", HP);

	return DamageAmount;
}

void ANAICharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANAICharacter, IsDie);
}

void ANAICharacter::Server_AIFireMontage_Implementation()
{
	Multicast_AIFireMontage();
}

void ANAICharacter::Multicast_AIFireMontage_Implementation()
{
	if (IsValid(FireSound))
	{
		const FVector SoundLocation = GunFireMesh ? GunFireMesh->GetComponentLocation() : GetActorLocation();
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, SoundLocation, SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}

	// 캐릭터 발사 몽타주
	if (AIChrFireMontage)
	{
		PlayAnimMontage(AIChrFireMontage);
	}

	// 총 발사 몽타주
	if (GunMesh && AIGunFireMontage)
	{
		UAnimInstance* GunAnim = GunMesh->GetAnimInstance();
		if (GunAnim)
		{
			GunAnim->Montage_Play(AIGunFireMontage);
		}
	}
}

void ANAICharacter::PlayFootStepSound(USoundCue* FootStepSound)
{
	if (!IsDie && IsValid(FootStepSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, FootStepSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void ANAICharacter::OnDetectSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (IsDie)
	{
		return;
	}

	//CUSTOM_LOG("Target On (SphereOverlap)");
	// AI 시야에 무언가 들어오면 호출
	// 캐릭터를 조종하는 친구가 AI 컨트롤러
	AAIController* AIController = Cast<AAIController>(GetController());

	if (AIController)
	{
		// SeenPawn이 PlayerCharacter니?
		APlayerCharacter* Character = Cast<APlayerCharacter>(OtherActor);

		if (Character)
		{
			UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent();

			if (BlackBoard)
			{
				// 중간에 타겟이 변경 될거니? 지금은 변경 X 코드
				UObject* RefObj = BlackBoard->GetValueAsObject(FName("TargetActor"));

				if (RefObj == nullptr)
				{
					// 데이터가 들어간다.
					BlackBoard->SetValueAsObject(FName("TargetActor"), Character);

					// 새 타겟을 잡았으니 거리 누적 시간 초기화
					OutOfRangeAccumulatedTime = 0.f;
				}
			}
		}
	}
}

void ANAICharacter::Server_FireAtTarget_Implementation(AActor* TargetActor)
{
	FireAtTarget(TargetActor);
}

void ANAICharacter::FireAtTarget(AActor* TargetActor)
{
	if (IsDie)
	{
		return;
	}

	if (!TargetActor)
	{
		return;
	}

	if (!AIAmmoClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AIAmmoClass not set"));
		return;
	}

	if (!GunFireMesh)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 발사 위치
	FVector SpawnLocation = GunFireMesh->GetComponentLocation();

	// 타겟 위치
	FVector TargetLocation = TargetActor->GetActorLocation();
	TargetLocation.Z = SpawnLocation.Z;

	// 방향 벡터 계산
	FVector Direction = TargetLocation - SpawnLocation;

	if (Direction.IsNearlyZero())
	{
		return;
	}

	Direction.Normalize();
	FRotator SpawnRotation = Direction.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	// AI가 직접 쏜 총알임을 명확히 남겨서 피격 로그/데미지 추적에 사용
	SpawnParams.Instigator = this;

	AActor* SpawnedActor = World->SpawnActor<AActor>(AIAmmoClass, SpawnLocation, SpawnRotation, SpawnParams);

	AAmmoActor* SpawnedAmmo = Cast<AAmmoActor>(SpawnedActor);
	if (SpawnedAmmo)
	{
		float AttackDamage = 0.f;

		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
			if (Blackboard)
			{
				AttackDamage = Blackboard->GetValueAsFloat(FName("AttackDamage"));
			}
		}

		// 플레이어 총알과 동일하게 Fire()를 거쳐야 발사 위치가 ShotOrigin에 저장됨
		SpawnedAmmo->Fire(Direction);
		SpawnedAmmo->SetOverrideDamage(AttackDamage);
	}

	// 총 발사 몽타주 재생
	Server_AIFireMontage();
}

void ANAICharacter::Server_DieMontage_Implementation()
{
	Multicast_DieMontage();
}

void ANAICharacter::Multicast_DieMontage_Implementation()
{
	if (AIDieMontage)
	{
		PlayAnimMontage(AIDieMontage);
	}
}

void ANAICharacter::Multicast_PlayDeathSound_Implementation()
{
	if (IsValid(DeathSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void ANAICharacter::DisableAllCollisionsOnDeath()
{
	// 캐릭터 캡슐 콜리전 끄기
	if (GetCapsuleComponent())
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

		// 기본은 막고
		GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);

		// 바닥은 유지
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);

		// 플레이어/적/카메라는 무시
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}

	// 캐릭터 메시 콜리전 끄기
	if (GetMesh())
	{
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GetMesh()->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	// 감지 스피어 끄기
	if (DetectSphere)
	{
		DetectSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DetectSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
		DetectSphere->SetGenerateOverlapEvents(false);
	}
}

void ANAICharacter::Multicast_DisableAllCollisionsOnDeath_Implementation()
{
	DisableAllCollisionsOnDeath();
}

// Called when the game starts or when spawned
void ANAICharacter::BeginPlay()
{
	Super::BeginPlay();

}

// Called every frame
void ANAICharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDie)
	{
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		return;
	}

	UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent();
	if (!BlackBoard)
	{
		return;
	}

	// 현재 블랙보드에 저장된 타겟 가져오기
	AActor* TargetActor = Cast<AActor>(BlackBoard->GetValueAsObject(FName("TargetActor")));
	if (!TargetActor)
	{
		// 타겟이 없으면 누적 시간 초기화
		OutOfRangeAccumulatedTime = 0.f;
		return;
	}

	// 타겟이 플레이어 캐릭터라면 죽었는지 확인
	APlayerCharacter* TargetPlayer = Cast<APlayerCharacter>(TargetActor);
	if (TargetPlayer && TargetPlayer->bIsDead)
	{
		BlackBoard->SetValueAsObject(FName("TargetActor"), nullptr);
		OutOfRangeAccumulatedTime = 0.f;
		return;
	}

	// AI와 타겟 사이 거리 계산
	const float DistanceToTarget = FVector::Dist(GetActorLocation(), TargetActor->GetActorLocation());

	// 1000.f 초과 상태인지 확인
	if (DistanceToTarget > LoseTargetDistance)
	{
		OutOfRangeAccumulatedTime += DeltaTime;

		// 3초 이상 유지되면 타겟 해제
		if (OutOfRangeAccumulatedTime >= LoseTargetTime)
		{
			//CUSTOM_LOG("Target Lost: Distance over %.1f for %.1f seconds", LoseTargetDistance, LoseTargetTime);

			BlackBoard->SetValueAsObject(FName("TargetActor"), nullptr);
			GetWorld()->GetTimerManager().ClearTimer(LoseSightTimerHandle);
			AIController->StopMovement();
			AIController->ClearFocus(EAIFocusPriority::Gameplay);
			OutOfRangeAccumulatedTime = 0.f;
		}
	}
	else
	{
		// 다시 가까워졌으면 누적 초기화
		OutOfRangeAccumulatedTime = 0.f;
	}
}

// Called to bind functionality to input
void ANAICharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

