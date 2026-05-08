// Fill out your copyright notice in the Description page of Project Settings.


#include "NQuestLocation.h"
#include "PlayerCharacter.h"
#include "NPlayerState.h"
#include "System/QuestManagementSubsystem.h"

// Sets default values
ANQuestLocation::ANQuestLocation()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	RootComponent = BoxCollision;

	BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoxCollision->SetGenerateOverlapEvents(true);
	BoxCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoxCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

// Called when the game starts or when spawned
void ANQuestLocation::BeginPlay()
{
	Super::BeginPlay();
	
	if (BoxCollision)
	{
		BoxCollision->OnComponentBeginOverlap.AddDynamic(this, &ANQuestLocation::OnBeginOverlap);
	}
}

// Called every frame
void ANQuestLocation::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANQuestLocation::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep,const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

    if (ZoneId.IsNone())
	{
		return;
	}

	APlayerCharacter* PlayerChar = Cast<APlayerCharacter>(OtherActor);
	if (!PlayerChar)
	{
		return;
	}

	ANPlayerState* PS = PlayerChar->GetPlayerState<ANPlayerState>();
	if (!PS)
	{
		return;
	}

	UQuestManagementSubsystem* QS = GetGameInstance()
		? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>()
		: nullptr;
	if (!QS)
	{
		return;
	}

	QS->HandleReachLocation(PS, ZoneId);

	if (bTriggerOnce)
	{
		SetActorEnableCollision(false);
	}
}
