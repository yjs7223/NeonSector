// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NInteractable.h"
#include "QuestNPCCharacter.generated.h"



class UBoxComponent;

//DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestUIOpen, const TArray<FName>&, QuestIds);

UCLASS()
class PROJECT_N_API AQuestNPCCharacter : public ACharacter, public INInteractable
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AQuestNPCCharacter();

protected:
	//상호작용하기 위한 콜리전
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	//퀘스트 받기
	UPROPERTY(EditAnywhere, Category = "Quest")
	FName GiveQuestId;

	//퀘스트 UI 위젯 클래스
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> QuestWidgetClass;

	//UPROPERTY(BlueprintAssignable)
	//FOnQuestUIOpen OnQuestUIOpen;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);
public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	//npc 상호작용
	virtual void Interact(ACharacter* Player) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	//npc가 가지고 있는 퀘스트 배열
	UPROPERTY(EditAnywhere, Category = "Quest")
	TArray<FName> NPCQuestIds;
};
