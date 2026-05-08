// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponDataAsset.generated.h"

// 무기 종류
UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Rifle	UMETA(DisplayName = "Rifle"),
	Pistol	UMETA(DisplayName = "Pistol"),
	Shotgun	UMETA(DisplayName = "Shotgun"),
	Sniper	UMETA(DisplayName = "Sniper"),
	Grenade	UMETA(DisplayName = "Grenade"),
	Melee	UMETA(DisplayName = "Melee"),
	None	UMETA(DisplayName = "None")
};

USTRUCT(BlueprintType)
struct FWeaponInfo
{
	GENERATED_BODY()

	// 총 스켈레탈 메시
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponAsset")
	TSoftObjectPtr<class USkeletalMesh> WeaponMesh;

	// 캐릭터 애님 인스턴스 클래스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponType")
	TSubclassOf<class UAnimInstance> WeaponChrAnimClass;

	// 총에 대한 애님 인스턴스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponType")
	TSubclassOf<class UAnimInstance> WeaponAnimClass;

	// 무기 종류
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponType")
	EWeaponType WeaponType = EWeaponType::None;

	// 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponStat")
	float Damage = 0.f;

	// 탄약
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponStat")
	int32 Ammo = 0;

	// 탄약 종류
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	EAmmoType AmmoType;

	// 발사 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponStat")
	float RPM = 0.f;

	// 무기 장착 위치
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponTransform")
	FVector RelativeLocation = FVector::ZeroVector;

	// 무기 장착 회전
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponTransform")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	// 필요하면 스케일도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponTransform")
	FVector RelativeScale = FVector(1.f, 1.f, 1.f);

	// 무기 몽타주
	// 기본 발사
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAnim")
	class UAnimMontage* WeaponFireMontage;

	// 장전
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAnim")
	UAnimMontage* WeaponReloadMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAnim")
	UAnimMontage* WeaponReloadEmptyMontage;

	// 캐릭터 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CharacterAnim")
	UAnimMontage* FireChrMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CharacterAnim")
	UAnimMontage* ReloadChrMontage;

	// 총 장착 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CharacterAnim")
	UAnimMontage* EquipChrMontage;

	// 격발 사운드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponSound")
	class USoundCue* FireSoundCue;
};

/**
 * 
 */
UCLASS()
class PROJECT_N_API UWeaponDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TMap<EWeaponType, FWeaponInfo> Weapons;

	// 무기 스켈레탈 메시
	UFUNCTION(BlueprintPure, Category = "Weapon")
	USkeletalMesh* GetWeaponMesh(const EWeaponType Type) const;

	// 애님인스턴스 가져오기
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponChrAnimClass(const EWeaponType Type, TSubclassOf<UAnimInstance>& AnimClass);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponAnimClass(const EWeaponType Type, TSubclassOf<UAnimInstance>& AnimClass);

	// 데미지
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponDamage(const EWeaponType Type, float& OutDamage);

	// 탄약
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponAmmo(const EWeaponType Type, int32& OutAmmo);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponAmmoType(EWeaponType Type, EAmmoType& OutType);

	// 발사 속도
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponRPM(const EWeaponType Type, float& OutRPM);

	// 무기 트랜스폼 정보 가져오기
	bool GetWeaponAttachTransform(EWeaponType WeaponType, FVector& OutLocation, FRotator& OutRotation, FVector& OutScale) const;

	// 총 발사 몽타주
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponFireMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage);
	
	// 장전 몽타주
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponReloadMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponReloadEmptyMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage);

	// 캐릭터 발사 몽타주
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetCharacterFireMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage);

	// 캐릭터 장전 몽타주
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetCharacterReloadMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage);

	// 캐릭터 총 장착 몽타주
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetCharacterEquipMontage(const EWeaponType Type, TSoftObjectPtr<UAnimMontage>& OutMontage);

	// 격발 사운드
	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool GetWeaponFireSound(const EWeaponType Type, TSoftObjectPtr<class USoundCue>& OutSound);

private:
	// 내부 공통 검색
	const FWeaponInfo* FindWeaponInfo(const EWeaponType Type) const;
};
