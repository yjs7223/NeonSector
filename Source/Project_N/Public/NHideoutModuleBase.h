// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NHideoutModuleBase.generated.h"

UCLASS()
class PROJECT_N_API ANHideoutModuleBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANHideoutModuleBase();

	// 메시
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Mesh;

	// 박스 콜리전 - 캐릭터가 안에 있으면 상호 작용
	UPROPERTY(VisibleAnywhere)
	class UBoxComponent* Box;

	//모듈 업그레이드 레벨
	int32 ModuleLevel;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
