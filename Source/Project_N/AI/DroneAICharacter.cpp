// Fill out your copyright notice in the Description page of Project Settings.


#include "DroneAICharacter.h"

#include "DroneAIController.h"
#include "NiagaraComponent.h"
#include "PlayerCharacter.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Perception/PawnSensingComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundCue.h"
#include <NiagaraFunctionLibrary.h>
#include <System/QuestManagementSubsystem.h>

DEFINE_LOG_CATEGORY(DroneAICharacter)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(DroneAICharacter, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
ADroneAICharacter::ADroneAICharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MaxHP = 90.f;
	HP = MaxHP;

	// AI폰이 사용할 AI컨트롤러 지정
	AIControllerClass = ADroneAIController::StaticClass();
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
	PSensingComp->SightRadius = 1200.f;

	PSensingComp->OnSeePawn.AddDynamic(this, &ADroneAICharacter::OnSeePawn);

	// 브레스 나이아가라 컴포넌트 생성
	BoomNiagaraComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("BoomNiagaraComp"));

	// 메시의 EffectSocket에 붙이기
	BoomNiagaraComp->SetupAttachment(GetMesh(), TEXT("EffectSocket"));

	// 처음 위치/회전은 소켓 기준
	BoomNiagaraComp->SetRelativeLocation(FVector::ZeroVector);
	BoomNiagaraComp->SetRelativeRotation(FRotator::ZeroRotator);

	// 처음에는 자동 재생 끄기
	BoomNiagaraComp->SetAutoActivate(false);

	// 처음에는 보이지 않게
	BoomNiagaraComp->SetVisibility(false);

	// 몽타주 가져오기
	// /Script/Engine.AnimMontage'/Game/AI/DroneAI/Anim_Wings_Montage.Anim_Wings_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> DieMontageAsset(TEXT("AnimMontage'/Game/AI/DroneAI/Anim_Wings_Montage.Anim_Wings_Montage'"));

	if (DieMontageAsset.Succeeded())
	{
		AIDieMontage = DieMontageAsset.Object;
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

void ADroneAICharacter::OnSeePawn(APawn* SeenPawn)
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
				UObject* RefObj = BlackBoard->GetValueAsObject(FName("TargetActor"));

				if (RefObj == nullptr)
				{
					// 타겟 설정
					BlackBoard->SetValueAsObject(FName("TargetActor"), Character);

					// 나이아가라 이펙트 켜기
					Multicast_SetTargetEffectActive(true);

					// 타겟 잡으면 5초 뒤 자폭 시작
					StartSelfDestructTimer();
				}
			}
		}
	}
}

void ADroneAICharacter::Server_DieMontage_Implementation()
{
	Multicast_DieMontage();
}

void ADroneAICharacter::Multicast_DieMontage_Implementation()
{
	if (AIDieMontage)
	{
		PlayAnimMontage(AIDieMontage);
	}
}

void ADroneAICharacter::SetTargetEffectActive(bool bActive)
{
	if (!IsValid(BoomNiagaraComp))
	{
		return;
	}

	if (IsDie)
	{
		bActive = false;
	}

	BoomNiagaraComp->SetVisibility(bActive, true);

	if (bActive)
	{
		if (!BoomNiagaraComp->IsActive())
		{
			BoomNiagaraComp->Activate(true);
		}

		PlayTargetFoundSound();
	}
	else
	{
		if (BoomNiagaraComp->IsActive())
		{
			BoomNiagaraComp->Deactivate();
		}

		StopDroneSounds();
	}
}

void ADroneAICharacter::PlayTargetFoundSound()
{
	if (IsDie || !IsValid(TargetFoundSound))
	{
		return;
	}

	if (IsValid(TargetFoundAudioComponent) && TargetFoundAudioComponent->IsPlaying())
	{
		return;
	}

	TargetFoundAudioComponent = UGameplayStatics::SpawnSoundAttached(
		TargetFoundSound,
		GetRootComponent(),
		NAME_None,
		FVector::ZeroVector,
		EAttachLocation::KeepRelativeOffset,
		false,
		SoundVolume,
		SoundPitch,
		0.f,
		SoundAttenuation
	);
}

void ADroneAICharacter::StopDroneSounds()
{
	if (IsValid(TargetFoundAudioComponent))
	{
		TargetFoundAudioComponent->Stop();
		TargetFoundAudioComponent = nullptr;
	}
}

void ADroneAICharacter::Multicast_StopDroneSounds_Implementation()
{
	StopDroneSounds();
}

void ADroneAICharacter::StartSelfDestructTimer()
{
	if (!HasAuthority())
	{
		return;
	}

	// 이미 시작했으면 다시 시작하지 않음
	if (bSelfDestructStarted)
	{
		return;
	}

	bSelfDestructStarted = true;

	GetWorldTimerManager().SetTimer(SelfDestructTimerHandle, this, &ADroneAICharacter::ExplodeAndDestroy, SelfDestructDelay, false);
}

void ADroneAICharacter::ExplodeAndDestroy()
{
	if (!HasAuthority())
	{
		return;
	}

	// 이미 죽은 상태면 중복 폭발 방지
	if (IsDie)
	{
		return;
	}

	// 컨트롤러에서 폭발 데미지 가져오기
	IsDie = true;
	bSelfDestructStarted = false;
	GetWorldTimerManager().ClearTimer(SelfDestructTimerHandle);

	const FVector_NetQuantize ExplosionLocation = GetActorLocation();
	const FRotator ExplosionRotation = GetActorRotation();

	if (AAIController* AIController = Cast<AAIController>(GetController()))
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
	}

	if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
	{
		MovementComp->StopMovementImmediately();
		MovementComp->DisableMovement();
	}

	float FinalExplosionDamage = 50.f;

	ADroneAIController* DroneController = Cast<ADroneAIController>(GetController());
	if (IsValid(DroneController))
	{
		FinalExplosionDamage = DroneController->AttackDamage;
	}

	// 폭발 이펙트 재생
	Multicast_SetTargetEffectActive(false);
	Multicast_PlayExplosionEffectAt(ExplosionLocation, ExplosionRotation);

	// 플레이어만 찾기 위한 오버랩
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel4));

	TArray<AActor*> IgnoreActors;
	IgnoreActors.Add(this);

	TArray<AActor*> OverlappedActors;

	const bool bFound = UKismetSystemLibrary::SphereOverlapActors(
		this,
		ExplosionLocation,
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

	// 충돌 제거
	Multicast_DisableAllCollisionsOnDeath();
	HideDroneAfterDeath();
	GetWorldTimerManager().ClearTimer(DestroyAfterDeathTimerHandle);
	GetWorldTimerManager().SetTimer(DestroyAfterDeathTimerHandle, this, &ADroneAICharacter::DestroyDroneActor, 2.0f, false);
}

void ADroneAICharacter::Multicast_PlayExplosionEffectAt_Implementation(FVector_NetQuantize EffectLocation, FRotator EffectRotation)
{
	StopDroneSounds();

	if (ExplosionEffectAsset)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			ExplosionEffectAsset,
			EffectLocation,
			EffectRotation,
			FVector(1.f, 1.f, 1.f),
			true,
			true,
			ENCPoolMethod::None,
			true
		);
	}

	if (IsValid(ExplosionSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, EffectLocation, SoundVolume, SoundPitch, 0.f, SoundAttenuation);
	}
}

void ADroneAICharacter::Multicast_SetTargetEffectActive_Implementation(bool bActive)
{
	SetTargetEffectActive(bActive);
}

void ADroneAICharacter::DisableAllCollisionsOnDeath()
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

void ADroneAICharacter::Multicast_DisableAllCollisionsOnDeath_Implementation()
{
	DisableAllCollisionsOnDeath();
}

void ADroneAICharacter::HideDroneAfterDeath()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);

	if (GetMesh())
	{
		GetMesh()->SetVisibility(false, true);
	}

	if (BoomNiagaraComp)
	{
		BoomNiagaraComp->SetVisibility(false, true);
		BoomNiagaraComp->Deactivate();
	}
}

void ADroneAICharacter::DestroyDroneActor()
{
	Destroy();
}

// Called when the game starts or when spawned
void ADroneAICharacter::BeginPlay()
{
	Super::BeginPlay();
	
	// 디테일 패널에서 지정한 나이아가라 에셋을 컴포넌트에 연결
	if (BoomNiagaraComp && BoomEffectAsset)
	{
		BoomNiagaraComp->SetAsset(BoomEffectAsset);
	}
}

void ADroneAICharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SelfDestructTimerHandle);
	GetWorldTimerManager().ClearTimer(DestroyAfterDeathTimerHandle);

	Super::EndPlay(EndPlayReason);
}

float ADroneAICharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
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

						// 나이아가라 이펙트 켜기
						Multicast_SetTargetEffectActive(true);

						// 타겟 잡으면 5초 뒤 자폭 시작
						StartSelfDestructTimer();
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
		GetWorldTimerManager().ClearTimer(SelfDestructTimerHandle);
		bSelfDestructStarted = false;
		Multicast_SetTargetEffectActive(false);
		Multicast_StopDroneSounds();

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

		APlayerCharacter* KillerPlayer = EventInstigator ? Cast<APlayerCharacter>(EventInstigator->GetPawn()) : nullptr;
		if (KillerPlayer)
		{
			KillerPlayer->Server_AddExp(20);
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

		GetWorldTimerManager().ClearTimer(DestroyAfterDeathTimerHandle);

		// 일반 피격 사망은 원래처럼 잠시 남겨두고 삭제한다.
		SetLifeSpan(3.f);
	}

	//CUSTOM_LOG("HP : %f", HP);

	return DamageAmount;
}

// Called every frame
void ADroneAICharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ADroneAICharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void ADroneAICharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ADroneAICharacter, IsDie);
}

