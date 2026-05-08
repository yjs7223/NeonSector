// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "NInteractableBase.h"
#include "NInteractDoor.generated.h"

class UBoxComponent;
class ACharacter;

UCLASS()
class PROJECT_N_API ANInteractDoor : public ANInteractableBase
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANInteractDoor();


	//상자 열기
	UFUNCTION()
	void OpenDoor(APlayerCharacter* Player);

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OpenDoor();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_CloseDoor();

	//캐릭터 상호작용
	virtual void Interact(ACharacter* Player) override;

	virtual bool IsLocked() const override { return bDoorLocked; }
	virtual FName GetRequiredKeyID() const override { return RequiredKeyID; }
protected:

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	//스태틱 메시
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	//문 힌지
	UPROPERTY(VisibleAnywhere)
	USceneComponent* Hinge;

	//캐릭터와 해당 Box와 충돌 시 패널 작동 가능
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Box;

	//문 열리는 방향
	UPROPERTY(Replicated, BlueprintReadOnly)
	float OpenDirection = 1.f;

	//문 손잡이에 따라 방향이 달라짐
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float DoorSide = 1.f;

	//RepNotify 문 열었는지 작동 여부
	UPROPERTY(ReplicatedUsing = OnRep_IsOpen)
	bool bDoorOpen = false;

	//문 잠김 여부 
	UPROPERTY(EditAnywhere, Replicated)
	bool bDoorLocked = false;

	//필요 열쇠 ID, 나중에 열쇠 추가되면 사용
	UPROPERTY(EditAnywhere)
	FName RequiredKeyID;

	//문 열었을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> OpenSound;

	//문 닫았을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> CloseSound;

	//문 잠겼을때 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> LockSound;

	//문 잠금 해제 시 사운드
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> UnLockSound;

	//사운드 어테뉴에이션,이게 있어야만 거리별 사운드 음량을 다르게 나타낼수 있음
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundAttenuation> AttenuationSettings;

	//상자를 연 사람만 애니메이션이 작동되게 하는 플레이어 오브젝트
	UPROPERTY()
	APlayerCharacter* CurrentUser = nullptr;

	UFUNCTION()
	void OnRep_IsOpen();

	//문 열리는 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayOpenSound();

	//문 닫히는 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayCloseSound();
	
	//문 잠김 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayLockSound();

	//문 잠금 해제 소리 멀티캐스트
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayUnLockSound();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;


};