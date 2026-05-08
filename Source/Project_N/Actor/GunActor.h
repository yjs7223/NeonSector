// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Project_N/Data/AmmoDataAsset.h"
#include "Project_N/Data/WeaponDataAsset.h"
#include "GunActor.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(GunActor, Log, All);

UCLASS()
class PROJECT_N_API AGunActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AGunActor();

	// 부모 캐릭터
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	class APlayerCharacter* OwnerCharacter;

	// 총 모형
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	class USkeletalMeshComponent* GunMesh;

	// 무기 능력치
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FWeaponInfo WeaponStatData;

	// 총 발사 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class UAnimMontage> FireMontage;

	// 총 발사 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class UAnimMontage> FireChrMontage;

	// 총 장전 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class UAnimMontage> WeaponReloadMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class UAnimMontage> WeaponReloadEmptyMontage;

	// 캐릭터 장전 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class UAnimMontage> ChrReloadMontage;

	// 캐릭터 총 장착 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class UAnimMontage> ChrEquipMontage;

	// 발사 사운드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<class USoundCue> FireSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Sound")
	TObjectPtr<class USoundAttenuation> FireSoundAttenuation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Sound")
	TSoftObjectPtr<class USoundCue> ReloadSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Sound")
	TSoftObjectPtr<class USoundCue> EmptyFireSound;

	// 데이터 에셋
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UWeaponDataAsset> WeaponDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EWeaponType CurrentWeaponType = EWeaponType::None;

protected:
	float LastFireTime = 0.f;
	float FireInterval = 0.1f;
	float NextFireTime = 0.f;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	int CurAmmo = 0;

	// 현재 탄창에 들어있는 탄약 아이템 ID.
	// 부분 장전 후 재장전할 때 다른 등급 탄이 섞이지 않도록 유지한다.
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	FName LoadedAmmoItemId = NAME_None;

	// 라이플을 다시 들었을 때 복원할 마지막 탄 수
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	int32 SavedRifleAmmo = 0;

	// 권총을 다시 들었을 때 복원할 마지막 탄 수
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	int32 SavedPistolAmmo = 0;

	// 샷건을 다시 들었을 때 복원할 마지막 탄 수
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	int32 SavedShotgunAmmo = 0;

	// 스나이퍼를 다시 들었을 때 복원할 마지막 탄 수
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	int32 SavedSniperAmmo = 0;

	// 무기별로 마지막으로 장전했던 탄약 아이템도 같이 저장해야
	// 무기 해제/재장착 후에도 같은 등급 탄창 상태를 복원할 수 있다.
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	FName SavedRifleAmmoItemId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	FName SavedPistolAmmoItemId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	FName SavedShotgunAmmoItemId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	FName SavedSniperAmmoItemId = NAME_None;

	UFUNCTION(Server, Reliable)
	void Server_FireCurAmmo();

	// 발사여부
	UPROPERTY(BlueprintReadWrite, Category = "Weapon")
	bool IsTrigger = false;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Weapon")
	bool IsReload = false;

	// 무기 초기화
	UPROPERTY()
	bool bWeaponDataInitialized = false;

	// 총알 클래스
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Projectile")
	TSubclassOf<class AAmmoActor> AmmoActorClass;

	// 발사 속도
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Projectile")
	float DefaultBulletSpeed = 0.f;

	// 사용할 탄종
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Projectile")
	EAmmoType FireAmmoType = EAmmoType::Medium;

	UFUNCTION(Server, Reliable)
	void Server_FireAmmo(const FVector_NetQuantize& SpawnLoc, const FRotator& SpawnRot, EAmmoType AmmoType);

	// 탄약 변경 시 OwnerCharacter를 통해 클라이언트 HUD에 알림
	// UI는 GunActor와 직접 연결하지 않으므로, 항상 이 함수를 통해 전달
	void NotifyAmmoChanged();

	// ── 재장전 링 ──────────────────────────────────────
	// ChrReloadMontage 길이에서 자동으로 계산되는 장전 총 시간
	float ReloadDuration = 0.f;
	// 장전 시작 시각 (GetWorld()->GetTimeSeconds() 기준)
	float ReloadStartTime = 0.f;
	// Progress (0.0 ~ 1.0) tick 타이머 핸들
	FTimerHandle ReloadProgressTimerHandle;

	// 매 1/60초마다 호출: progress 계산 후 OwnerCharacter->OnReloadProgress 브로드캐스트
	UFUNCTION()
	void TickReloadProgress();

	// 타이머 시작 (Multicast_WeaponReload 로컬 클라이언트 측에서 호출)
	void StartReloadProgressTimer(float Duration);
	// 타이머 강제 종료 (완료 또는 중단 시)
	void StopReloadProgressTimer();


public:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void Fire();

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "Weapon")
	void Multicast_WeaponReload();

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// GetLifetimeReplicatedProps
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 장착 함수
	UFUNCTION()
	void EquipWeapon(EWeaponType NewType);

	UFUNCTION()
	void FireStart();
	UFUNCTION()
	void FireEnd();

	UFUNCTION()
	void WeaponReloadProcess();

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	EWeaponType GetWeaponType();

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	float GetWeaponRPM();

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	float GetWeaponDamage();

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	int32 GetWeaponCurAmmo();

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	int32 GetWeaponMaxAmmo();

	UFUNCTION()
	void ApplyWeaponData(EWeaponType NewType);

	// 무기 타입별 저장 슬롯에 현재 탄 수를 기록
	void SaveAmmoForWeapon(EWeaponType WeaponType, int32 AmmoCount);

	// 무기 타입별 저장 슬롯에 현재 장전된 탄약 아이템을 기록
	void SaveLoadedAmmoForWeapon(EWeaponType WeaponType, FName AmmoItemId);

	// 장착 시 무기 타입에 맞는 저장 탄 수를 꺼내옴
	int32 GetSavedAmmoForWeapon(EWeaponType WeaponType) const;

	// 장착 시 무기 타입에 맞는 마지막 탄약 아이템을 꺼내옴
	FName GetSavedLoadedAmmoForWeapon(EWeaponType WeaponType) const;

	// 지금 들고 있는 무기의 CurAmmo를 해당 저장 슬롯에 반영
	void SaveCurrentAmmoState();

	// 총 애님몽타주
	UFUNCTION(Server, UnReliable, BlueprintCallable)
	void Server_GunFireMontage();

	UFUNCTION(NetMulticast, UnReliable, BlueprintCallable)
	void Multicast_GunFireMontage();

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool IsWeaponDataInitialized() const;

	UFUNCTION(Server, Reliable)
	void Server_WeaponReloadProcess();

	void WeaponReloadProcess_ServerOnly();

	// Owner 캐릭터 참조 얻는 함수
	APlayerCharacter* ResolveOwnerCharacter();

	// 아이템 정의 조회용 헬퍼
	const class UNItemDefinition* ResolveItemDefinition(FName StableId) const;

	// StableId 규칙(Medium_*, Small_* ...)으로 현재 무기에 맞는 탄약인지 판별
	bool IsAmmoCompatibleWithWeapon(EWeaponType WeaponType, const class UNItemDefinition* ItemDef) const;

	// 인벤토리 앞 슬롯부터 훑어서 현재 무기에 맞는 첫 탄약 아이템을 찾음
	FName FindFirstCompatibleAmmoItemId(class UNInventoryComponent* Inventory) const;

	// 재장전 시 사용할 탄약 결정:
	// 1. 탄창에 남은 탄이 있으면 같은 탄약 아이템만 계속 사용
	// 2. 비어 있으면 인벤토리 앞쪽의 첫 호환 탄약을 선택
	FName FindAmmoItemIdForReload(class UNInventoryComponent* Inventory) const;

	// 탄약 희귀도(Common/Rare/Unique/Epic)에 따른 데미지 배율 반환
	float GetAmmoDamageMultiplier(FName AmmoItemId) const;

public:
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StartReload();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool HasCompatibleAmmoInInventory() const;

	int32 GetCompatibleAmmoCountInInventory() const;

	// 탄 퍼짐/반동 설정 (도 단위)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Recoil")
	float BaseSpreadDeg = 1.0f;

	// 늘어나는 각도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Recoil")
	float SpreadPerShotDeg = 1.5f;

	// 최대 각도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Recoil")
	float MaxSpreadDeg = 6.0f;

	// 회복 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Recoil")
	float SpreadRecoveryDegPerSec = 8.0f;

	// 현재 퍼짐 각도
	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Recoil")
	float CurrentSpreadDeg = 1.0f;

	// Idle 퍼짐 배율
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Spread")
	float IdleSpreadMultiplier = 1.0f;

	// 걷기 퍼짐 배율
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Spread")
	float WalkSpreadMultiplier = 1.5f;

	// 뛰기 퍼짐 배율
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Spread")
	float SprintSpreadMultiplier = 3.f;

	// 조준 시 퍼짐 배율 (작을수록 더 정확)
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Aim")
	float AimSpreadMultiplier = 0.4f;

	// 샷건 1회 발사당 생성할 산탄 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Shotgun")
	int32 ShotgunPelletCount = 8;

	// 샷건 산탄의 좌우 퍼짐 각도
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Shotgun")
	float ShotgunSpreadDeg = 6.f;
};
