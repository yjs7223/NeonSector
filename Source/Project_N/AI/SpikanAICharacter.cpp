// Fill out your copyright notice in the Description page of Project Settings.


#include "SpikanAICharacter.h"

#include "NiagaraComponent.h"
#include "PlayerCharacter.h"
#include "SpikanAIController.h"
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

DEFINE_LOG_CATEGORY(SpikanAICharacter)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(SpikanAICharacter, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
ASpikanAICharacter::ASpikanAICharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	MaxHP = 300.f;
	HP = MaxHP;

	// AI폰이 사용할 AI컨트롤러 지정
	AIControllerClass = ASpikanAIController::StaticClass();
	// 월드에 배치되어있든, 동적으로 스폰시키든 위에 설정한 컨트롤러 클래스로 빙의된다.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 폰 센싱(탐지) 컴포넌트 생성
	PSensingComp = CreateDefaultSubobject<UPawnSensingComponent>("PawnSensingComp");

	// AI가 감지할 시야각
	// 20도면 총 40도를 감지
	PSensingComp->SetPeripheralVisionAngle(50.f);

	// 감지 간격
	PSensingComp->SensingInterval = 0.1f;

	// AI가 감지할 시야 거리
	PSensingComp->SightRadius = 1500.f;

	PSensingComp->OnSeePawn.AddDynamic(this, &ASpikanAICharacter::OnSeePawn);

	// 몽타주 가져오기
	// /Script/Engine.AnimMontage'/Game/AI/SpikanAI/BreathMontage.BreathMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> BreathMontageAsset(TEXT("AnimMontage'/Game/AI/SpikanAI/BreathMontage.BreathMontage'"));

	if (BreathMontageAsset.Succeeded())
	{
		BreathMontage = BreathMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/SpikanAI/SpikanDieMontage.SpikanDieMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> DieMontageAsset(TEXT("AnimMontage'/Game/AI/SpikanAI/SpikanDieMontage.SpikanDieMontage'"));

	if (DieMontageAsset.Succeeded())
	{
		AIDieMontage = DieMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/SpikanAI/SpikanHitMontage.SpikanHitMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> HitMontageAsset(TEXT("AnimMontage'/Game/AI/SpikanAI/SpikanHitMontage.SpikanHitMontage'"));

	if (HitMontageAsset.Succeeded())
	{
		AIHitMontage = HitMontageAsset.Object;
	}

	// 브레스 나이아가라 컴포넌트 생성
	BreathNiagaraComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("BreathNiagaraComp"));

	// 메시의 MouthSocket에 붙이기
	BreathNiagaraComp->SetupAttachment(GetMesh(), TEXT("MouthSocket"));

	// 처음 위치/회전은 소켓 기준
	BreathNiagaraComp->SetRelativeLocation(FVector::ZeroVector);
	BreathNiagaraComp->SetRelativeRotation(FRotator::ZeroRotator);

	// 처음에는 자동 재생 끄기
	BreathNiagaraComp->SetAutoActivate(false);

	// 처음에는 보이지 않게
	BreathNiagaraComp->SetVisibility(false);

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

bool ASpikanAICharacter::IsValidCombatTarget(AActor* TargetActor) const
{
	if (!IsValid(TargetActor))
	{
		return false;
	}

	const APlayerCharacter* TargetPlayer = Cast<APlayerCharacter>(TargetActor);
	return TargetPlayer && !TargetPlayer->bIsDead;
}

bool ASpikanAICharacter::SetCombatTarget(UBlackboardComponent* BlackBoard, AActor* NewTarget)
{
	if (!BlackBoard || !IsValidCombatTarget(NewTarget))
	{
		return false;
	}

	BlackBoard->SetValueAsObject(FName("TargetActor"), NewTarget);
	OutOfRangeAccumulatedTime = 0.f;
	ResetLoseSightTimer();
	return true;
}

void ASpikanAICharacter::OnSeePawn(APawn* SeenPawn)
{
	if (IsDie)
	{
		return;
	}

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
				AActor* CurrentTarget = Cast<AActor>(BlackBoard->GetValueAsObject(FName("TargetActor")));
				const float DistanceToSeenPawn = FVector::Dist(GetActorLocation(), Character->GetActorLocation());
				const float AcquireDistance = PSensingComp ? FMath::Max(LoseTargetDistance, PSensingComp->SightRadius) : LoseTargetDistance;
				if (DistanceToSeenPawn > AcquireDistance || Character->bIsDead)
				{
					return;
				}

				if (!IsValidCombatTarget(CurrentTarget))
				{
					// 데이터가 들어간다. 타겟 설정
					SetCombatTarget(BlackBoard, Character);
					return;
				}

				OutOfRangeAccumulatedTime = 0.f;
				ResetLoseSightTimer();
			}
		}
	}
}

float ASpikanAICharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	class AController* EventInstigator, AActor* DamageCauser)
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
				if (!IsValidCombatTarget(CurrentTarget) || (IsValid(CurrentTarget) && FVector::Dist(GetActorLocation(), CurrentTarget->GetActorLocation()) > LoseTargetDistance))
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
						SetCombatTarget(BlackBoard, AttackerPlayer);
					}
				}
			}
		}
	}

	HP -= DamageAmount;

	UpdateHPBar();

	// 히트 애니메이션
	// 공격 몽타주가 실행중이면 히트 몽타주 실행 안함
	if (!GetMesh()->GetAnimInstance()->Montage_IsPlaying(BreathMontage))
	{
		Server_HitMontage();
	}

	if (HP <= 0.f && !IsDie)
	{
		HP = 0.f;
		IsDie = true;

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
			KillerPlayer->Server_AddExp(30);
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

void ASpikanAICharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASpikanAICharacter, IsDie);
}

void ASpikanAICharacter::ResetLoseSightTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(LoseSightTimerHandle);
	World->GetTimerManager().SetTimer(LoseSightTimerHandle, this, &ASpikanAICharacter::HandleLoseSight, LoseSightTime, false);
}

void ASpikanAICharacter::HandleLoseSight()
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
	if (!IsValid(TargetActor))
	{
		return;
	}

	//CUSTOM_LOG("Target Lost: Not seen for %.1f seconds", LoseSightTime);

	BlackBoard->SetValueAsObject(FName("TargetActor"), nullptr);
	AIController->StopMovement();
	AIController->ClearFocus(EAIFocusPriority::Gameplay);
	OutOfRangeAccumulatedTime = 0.f;
}

void ASpikanAICharacter::Server_PlayRandomAttack_Implementation()
{
	Multicast_PlayRandomAttack();
}

void ASpikanAICharacter::Multicast_PlayRandomAttack_Implementation()
{
	if (BreathMontage)
	{
		PlayAnimMontage(BreathMontage);
	}
}

void ASpikanAICharacter::Server_DieMontage_Implementation()
{
	Multicast_DieMontage();
}

void ASpikanAICharacter::Multicast_DieMontage_Implementation()
{
	if (IsValid(DeathSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}

	if (AIDieMontage)
	{
		PlayAnimMontage(AIDieMontage);
	}
}

void ASpikanAICharacter::StartBreathEffect()
{
	if (!BreathNiagaraComp)
	{
		return;
	}

	BreathNiagaraComp->SetVisibility(true);
	BreathNiagaraComp->Activate(true);
}

void ASpikanAICharacter::StopBreathEffect()
{
	if (!BreathNiagaraComp)
	{
		return;
	}

	BreathNiagaraComp->Deactivate();
	BreathNiagaraComp->SetVisibility(false);
}

void ASpikanAICharacter::PlayAttackSound()
{
	if (!IsDie && IsValid(AttackSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, AttackSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void ASpikanAICharacter::FaceTargetActor(AActor* TargetActor)
{
	if (IsDie || !IsValid(TargetActor))
	{
		return;
	}

	AttackFacingTarget = TargetActor;
	bAttackFacingActive = true;
	GetWorldTimerManager().ClearTimer(StopAttackFacingTimerHandle);
	UpdateAttackFacing(0.f);
}

void ASpikanAICharacter::UpdateAttackFacing(float DeltaTime)
{
	if (!bAttackFacingActive || !IsValid(AttackFacingTarget))
	{
		bAttackFacingActive = false;
		AttackFacingTarget = nullptr;
		return;
	}

	FVector DirectionToTarget = AttackFacingTarget->GetActorLocation() - GetActorLocation();
	DirectionToTarget.Z = 0.f;

	if (DirectionToTarget.IsNearlyZero())
	{
		return;
	}

	const FRotator TargetRotation = DirectionToTarget.Rotation();
	const FRotator NewRotation = FMath::RInterpTo(
		GetActorRotation(),
		TargetRotation,
		DeltaTime,
		AttackTurnInterpSpeed
	);

	SetActorRotation(NewRotation);
}

void ASpikanAICharacter::ScheduleClearAttackFocus()
{
	if (!HasAuthority())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(AttackFocusClearTimerHandle);

	const float Delay = BreathMontage
		? FMath::Max(0.1f, BreathMontage->GetPlayLength())
		: FMath::Max(0.1f, AttackFocusClearDelay);

	GetWorldTimerManager().SetTimer(
		AttackFocusClearTimerHandle,
		this,
		&ASpikanAICharacter::ClearAttackFocus,
		Delay,
		false
	);
}

void ASpikanAICharacter::ClearAttackFocus()
{
	if (IsDie)
	{
		return;
	}

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent())
		{
			if (AActor* TargetActor = Cast<AActor>(BlackBoard->GetValueAsObject(FName("TargetActor"))))
			{
				FaceTargetActor(TargetActor);
			}
		}

		AIController->ClearFocus(EAIFocusPriority::Gameplay);
	}

	GetWorldTimerManager().ClearTimer(StopAttackFacingTimerHandle);
	GetWorldTimerManager().SetTimer(
		StopAttackFacingTimerHandle,
		this,
		&ASpikanAICharacter::StopAttackFacing,
		FMath::Max(0.1f, PostAttackFacingDuration),
		false
	);
}

void ASpikanAICharacter::StopAttackFacing()
{
	bAttackFacingActive = false;
	AttackFacingTarget = nullptr;
}

void ASpikanAICharacter::Server_HitMontage_Implementation()
{
	Multicast_HitMontage();
}

void ASpikanAICharacter::Multicast_HitMontage_Implementation()
{
	if (AIHitMontage)
	{
		PlayAnimMontage(AIHitMontage);
	}
}

void ASpikanAICharacter::DisableAllCollisionsOnDeath()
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

void ASpikanAICharacter::Multicast_DisableAllCollisionsOnDeath_Implementation()
{
	DisableAllCollisionsOnDeath();
}

// Called when the game starts or when spawned
void ASpikanAICharacter::BeginPlay()
{
	Super::BeginPlay();

	// 디테일 패널에서 지정한 나이아가라 에셋을 컴포넌트에 연결
	if (BreathNiagaraComp && BreathEffectAsset)
	{
		BreathNiagaraComp->SetAsset(BreathEffectAsset);
	}
}

// Called every frame
void ASpikanAICharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDie)
	{
		return;
	}

	UpdateAttackFacing(DeltaTime);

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
	if (!IsValidCombatTarget(TargetActor))
	{
		// 타겟이 없으면 누적 시간 초기화
		BlackBoard->SetValueAsObject(FName("TargetActor"), nullptr);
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
void ASpikanAICharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

