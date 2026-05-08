// Fill out your copyright notice in the Description page of Project Settings.


#include "ShortRangeAICharacter.h"

#include "PlayerCharacter.h"
#include "ShortRangeAIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Perception/PawnSensingComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundCue.h"
#include "System/QuestManagementSubsystem.h"

DEFINE_LOG_CATEGORY(ShortRangeAICharacter)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(ShortRangeAICharacter, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
AShortRangeAICharacter::AShortRangeAICharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MaxHP = 105.f;
	HP = MaxHP;

	// AI폰이 사용할 AI컨트롤러 지정
	AIControllerClass = AShortRangeAIController::StaticClass();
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
	PSensingComp->SightRadius = 1100.f;

	PSensingComp->OnSeePawn.AddDynamic(this, &AShortRangeAICharacter::OnSeePawn);

	// 칼 메시
	KnifeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));

	// /Script/Engine.StaticMesh'/Game/Asset/Dark_Knight/Dark_Knight_Male/Meshes/SM_DKM_Sword.SM_DKM_Sword'
	static ConstructorHelpers::FObjectFinder<UStaticMesh> KnifeAsset(TEXT("StaticMesh'/Game/Asset/Dark_Knight/Dark_Knight_Male/Meshes/SM_DKM_Sword.SM_DKM_Sword'"));

	if (KnifeAsset.Succeeded())
	{
		KnifeMesh->SetStaticMesh(KnifeAsset.Object);
	}

	KnifeMesh->SetupAttachment(GetMesh(), TEXT("R_KnifeSocket"));
	KnifeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	KnifeMesh->SetCollisionResponseToAllChannels(ECR_Ignore);

	// 몽타주 가져오기
	// /Script/Engine.AnimMontage'/Game/AI/ShortRangeAI/ShortRangeAttackMontage.ShortRangeAttackMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset(TEXT("AnimMontage'/Game/AI/ShortRangeAI/ShortRangeAttackMontage.ShortRangeAttackMontage'"));

	if (AttackMontageAsset.Succeeded())
	{
		AIChrAttackMontage = AttackMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/ShortRangeAI/ShortRangeAttackMontage2.ShortRangeAttackMontage2'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset2(TEXT("AnimMontage'/Game/AI/ShortRangeAI/ShortRangeAttackMontage2.ShortRangeAttackMontage2'"));

	if (AttackMontageAsset2.Succeeded())
	{
		AIChrAttackMontage2 = AttackMontageAsset2.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/ShortRangeAI/ShortRangeAttackMontage3.ShortRangeAttackMontage3'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset3(TEXT("AnimMontage'/Game/AI/ShortRangeAI/ShortRangeAttackMontage3.ShortRangeAttackMontage3'"));

	if (AttackMontageAsset3.Succeeded())
	{
		AIChrAttackMontage3 = AttackMontageAsset3.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/ShortRangeAI/ShortRangeDeathMontage.ShortRangeDeathMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> DieMontageAsset(TEXT("AnimMontage'/Game/AI/ShortRangeAI/ShortRangeDeathMontage.ShortRangeDeathMontage'"));

	if (DieMontageAsset.Succeeded())
	{
		AIDieMontage = DieMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/ShortRangeAI/ShortRangeHitMontage.ShortRangeHitMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> HitMontageAsset(TEXT("AnimMontage'/Game/AI/ShortRangeAI/ShortRangeHitMontage.ShortRangeHitMontage'"));

	if (HitMontageAsset.Succeeded())
	{
		AIHitMontage = HitMontageAsset.Object;
	}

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

void AShortRangeAICharacter::OnSeePawn(APawn* SeenPawn)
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

void AShortRangeAICharacter::ResetLoseSightTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(LoseSightTimerHandle);
	World->GetTimerManager().SetTimer(LoseSightTimerHandle, this, &AShortRangeAICharacter::HandleLoseSight, LoseSightTime, false);
}

void AShortRangeAICharacter::HandleLoseSight()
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

void AShortRangeAICharacter::Server_DieMontage_Implementation()
{
	Multicast_DieMontage();
}

void AShortRangeAICharacter::PlayKnifeSound()
{
	if (!IsDie && IsValid(KnifeSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, KnifeSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AShortRangeAICharacter::PlayFootStepSound(USoundCue* FootStepSound)
{
	if (!IsDie && IsValid(FootStepSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, FootStepSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AShortRangeAICharacter::Multicast_DieMontage_Implementation()
{
	if (AIDieMontage)
	{
		PlayAnimMontage(AIDieMontage);
	}
}

void AShortRangeAICharacter::Multicast_PlayDeathSound_Implementation()
{
	if (IsValid(DeathSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AShortRangeAICharacter::Server_PlayDefaultAttack_Implementation()
{
	// 서버에서만 랜덤을 한 번 결정
	const int32 RandomIndex = FMath::RandRange(0, 2);

	// 결정된 값을 모든 클라이언트에게 동일하게 전달
	Multicast_PlayDefaultAttack(RandomIndex);
}

void AShortRangeAICharacter::Multicast_PlayDefaultAttack_Implementation(int32 AttackIndex)
{
	switch (AttackIndex)
	{
	case 0:
		if (AIChrAttackMontage)
		{
			PlayAnimMontage(AIChrAttackMontage);
		}
		break;

	case 1:
		if (AIChrAttackMontage2)
		{
			PlayAnimMontage(AIChrAttackMontage2);
		}
		break;

	case 2:
		if (AIChrAttackMontage3)
		{
			PlayAnimMontage(AIChrAttackMontage3);
		}
		break;

	default:
		break;
	}
}

void AShortRangeAICharacter::Server_HitMontage_Implementation()
{
	Multicast_HitMontage();
}

void AShortRangeAICharacter::Multicast_HitMontage_Implementation()
{
	if (AIHitMontage)
	{
		PlayAnimMontage(AIHitMontage);
	}
}

void AShortRangeAICharacter::DisableAllCollisionsOnDeath()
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
}

void AShortRangeAICharacter::Multicast_DisableAllCollisionsOnDeath_Implementation()
{
	DisableAllCollisionsOnDeath();
}

// Called when the game starts or when spawned
void AShortRangeAICharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

float AShortRangeAICharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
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

	// 히트 애니메이션
	UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

	const bool bIsAnyAttackMontagePlaying =
		(AIChrAttackMontage && AnimInst->Montage_IsPlaying(AIChrAttackMontage)) ||
		(AIChrAttackMontage2 && AnimInst->Montage_IsPlaying(AIChrAttackMontage2)) ||
		(AIChrAttackMontage3 && AnimInst->Montage_IsPlaying(AIChrAttackMontage3));

	if (!bIsAnyAttackMontagePlaying)
	{
		Server_HitMontage();
	}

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
			KillerPlayer->Server_AddExp(15);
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

// Called every frame
void AShortRangeAICharacter::Tick(float DeltaTime)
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
void AShortRangeAICharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void AShortRangeAICharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShortRangeAICharacter, IsDie);
}

