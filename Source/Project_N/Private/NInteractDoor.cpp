// Fill out your copyright notice in the Description page of Project Settings.


#include "NInteractDoor.h"
#include "Components/BoxComponent.h"
#include "PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "NPlayerState.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ANInteractDoor::ANInteractDoor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(SceneRoot);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Hinge);

}

//캐릭터 상호작용
void ANInteractDoor::Interact(ACharacter* Player)
{
	Super::Interact(Player);

	APlayerCharacter* MyPlayer = Cast<APlayerCharacter>(Player);

	if (!MyPlayer)
		return;

	if (!CanInteract(MyPlayer))
		return;

	// 기존 문 열기 로직
	OpenDoor(MyPlayer);

}

void ANInteractDoor::OpenDoor(APlayerCharacter* Player)
{
	ANPlayerState* PS = Player->GetPlayerState<ANPlayerState>();

	if (bDoorLocked)
	{
		//인벤토리에 해당 열쇠가 없으면 return
		if (!PS || !PS->Inventory->HasItemAtLeast(RequiredKeyID, 1))
		{
			//문 잠김 소리
			Multicast_PlayLockSound();
			return;
		}

		//2026-04-21 사용한 열쇠 삭제
		PS->Inventory->RemoveItemById(RequiredKeyID, 1);


		//문 잠금 해제 소리
		Multicast_PlayUnLockSound();

		bDoorLocked = false;
	}

	if (!bDoorOpen)
	{
		FVector HingeRight = Hinge->GetRightVector();
		FVector ToPlayer = (Player->GetActorLocation() - Hinge->GetComponentLocation()).GetSafeNormal();
		float Dot = FVector::DotProduct(HingeRight, ToPlayer);
		OpenDirection = (Dot > 0 ? 1.f : -1.f) * DoorSide;
		//문 열기 소리
		Multicast_PlayOpenSound();
	}
	else
	{
		//문 닫기 소리
		FTimerHandle TimerHandle_CloseSound;

		GetWorldTimerManager().SetTimer(
			TimerHandle_CloseSound,
			this,
			&ANInteractDoor::Multicast_PlayCloseSound,
			1.0f,   // 1초 딜레이
			false
		);
	}
	bDoorOpen = !bDoorOpen;
	OnRep_IsOpen();
}

// Called every frame
void ANInteractDoor::OnRep_IsOpen()
{
	UE_LOG(LogTemp, Warning, TEXT("OnRep_IsOpen called"));

	if (bDoorOpen)
	{
		//블루프린트 - TimeLine Play
		BP_OpenDoor();
	}
	else
	{
		//블루프린트 - TimeLine Reverse
		BP_CloseDoor();
	}

}

//문 열기 소리 멀티캐스트
void ANInteractDoor::Multicast_PlayOpenSound_Implementation()
{
	if (OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			OpenSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

//문 닫기 소리 멀티캐스트
void ANInteractDoor::Multicast_PlayCloseSound_Implementation()
{
	if (CloseSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			CloseSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

//문 잠김 소리 멀티캐스트
void ANInteractDoor::Multicast_PlayLockSound_Implementation()
{
	if (LockSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			LockSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

//문 잠금 해제 소리 멀티캐스트
void ANInteractDoor::Multicast_PlayUnLockSound_Implementation()
{
	if (UnLockSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			UnLockSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

// Called when the game starts or when spawned
void ANInteractDoor::BeginPlay()
{
	Super::BeginPlay();

}

// Called every frame
void ANInteractDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANInteractDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ANInteractDoor, bDoorOpen);
	DOREPLIFETIME(ANInteractDoor, OpenDirection);
}