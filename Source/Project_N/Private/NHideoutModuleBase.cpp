// Fill out your copyright notice in the Description page of Project Settings.


#include "NHideoutModuleBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "PlayerController/NPlayerController_Hideout.h"

// Sets default values
ANHideoutModuleBase::ANHideoutModuleBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetupAttachment(RootComponent);

}

// Called when the game starts or when spawned
void ANHideoutModuleBase::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ANHideoutModuleBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}
