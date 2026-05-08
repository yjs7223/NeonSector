// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MechBossDamageActor.generated.h"

UCLASS()
class PROJECT_N_API AMechBossDamageActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMechBossDamageActor();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class USceneComponent* RootComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class USphereComponent* DamageSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UNiagaraComponent* NiagaraComp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float DamagePerTick = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float TickInterval = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float ZoneLifetime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float DamageRadius = 100.f;

	FTimerHandle DamageTickTimerHandle;

	UFUNCTION()
	void ApplyTickDamage();

	void StartDamageTick();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
