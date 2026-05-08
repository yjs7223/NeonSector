#include "MechBossIntroTrigger.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/BoxComponent.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MechBossAICharacter.h"
#include "MovieSceneSequencePlayer.h"
#include "GameFramework/Character.h"
#include "PlayerCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AMechBossIntroTrigger::AMechBossIntroTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	bHasTriggered = false;

	// 박스 콜리전 생성
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(RootComponent);

	// 기본 박스 크기
	TriggerBox->SetBoxExtent(FVector(600.f, 600.f, 50.f));

	// 오버랩 전용 콜리전 설정
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);
}

void AMechBossIntroTrigger::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AMechBossIntroTrigger::OnTriggerBoxBeginOverlap);
	}
}

void AMechBossIntroTrigger::OnTriggerBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 이미 한 번 실행되었으면 다시 실행하지 않음
	if (bHasTriggered)
	{
		return;
	}

	// 오버랩한 액터가 플레이어 캐릭터인지 확인
	APlayerCharacter* OverlappedPlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (!OverlappedPlayerCharacter)
	{
		return;
	}

	// 플레이어 저장 및 한 번만 실행되도록 플래그 설정
	TriggeredPlayerCharacter = OverlappedPlayerCharacter;
	bHasTriggered = true;

	// 컷신 재생
	PlayIntroSequence();
}

void AMechBossIntroTrigger::PlayIntroSequence()
{
	// 시퀀스가 없으면 종료
	if (!IntroSequence)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMechBossIntroTrigger::PlayIntroSequence - IntroSequence is null"));
		return;
	}

	// 레벨 시퀀스 플레이어 생성
	FMovieSceneSequencePlaybackSettings PlaybackSettings;
	PlaybackSettings.bAutoPlay = false;
	PlaybackSettings.bPauseAtEnd = false;

	SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), IntroSequence, PlaybackSettings, SequenceActor);

	if (!SequencePlayer)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMechBossIntroTrigger::PlayIntroSequence - Failed to create SequencePlayer"));
		return;
	}

	// 시퀀스 종료 이벤트 바인딩
	SequencePlayer->OnFinished.AddDynamic(this, &AMechBossIntroTrigger::OnSequenceFinished);

	// 시퀀스 재생
	SequencePlayer->Play();
}

void AMechBossIntroTrigger::OnSequenceFinished()
{
	if (IsValid(TargetBossCharacter))
	{
		// 시퀀스가 남긴 이동값 정리
		if (UCharacterMovementComponent* MoveComp = TargetBossCharacter->FindComponentByClass<UCharacterMovementComponent>())
		{
			MoveComp->StopMovementImmediately();
		}

		FRotator BossRot = TargetBossCharacter->GetActorRotation();
		BossRot.Roll = 0.f;
		BossRot.Pitch = 0.f;
		TargetBossCharacter->SetActorRotation(BossRot);

		// 인트로 종료 처리
		if (AMechBossAICharacter* BossCharacter = Cast<AMechBossAICharacter>(TargetBossCharacter))
		{
			BossCharacter->SetIntroFinished(true);
		}

		// 이미 붙어 있는 AIController의 로직만 다시 시작
		if (AAIController* AIController = Cast<AAIController>(TargetBossCharacter->GetController()))
		{
			if (UBlackboardComponent* BB = AIController->GetBlackboardComponent())
			{
				BB->SetValueAsBool(TEXT("IntroFinished"), true);
			}

			if (AIController->BrainComponent)
			{
				AIController->BrainComponent->RestartLogic();
			}
		}
	}

	DisableTrigger();
}

void AMechBossIntroTrigger::DisableTrigger()
{
	if (IsValid(TriggerBox))
	{
		TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TriggerBox->SetGenerateOverlapEvents(false);
	}
}