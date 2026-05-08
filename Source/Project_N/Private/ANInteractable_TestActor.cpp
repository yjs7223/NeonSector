// Fill out your copyright notice in the Description page of Project Settings.


#include "ANInteractable_TestActor.h"

#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
// Sets default values
AANInteractable_TestActor::AANInteractable_TestActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
}

void AANInteractable_TestActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AANInteractable_TestActor, TestValue);
}

// Called when the game starts or when spawned
void AANInteractable_TestActor::BeginPlay()
{
	Super::BeginPlay();
	
	ApplyVisualByValue();
}

// Called every frame
void AANInteractable_TestActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);


}

bool AANInteractable_TestActor::Interact_Implementation(const FInteractContext& Context)
{
	UE_LOG(LogTemp, Warning, TEXT("[TestInteractable] Interacted by %s"),
		*GetNameSafe(Context.InstigatorPawn));

	// 서버에서만 의미 있게 동작하도록(권장)
	if (!HasAuthority()) return false;

	TestValue++;
	ApplyVisualByValue();
	ForceNetUpdate();
	

	return true;
}

bool AANInteractable_TestActor::CanInteract_Implementation(const FInteractContext& Context) const
{
	return true;
}

FText AANInteractable_TestActor::GetInteractText_Implementation(const FInteractContext& Context) const
{
	return FText::FromString(TEXT("Interact"));
}

void AANInteractable_TestActor::OnRep_TestValue()
{
	// ✅ 클라에서 값 수신 시 시각/로직 반영
	ApplyVisualByValue();
}

void AANInteractable_TestActor::ApplyVisualByValue()
{
	FVector L = GetActorLocation();
	float BaseZ = GetActorLocation().Z;
	L.Z = BaseZ + TestValue * 5.f;
	SetActorLocation(L);
}