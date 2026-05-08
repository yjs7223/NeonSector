// Fill out your copyright notice in the Description page of Project Settings.


#include "AmmoDataAsset.h"

const FAmmoInfo* UAmmoDataAsset::FindAmmoInfo(const EAmmoType Type) const
{
	return AmmoInfo.Find(Type);
}

UStaticMesh* UAmmoDataAsset::GetAmmoMesh(const EAmmoType Type) const
{
	if (const FAmmoInfo* Info = FindAmmoInfo(Type))
	{
		if (Info->AmmoMesh.IsNull())
		{
			return nullptr;
		}
		return Info->AmmoMesh.LoadSynchronous();
	}
	return nullptr;
}

bool UAmmoDataAsset::GetAmmoDamage(const EAmmoType Type, float& OutDamage)
{
	if (const FAmmoInfo* Info = FindAmmoInfo(Type))
	{
		OutDamage = Info->Damage;
		return true;
	}
	return false;
}

bool UAmmoDataAsset::GetAmmoPenetratingPower(const EAmmoType Type, int& OutPenPower)
{
	if (const FAmmoInfo* Info = FindAmmoInfo(Type))
	{
		OutPenPower = Info->PenetratingPower;
		return true;
	}
	return false;
}

bool UAmmoDataAsset::GetAmmoBulletSpeed(const EAmmoType Type, float& OutBulletSpeed)
{
	if (const FAmmoInfo* Info = FindAmmoInfo(Type))
	{
		OutBulletSpeed = Info->BulletSpeed;
		return true;
	}
	return false;
}
