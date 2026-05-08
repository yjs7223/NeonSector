// Fill out your copyright notice in the Description page of Project Settings.


#include "GunAnimInstance.h"
#include "PlayerCharacter.h"
#include "GunActor.h"

void UGunAnimInstance::NativeBeginPlay()
{
	Super::NativeBeginPlay();
}

void UGunAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!IsValid(GunActor))
	{
		AGunActor* TempGunActor = Cast<AGunActor>(GetOwningActor());

		if (TempGunActor)
		{
			GunActor = TempGunActor;

			if (IsValid(TempGunActor->OwnerCharacter))
			{
				PlayerChar = TempGunActor->OwnerCharacter;
			}
		}
	}
}

void UGunAnimInstance::AnimNotify_WeaponStartReload()
{
}

void UGunAnimInstance::AnimNotify_WeaponEndReload()
{
	//if (IsValid(GunActor))
	//{
	//	GunActor->WeaponReloadProcess();
	//}
}
