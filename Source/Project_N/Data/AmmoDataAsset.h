// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AmmoDataAsset.generated.h"

// 탄약 종류
UENUM(BlueprintType)
enum class EAmmoType : uint8
{
	Small	UMETA(DisplayName = "Small"),
	Medium	UMETA(DisplayName = "Medium"),
	Large	UMETA(DisplayName = "Large"),
	Slug	UMETA(DisplayName = "Slug"),
	None	UMETA(DisplayName = "None")
};

USTRUCT(BlueprintType)
struct FAmmoInfo
{
	GENERATED_BODY()

	// 총알 스태틱 메시
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AmmoAsset")
	TSoftObjectPtr<UStaticMesh> AmmoMesh;

	// 총알 종류
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AmmoType")
	EAmmoType AmmoType = EAmmoType::None;

	// 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AmmoStat")
	float Damage = 0.f;

	// 관통력
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AmmoStat")
	int PenetratingPower = 0;

	// 총알 날아가는 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AmmoStat")
	float BulletSpeed = 0.f;
};

/**
 * 
 */
UCLASS()
class PROJECT_N_API UAmmoDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TMap<EAmmoType, FAmmoInfo> AmmoInfo;

	// 총알 스태틱 메시
	UFUNCTION(BlueprintPure, Category = "Weapon")
	UStaticMesh* GetAmmoMesh(const EAmmoType Type) const;

	// 데미지
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetAmmoDamage(const EAmmoType Type, float& OutDamage);

	// 관통력
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetAmmoPenetratingPower(const EAmmoType Type, int& OutPenPower);

	// 총알 속도
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetAmmoBulletSpeed(const EAmmoType Type, float& OutBulletSpeed);

private:
	// 내부 공통 검색
	const FAmmoInfo* FindAmmoInfo(const EAmmoType Type) const;
};
