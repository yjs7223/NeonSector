// Fill out your copyright notice in the Description page of Project Settings.


#include "MechBossAICharacter.h"

#include "MechBossAIController.h"
#include "MechBossDamageActor.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ProgressBar.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Perception/PawnSensingComponent.h"
#include "Project_N/Actor/AmmoActor.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundCue.h"
#include "System/QuestManagementSubsystem.h"

DEFINE_LOG_CATEGORY(MechBossAICharacter)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(MechBossAICharacter, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
AMechBossAICharacter::AMechBossAICharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MaxHP = 6000.f;
	HP = MaxHP;

	Shield = 0.f;
	MaxShield = 500.f;
	bHasActivatedFinalShieldPhase = false;
	bIsFinalKnockState = false;

	FinalShieldDuration = 30.f;
	bFinalShieldBrokenInTime = false;
	bFinalShieldTimerActive = false;
	bFinalShieldFailed = false;

	// AI폰이 사용할 AI컨트롤러 지정
	AIControllerClass = AMechBossAIController::StaticClass();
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
	PSensingComp->SightRadius = 6000.f;

	PSensingComp->OnSeePawn.AddDynamic(this, &AMechBossAICharacter::OnSeePawn);

	//// 근접 감지 스피어 생성
	//DetectSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectSphere"));
	//DetectSphere->SetupAttachment(RootComponent);

	//// 반경 설정
	//DetectSphere->SetSphereRadius(DetectRadius);

	//// 오버랩만 사용
	//DetectSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	//DetectSphere->SetCollisionObjectType(ECC_WorldDynamic);
	//DetectSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	//DetectSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	//// 캐릭터 본체 콜리전과 겹치지 않게
	//DetectSphere->SetGenerateOverlapEvents(true);

	//// BeginOverlap
	//DetectSphere->OnComponentBeginOverlap.AddDynamic(this, &AMechBossAICharacter::OnDetectSphereBeginOverlap);

	// 몽타주 가져오기
	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack1_Montage.Anim_SciFi_ToiletMech_Attack1_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack1_Montage.Anim_SciFi_ToiletMech_Attack1_Montage'"));

	if (AttackMontageAsset.Succeeded())
	{
		AIChrAttackMontage = AttackMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack2_Montage.Anim_SciFi_ToiletMech_Attack2_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset2(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack2_Montage.Anim_SciFi_ToiletMech_Attack2_Montage'"));

	if (AttackMontageAsset2.Succeeded())
	{
		AIChrAttackMontage2 = AttackMontageAsset2.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack3_Montage.Anim_SciFi_ToiletMech_Attack3_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset3(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack3_Montage.Anim_SciFi_ToiletMech_Attack3_Montage'"));

	if (AttackMontageAsset3.Succeeded())
	{
		AIChrAttackMontage3 = AttackMontageAsset3.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack4_Montage.Anim_SciFi_ToiletMech_Attack4_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset4(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack4_Montage.Anim_SciFi_ToiletMech_Attack4_Montage'"));

	if (AttackMontageAsset4.Succeeded())
	{
		AIChrAttackMontage4 = AttackMontageAsset4.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack5_Montage.Anim_SciFi_ToiletMech_Attack5_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset5(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack5_Montage.Anim_SciFi_ToiletMech_Attack5_Montage'"));

	if (AttackMontageAsset5.Succeeded())
	{
		AIChrAttackMontage5 = AttackMontageAsset5.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack6_Montage.Anim_SciFi_ToiletMech_Attack6_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset6(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Attack6_Montage.Anim_SciFi_ToiletMech_Attack6_Montage'"));

	if (AttackMontageAsset6.Succeeded())
	{
		AIChrAttackMontage6 = AttackMontageAsset6.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Death1_Montage.Anim_SciFi_ToiletMech_Death1_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> DieMontageAsset(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Death1_Montage.Anim_SciFi_ToiletMech_Death1_Montage'"));

	if (DieMontageAsset.Succeeded())
	{
		AIDieMontage = DieMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_GetHit_F2_Montage.Anim_SciFi_ToiletMech_GetHit_F2_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> HitMontageAsset(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_GetHit_F2_Montage.Anim_SciFi_ToiletMech_GetHit_F2_Montage'"));

	if (HitMontageAsset.Succeeded())
	{
		AIHitMontage = HitMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_KnockStart_Montage.Anim_SciFi_ToiletMech_KnockStart_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> KnockMontageAsset(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_KnockStart_Montage.Anim_SciFi_ToiletMech_KnockStart_Montage'"));

	if (KnockMontageAsset.Succeeded())
	{
		KnockMontage = KnockMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Roar_Montage.Anim_SciFi_ToiletMech_Roar_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> RoarMontageAsset(TEXT("AnimMontage'/Game/AI/MechBossAI/Anim_SciFi_ToiletMech_Roar_Montage.Anim_SciFi_ToiletMech_Roar_Montage'"));

	if (RoarMontageAsset.Succeeded())
	{
		RoarMontage = RoarMontageAsset.Object;
	}

	// 총 발사 위치 메시
	GunFireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunFireMesh"));
	GunFireMesh->SetupAttachment(GetMesh());
	GunFireMesh->SetRelativeLocation(FVector(-60.f, 80.f, 85.f));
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

	// 인트로
	bIntroFinished = false;

	// 나이아가라
	FinalKnockNiagaraComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FinalKnockNiagaraComp"));

	// 메시의 EffectSocket에 붙이기
	FinalKnockNiagaraComp->SetupAttachment(GetMesh(), TEXT("EffectSocket"));

	// 처음 위치/회전은 소켓 기준
	FinalKnockNiagaraComp->SetRelativeLocation(FVector::ZeroVector);
	FinalKnockNiagaraComp->SetRelativeRotation(FRotator::ZeroRotator);

	// 처음에는 자동 재생 끄기
	FinalKnockNiagaraComp->SetAutoActivate(false);

	// 처음에는 보이지 않게
	FinalKnockNiagaraComp->SetVisibility(false);

	ShieldBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("ShieldBarWidgetComponent"));
	ShieldBarWidgetComponent->SetupAttachment(GetMesh());
	ShieldBarWidgetComponent->SetRelativeLocation(FVector(0.f, 0.f, 300.f));
	ShieldBarWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	ShieldBarWidgetComponent->SetDrawSize(FVector2D(200.f, 40.f));
	ShieldBarWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShieldBarWidgetComponent->SetHiddenInGame(true);
}

void AMechBossAICharacter::OnSeePawn(APawn* SeenPawn)
{
	if (IsDie)
	{
		return;
	}

	if (!bIntroFinished)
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

void AMechBossAICharacter::OnDetectSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (IsDie)
	{
		return;
	}

	if (!bIntroFinished)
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
		APlayerCharacter* Character = Cast<APlayerCharacter>(OtherActor);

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

void AMechBossAICharacter::ResetLoseSightTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(LoseSightTimerHandle);
	World->GetTimerManager().SetTimer(LoseSightTimerHandle, this, &AMechBossAICharacter::HandleLoseSight, LoseSightTime, false);
}

void AMechBossAICharacter::HandleLoseSight()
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

void AMechBossAICharacter::Server_PlayDefaultAttack_Implementation()
{
	if (bIsKnocked || IsDie)
	{
		return;
	}

	// 서버에서만 랜덤을 한 번 결정
	const int32 RandomIndex = FMath::RandRange(0, 5);

	// 결정된 값을 모든 클라이언트에게 동일하게 전달
	Multicast_PlayDefaultAttack(RandomIndex);
}

void AMechBossAICharacter::Multicast_PlayDefaultAttack_Implementation(int32 AttackIndex)
{
	const float AttackPlayRate = bIsPhase2 ? 1.5f : 1.0f;

	switch (AttackIndex)
	{
	case 0:
		if (AIChrAttackMontage)
		{
			PlayAnimMontage(AIChrAttackMontage, AttackPlayRate);
		}
		break;

	case 1:
		if (AIChrAttackMontage2)
		{
			PlayAnimMontage(AIChrAttackMontage2, AttackPlayRate);
		}
		break;

	case 2:
		if (AIChrAttackMontage3)
		{
			PlayAnimMontage(AIChrAttackMontage3, AttackPlayRate);
		}
		break;

	case 3:
		if (AIChrAttackMontage4)
		{
			PlayAnimMontage(AIChrAttackMontage4, AttackPlayRate);
		}
		break;

	case 4:
		if (AIChrAttackMontage5)
		{
			PlayAnimMontage(AIChrAttackMontage5, AttackPlayRate);
		}
		break;

	case 5:
		if (AIChrAttackMontage6)
		{
			PlayAnimMontage(AIChrAttackMontage6, AttackPlayRate);
		}
		break;

	default:
		break;
	}
}

void AMechBossAICharacter::Server_HitMontage_Implementation()
{
	Multicast_HitMontage();
}

void AMechBossAICharacter::Multicast_HitMontage_Implementation()
{
	if (AIHitMontage)
	{
		PlayAnimMontage(AIHitMontage);
	}
}

void AMechBossAICharacter::Server_DieMontage_Implementation()
{
	Multicast_DieMontage();
}

void AMechBossAICharacter::Multicast_DieMontage_Implementation()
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

void AMechBossAICharacter::PlayFootStepSound()
{
	if (!IsDie && IsValid(FootStepSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, FootStepSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AMechBossAICharacter::PlayAttackSound()
{
	if (!IsDie && IsValid(AttackSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, AttackSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AMechBossAICharacter::PlayReloadSound()
{
	if (!IsDie && IsValid(ReloadSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AMechBossAICharacter::PlayKnockSound()
{
	if (!IsDie && IsValid(KnockSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, KnockSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AMechBossAICharacter::Multicast_PlayLightningSound_Implementation(FVector SoundLocation)
{
	if (IsValid(LightningSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, LightningSound, SoundLocation, SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AMechBossAICharacter::Multicast_PlayFireSound_Implementation(FVector SoundLocation)
{
	if (IsValid(FireSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, SoundLocation, SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void AMechBossAICharacter::DisableAllCollisionsOnDeath()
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

void AMechBossAICharacter::OnRep_HP()
{
	Super::OnRep_HP();
	OnBossHPChanged.Broadcast(HP, MaxHP);
}

void AMechBossAICharacter::OnRep_KnockAt4000()
{
	if (bHasTriggeredKnockAt4000)
		OnBossPhaseTransitionStarted.Broadcast();
}

void AMechBossAICharacter::OnRep_Shield()
{
	UpdateShieldBar();

	// 보호막이 0이면 숨김
	if (Shield <= 0.f)
	{
		SetShieldBarVisible(false);
	}
	else
	{
		SetShieldBarVisible(true);
	}
}

void AMechBossAICharacter::OnRep_FinalShieldPhase()
{
	// 최종 보호막 페이즈 시작 시 클라에서도 위젯 표시
	if (bHasActivatedFinalShieldPhase && Shield > 0.f)
	{
		SetShieldBarVisible(true);
		UpdateShieldBar();
	}
	else
	{
		SetShieldBarVisible(false);
	}
}

void AMechBossAICharacter::OnRep_FinalShieldTimerActive()
{
	if (bFinalShieldTimerActive && Shield > 0.f)
	{
		SetShieldBarVisible(true);
		UpdateShieldBar();
	}
	else if (!bFinalShieldTimerActive)
	{
		SetShieldBarVisible(false);
	}
}

void AMechBossAICharacter::Multicast_DisableAllCollisionsOnDeath_Implementation()
{
	DisableAllCollisionsOnDeath();
}

void AMechBossAICharacter::StopMovementForKnockState()
{
	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		AIController->StopMovement();
		AIController->ClearFocus(EAIFocusPriority::Gameplay);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->Velocity = FVector::ZeroVector;
		MoveComp->DisableMovement();
	}
}

void AMechBossAICharacter::RestoreMovementAfterKnockState()
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->SetMovementMode(MOVE_Walking);
		MoveComp->StopMovementImmediately();
	}

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* BlackBoard = AIController->GetBlackboardComponent())
		{
			if (AActor* TargetActor = Cast<AActor>(BlackBoard->GetValueAsObject(TEXT("TargetActor"))))
			{
				AIController->SetFocus(TargetActor, EAIFocusPriority::Gameplay);
			}
		}
	}
}

float AMechBossAICharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	if (IsDie || HP <= 0.f || bFinalShieldFailed)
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

	float RemainingDamage = DamageAmount;

	// 보호막이 있으면 보호막부터 먼저 차감
	if (Shield > 0.f)
	{
		const float DamageToShield = FMath::Min(Shield, RemainingDamage);
		Shield -= DamageToShield;
		RemainingDamage -= DamageToShield;

		OnRep_Shield();

		//CUSTOM_LOG("Shield : %f", Shield);
	}

	// 최종 보호막 파훼 성공
	if (bFinalShieldTimerActive && !bFinalShieldBrokenInTime && Shield <= 0.f && bHasActivatedFinalShieldPhase)
	{
		Shield = 0.f;
		OnBossHPChanged.Broadcast(HP, MaxHP);
		HandleFinalShieldBreakSuccess();
		return DamageAmount;
	}

	// 남은 데미지만 HP에 적용
	if (RemainingDamage > 0.f)
	{
		HP -= RemainingDamage;
		if (HP < 0.f)
		{
			HP = 0.f;
		}
	}

	OnBossHPChanged.Broadcast(HP, MaxHP);

	// 1페이즈 Knock 상태 진입
	if (HP <= 4000.f && !bHasTriggeredKnockAt4000 && !IsDie)
	{
		bHasTriggeredKnockAt4000 = true;
		bIsKnocked = true;
		OnBossPhaseTransitionStarted.Broadcast();

		// 총쏘는 공격일시 공격 중단
		Server_StopAutoFire();
		RestoreDefaultAttackMode();

		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
			{
				BB->SetValueAsBool(TEXT("IsKnocked"), true);
			}
		}
		StopMovementForKnockState();

		// 그로기 몽타주 실행
		Server_PlayKnockMontage();

		GetWorldTimerManager().SetTimer(
			KnockEndTimerHandle,
			this,
			&AMechBossAICharacter::EndKnockState,
			7.0f,
			false
		);
	}

	// 보호막 패턴 진입
	if (HP <= 1500.f && !bHasActivatedFinalShieldPhase && !IsDie)
	{
		bHasActivatedFinalShieldPhase = true;
		bIsFinalKnockState = true;
		bIsKnocked = true;

		// HP는 1500 밑으로 떨어지지 않게 잠깐 고정
		HP = 1500.f;

		// 보호막 1000 생성
		Shield = MaxShield;

		bFinalShieldBrokenInTime = false;
		bFinalShieldTimerActive = true;
		bFinalShieldFailed = false;

		// 서버에서도 즉시 UI 반영
		OnRep_FinalShieldPhase();
		OnRep_Shield();
		OnRep_FinalShieldTimerActive();

		// UI 갱신
		OnBossHPChanged.Broadcast(HP, MaxHP);

		// 총쏘는 공격일시 공격 중단
		Server_StopAutoFire();
		RestoreDefaultAttackMode();

		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
			{
				BB->SetValueAsBool(TEXT("IsKnocked"), true);
			}
		}
		StopMovementForKnockState();

		// 그로기 몽타주 실행
		Server_PlayKnockMontage();

		// 나이아가라 이펙트 켜기
		Multicast_FinalKnockEffectActive(true);

		GetWorldTimerManager().ClearTimer(FinalShieldFailTimerHandle);
		GetWorldTimerManager().SetTimer(
			FinalShieldFailTimerHandle,
			this,
			&AMechBossAICharacter::HandleFinalShieldFail,
			FinalShieldDuration,
			false
		);

		GetWorldTimerManager().SetTimer(
			KnockEndTimerHandle,
			this,
			&AMechBossAICharacter::EndKnockState,
			7.0f,
			false
		);

		OnBossHPChanged.Broadcast(HP, MaxHP);

		//CUSTOM_LOG("Final Shield Phase Activated! HP : %f / Shield : %f", HP, Shield);

		// 여기서 바로 죽음 판정으로 내려가지 않도록 반환
		return DamageAmount;
	}

	// 히트 애니메이션
	//UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

	//const bool bIsAnyAttackMontagePlaying =
	//	(AIChrAttackMontage && AnimInst->Montage_IsPlaying(AIChrAttackMontage)) ||
	//	(AIChrAttackMontage2 && AnimInst->Montage_IsPlaying(AIChrAttackMontage2)) ||
	//	(AIChrAttackMontage3 && AnimInst->Montage_IsPlaying(AIChrAttackMontage3)) ||
	//	(AIChrAttackMontage4 && AnimInst->Montage_IsPlaying(AIChrAttackMontage4)) ||
	//	(AIChrAttackMontage5 && AnimInst->Montage_IsPlaying(AIChrAttackMontage5)) ||
	//	(AIChrAttackMontage6 && AnimInst->Montage_IsPlaying(AIChrAttackMontage6));

	//if (!bIsAnyAttackMontagePlaying && !bIsKnocked)
	//{
	//	Server_HitMontage();
	//}

	if (HP <= 0.f && Shield <= 0.f && !IsDie && (!bHasActivatedFinalShieldPhase || bFinalShieldBrokenInTime))
	{
		HP = 0.f;
		Shield = 0.f;
		IsDie = true;
		OnBossHPChanged.Broadcast(HP, MaxHP);
		OnBossDied.Broadcast();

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
			KillerPlayer->Server_AddExp(500);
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

void AMechBossAICharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMechBossAICharacter, IsDie);
	DOREPLIFETIME(AMechBossAICharacter, bIsKnocked);
	DOREPLIFETIME(AMechBossAICharacter, bHasTriggeredKnockAt4000);
	DOREPLIFETIME(AMechBossAICharacter, bIsPhase2);

	DOREPLIFETIME(AMechBossAICharacter, Shield);
	DOREPLIFETIME(AMechBossAICharacter, bHasActivatedFinalShieldPhase);
	DOREPLIFETIME(AMechBossAICharacter, bIsFinalKnockState);

	DOREPLIFETIME(AMechBossAICharacter, bFinalShieldBrokenInTime);
	DOREPLIFETIME(AMechBossAICharacter, bFinalShieldTimerActive);
}

void AMechBossAICharacter::Server_PlayKnockMontage_Implementation()
{
	Multicast_PlayKnockMontage();
}

void AMechBossAICharacter::Multicast_PlayKnockMontage_Implementation()
{
	if (KnockMontage)
	{
		PlayAnimMontage(KnockMontage);
	}
}

void AMechBossAICharacter::HandleFinalShieldFail()
{
	if (!HasAuthority() || IsDie)
	{
		return;
	}

	if (bFinalShieldBrokenInTime || Shield <= 0.f)
	{
		return;
	}

	bFinalShieldFailed = true;
	bFinalShieldTimerActive = false;
	bIsKnocked = true;
	Shield = 0.f;

	Server_StopAutoFire();
	RestoreDefaultAttackMode();

	// 서버에서도 즉시 UI 반영
	OnRep_Shield();
	OnRep_FinalShieldTimerActive();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		if (AIController->BrainComponent)
		{
			if (UBehaviorTreeComponent* BT = Cast<UBehaviorTreeComponent>(AIController->BrainComponent))
			{
				BT->StopTree();
			}
		}

		AIController->StopMovement();
		AIController->ClearFocus(EAIFocusPriority::Gameplay);

		if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("IsKnocked"), true);
		}
	}

	Multicast_StopBossAndPlayRoar();

	GetWorldTimerManager().ClearTimer(FinalShieldDestroyTimerHandle);
	GetWorldTimerManager().SetTimer(
		FinalShieldDestroyTimerHandle,
		this,
		&AMechBossAICharacter::DestroyBossAfterRoar,
		4.5f,
		false
	);

	//CUSTOM_LOG("Final Shield Break Failed. Boss will be destroyed after roar.");
}

void AMechBossAICharacter::HandleFinalShieldBreakSuccess()
{
	if (!HasAuthority() || IsDie)
	{
		return;
	}

	bFinalShieldBrokenInTime = true;
	bFinalShieldTimerActive = false;
	bFinalShieldFailed = false;
	bIsFinalKnockState = true;
	bIsKnocked = true;

	GetWorldTimerManager().ClearTimer(FinalShieldFailTimerHandle);

	Multicast_FinalKnockEffectActive(false);

	Server_StopAutoFire();
	RestoreDefaultAttackMode();

	Shield = 0.f;
	OnRep_Shield();

	bFinalShieldTimerActive = false;
	OnRep_FinalShieldTimerActive();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		AIController->StopMovement();
		AIController->ClearFocus(EAIFocusPriority::Gameplay);

		if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("IsKnocked"), true);
		}
	}

	Server_PlayKnockMontage();

	GetWorldTimerManager().ClearTimer(KnockEndTimerHandle);
	GetWorldTimerManager().SetTimer(
		KnockEndTimerHandle,
		this,
		&AMechBossAICharacter::EndKnockState,
		7.0f,
		false
	);

	//CUSTOM_LOG("Final Shield Break Success!");
}

void AMechBossAICharacter::DestroyBossAfterRoar()
{
	if (!HasAuthority())
	{
		return;
	}

	// 폭발 데미지
	float FinalExplosionDamage = 5000.f;

	// 폭발 이펙트 재생
	Multicast_PlayExplosionEffect();

	// 플레이어만 찾기 위한 오버랩
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel4));

	TArray<AActor*> IgnoreActors;
	IgnoreActors.Add(this);

	TArray<AActor*> OverlappedActors;

	const bool bFound = UKismetSystemLibrary::SphereOverlapActors(
		this,
		GetActorLocation(),
		ExplosionRadius,
		ObjectTypes,
		nullptr,
		IgnoreActors,
		OverlappedActors
	);

	if (bFound)
	{
		APawn* InstigatorPawn = GetInstigator();
		AController* InstigatorController = InstigatorPawn ? InstigatorPawn->GetController() : nullptr;

		for (AActor* HitActor : OverlappedActors)
		{
			if (!IsValid(HitActor))
			{
				continue;
			}

			// 플레이어 캐릭터에게만 데미지
			APlayerCharacter* Player = Cast<APlayerCharacter>(HitActor);
			if (!IsValid(Player))
			{
				continue;
			}

			// 이미 죽은 플레이어면 스킵하고 싶으면 이 조건 유지
			if (Player->bIsDead)
			{
				continue;
			}

			UGameplayStatics::ApplyDamage(
				Player,
				FinalExplosionDamage,
				InstigatorController,
				this,
				UDamageType::StaticClass()
			);
		}
	}

	Destroy();
}

void AMechBossAICharacter::Multicast_StopBossAndPlayRoar_Implementation()
{
	UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInst)
	{
		return;
	}

	if (RoarMontage)
	{
		AnimInst->Montage_Play(RoarMontage, 0.5f);
	}
}

void AMechBossAICharacter::EndFinalKnockState()
{
	if (!HasAuthority())
	{
		return;
	}

	// 최종 그로기는 페이즈2 재진입 연출이 아니라
	// 단순히 그로기 해제 + 전투 재개만 한다.
	bIsKnocked = false;
	RestoreMovementAfterKnockState();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("IsKnocked"), false);
			BB->SetValueAsFloat(TEXT("AttackWaitTime"), 2.f);
		}
	}
}

void AMechBossAICharacter::Multicast_FinalKnockEffectActive_Implementation(bool bActive)
{
	if (!IsValid(FinalKnockNiagaraComp))
	{
		return;
	}

	FinalKnockNiagaraComp->SetVisibility(bActive, true);

	if (bActive)
	{
		if (!FinalKnockNiagaraComp->IsActive())
		{
			FinalKnockNiagaraComp->Activate(true);
		}
	}
	else
	{
		if (FinalKnockNiagaraComp->IsActive())
		{
			FinalKnockNiagaraComp->Deactivate();
		}
	}
}

void AMechBossAICharacter::Multicast_PlayFinalKnockRecover_Implementation()
{
	// 필요하면 최종 그로기 해제 연출용 몽타주를 따로 넣고,
	// 지금은 비워두거나 Knock/Roar 없이 넘어감
}

void AMechBossAICharacter::Multicast_PlayExplosionEffect_Implementation()
{
	if (IsValid(ExplosionSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}

	if (ExplosionEffectAsset)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			ExplosionEffectAsset,
			GetActorLocation(),
			GetActorRotation(),
			FVector(10.f, 10.f, 10.f),
			true,
			true,
			ENCPoolMethod::None,
			true
		);
	}
}

void AMechBossAICharacter::InitShieldBarWidget()
{
	if (!ShieldBarWidgetComponent)
	{
		return;
	}

	UUserWidget* ShieldWidget = ShieldBarWidgetComponent->GetUserWidgetObject();
	if (!ShieldWidget)
	{
		return;
	}

	UWidget* FoundWidget = ShieldWidget->GetWidgetFromName(TEXT("PB_Shield"));
	if (!FoundWidget)
	{
		return;
	}

	ShieldProgressBar = Cast<UProgressBar>(FoundWidget);
	if (ShieldProgressBar)
	{
		const float Percent = (MaxShield > 0.f) ? (Shield / MaxShield) : 0.f;
		ShieldProgressBar->SetPercent(Percent);
	}
}

void AMechBossAICharacter::UpdateShieldBar()
{
	if (!ShieldProgressBar)
	{
		InitShieldBarWidget();
	}

	if (!ShieldProgressBar)
	{
		return;
	}

	const float Percent = (MaxShield > 0.f)
		? FMath::Clamp(Shield / MaxShield, 0.f, 1.f)
		: 0.f;

	ShieldProgressBar->SetPercent(Percent);
}

void AMechBossAICharacter::SetShieldBarVisible(bool bVisible)
{
	if (!ShieldBarWidgetComponent)
	{
		return;
	}

	ShieldBarWidgetComponent->SetHiddenInGame(!bVisible);
	ShieldBarWidgetComponent->SetVisibility(bVisible);
}

void AMechBossAICharacter::EndKnockState()
{
	if (!HasAuthority())
	{
		return;
	}

	// 최종 그로기면 기존 페이즈2 연출을 다시 타지 않는다.
	if (bIsFinalKnockState)
	{
		Multicast_PlayFinalKnockRecover();

		GetWorldTimerManager().SetTimer(
			RoarEndTimerHandle,
			this,
			&AMechBossAICharacter::EndFinalKnockState,
			0.2f,
			false
		);

		return;
	}

	// 첫 번째 그로기만 기존 포효 + 머티리얼 변경 + 페이즈2 진입
	Multicast_PlayRoarAndChangeMaterial();

	GetWorldTimerManager().SetTimer(
		RoarEndTimerHandle,
		this,
		&AMechBossAICharacter::FinishRoarState,
		2.2f,
		false
	);
}

void AMechBossAICharacter::Multicast_PlayRoarAndChangeMaterial_Implementation()
{
	if (!IsDie && IsValid(RoarSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, RoarSound, GetActorLocation(), SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}

	// Roar 몽타주 재생
	UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInst)
	{
		return;
	}

	if (RoarMontage)
	{
		AnimInst->Montage_Play(RoarMontage);
	}

	// 머티리얼 2개 변경
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	if (ChangedMaterial0)
	{
		MeshComp->SetMaterial(MaterialElementIndex0, ChangedMaterial0);
	}

	if (ChangedMaterial1)
	{
		MeshComp->SetMaterial(MaterialElementIndex1, ChangedMaterial1);
	}
}

void AMechBossAICharacter::FinishRoarState()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsKnocked = false;
	bIsPhase2 = true;
	RestoreMovementAfterKnockState();
	OnBossPhase2Activated.Broadcast();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("IsKnocked"), false);
			BB->SetValueAsFloat(TEXT("AttackWaitTime"), 2.f);

			if (AActor* TargetActor = Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor"))))
			{
				AIController->SetFocus(TargetActor, EAIFocusPriority::Gameplay);
			}
		}
	}
}

void AMechBossAICharacter::Server_SpawnAttack4DamageZones_Implementation()
{
	if (!HasAuthority())
	{
		return;
	}

	if (!bIsPhase2)
	{
		return;
	}

	if (!Phase2DamageZoneClass)
	{
		return;
	}

	Multicast_PlayLightningSound(GetActorLocation());

	for (int32 i = 0; i < Attack4ZoneSpawnCount; ++i)
	{
		const float RandomAngleDeg = FMath::RandRange(0.f, 360.f);
		const float RandomRadius = FMath::RandRange(Attack4SpawnMinRadius, Attack4SpawnMaxRadius);

		const FVector ForwardDir = FVector(
			FMath::Cos(FMath::DegreesToRadians(RandomAngleDeg)),
			FMath::Sin(FMath::DegreesToRadians(RandomAngleDeg)),
			0.f
		);

		const FVector SpawnLocation =
			GetActorLocation() + (ForwardDir * RandomRadius);

		const FRotator SpawnRotation = FRotator::ZeroRotator;

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		GetWorld()->SpawnActor<AMechBossDamageActor>(
			Phase2DamageZoneClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);
	}
}

void AMechBossAICharacter::SpawnNextAttackLightning()
{
	if (!HasAuthority())
	{
		return;
	}

	if (!Phase2DamageZoneClass)
	{
		GetWorldTimerManager().ClearTimer(Attack3LightningTimerHandle);
		return;
	}

	int32 MaxSpawnCount = Attack3LightningSpawnCount;

	if (CurrentLightningPatternIndex == 2)
	{
		MaxSpawnCount = 2;
	}

	if (CurrentAttack3LightningIndex >= MaxSpawnCount)
	{
		GetWorldTimerManager().ClearTimer(Attack3LightningTimerHandle);
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		GetWorldTimerManager().ClearTimer(Attack3LightningTimerHandle);
		return;
	}

	const float Distance =
		Attack3LightningStartDistance +
		(Attack3LightningStepDistance * CurrentAttack3LightningIndex);

	const FVector BossLocation = GetActorLocation();
	const FVector ForwardVector = GetActorForwardVector();

	TArray<float> Angles;

	// Attack1 : 72도씩 5방향
	if (CurrentLightningPatternIndex == 1)
	{
		Angles = { 0.f, 72.f, 144.f, 216.f, 288.f };
	}
	// Attack2
	else if (CurrentLightningPatternIndex == 2)
	{
		Angles = { -90.f, -60.f, -30.f, 30.f, 60.f, 90.f };
	}
	// Attack3 : 직선
	else
	{
		Angles = { 0.f };
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	bool bPlayedLightningSound = false;
	for (float Angle : Angles)
	{
		const FVector RotatedDirection =
			FRotator(0.f, Angle, 0.f).RotateVector(ForwardVector);

		const FVector SpawnLocation =
			BossLocation + (RotatedDirection * Distance);

		if (!bPlayedLightningSound)
		{
			Multicast_PlayLightningSound(SpawnLocation);
			bPlayedLightningSound = true;
		}

		World->SpawnActor<AMechBossDamageActor>(
			Phase2DamageZoneClass,
			SpawnLocation,
			RotatedDirection.Rotation(),
			SpawnParams
		);
	}

	CurrentAttack3LightningIndex++;
}

void AMechBossAICharacter::Server_StartLightningPattern_Implementation(int32 InPatternIndex)
{
	StartLightningPattern(InPatternIndex);
}

void AMechBossAICharacter::StartLightningPattern(int32 InPatternIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!bIsPhase2)
	{
		return;
	}

	if (!Phase2DamageZoneClass)
	{
		return;
	}

	CurrentLightningPatternIndex = InPatternIndex;
	CurrentAttack3LightningIndex = 0;

	GetWorldTimerManager().ClearTimer(Attack3LightningTimerHandle);

	// 첫 번째는 바로 생성
	SpawnNextAttackLightning();

	int32 MaxSpawnCount = Attack3LightningSpawnCount;

	if (CurrentLightningPatternIndex == 2)
	{
		MaxSpawnCount = 2;
	}

	if (MaxSpawnCount > 1)
	{
		GetWorldTimerManager().SetTimer(
			Attack3LightningTimerHandle,
			this,
			&AMechBossAICharacter::SpawnNextAttackLightning,
			Attack3LightningInterval,
			true
		);
	}
}

void AMechBossAICharacter::ApplyAttack6Mode()
{
	AMechBossAIController* AIController = Cast<AMechBossAIController>(GetController());
	if (AIController)
	{
		AIController->AttackRange = Attack6AttackRange;
	}

	AAIController* BaseAIController = Cast<AAIController>(GetController());
	if (BaseAIController)
	{
		UBlackboardComponent* Blackboard = BaseAIController->GetBlackboardComponent();
		if (Blackboard)
		{
			Blackboard->SetValueAsFloat(TEXT("MoveToDistance"), Attack6MoveToDistance);
		}
	}
}

void AMechBossAICharacter::RestoreDefaultAttackMode()
{
	AMechBossAIController* AIController = Cast<AMechBossAIController>(GetController());
	if (AIController)
	{
		AIController->AttackRange = DefaultAttackRange;
	}

	AAIController* BaseAIController = Cast<AAIController>(GetController());
	if (BaseAIController)
	{
		UBlackboardComponent* Blackboard = BaseAIController->GetBlackboardComponent();
		if (Blackboard)
		{
			Blackboard->SetValueAsFloat(TEXT("MoveToDistance"), DefaultMoveToDistance);
		}
	}
}

void AMechBossAICharacter::Server_StartAutoFire_Implementation()
{
	if (!HasAuthority())
	{
		return;
	}

	if (IsDie)
	{
		return;
	}

	// 기존 타이머들 정리
	GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
	GetWorldTimerManager().ClearTimer(AutoFireForceStopTimerHandle);

	// 첫 발 즉시
	HandleAutoFire();

	// 이후 반복 발사
	GetWorldTimerManager().SetTimer(
		AutoFireTimerHandle,
		this,
		&AMechBossAICharacter::HandleAutoFire,
		Attack6FireInterval,
		true
	);

	// 노티파이 End가 안 와도 2초 뒤 무조건 종료
	GetWorldTimerManager().SetTimer(
		AutoFireForceStopTimerHandle,
		this,
		&AMechBossAICharacter::ForceStopAutoFire,
		2.0f,
		false
	);
}

void AMechBossAICharacter::Server_StopAutoFire_Implementation()
{
	if (!HasAuthority())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
	GetWorldTimerManager().ClearTimer(AutoFireForceStopTimerHandle);
}

void AMechBossAICharacter::HandleAutoFire()
{
	if (!HasAuthority())
	{
		return;
	}

	if (IsDie)
	{
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
		return;
	}

	UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
	if (!Blackboard)
	{
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
		return;
	}

	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TEXT("TargetActor")));
	if (!TargetActor)
	{
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
		GetWorldTimerManager().ClearTimer(AutoFireForceStopTimerHandle);
		Server_EndAttack6Mode();
		return;
	}

	if (!AIAmmoClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AIAmmoClass not set"));
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
		return;
	}

	if (!GunFireMesh)
	{
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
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
	SpawnParams.Instigator = this;

	AActor* SpawnedActor = World->SpawnActor<AActor>(
		AIAmmoClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	AAmmoActor* SpawnedAmmo = Cast<AAmmoActor>(SpawnedActor);
	if (SpawnedAmmo)
	{
		SpawnedAmmo->Fire(Direction);
		SpawnedAmmo->SetOverrideDamage(10.f);
		Multicast_PlayFireSound(SpawnLocation);
	}
}

void AMechBossAICharacter::Server_BeginAttack6Mode_Implementation()
{
	ApplyAttack6Mode();
}

void AMechBossAICharacter::Server_EndAttack6Mode_Implementation()
{
	RestoreDefaultAttackMode();
}

void AMechBossAICharacter::ForceStopAutoFire()
{
	if (!HasAuthority())
	{
		return;
	}

	// 반복 발사 종료
	GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);

	// 강제 종료 타이머도 정리
	GetWorldTimerManager().ClearTimer(AutoFireForceStopTimerHandle);

	// Attack6 모드 원복
	Server_EndAttack6Mode();
}

void AMechBossAICharacter::SetIntroFinished(bool bNewIntroFinished)
{
	bIntroFinished = bNewIntroFinished;
	if (bIntroFinished)
		OnBossIntroFinished.Broadcast();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
		{
			BB->SetValueAsBool(TEXT("IntroFinished"), bIntroFinished);
		}
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		if (bIntroFinished)
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
		else
		{
			MoveComp->StopMovementImmediately();
			MoveComp->DisableMovement();
		}
	}
}

APlayerCharacter* AMechBossAICharacter::FindNextTargetActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(World, APlayerCharacter::StaticClass(), FoundPlayers);

	if (FoundPlayers.Num() == 0)
	{
		return nullptr;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	AActor* CurrentTarget = nullptr;

	if (AIController)
	{
		if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
		{
			CurrentTarget = Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor")));
		}
	}

	TArray<APlayerCharacter*> Candidates;

	for (AActor* Actor : FoundPlayers)
	{
		APlayerCharacter* Player = Cast<APlayerCharacter>(Actor);
		if (!Player)
		{
			continue;
		}

		// 죽은 플레이어 제외
		if (Player->bIsDead)
		{
			continue;
		}

		// 현재 타겟은 우선 제외해서 다른 사람으로 바꾸도록
		//if (Player == CurrentTarget)
		//{
		//	continue;
		//}

		// 너무 멀면 제외
		const float Dist = FVector::Dist(GetActorLocation(), Player->GetActorLocation());
		if (Dist > PSensingComp->SightRadius)
		{
			continue;
		}

		Candidates.Add(Player);
	}

	// 다른 후보가 있으면 그중 랜덤 선택
	if (Candidates.Num() > 0)
	{
		const int32 RandIndex = FMath::RandRange(0, Candidates.Num() - 1);
		return Candidates[RandIndex];
	}

	// 다른 후보가 없으면 기존 타겟 유지 가능
	return Cast<APlayerCharacter>(CurrentTarget);
}

void AMechBossAICharacter::EnsureBossCombatState(AAIController* AIController, UBlackboardComponent* Blackboard)
{
	if (!AIController || !Blackboard)
	{
		return;
	}

	// 그로기가 끝났는데 블랙보드가 여전히 그로기 상태면 BT가 아무 것도 못 할 수 있으니 즉시 복구한다.
	if (!bIsKnocked && Blackboard->GetValueAsBool(TEXT("IsKnocked")))
	{
		Blackboard->SetValueAsBool(TEXT("IsKnocked"), false);
	}

	// 전투 가능한 상태인데 이동이 꺼져 있으면 BT가 MoveTo를 실행해도 실제로는 멈춰 있게 된다.
	if (bIntroFinished)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			if (MoveComp->MovementMode == MOVE_None)
			{
				RestoreMovementAfterKnockState();
			}
		}
	}

	AActor* CurrentTarget = Cast<AActor>(Blackboard->GetValueAsObject(TEXT("TargetActor")));

	if (APlayerCharacter* TargetPlayer = Cast<APlayerCharacter>(CurrentTarget))
	{
		if (TargetPlayer->bIsDead)
		{
			Blackboard->SetValueAsObject(TEXT("TargetActor"), nullptr);
			AIController->ClearFocus(EAIFocusPriority::Gameplay);
			CurrentTarget = nullptr;
		}
	}

	if (CurrentTarget)
	{
		AIController->SetFocus(CurrentTarget, EAIFocusPriority::Gameplay);
		OutOfRangeAccumulatedTime = 0.f;
		return;
	}

	AIController->ClearFocus(EAIFocusPriority::Gameplay);

	// 타겟을 잃고 멈춘 뒤 시야 이벤트가 다시 안 들어오면 그대로 굳을 수 있어,
	// 틱에서 한 번 더 살아 있는 플레이어를 찾아 타겟을 복구한다.
	if (!Blackboard->GetValueAsObject(TEXT("TargetActor")))
	{
		if (APlayerCharacter* NewTarget = FindNextTargetActor())
		{
			Blackboard->SetValueAsObject(TEXT("TargetActor"), NewTarget);
			AIController->SetFocus(NewTarget, EAIFocusPriority::Gameplay);
			OutOfRangeAccumulatedTime = 0.f;
			ResetLoseSightTimer();
		}
	}
}

void AMechBossAICharacter::ChangeTargetAfterAttack()
{
	if (!HasAuthority())
	{
		return;
	}

	if (IsDie)
	{
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		return;
	}

	UBlackboardComponent* BB = AIController->GetBlackboardComponent();
	if (!BB)
	{
		return;
	}

	APlayerCharacter* NewTarget = FindNextTargetActor();
	BB->SetValueAsObject(TEXT("TargetActor"), NewTarget);

	OutOfRangeAccumulatedTime = 0.f;

	// 새 타겟이 있으면 시야 유실 타이머도 다시 시작
	if (NewTarget)
	{
		ResetLoseSightTimer();
		//CUSTOM_LOG("Target Changed After Attack: %s", *NewTarget->GetName());
	}
	else
	{
		//CUSTOM_LOG("Target Changed After Attack: None");
	}
}

// Called when the game starts or when spawned
void AMechBossAICharacter::BeginPlay()
{
	Super::BeginPlay();

	InitShieldBarWidget();

	if (Shield > 0.f)
	{
		SetShieldBarVisible(true);
		UpdateShieldBar();
	}
	else
	{
		SetShieldBarVisible(false);
	}

	// 컷신 시작 전에는 움직이지 않도록 잠가둠
	if (!bIntroFinished)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
			MoveComp->DisableMovement();
		}
	}

	if (HasAuthority())
	{
		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
			{
				BB->SetValueAsBool(TEXT("IntroFinished"), bIntroFinished);
			}
		}
	}

	if (HasAuthority())
	{
		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
			{
				BB->SetValueAsFloat(TEXT("AttackWaitTime"), 3.2f);
				BB->SetValueAsFloat(TEXT("MoveToDistance"), 300.f);
			}
		}
	}
}

// Called every frame
void AMechBossAICharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDie || bIsKnocked)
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

	if (HasAuthority())
	{
		EnsureBossCombatState(AIController, BlackBoard);
	}

	// 현재 블랙보드에 저장된 타겟 가져오기
	AActor* TargetActor = Cast<AActor>(BlackBoard->GetValueAsObject(FName("TargetActor")));
	if (!TargetActor)
	{
		// 타겟이 없으면 누적 시간 초기화
		OutOfRangeAccumulatedTime = 0.f;
		Server_StopAutoFire();
		Server_EndAttack6Mode();
		return;
	}

	// 타겟이 플레이어 캐릭터라면 죽었는지 확인
	APlayerCharacter* TargetPlayer = Cast<APlayerCharacter>(TargetActor);
	if (TargetPlayer && TargetPlayer->bIsDead)
	{
		BlackBoard->SetValueAsObject(FName("TargetActor"), nullptr);
		OutOfRangeAccumulatedTime = 0.f;
		Server_StopAutoFire();
		Server_EndAttack6Mode();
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

			Server_StopAutoFire();
			Server_EndAttack6Mode();
		}
	}
	else
	{
		// 다시 가까워졌으면 누적 초기화
		OutOfRangeAccumulatedTime = 0.f;
	}

}

// Called to bind functionality to input
void AMechBossAICharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

