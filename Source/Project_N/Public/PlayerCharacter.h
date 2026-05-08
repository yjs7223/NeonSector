// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NControlPanel.h"
#include "NInteractCrate.h"
#include "NInteractDoor.h"
#include "Project_N/Data/WeaponDataAsset.h"
#include "PlayerCharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(PlayerCharacter, Log, All);

struct FInputActionValue;
//HP위젯 델리게이트 선언(조준희)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHPChanged, float, CurrentHP, float, MaxHP);
//스테미너 위젯 델리게이트 선언(조준희)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStaminaChanged, float, CurrentStamina, float, MaxStamina);
//히트이펙트 위젯 델리게이트 선언(조준희)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerHit, float, DamageStrength);
//쉴드 위젯 델리게이트 선언(조준희)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShieldChanged, float, CurrentShield, float, MaxShield);
//크로스헤어 조준 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAimingChanged, bool, bNewAiming);
// 히트 인디케이터 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDirectionalHit, FVector, ShotOrigin);
// 탄약 위젯 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAmmoChanged, int32, CurrentAmmo, int32, MaxAmmo, EWeaponType, WeaponType);
// 실드 회복 딜레이 진행률 델리게이트 (0=시작, 1=완료)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShieldRegenProgress, float, Progress);
// 스태미나 회복 잠금 진행률 델리게이트 (0=시작, 1=완료)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStaminaRegenProgress, float, Progress);
// 재장전 링 진행도 델리게이트 (0.0=시작, 1.0=완료). 로컬 클라이언트 전용
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReloadProgress, float, Progress);
// 탄 퍼짐 변경 델리게이트 (GunActor → HUD → CrosshairWidget)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpreadChanged, float, SpreadDeg);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCrosshairKick, float, KickAmount);
// 발사 시작/종료 델리게이트 (GunActor → CrosshairWidget 킥 복귀 제어용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFiringChanged, bool, bIsFiring);
// 상호작용 위젯 델리게이트 — 범위 진입 시 액션명/오브젝트명/잠김여부 전달
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnInteractFocus, FString, ActionName, FString, ObjectName, bool, bLocked);
// 상호작용 위젯 델리게이트 — 범위 이탈 시 위젯 숨김
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractBlur);
// 잠긴 액터 F 눌렀을 때 — 락 위젯 표시
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractLocked);
// 해제 중 — 프로그레스 전달 (0.0~1.0), 주황색
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractUnlocking, float, Progress);
// 해제 완료 — 초록색 0.5초 후 위젯 숨김
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractUnlocked);
// 이동 상태 변경 델리게이트 (크로스헤어 Walk/Sprint/Idle 전환용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWalkChanged, bool, bIsWalking);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToggleHelpUIRequested);
// ── 상태창 전용 델리게이트 ─────────────────────────────────────
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFloatStatChanged, float, Value);
// 레벨업 이벤트 델리게이트 (레벨업 팝업 위젯용) — 실제 레벨업 타이밍에만 브로드캐스트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLevelUp, int32, NewLevel);

struct FEquipmentSummary;
class USoundBase;

// 구르기 방향
UENUM(BlueprintType)
enum class ERollDirection : uint8
{
	Forward,
	ForwardRight,
	Right,
	BackwardRight,
	Backward,
	BackwardLeft,
	Left,
	ForwardLeft,
	None
};

UCLASS()
class PROJECT_N_API APlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APlayerCharacter();
	void AppendPersistentStatsToSave(class UNSaveGame_Profile& SaveData) const;
	void ApplyPersistentStatsFromSave(const class UNSaveGame_Profile& SaveData);
	void ApplyPersistentWeaponAmmoFromSave(const class UNSaveGame_Profile& SaveData);

	// 플레이어 스테이터스
	// 최대 체력
	UPROPERTY(ReplicatedUsing = OnRep_MaxHP, BlueprintReadOnly, Category = "PlayerStatus")
	float MaxHP = 100.f;

	//델리게이트 HP함수추가 클라에 보내는용(조준희)
	UFUNCTION()
	void OnRep_CurHP();

	UFUNCTION()
	void OnRep_MaxHP();

	UFUNCTION()
	void OnRep_MaxStamina();

	UFUNCTION()
	void OnRep_MaxShield();

	// 현재 체력
	// 델리게이트 함수추가(조준희) : HP 변경 시 UI 업데이트 위해 ReplicatedUsing으로 변경
	UPROPERTY(ReplicatedUsing = OnRep_CurHP, EditAnywhere, BlueprintReadWrite, Category = "PlayerStatus")
	float CurHP = 100.f;

	// 현재 스태미너
	// 델리게이트 함수추가(조준희) : 스테미나 변경 시 UI 업데이트 위해 ReplicatedUsing으로 변경
	UPROPERTY(ReplicatedUsing = OnRep_Stamina, EditAnywhere, BlueprintReadOnly, Category = "PlayerStatus")
	float Stamina = 100.f;

	//델리게이트 스테미너 함수추가 클라에 보내는용(조준희)
	UFUNCTION()
	void OnRep_Stamina();

	UFUNCTION(Client, Unreliable)
	void Client_PlayHitEffect(float DamageStrength);
	void Client_PlayHitEffect_Implementation(float DamageStrength);

	//델리게이트 히트 인디케이트 클라에 보냄
	UFUNCTION(Client, Unreliable)
	void Client_ShowDirectionIndicator(FVector ShotOrigin);
	void Client_ShowDirectionIndicator_Implementation(FVector ShotOrigin);

	UFUNCTION(Client, Reliable)
	void Client_PlayUISound(USoundBase* Sound);

	// 탄약 변경 시 클라이언트 HUD로 전달하는 Client RPC
	// GunActor가 서버에서 호출 → 로컬 클라이언트의 OnAmmoChanged 델리게이트 브로드캐스트
	UFUNCTION(Client, Unreliable)
	void Client_NotifyAmmoChanged(int32 CurrentAmmo, int32 MaxAmmo, EWeaponType WeaponType);

	// HUD가 GunActor를 직접 참조하지 않도록 제공하는 래퍼 함수
	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	int32 GetCurrentAmmo() const;

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	int32 GetCurrentMaxAmmo() const;

	UFUNCTION(BlueprintCallable, Category = "WeaponInfo")
	int32 GetCurrentReserveAmmo() const;


	// 스태미너 최대치
	UPROPERTY(ReplicatedUsing = OnRep_MaxStamina, BlueprintReadOnly, Category = "Sprint|Stamina")
	float MaxStamina = 100.f;

	// 스프린트 중 초당 소모량
	UPROPERTY(EditDefaultsOnly, Category = "Sprint|Stamina")
	float StaminaDrainPerSec = 10.f;

	// 회복 초당 회복량
	UPROPERTY(EditDefaultsOnly, Category = "Sprint|Stamina")
	float StaminaRegenPerSec = 10.f;

	// 스태미너가 이 값보다 낮으면 스프린트 시작/유지 불가
	UPROPERTY(EditDefaultsOnly, Category = "Sprint|Stamina")
	float MinStaminaToSprint = 5.f;

	// 스태미너 회복 잠금 상태
	bool bStaminaRegenLocked = false;

	// 회복 잠금 시간
	UPROPERTY(EditDefaultsOnly, Category = "Sprint|Stamina")
	float StaminaRegenLockTime = 5.f;

	// 타이머 핸들
	FTimerHandle StaminaRegenLockTimerHandle;

	// 스태미나 잠금 진행률을 0.05초 간격으로 클라에 전송하는 타이머
	FTimerHandle StaminaRegenProgressTimerHandle;

	// 딜레이 진행률을 0.05초 간격으로 클라에 전송하는 타이머(조준희)
	FTimerHandle ShieldRegenProgressTimerHandle;

	UFUNCTION(Client, Unreliable)
	void Client_NotifyStaminaRegenProgress(float Progress);

	UFUNCTION()
	void UpdateStaminaRegenProgress();

	// 딜레이 진행률 클라이언트 전송 RPC(조준희)
	UFUNCTION(Client, Unreliable)
	void Client_NotifyShieldRegenProgress(float Progress);

	// 진행률 타이머 콜백 — 남은 시간으로 0~1 계산 후 전송(조준희)
	UFUNCTION()
	void UpdateShieldRegenProgress();

	// 스테미너 업데이트
	void UpdateStamina(float DeltaTime);
	bool IsMovingEnoughToDrainSprintStamina() const;

	// 회복 잠금 해제 함수
	void UnlockStaminaRegen();

	//걷기, 달리기, 줌상태 속도
	float WalkSpeed = 300.f;
	float SprintSpeed = 500.f;
	float AimModeSpeed = 150.f;

	// 현재 보호막
	UPROPERTY(ReplicatedUsing = OnRep_Shield, BlueprintReadOnly, Category = "Defense|Shield")
	float Shield = 50.f;

	// 보호막 최대치
	UPROPERTY(ReplicatedUsing = OnRep_MaxShield, BlueprintReadOnly, Category = "Defense|Shield")
	float MaxShield = 50.f;

	UFUNCTION()
	void OnRep_Shield();

	// 보호막 회복 딜레이(0이 된 뒤 몇 초 후 회복 시작)
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Shield|Regen")
	float ShieldRegenDelay = 10.f;

	// 보호막 초당 회복량
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Shield|Regen")
	float ShieldRegenPerSec = 10.f;

	// 현재 보호막 회복 중인지(서버에서만 의미)
	bool bShieldRegenActive = false;

	// 타이머 핸들 : 회복 시작 딜레이
	FTimerHandle ShieldRegenDelayTimerHandle;

	// 보호막 회복 시작 함수(딜레이 끝나면 호출)
	void StartShieldRegen();

	// 보호막 회복 중지(피격 시 호출)
	void StopShieldRegen();

	// Tick에서 회복 처리(서버에서만 호출)
	void UpdateShieldRegen(float DeltaTime);

	// 플레이어 방어력 추가
	UPROPERTY(ReplicatedUsing = OnRep_Defense, BlueprintReadOnly, Category = "Defense")
	float Defense = 0.f;

	UFUNCTION()
	void OnRep_Defense();

public:
	// 플레이어 스탯 조절 함수
	// 체력 회복
	UFUNCTION(Server, Reliable)
	void Server_RecoverHP(float Amount);

	// 최대 체력 증가
	UFUNCTION(Server, Reliable)
	void Server_IncreaseMaxHP(float Amount);

	// 스테미너 회복
	UFUNCTION(Server, Reliable)
	void Server_RecoverStamina(float Amount);

	// 최대 스테미너 증가
	UFUNCTION(Server, Reliable)
	void Server_IncreaseMaxStamina(float Amount);

	// 스테미너 회복속도 증가
	UFUNCTION(Server, Reliable)
	void Server_IncreaseStaminaRegenRate(float Amount);

	// 실드 회복
	UFUNCTION(Server, Reliable)
	void Server_RecoverShield(float Amount);

	// 최대 실드 증가
	UFUNCTION(Server, Reliable)
	void Server_IncreaseMaxShield(float Amount);

	// 실드 회복속도 증가
	UFUNCTION(Server, Reliable)
	void Server_IncreaseShieldRegenRate(float Amount);

	void ExpireTemporaryStaminaRegenBuff();
	void ExpireTemporaryShieldRegenBuff();

	// 방어력 증가
	UFUNCTION(Server, Reliable)
	void Server_IncreaseDefense(float Amount);

	void ApplyEquipmentStatSummary(const FEquipmentSummary& EquipmentSummary);
	void RestoreVitalsToMax();

public:
	// 브로드캐스트 함수
	void BroadcastHPChanged();
	void BroadcastStaminaChanged();
	void BroadcastShieldChanged();

	// 스프링 암
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class USpringArmComponent* SpringArm;

	// 카메라
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UCameraComponent* Camera;

	//차일드 액터 컴포넌트
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UChildActorComponent* GunActorComp;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Components")
	TObjectPtr<class AGunActor> GunActor;

	// 무기 스켈레탈 메시
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class USkeletalMeshComponent* WeaponMesh;

	// 라이플 발사위치 지정 메시
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UStaticMeshComponent* RifleFireMesh;

	//Input
	//인풋 맵핑 컨택스트 IMC
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputMappingContext* CharacterMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* AttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* ReloadAction;

	//2026-02-06 상호작용 키 추가
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* WeaponSlot1Action;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* WeaponSlot2Action;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* AimModeAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* RollingAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* GrenadeAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* OnOffHelpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* DevGodModeAction;


	float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	void SetRollingState(bool bNewRolling);

	UFUNCTION(Server, Reliable)
	void Server_SetRollingState(bool bNewRolling);

	void SetRollInvincible(bool bNewInvincible);

	UFUNCTION(Server, Reliable)
	void Server_SetRollInvincible(bool bNewInvincible);


	// 달리기, 걷기
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void Server_SetSprinting(bool bNewSprinting);

	UPROPERTY(ReplicatedUsing = OnRep_IsSprinting)
	bool bIsSprinting = false;

	bool bSprintInputHeld = false;

	UFUNCTION()
	void OnRep_IsSprinting();


	// 무기 장착
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void Server_SetWeaponEquipped(bool bNewEquipped);

	// 현재 장착 상태
	UPROPERTY(ReplicatedUsing = OnRep_WeaponEquipped)
	bool bWeaponEquipped = false;

	UFUNCTION()
	void OnRep_WeaponEquipped();

	// 무기 타입
	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeaponType)
	EWeaponType CurrentWeaponType = EWeaponType::None;

	UFUNCTION()
	void OnRep_CurrentWeaponType();

	UFUNCTION()
	void SelectRifle();

	UFUNCTION()
	void SelectPistol();

	UFUNCTION()
	void SelectShotgun();

	UFUNCTION()
	void SelectSniper();

	UFUNCTION(Server, Reliable)
	void Server_SelectWeapon(EWeaponType NewType);

	void RefreshWeaponEquipStateFromEquipment();
	EWeaponType GetWeaponTypeFromStableId(FName ItemId) const;


	// 총 들고있을때 마우스 회전
	UPROPERTY(ReplicatedUsing = OnRep_AimYaw)
	float ReplicatedAimYaw = 0.f;

	UFUNCTION()
	void OnRep_AimYaw();

	UFUNCTION(Server, Reliable)
	void Server_SetAimYaw(float NewYaw);

	void UpdateAimYaw_LocalAndSend();   // 로컬에서 마우스로 yaw 계산 + 서버 전송
	void ApplyAimYaw(float NewYaw);     // 실제 회전 적용 (서버/클라 공통)

	UFUNCTION(Server, Reliable, Category = "Weapon")
	void Server_Reload();

	UFUNCTION(Server, Reliable)
	void Server_CompleteReload();

	//2026-03-12 캐릭터 상호작용 액터
	UPROPERTY()
	AActor* CurrentInteractActor;


	// 상태값
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Bool")
	bool IsReload = false;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead)
	bool bIsDead = false;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Bool")
	bool IsEquip = false;

	UFUNCTION(Server, Reliable)
	void Server_SetEquipState(bool bNewIsEquip);

	// 조준 중 여부 (조준희 교체 크로스헤어 클라에도 보내기)
	UPROPERTY(ReplicatedUsing = OnRep_bIsAiming, BlueprintReadOnly, Category = "Aim")
	bool bIsAiming = false;

	UFUNCTION()
	void OnRep_bIsAiming();

	// 기본 카메라 거리
	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	float DefaultTargetArmLength = 1300.f;

	// 조준 카메라 오프셋 관련
	// 커서 방향으로 얼마나 이동할지
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Camera")
	float AimCameraOffsetDistance = 400.f;

	// 부드럽게 이동하는 속도
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Camera")
	float CameraOffsetInterpSpeed = 8.f;

	// 현재 목표 카메라 오프셋
	UPROPERTY(VisibleAnywhere, Category = "Aim|Camera")
	FVector TargetCameraOffset = FVector::ZeroVector;

	// 한 발당 위쪽 반동 픽셀 범위
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Recoil")
	float RecoilPitchPixelsPerShot = 10.f;

	// 이번 연사의 좌우 반동 방향 (-1 or 1)
	float RecoilYawDirection = 1.f;

	// 한 발당 좌우 랜덤 반동 픽셀 범위
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Recoil")
	float RecoilYawPixelsPerShot = 5.f;

	// 반동 목표 위치 (ApplyShotRecoil에서 누적, UpdateAimRecoil에서 보간)
	FVector2D RecoilTargetPos = FVector2D::ZeroVector;

	FVector2D PrevMousePos = FVector2D::ZeroVector; // 이전 프레임 마우스 위치

	// 반동 이동 속도 (픽셀/초)
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Recoil")
	float RecoilInterpSpeed = 500.f;

	// 손 뗀 후 원점 복귀 속도 (픽셀/초)
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Recoil")
	float RecoilRecoverySpeed = 300.f;

	// 화면 가장자리 클램프 마진
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Recoil")
	float RecoilScreenEdgePadding = 24.f;

	// 반동 시작 전 마우스 원점 (복귀 목표)
	FVector2D RecoilOrigin = FVector2D::ZeroVector;

	// 현재 반동이 활성화 중인지
	bool bRecoilActive = false;

	// 현재 발사 중인지 (반동 복귀 속도 제어용)
	bool bIsFiringRecoil = false;

	// 캐릭터/카메라용 반동 상쇄값 (레거시 — 미사용)
	UPROPERTY(VisibleAnywhere, Category = "Aim|Recoil")
	FVector2D AimRecoilCompensation = FVector2D::ZeroVector;

	// 이동 입력 중인지 (크로스헤어 Walk/Idle 상태 전환용)
	bool bIsMovingInput = false;

	// 현재 마우스 커서가 가리키는 월드 지점을 구함
	bool GetMouseWorldPoint(FVector& OutWorldPoint) const;

	// 반동 보정을 적용할지 선택해서 실제 조준에 사용할 월드 지점을 구함
	bool GetAimWorldPoint(FVector& OutWorldPoint, bool bApplyRecoilCompensation) const;

	// 현재 마우스 커서의 화면 좌표를 가져옴
	bool GetMouseScreenPosition(FVector2D& OutScreenPosition) const;

	// 화면 좌표를 받아 해당 위치가 가리키는 월드 지점을 계산
	bool GetWorldPointFromScreenPosition(const FVector2D& ScreenPosition, FVector& OutWorldPoint) const;

	// 발사 직후 조준점이 튀는 반동값을 누적 적용
	void ApplyShotRecoil();

	// 매 프레임 반동 보정값을 서서히 원래 상태로 복구
	void UpdateAimRecoil(float DeltaTime);

	// 조준 상태일때 목표 카메라 오프셋 계산 함수
	void UpdateAimCameraOffset();

	UFUNCTION()
	void OnRep_IsDead();

	// 사망 애니메이션 재생 함수
	void PlayDeathMontage();

	// 죽으면 모든 콜리전 노콜리전으로 변경
	void DisableDeathCollision();

	bool bDeathMontagePlayed = false;

	// Death 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* DeathMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* DeathSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundAttenuation* DeathSoundAttenuation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	class USoundCue* EquipSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float EquipSoundDelay = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* RifleEquipMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	UAnimMontage* PistolEquipMontage = nullptr;

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayEquipMontage(EWeaponType InWeaponType);

	UFUNCTION()
	void OnEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	void PlayEquipMontageLocal(EWeaponType InWeaponType);
	void ScheduleEquipSoundLocal();
	void PlayEquipSoundLocal();

	FTimerHandle EquipSoundTimerHandle;

	// 조준모드
	UFUNCTION(Server, Reliable)
	void Server_SetAiming(bool bNewAiming);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	void Move(const FInputActionValue& Value);

	// 이동 키 뗄 때 — Walk/Idle 크로스헤어 상태 전환
	void MoveEnd(const FInputActionValue& Value);

	void StartAttack();
	void EndAttack();

	void StartSprint();
	void StopSprint();

	void ApplySprintSpeed();

	// 무기 장착/해제
	void ToggleWeapon();
	void HandleWeaponSlotInput(int32 SlotIndex);
	bool CanProcessWeaponSlotInput() const;

	void EquipWeapon();
	void UnequipWeapon();

	void Reload();

	// 조준 모드
	void StartAim();
	void StopAim();

	void OnOffHelpUI();

	//2026-02-06 캐릭터 상호작용 시 실행
	void InputInteract();
	// 잠긴 액터 홀드 중 매 프레임 호출
	void InputInteractHold();
	// 홀드 키 뗐을 때
	void InputInteractReleased();

	//2026-03-12 캐릭터 상호작용 서버 RPC
	UFUNCTION(Server, Reliable)
	void Server_Interact(AActor* TargetActor);

public:
	void StartRoll();

	UFUNCTION(Server, Reliable)
	void Server_StartRoll(ERollDirection RollDirection);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayRollMontage(ERollDirection RollDirection);

	ERollDirection GetRollDirectionFromInput(const FVector2D& InputAxis) const;

	void PlayRollMontageByDirection(ERollDirection RollDirection);

	UFUNCTION()
	void OnRollMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollForwardMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollForwardRightMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollRightMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollBackwardRightMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollBackwardMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollBackwardLeftMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollLeftMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UAnimMontage* RollForwardLeftMontage = nullptr;

	// 마지막 이동 입력 방향
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roll")
	FVector2D LastMoveInput = FVector2D::ZeroVector;

	UPROPERTY(Replicated)
	bool bIsRolling = false;

	UPROPERTY(Replicated)
	bool bIsRollInvincible = false;

	// 구르기 스테미너
	float RollStaminaCost = 30.f;

	// 구르기 해제 타이머
	FTimerHandle RollEndTimerHandle;

	UFUNCTION()
	void ForceEndRoll();

public:
	// 크리티컬 확률
	UPROPERTY(ReplicatedUsing = OnRep_CriticalChance, EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float CriticalChance = 0.1f;

	// 크리티컬 데미지 배율
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float CriticalDamageMultiplier = 2.f;

	// 최종 크리티컬 확률 반환
	UFUNCTION(BlueprintCallable, Category = "Combat")
	float GetCriticalChance() const;

	// 최종 크리티컬 배율 반환
	UFUNCTION(BlueprintCallable, Category = "Combat")
	float GetCriticalDamageMultiplier() const;

	// 크리티컬 확률 증가
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void AddCriticalChance(float AddValue);

	// 크리티컬 확률 직접 설정
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetCriticalChance(float NewValue);

	UFUNCTION()
	void OnRep_CriticalChance();

public:
	// 레벨
	UPROPERTY(ReplicatedUsing = OnRep_Level, BlueprintReadOnly, Category = "Level")
	int32 Level = 1;

	// 현재 경험치
	UPROPERTY(ReplicatedUsing = OnRep_CurrentExp, BlueprintReadOnly, Category = "Level")
	int32 CurrentExp = 0;

	// 다음 레벨까지 필요한 경험치
	UPROPERTY(ReplicatedUsing = OnRep_ExpToNextLevel, EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 ExpToNextLevel = 100;

	UFUNCTION()
	void OnRep_Level();

	UFUNCTION()
	void OnRep_CurrentExp();

	UFUNCTION()
	void OnRep_ExpToNextLevel();

	// 레벨업 시 최대 체력 증가량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float LevelUpMaxHPBonus = 5.f;

	// 레벨업 시 크리티컬 확률 증가량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float LevelUpCriticalChanceBonus = 0.01f;

	// 레벨업 시 최대 실드 증가량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float LevelUpMaxShieldBonus = 5.f;

	// 레벨업 시 최대 스테미너 증가량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float LevelUpMaxStaminaBonus = 5.f;

	// 경험치 획득
	UFUNCTION(Server, Reliable)
	void Server_AddExp(int32 ExpAmount);

	// 레벨업 처리
	void HandleLevelUp();

	UFUNCTION(Client, Reliable)
	void Client_NotifyLevelUp(int32 NewLevel);

	// 레벨업 보너스 적용
	void ApplyLevelUpStatBonus();

	// 다음 레벨 필요 경험치 갱신
	void UpdateNextLevelExp();

	UFUNCTION(BlueprintCallable, Category = "Level")
	int32 GetPlayerLevel() const { return Level; }

	UFUNCTION(BlueprintCallable, Category = "Level")
	int32 GetCurrentExp() const { return CurrentExp; }

	UFUNCTION(BlueprintCallable, Category = "Level")
	int32 GetExpToNextLevel() const { return ExpToNextLevel; }

private:
	void RefreshDerivedStatsFromEquipment();

	float BaseMaxHP = 100.f;
	float BaseMaxShield = 50.f;
	float BaseMaxStamina = 100.f;
	float BaseDefense = 0.f;

	float EquipmentBonusMaxHP = 0.f;
	float EquipmentBonusMaxShield = 0.f;
	float EquipmentBonusMaxStamina = 0.f;
	float EquipmentBonusDefense = 0.f;
	float ActiveTemporaryStaminaRegenBonus = 0.f;
	float ActiveTemporaryShieldRegenBonus = 0.f;
	FTimerHandle TemporaryStaminaRegenBuffTimerHandle;
	FTimerHandle TemporaryShieldRegenBuffTimerHandle;
	float TemporaryRegenBuffDuration = 30.f;

public:
	void CheckAllPlayersDeadAndReturnToHideout();
	bool AreAllPlayersDead() const;

public:
	// 수류탄 클래스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	TSubclassOf<class AGrenadeActor> GrenadeClass;

	// 수류탄 던지기 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	class UAnimMontage* GrenadeThrowMontage = nullptr;

	// 수류탄 소켓 이름
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	FName GrenadeSocketName = TEXT("GrenadeSocket");

	// 던지는 힘
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	float GrenadeThrowStrength = 700.f;

	// 위로 뜨는 힘
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	float GrenadeThrowUpwardStrength = 600.f;

	// 수류탄 개수
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	int32 GrenadeCount = 10;

	// 노티파이가 누락되거나 몽타주가 끊겼을 때 먹통을 방지하는 안전 타임아웃
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	float GrenadeThrowSafetyTimeout = 2.0f;

	// 수류탄 던지는 중인지
	UPROPERTY(Replicated)
	bool bIsThrowingGrenade = false;

	FTimerHandle GrenadeThrowSafetyTimerHandle;

	// 입력 함수
	void StartGrenadeThrow();

	// 서버에 몽타주 시작 요청
	UFUNCTION(Server, Reliable)
	void Server_StartGrenadeThrow();

	// 모든 클라에 몽타주 재생
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayGrenadeThrowMontage();

	// 애님 노티파이에서 호출할 실제 스폰 함수
	UFUNCTION(BlueprintCallable)
	void SpawnGrenadeFromSocket();

	// 서버에서 실제 수류탄 생성
	UFUNCTION(Server, Reliable)
	void Server_SpawnGrenadeFromSocket();

	// 던지기 종료
	UFUNCTION(BlueprintCallable)
	void EndGrenadeThrow();

	UFUNCTION(Server, Reliable)
	void Server_EndGrenadeThrow();

	void StartGrenadeThrowSafetyTimer(float OverrideDuration = -1.f);
	void ClearGrenadeThrowSafetyTimer();

	UFUNCTION()
	void ResetGrenadeThrowStateSafely();

	// 인벤토리 앞 슬롯부터 첫 수류탄 아이템과 총 보유량을 함께 찾는다
	bool FindGrenadeSelection(const class UNInventoryComponent* Inventory, int32& OutSlotIndex, FName& OutItemDefId, float& OutDamageMultiplier, int32& OutTotalQuantity) const;

	// 수류탄 아이템의 rarity를 실제 폭발 데미지 배율로 변환한다
	float GetGrenadeDamageMultiplier(const class UNItemDefinition* ItemDef) const;

	void BroadcastCurrentAmmoToHUD();
	void TryBindInventoryAmmoDelegate();
	void HandleInventoryAmmoUpdated();
	int32 GetGrenadeInventoryCount() const;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// 리플리케이션 변수 등록 함수
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// GunActor가 발사 시 HUD 크로스헤어 킥을 전달하는 래퍼
	void BroadcastCrosshairKick(float KickAmount);

public:
	//델리게이트 HP변수추가(조준희)
	UPROPERTY(BlueprintAssignable)
	FOnHPChanged OnHPChanged;

	//델리게이트 스테미너 변수추가(조준희)
	UPROPERTY(BlueprintAssignable)
	FOnStaminaChanged OnStaminaChanged;

	//델리게이트 히트 이펙트 변수추가(조준희)
	UPROPERTY(BlueprintAssignable)
	FOnPlayerHit OnPlayerHit;

	//델리게이트 쉴드 변수추가(조준희)
	UPROPERTY(BlueprintAssignable)
	FOnShieldChanged OnShieldChanged;

	//크로스헤어 조준 델리게이트
	UPROPERTY(BlueprintAssignable)
	FOnAimingChanged OnAimingChanged;

	//히트 인디케이터 델리게이트
	UPROPERTY(BlueprintAssignable)
	FOnDirectionalHit OnDirectionalHit;

	// 탄약 위젯 델리게이트
	UPROPERTY(BlueprintAssignable)
	FOnAmmoChanged OnAmmoChanged;

	UPROPERTY(BlueprintAssignable)
	FOnShieldRegenProgress OnShieldRegenProgress;

	UPROPERTY(BlueprintAssignable)
	FOnStaminaRegenProgress OnStaminaRegenProgress;

	// 재장전 링 진행도 브로드캐스트 (GunActor → HUDWidget → CrosshairWidget)
	UPROPERTY(BlueprintAssignable)
	FOnReloadProgress OnReloadProgress;

	// 탄 퍼짐 변경 델리게이트 (GunActor → HUDWidget → CrosshairWidget)
	UPROPERTY(BlueprintAssignable)
	FOnSpreadChanged OnSpreadChanged;

	// 크로스헤어 킥 델리게이트 (GunActor → HUDWidget → CrosshairWidget)
	UPROPERTY(BlueprintAssignable)
	FOnCrosshairKick OnCrosshairKick;

	// 발사 시작/종료 델리게이트 (GunActor → CrosshairWidget 킥 복귀 제어)
	UPROPERTY(BlueprintAssignable)
	FOnFiringChanged OnFiringChanged;

	// 상호작용 범위 진입 — HUDWidget에서 InteractWidget 표시
	UPROPERTY(BlueprintAssignable)
	FOnInteractFocus OnInteractFocus;

	// 상호작용 범위 이탈 — HUDWidget에서 InteractWidget 숨김
	UPROPERTY(BlueprintAssignable)
	FOnInteractBlur OnInteractBlur;

	// 잠긴 액터 F 눌렀을 때
	UPROPERTY(BlueprintAssignable)
	FOnInteractLocked OnInteractLocked;

	// 해제 중 프로그레스 (주황)
	UPROPERTY(BlueprintAssignable)
	FOnInteractUnlocking OnInteractUnlocking;

	// 해제 완료 (초록 → 0.5초 후 숨김)
	UPROPERTY(BlueprintAssignable)
	FOnInteractUnlocked OnInteractUnlocked;

	// 이동 상태 변경 델리게이트 — true: 이동 시작, false: 이동 종료
	UPROPERTY(BlueprintAssignable)
	FOnWalkChanged OnWalkChanged;

	UPROPERTY(BlueprintAssignable)
	FOnToggleHelpUIRequested OnToggleHelpUIRequested;

	// ── 상태창 전용 델리게이트 변수 ────────────────────────────────
	// Vitals
	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnCurHPStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnMaxHPStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnShieldStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnMaxShieldStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnStaminaStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnMaxStaminaStat;

	// Regen 속도
	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnShieldRegenPerSecStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnStaminaRegenPerSecStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnDefenseStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnXPStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnMaxXPStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnCritRateStat;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnFloatStatChanged OnLevelStat;

	// 레벨업 순간에만 브로드캐스트 (레벨업 팝업 위젯용)
	UPROPERTY(BlueprintAssignable, Category = "Stat|Delegate")
	FOnLevelUp OnLevelUp;

	// 홀드 진행 상태
	bool bIsHoldingInteract = false;
	float HoldInteractProgress = 0.f;
	static constexpr float HoldInteractDuration = 1.5f;

public:
	// 개발자 모드
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Dev")
	bool bDevGodMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dev")
	float DevGodModeWalkSpeed = 1500.f;

	UFUNCTION(Exec)
	void ToggleGodMode();

	void ToggleDevGodMode();

	UFUNCTION(Server, Reliable)
	void Server_SetDevGodMode(bool bEnable);

	UFUNCTION()
	void OnRep_DevGodMode();

private:
	bool bInventoryAmmoDelegateBound = false;
};
