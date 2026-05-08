// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GunAnimInstance.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_N_API UGunAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
	virtual void NativeBeginPlay() override;

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(BlueprintReadWrite, Category = "WeaponAnim")
	class APlayerCharacter* PlayerChar;

	UPROPERTY(BlueprintReadWrite, Category = "WeaponAnim")
	class AGunActor* GunActor;

public:
	// 노티파이
	UFUNCTION(BlueprintCallable, Category = "WeaponAnim")
	void AnimNotify_WeaponStartReload();
	UFUNCTION(BlueprintCallable, Category = "WeaponAnim")
	void AnimNotify_WeaponEndReload();
};
