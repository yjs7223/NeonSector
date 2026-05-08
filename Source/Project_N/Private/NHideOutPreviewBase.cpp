// Fill out your copyright notice in the Description page of Project Settings.
#include "NHideOutPreviewBase.h"
#include "NHideOutModuleBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Components/BoxComponent.h"

// Sets default values
ANHideOutPreviewBase::ANHideOutPreviewBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//프리뷰는 로컬 전용으로 설정
	bReplicates = false; 

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	//프리뷰 메시는 충돌이 없어야 함
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BoxPlacement = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxPlacement"));
	BoxPlacement->SetupAttachment(RootComponent);

    BoxPlacement->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoxPlacement->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoxPlacement->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	BoxPlacement->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);


}

// Called when the game starts or when spawned
void ANHideOutPreviewBase::BeginPlay()
{
	Super::BeginPlay();

	if (!Mesh || !PreviewMaterial) 
		return;

	//액터를 합쳐서 생성한 스태틱 메시라서 머티리얼이 여러개임
	DynMaterial = UMaterialInstanceDynamic::Create(PreviewMaterial, this);

	for (int32 i = 0; i < Mesh->GetNumMaterials(); i++)
	{
		Mesh->SetMaterial(i, DynMaterial);
	}

	FVector Origin, MeshExtent;
	Mesh->GetLocalBounds(Origin, MeshExtent);

	// 메시 로컬 기준 최하단 위치
	float BottomOffset = Origin.Z - MeshExtent.Z;

	// 메시를 아래로 내려서 피벗을 바닥처럼 만들기
	Mesh->SetRelativeLocation(FVector(0, 0, -BottomOffset));
}

//마우스 위치에 따라 프리뷰 액터를 이동시키고
//해당 위치에 설치 가능한지 검사하는 함수
void ANHideOutPreviewBase::UpdatePlacement()
{
	//플레이어 컨트롤러 가져옴,프리뷰는 로컬 전용
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC) 
		return;


	//카메라 근처의 시작점
	FVector WorldLocation;

	//마우스가 향하는 방향 벡터
	FVector WorldDirection;

	//마우스 스크린 좌표를 월드 방향 벡터로 전환
	PC->DeprojectMousePositionToWorld(WorldLocation, WorldDirection);

	//마우스 방향으로 라인트레이스 범위 설정
	FVector Start = WorldLocation;
	FVector End = Start + WorldDirection * 5000.f;

	FHitResult Hit;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	//마우스가 가리키는 위치에 있는 “바닥”을 찾는 과정
	if (GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params))
	{
		FVector Impact = Hit.ImpactPoint;
		FVector Extent = BoxPlacement->GetScaledBoxExtent();

		FVector NewLocation;
		NewLocation.X = Impact.X;
		NewLocation.Y = Impact.Y;
		NewLocation.Z = Hit.ImpactPoint.Z;

		// 2) 공간 점유 체크 (캐릭터/모듈 등)
//    - BuildArea 볼륨 자체는 점유로 치면 안 되니 제외
		TArray<FOverlapResult> AreaOverlaps;

		bool bInsideArea = GetWorld()->OverlapMultiByChannel(
			AreaOverlaps,
			NewLocation,
			FQuat::Identity,
			ECC_GameTraceChannel3,
			FCollisionShape::MakeBox(Extent),
			Params
		);

		// 실제로 “막는 대상”만 골라서 판정
		bool bFullyInside = false;

		for (const FOverlapResult& R : AreaOverlaps)
		{
			if (AActor* A = R.GetActor())
			{
				//BuildArea라는 태그가 존재하면
				if (A->ActorHasTag("BuildArea"))
				{
					FVector AreaOrigin, AreaExtent;
					A->GetActorBounds(true, AreaOrigin, AreaExtent);

					FVector ModuleMin(NewLocation.X - Extent.X,
								       NewLocation.Y - Extent.Y,0.f);
					FVector ModuleMax(NewLocation.X + Extent.X,
									   NewLocation.Y + Extent.Y, 0.f);

					FVector AreaMin(AreaOrigin.X - AreaExtent.X,
						AreaOrigin.Y - AreaExtent.Y, 0.f);

					FVector AreaMax(AreaOrigin.X + AreaExtent.X,
						AreaOrigin.Y + AreaExtent.Y, 0.f);

					bFullyInside =
						ModuleMin.X >= AreaMin.X &&
						ModuleMax.X <= AreaMax.X &&
						ModuleMin.Y >= AreaMin.Y &&
						ModuleMax.Y <= AreaMax.Y;

					break;
				}
			}
		}

		TArray<FOverlapResult> SpaceOverlaps;

		FCollisionObjectQueryParams ObjParams;
		ObjParams.AddObjectTypesToQuery(ECC_Pawn);
		ObjParams.AddObjectTypesToQuery(ECC_WorldDynamic);

		bool bAnyOverlap = GetWorld()->OverlapMultiByObjectType(
			SpaceOverlaps,
			NewLocation,
			FQuat::Identity,
			ObjParams,
			FCollisionShape::MakeBox(Extent),
			Params
		);

		bool bSpaceBlocked = false;

		for (const FOverlapResult& R : SpaceOverlaps)
		{
			AActor* A = R.GetActor();

			if (!A) continue;

			if (A->ActorHasTag("BuildArea")) continue;
			if (A == this) continue;

			if (A->IsA(APawn::StaticClass()) ||
				A->IsA(ANHideoutModuleBase::StaticClass()))
			{
				bSpaceBlocked = true;
				break;
			}
		}

		// BuildArea에 닿았을 때만 설치 가능
		bCanBuild = bFullyInside && !bSpaceBlocked;

		SetActorLocation(NewLocation);
	}
}

//설치가 가능하다면 프리뷰를 초록색
//불가능하다면 빨간색으로 표기되는 함수
void ANHideOutPreviewBase::UpdateColorMesh()
{
	if (!DynMaterial)
	{
		return;
	}
	
	if (!bCanBuild)
	{
		DynMaterial->SetVectorParameterValue("Color", FLinearColor::Red);
	}
	else
	{
		DynMaterial->SetVectorParameterValue("Color", FLinearColor::Green);
	}

	DynMaterial->SetScalarParameterValue("Opacity", 0.3f);


}

void ANHideOutPreviewBase::RotatePreview(float Direction)
{
	CurrentYaw += RotationStep * Direction;

	FRotator NewRot = GetActorRotation();
	NewRot.Yaw = CurrentYaw;

	SetActorRotation(NewRot);
}

// Called every frame
void ANHideOutPreviewBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdatePlacement();
	UpdateColorMesh();
}


