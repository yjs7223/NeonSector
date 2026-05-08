// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NHideOutPreviewBase.generated.h"

UCLASS()
class PROJECT_N_API ANHideOutPreviewBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANHideOutPreviewBase();

protected:
	// 메시
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Mesh;

	// 설치 가능 체크용 박스
	UPROPERTY(VisibleAnywhere)
	class UBoxComponent* BoxPlacement;

	UPROPERTY(EditDefaultsOnly)
	UMaterialInterface* PreviewMaterial;

	UPROPERTY(VisibleAnywhere)
	UMaterialInstanceDynamic* DynMaterial;

	//프리뷰 회전
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	float RotationStep = 45.f;

	float CurrentYaw = 0.f;

	void UpdatePlacement();

	//bCanBuild에 따라 색깔이 나뉘어짐
	//true = 초록색
	//false = 빨간색
	void UpdateColorMesh();



	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// 설치 가능 여부
	bool bCanBuild = false;

	//프리뷰 회전시키는 함수
	void RotatePreview(float Direction);
};
