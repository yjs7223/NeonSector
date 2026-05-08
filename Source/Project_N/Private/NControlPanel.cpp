// Fill out your copyright notice in the Description page of Project Settings.


#include "NControlPanel.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "System/QuestManagementSubsystem.h"

// Sets default values
ANControlPanel::ANControlPanel()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	PanelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PanelMesh"));
    PanelMesh->SetupAttachment(SceneRoot);

	PanelLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PanelLight"));
	PanelLight->SetupAttachment(SceneRoot);
	PanelLight->SetLightColor(FLinearColor::Red);

}

//캐릭터 상호작용
void ANControlPanel::Interact(ACharacter* Player)
{
	Super::Interact(Player);

	APlayerCharacter* MyPlayer = Cast<APlayerCharacter>(Player);
	if (!MyPlayer)
		return;

	if (!CanInteract(MyPlayer))
		return;

	ActivatePanel();
}

// Called when the game starts or when spawned
void ANControlPanel::BeginPlay()
{
	Super::BeginPlay();
	
}

//패널 라이트 변경 및 사운드 재생
void ANControlPanel::Multicast_ActivatePanel_Implementation()
{
	if (PanelLight)
	{
		PanelLight->SetLightColor(FLinearColor::Green);
	}
	if (ActivateSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ActivateSound, GetActorLocation());
	}
}

//패널 상호작용
void ANControlPanel::ActivatePanel()
{
	if (!HasAuthority())
		return;


	if (bPanelActivated) 
		return;

	bPanelActivated = true;

	//탈출지점 활성화
	if (LinkedExtractZone)
	{
		LinkedExtractZone->ActivateEscapePoint();
	}

	//클라이언트에 전부 작동
	Multicast_ActivatePanel();
}

// Called every frame
void ANControlPanel::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANControlPanel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANControlPanel, bPanelActivated);
	DOREPLIFETIME(ANControlPanel, LinkedExtractZone);
	DOREPLIFETIME(ANControlPanel, bIsEscaping);
}

