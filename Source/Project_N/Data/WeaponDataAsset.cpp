// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponDataAsset.h"

#include "Sound/SoundCue.h"

const FWeaponInfo* UWeaponDataAsset::FindWeaponInfo(const EWeaponType Type) const
{
	return Weapons.Find(Type);
}

USkeletalMesh* UWeaponDataAsset::GetWeaponMesh(const EWeaponType Type) const
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		if (Info->WeaponMesh.IsNull())
		{
			return nullptr;
		}

		return Info->WeaponMesh.LoadSynchronous();
	}

	return nullptr;
}

bool UWeaponDataAsset::GetWeaponChrAnimClass(const EWeaponType Type, TSubclassOf<UAnimInstance>& AnimClass)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		AnimClass = Info->WeaponChrAnimClass;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponAnimClass(const EWeaponType Type, TSubclassOf<UAnimInstance>& AnimClass)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		AnimClass = Info->WeaponAnimClass;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponDamage(const EWeaponType Type, float& OutDamage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutDamage = Info->Damage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponAmmo(const EWeaponType Type, int32& OutAmmo)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutAmmo = Info->Ammo;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponAmmoType(EWeaponType Type, EAmmoType& OutType)
{
	if (const FWeaponInfo* Data = FindWeaponInfo(Type))
	{
		OutType = Data->AmmoType;
		return true;
	}

	return false;
}

bool UWeaponDataAsset::GetWeaponRPM(const EWeaponType Type, float& OutRPM)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutRPM = Info->RPM;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponAttachTransform(EWeaponType WeaponType, FVector& OutLocation, FRotator& OutRotation, FVector& OutScale) const
{
	const FWeaponInfo* FoundData = Weapons.Find(WeaponType);
	if (!FoundData)
	{
		return false;
	}

	OutLocation = FoundData->RelativeLocation;
	OutRotation = FoundData->RelativeRotation;
	OutScale = FoundData->RelativeScale;
	return true;
}

bool UWeaponDataAsset::GetWeaponFireMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutMontage = Info->WeaponFireMontage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponReloadMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutMontage = Info->WeaponReloadMontage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponReloadEmptyMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutMontage = Info->WeaponReloadEmptyMontage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetCharacterFireMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutMontage = Info->FireChrMontage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetCharacterReloadMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutMontage = Info->ReloadChrMontage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetCharacterEquipMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutMontage = Info->EquipChrMontage;
		return true;
	}
	return false;
}

bool UWeaponDataAsset::GetWeaponFireSound(const EWeaponType Type, TSoftObjectPtr<USoundCue>& OutSound)
{
	if (const FWeaponInfo* Info = FindWeaponInfo(Type))
	{
		OutSound = Info->FireSoundCue;
		return true;
	}
	return false;
}
