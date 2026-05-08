// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonInteractable.h"
#include "ANInteractable_TestActor.generated.h"

UCLASS()
class PROJECT_N_API AANInteractable_TestActor : public AActor, public INeonInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AANInteractable_TestActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	virtual bool Interact_Implementation(const FInteractContext& Context) override;
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual FText GetInteractText_Implementation(const FInteractContext& Context) const override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
	
	//서버가 바꾸고 클라가 따라갈 상태값(예: 토글)
	UPROPERTY(ReplicatedUsing = OnRep_TestValue)
	int32 TestValue = 1;

	UFUNCTION()
	void OnRep_TestValue();

	void ApplyVisualByValue();
};
