// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MechBossIntroTrigger.generated.h"

UCLASS()
class PROJECT_N_API AMechBossIntroTrigger : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMechBossIntroTrigger();

protected:
	virtual void BeginPlay() override;

protected:
	// 플레이어 오버랩을 감지할 박스 콜리전
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<class UBoxComponent> TriggerBox;

	// 재생할 레벨 시퀀스
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sequence")
	TObjectPtr<class ULevelSequence> IntroSequence;

	// 컷신 종료 후 AI를 활성화할, 레벨에 배치된 AI 캐릭터
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<class ACharacter> TargetBossCharacter;

	// 시퀀스를 트리거한 플레이어 캐릭터 저장
	UPROPERTY()
	TObjectPtr<class APlayerCharacter> TriggeredPlayerCharacter;

	// 생성된 레벨 시퀀스 플레이어
	UPROPERTY()
	class ULevelSequencePlayer* SequencePlayer;

	// 생성된 레벨 시퀀스 액터
	UPROPERTY()
	class ALevelSequenceActor* SequenceActor;

	// 이미 실행되었는지 여부
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
	bool bHasTriggered;

protected:
	// 박스 오버랩 시작 콜백
	UFUNCTION()
	void OnTriggerBoxBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	// 시퀀스 재생
	void PlayIntroSequence();

	// 시퀀스 종료 시 호출
	UFUNCTION()
	void OnSequenceFinished();

	// 트리거 비활성화
	void DisableTrigger();

};
