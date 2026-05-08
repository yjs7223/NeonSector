// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "NInteractableBase.h"
#include "Components/PointLightComponent.h"
#include "NExtractZone.h"
#include "NControlPanel.generated.h"

class UBoxComponent;
class ACharacter;


UCLASS()
class PROJECT_N_API ANControlPanel : public ANInteractableBase
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANControlPanel();

	//캐릭터 상호작용
	virtual void Interact(ACharacter* Player) override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	//멀티캐스팅_패널작동
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_ActivatePanel();

	UFUNCTION()
	void ActivatePanel();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
protected:
	//패널 스태틱 메시
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> PanelMesh;

	//캐릭터와 해당 Box와 충돌 시 패널 작동 가능
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Box;

	//패널에서 나오는 빛, 기존은 빨간색, 작동 시 초록색
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> PanelLight;

	//패널 작동 소리
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> ActivateSound;

	//퀘스트용 패널 ID
	UPROPERTY(EditAnywhere)
	FName PanelId;

	//탈출구 활성화, 현재 CyberCity 레벨 탈출구 6번으로 되어있음
	UPROPERTY(EditInstanceOnly, Replicated)
	ANExtractZone* LinkedExtractZone;

	//탈출 상태인지 확인
	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bIsEscaping = false;

	//RepNotify 패널 작동 여부
	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bPanelActivated = false;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
