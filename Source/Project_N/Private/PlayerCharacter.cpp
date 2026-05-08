// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerCharacter.h"

#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/InputComponent.h"
#include "InputActionValue.h"
#include "PlayerAnimInstance.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "NControlPanel.h"
#include "NInteractDoor.h"
#include "NInteractableBase.h"
#include "NInventoryComponent.h"
#include "NPlayerState.h"
#include "NSaveGame_Profile.h"
#include "GameplayTagContainer.h"
#include "../Actor/GunActor.h"
#include "../Actor/AmmoActor.h"
#include "Components/CapsuleComponent.h"
#include "PlayerController/NPlayerController.h"
#include "PlayerController/NPlayerController_Raid.h"
#include "NInteractable.h"
#include "Project_N/Actor/GrenadeActor.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(PlayerCharacter)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(PlayerCharacter, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
APlayerCharacter::APlayerCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;

	// 스테이터스 초기화
	MaxHP = 100.f;
	MaxStamina = 100.f;
	MaxShield = 50.f;
	BaseMaxHP = MaxHP;
	BaseMaxStamina = MaxStamina;
	BaseMaxShield = MaxShield;
	BaseDefense = Defense;

	CurHP = MaxHP;
	Stamina = MaxStamina;
	Shield = MaxShield;

	Level = 1;
	CurrentExp = 0;
	ExpToNextLevel = 100;

	LevelUpMaxHPBonus = 5.f;
	LevelUpCriticalChanceBonus = 0.01f;
	LevelUpMaxShieldBonus = 10.f;
	LevelUpMaxStaminaBonus = 5.f;

	GrenadeSocketName = TEXT("GrenadeSocket");
	GrenadeThrowStrength = 700.f;
	GrenadeThrowUpwardStrength = 600.f;
	GrenadeCount = 10;
	bIsThrowingGrenade = false;
	BroadcastCurrentAmmoToHUD();

	// 메쉬 기본값
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	// 스프링암 컴포넌트
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpinrgArm"));
	SpringArm->SetupAttachment(RootComponent);

	// 타겟 암 길이
	SpringArm->TargetArmLength = DefaultTargetArmLength;

	// 콜리전 테스트 끄기
	SpringArm->bDoCollisionTest = false;

	// 카메라 렉을 사용
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 8.f;

	SpringArm->SetWorldRotation(FRotator(-55.f, 0.f, 0.f));

	// 카메라 컴포넌트
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	// 필드 오브 뷰 : 90도
	Camera->FieldOfView = 90.f;

	// 네트워크 스무딩 모드 끄기
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;

	// 라이플 발사 위치 메시
	RifleFireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleFireMesh"));
	RifleFireMesh->SetupAttachment(GetMesh());
	RifleFireMesh->SetRelativeLocation(FVector(-10.f, 90.f, 140.f));
	RifleFireMesh->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));

	// 몽타주 가져오기
	// /Script/Engine.AnimMontage'/Game/Charactor/Anim/RifleEquipMontage.RifleEquipMontage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> ChrRifleEquip(TEXT("AnimMontage'/Game/Charactor/Anim/RifleEquipMontage.RifleEquipMontage'"));

	if (ChrRifleEquip.Succeeded())
	{
		RifleEquipMontage = ChrRifleEquip.Object;
	}

	// /Script/Engine.AnimMontage'/Game/Charactor/Anim/PistolEquipMontage.PistolEquipMontage'
	// /Script/Engine.AnimMontage'/Game/Charactor/Anim/RE_Equip_Pistol_Standing_Montage.RE_Equip_Pistol_Standing_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> ChrPistolEquip(TEXT("AnimMontage'/Game/Charactor/Anim/RE_Equip_Pistol_Standing_Montage.RE_Equip_Pistol_Standing_Montage'"));

	if (ChrPistolEquip.Succeeded())
	{
		PistolEquipMontage = ChrPistolEquip.Object;
	}

	// /Script/Engine.AnimMontage'/Game/Charactor/Anim/RE_Death_1_Montage.RE_Death_1_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> DeathMontageAsset(TEXT("AnimMontage'/Game/Charactor/Anim/RE_Death_1_Montage.RE_Death_1_Montage'"));

	if (DeathMontageAsset.Succeeded())
	{
		DeathMontage = DeathMontageAsset.Object;
	}

	// /Script/Engine.AnimMontage'/Game/Charactor/Anim/grenade/RE_Toss_Grenade_Anim_Montage.RE_Toss_Grenade_Anim_Montage'
	static ConstructorHelpers::FObjectFinder<UAnimMontage> GrenadeMontageAsset(TEXT("AnimMontage'/Game/Charactor/Anim/grenade/RE_Toss_Grenade_Anim_Montage.RE_Toss_Grenade_Anim_Montage'"));

	if (GrenadeMontageAsset.Succeeded())
	{
		GrenadeThrowMontage = GrenadeMontageAsset.Object;
	}

	// 자식 액터
	GunActorComp = CreateDefaultSubobject<UChildActorComponent>(TEXT("GunACtorComponent"));
	if (GunActorComp)
	{
		// /Script/Engine.Blueprint'/Game/Actor/BP_GunActor.BP_GunActor'
		static ConstructorHelpers::FClassFinder<AActor> ChildClass(TEXT("Blueprint'/Game/Actor/BP_GunActor.BP_GunActor_C'"));

		GunActorComp->SetupAttachment(GetMesh(), TEXT("weapon_r"));
		GunActorComp->SetIsReplicated(true);
		GunActorComp->SetRelativeRotation(FRotator::ZeroRotator);
		GunActorComp->SetRelativeLocation(FVector::ZeroVector);
		GunActorComp->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));

		if (ChildClass.Succeeded())
		{
			UE_LOG(LogTemp, Warning, TEXT("Succeeded to create GunActorComp"));
			GunActorComp->SetChildActorClass(ChildClass.Class);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to create GunActorComp"));
			GunActorComp->SetChildActorClass(AGunActor::StaticClass());
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create GunActorComp"));
	}
}
// HP 델리게이트 브로드캐스트 함수추가(조준희)
void APlayerCharacter::OnRep_CurHP()
{
	BroadcastHPChanged();
}

void APlayerCharacter::OnRep_Stamina()
{
	BroadcastStaminaChanged();
}

void APlayerCharacter::OnRep_Shield()
{
	BroadcastShieldChanged();
}

void APlayerCharacter::OnRep_MaxHP()
{
	BroadcastHPChanged();
}

void APlayerCharacter::OnRep_MaxStamina()
{
	BroadcastStaminaChanged();
}

void APlayerCharacter::OnRep_MaxShield()
{
	BroadcastShieldChanged();
}

void APlayerCharacter::OnRep_Defense()
{
	OnDefenseStat.Broadcast(Defense);
}

void APlayerCharacter::OnRep_CriticalChance()
{
	OnCritRateStat.Broadcast(GetCriticalChance());
}

void APlayerCharacter::OnRep_Level()
{
	OnLevelStat.Broadcast(static_cast<float>(Level));
}

void APlayerCharacter::OnRep_CurrentExp()
{
	OnXPStat.Broadcast(static_cast<float>(CurrentExp));
}

void APlayerCharacter::OnRep_ExpToNextLevel()
{
	OnMaxXPStat.Broadcast(static_cast<float>(ExpToNextLevel));
}

void APlayerCharacter::UnlockStaminaRegen()
{
	bStaminaRegenLocked = false;
	GetWorldTimerManager().ClearTimer(StaminaRegenProgressTimerHandle);
	Client_NotifyStaminaRegenProgress(0.f);
}

void APlayerCharacter::Client_NotifyStaminaRegenProgress_Implementation(float Progress)
{
	OnStaminaRegenProgress.Broadcast(Progress);
}

void APlayerCharacter::UpdateStaminaRegenProgress()
{
	if (!GetWorldTimerManager().IsTimerActive(StaminaRegenLockTimerHandle) || StaminaRegenLockTime <= 0.f)
	{
		GetWorldTimerManager().ClearTimer(StaminaRegenProgressTimerHandle);
		return;
	}

	const float Remaining = GetWorldTimerManager().GetTimerRemaining(StaminaRegenLockTimerHandle);
	const float Progress = 1.f - (Remaining / StaminaRegenLockTime);
	Client_NotifyStaminaRegenProgress(FMath::Clamp(Progress, 0.f, 1.f));
}

void APlayerCharacter::StartShieldRegen()
{
	// 딜레이가 끝났을 때 호출
	// 이미 최대면 회복할 필요 없음
	if (Shield >= MaxShield)
	{
		bShieldRegenActive = false;
		return;
	}

	bShieldRegenActive = true;

	// 조준희: 진행률 타이머 종료
	GetWorldTimerManager().ClearTimer(ShieldRegenProgressTimerHandle);

	// 조준희 : 딜레이 바 가득 채움
	Client_NotifyShieldRegenProgress(1.f);
}

void APlayerCharacter::StopShieldRegen()
{
	// 회복 중단
	bShieldRegenActive = false;

	// 회복 시작 딜레이 타이머도 취소(피격 시 딜레이 다시 재야 하므로)
	if (GetWorldTimerManager().IsTimerActive(ShieldRegenDelayTimerHandle))
	{
		GetWorldTimerManager().ClearTimer(ShieldRegenDelayTimerHandle);
	}
	// 조준희 : 딜레이 바 초기화
	Client_NotifyShieldRegenProgress(0.f);

	// 조준희 : 진행률 타이머 시작 (0.05초 간격 반복)
	GetWorldTimerManager().SetTimer(
		ShieldRegenProgressTimerHandle,
		this,
		&APlayerCharacter::UpdateShieldRegenProgress,
		0.05f,
		true
	);
}

void APlayerCharacter::UpdateShieldRegen(float DeltaTime)
{
	// 회복 중이 아니면 아무것도 안 함
	if (!bShieldRegenActive)
	{
		return;
	}

	// 회복 진행
	Shield += ShieldRegenPerSec * DeltaTime;
	Shield = FMath::Clamp(Shield, 0.f, MaxShield);

	//쉴드 위젯 델리게
	OnRep_Shield();

	// 최대치 도달하면 회복 종료
	if (Shield >= MaxShield)
	{
		bShieldRegenActive = false;
		// 실드 다 찼으면 바 숨기기
		Client_NotifyShieldRegenProgress(0.f);
	}
}

void APlayerCharacter::Server_RecoverHP_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	CurHP += Amount;
	CurHP = FMath::Clamp(CurHP, 0.f, MaxHP);

	BroadcastHPChanged();
}

void APlayerCharacter::Server_IncreaseMaxHP_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	// 장비 보너스와 분리하기 위해 기본 최대 체력만 누적한다.
	BaseMaxHP += Amount;
	BaseMaxHP = FMath::Max(0.f, BaseMaxHP);
	RefreshDerivedStatsFromEquipment();
}

void APlayerCharacter::Server_RecoverStamina_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	Stamina += Amount;
	Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);

	BroadcastStaminaChanged();
}

void APlayerCharacter::Server_IncreaseMaxStamina_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	// 최종 최대 스태미나는 아래 재계산 함수에서 base + 장비 보너스로 합산된다.
	BaseMaxStamina += Amount;
	BaseMaxStamina = FMath::Max(0.f, BaseMaxStamina);
	RefreshDerivedStatsFromEquipment();
}

void APlayerCharacter::Server_IncreaseStaminaRegenRate_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	StaminaRegenPerSec += Amount;
	StaminaRegenPerSec = FMath::Max(0.f, StaminaRegenPerSec);
	ActiveTemporaryStaminaRegenBonus += Amount;
	GetWorldTimerManager().ClearTimer(TemporaryStaminaRegenBuffTimerHandle);
	GetWorldTimerManager().SetTimer(
		TemporaryStaminaRegenBuffTimerHandle,
		this,
		&APlayerCharacter::ExpireTemporaryStaminaRegenBuff,
		TemporaryRegenBuffDuration,
		false
	);
	OnStaminaRegenPerSecStat.Broadcast(StaminaRegenPerSec);
}

void APlayerCharacter::Server_RecoverShield_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	Shield += Amount;
	Shield = FMath::Clamp(Shield, 0.f, MaxShield);

	BroadcastShieldChanged();
}

void APlayerCharacter::Server_IncreaseMaxShield_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	// 장착/해제 반복 시 계산이 꼬이지 않도록 기본 실드값만 관리한다.
	BaseMaxShield += Amount;
	BaseMaxShield = FMath::Max(0.f, BaseMaxShield);
	RefreshDerivedStatsFromEquipment();
}

void APlayerCharacter::Server_IncreaseShieldRegenRate_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	ShieldRegenPerSec += Amount;
	ShieldRegenPerSec = FMath::Max(0.f, ShieldRegenPerSec);
	ActiveTemporaryShieldRegenBonus += Amount;
	GetWorldTimerManager().ClearTimer(TemporaryShieldRegenBuffTimerHandle);
	GetWorldTimerManager().SetTimer(
		TemporaryShieldRegenBuffTimerHandle,
		this,
		&APlayerCharacter::ExpireTemporaryShieldRegenBuff,
		TemporaryRegenBuffDuration,
		false
	);
	OnShieldRegenPerSecStat.Broadcast(ShieldRegenPerSec);
}

void APlayerCharacter::ExpireTemporaryStaminaRegenBuff()
{
	if (ActiveTemporaryStaminaRegenBonus <= 0.f)
	{
		return;
	}

	StaminaRegenPerSec = FMath::Max(0.f, StaminaRegenPerSec - ActiveTemporaryStaminaRegenBonus);
	ActiveTemporaryStaminaRegenBonus = 0.f;
	OnStaminaRegenPerSecStat.Broadcast(StaminaRegenPerSec);
}

void APlayerCharacter::ExpireTemporaryShieldRegenBuff()
{
	if (ActiveTemporaryShieldRegenBonus <= 0.f)
	{
		return;
	}

	ShieldRegenPerSec = FMath::Max(0.f, ShieldRegenPerSec - ActiveTemporaryShieldRegenBonus);
	ActiveTemporaryShieldRegenBonus = 0.f;
	OnShieldRegenPerSecStat.Broadcast(ShieldRegenPerSec);
}

void APlayerCharacter::Server_IncreaseDefense_Implementation(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	// 방어력도 동일하게 base 값과 장비 보너스를 분리한다.
	BaseDefense += Amount;
	BaseDefense = FMath::Max(0.f, BaseDefense);
	RefreshDerivedStatsFromEquipment();
}

void APlayerCharacter::ApplyEquipmentStatSummary(const FEquipmentSummary& EquipmentSummary)
{
	const FGameplayTag MaxHPTag = FGameplayTag::RequestGameplayTag(TEXT("Effect.Stat.MaxHP"), false);
	const FGameplayTag MaxShieldTag = FGameplayTag::RequestGameplayTag(TEXT("Effect.Stat.MaxShield"), false);
	const FGameplayTag MaxStaminaTag = FGameplayTag::RequestGameplayTag(TEXT("Effect.Stat.StaminaMax"), false);
	const FGameplayTag DefenseTag = FGameplayTag::RequestGameplayTag(TEXT("Effect.Stat.Armor"), false);

	// PlayerState가 모아둔 태그별 누적값에서 필요한 스탯만 꺼내온다.
	EquipmentBonusMaxHP = MaxHPTag.IsValid() ? EquipmentSummary.AdditiveValues.FindRef(MaxHPTag) : 0.f;
	EquipmentBonusMaxShield = MaxShieldTag.IsValid() ? EquipmentSummary.AdditiveValues.FindRef(MaxShieldTag) : 0.f;
	EquipmentBonusMaxStamina = MaxStaminaTag.IsValid() ? EquipmentSummary.AdditiveValues.FindRef(MaxStaminaTag) : 0.f;
	EquipmentBonusDefense = DefenseTag.IsValid() ? EquipmentSummary.AdditiveValues.FindRef(DefenseTag) : 0.f;

	RefreshDerivedStatsFromEquipment();
}

void APlayerCharacter::RestoreVitalsToMax()
{
	CurHP = MaxHP;
	Shield = MaxShield;
	Stamina = MaxStamina;

	BroadcastHPChanged();
	BroadcastShieldChanged();
	BroadcastStaminaChanged();
}

void APlayerCharacter::AppendPersistentStatsToSave(UNSaveGame_Profile& SaveData) const
{
	SaveData.bHasSavedPlayerStats = true;
	SaveData.SavedCurrentHP = CurHP;
	SaveData.SavedMaxHP = MaxHP;
	SaveData.SavedShield = Shield;
	SaveData.SavedMaxShield = MaxShield;
	SaveData.SavedStamina = Stamina;
	SaveData.SavedMaxStamina = MaxStamina;
	SaveData.SavedDefense = Defense;
	SaveData.SavedCriticalChance = CriticalChance;
	SaveData.SavedLevel = Level;
	SaveData.SavedCurrentExp = CurrentExp;
	SaveData.SavedExpToNextLevel = ExpToNextLevel;

	const AGunActor* SourceGunActor = GunActor;
	if (!IsValid(SourceGunActor) && IsValid(GunActorComp))
	{
		SourceGunActor = Cast<AGunActor>(GunActorComp->GetChildActor());
	}

	if (IsValid(SourceGunActor))
	{
		SaveData.bHasSavedWeaponAmmo = true;
		SaveData.SavedRifleAmmo = SourceGunActor->GetSavedAmmoForWeapon(EWeaponType::Rifle);
		SaveData.SavedPistolAmmo = SourceGunActor->GetSavedAmmoForWeapon(EWeaponType::Pistol);
		SaveData.SavedShotgunAmmo = SourceGunActor->GetSavedAmmoForWeapon(EWeaponType::Shotgun);
		SaveData.SavedSniperAmmo = SourceGunActor->GetSavedAmmoForWeapon(EWeaponType::Sniper);
		SaveData.SavedRifleAmmoItemId = SourceGunActor->GetSavedLoadedAmmoForWeapon(EWeaponType::Rifle);
		SaveData.SavedPistolAmmoItemId = SourceGunActor->GetSavedLoadedAmmoForWeapon(EWeaponType::Pistol);
		SaveData.SavedShotgunAmmoItemId = SourceGunActor->GetSavedLoadedAmmoForWeapon(EWeaponType::Shotgun);
		SaveData.SavedSniperAmmoItemId = SourceGunActor->GetSavedLoadedAmmoForWeapon(EWeaponType::Sniper);
	}
}

void APlayerCharacter::ApplyPersistentStatsFromSave(const UNSaveGame_Profile& SaveData)
{
	if (!SaveData.bHasSavedPlayerStats)
	{
		return;
	}

	BaseMaxHP = FMath::Max(1.f, SaveData.SavedMaxHP - EquipmentBonusMaxHP);
	BaseMaxShield = FMath::Max(0.f, SaveData.SavedMaxShield - EquipmentBonusMaxShield);
	BaseMaxStamina = FMath::Max(0.f, SaveData.SavedMaxStamina - EquipmentBonusMaxStamina);
	BaseDefense = FMath::Max(0.f, SaveData.SavedDefense - EquipmentBonusDefense);
	CriticalChance = FMath::Clamp(SaveData.SavedCriticalChance, 0.f, 1.f);
	Level = FMath::Max(1, SaveData.SavedLevel);
	CurrentExp = FMath::Max(0, SaveData.SavedCurrentExp);
	ExpToNextLevel = FMath::Max(1, SaveData.SavedExpToNextLevel);

	RefreshDerivedStatsFromEquipment();

	// 게임 시작 시 체력/보호막은 저장된 현재값 대신 최종 계산된 최대치 기준으로 풀로 시작한다.
	CurHP = MaxHP;
	Shield = MaxShield;
	Stamina = FMath::Clamp(SaveData.SavedStamina, 0.f, MaxStamina);

	BroadcastHPChanged();
	BroadcastShieldChanged();
	BroadcastStaminaChanged();
	OnRep_Defense();
	OnRep_CriticalChance();
	OnRep_Level();
	OnRep_CurrentExp();
	OnRep_ExpToNextLevel();
}

void APlayerCharacter::ApplyPersistentWeaponAmmoFromSave(const UNSaveGame_Profile& SaveData)
{
	if (!SaveData.bHasSavedWeaponAmmo || !GunActorComp)
	{
		return;
	}

	AActor* Child = GunActorComp->GetChildActor();
	if (!Child)
	{
		GunActorComp->CreateChildActor();
		Child = GunActorComp->GetChildActor();
	}

	AGunActor* LoadedGunActor = Cast<AGunActor>(Child);
	if (!IsValid(LoadedGunActor))
	{
		return;
	}

	GunActor = LoadedGunActor;
	GunActor->OwnerCharacter = this;
	GunActor->SetOwner(this);

	GunActor->SaveAmmoForWeapon(EWeaponType::Rifle, SaveData.SavedRifleAmmo);
	GunActor->SaveAmmoForWeapon(EWeaponType::Pistol, SaveData.SavedPistolAmmo);
	GunActor->SaveAmmoForWeapon(EWeaponType::Shotgun, SaveData.SavedShotgunAmmo);
	GunActor->SaveAmmoForWeapon(EWeaponType::Sniper, SaveData.SavedSniperAmmo);
	GunActor->SaveLoadedAmmoForWeapon(EWeaponType::Rifle, SaveData.SavedRifleAmmoItemId);
	GunActor->SaveLoadedAmmoForWeapon(EWeaponType::Pistol, SaveData.SavedPistolAmmoItemId);
	GunActor->SaveLoadedAmmoForWeapon(EWeaponType::Shotgun, SaveData.SavedShotgunAmmoItemId);
	GunActor->SaveLoadedAmmoForWeapon(EWeaponType::Sniper, SaveData.SavedSniperAmmoItemId);
}

void APlayerCharacter::BroadcastHPChanged()
{
	OnHPChanged.Broadcast(CurHP, MaxHP);

	// ★ 상태창 전용
	OnCurHPStat.Broadcast(CurHP);
	OnMaxHPStat.Broadcast(MaxHP);
}

void APlayerCharacter::BroadcastStaminaChanged()
{
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);

	// ★ 상태창 전용
	OnStaminaStat.Broadcast(Stamina);
	OnMaxStaminaStat.Broadcast(MaxStamina);
	OnStaminaRegenPerSecStat.Broadcast(StaminaRegenPerSec);
}

void APlayerCharacter::BroadcastShieldChanged()
{
	OnShieldChanged.Broadcast(Shield, MaxShield);

	// ★ 상태창 전용
	OnShieldStat.Broadcast(Shield);
	OnMaxShieldStat.Broadcast(MaxShield);
	OnShieldRegenPerSecStat.Broadcast(ShieldRegenPerSec);
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MoveAxis = Value.Get<FVector2D>();

	// 최근 이동 입력 저장
	LastMoveInput = MoveAxis;

	if (Controller == nullptr)
	{
		return;
	}

	if (!bIsMovingInput)
	{
		bIsMovingInput = true;
		OnWalkChanged.Broadcast(true);
	}

	const FRotator ControlRot = Controller->GetControlRotation();
	const FRotator YawOnlyRot(0.f, ControlRot.Yaw, 0.f);

	const FVector ForwardDir = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::Y);

	if (!FMath::IsNearlyZero(MoveAxis.Y))
	{
		AddMovementInput(ForwardDir, MoveAxis.Y);
	}

	if (!FMath::IsNearlyZero(MoveAxis.X))
	{
		AddMovementInput(RightDir, MoveAxis.X);
	}
}

void APlayerCharacter::MoveEnd(const FInputActionValue& Value)
{
	if (bIsMovingInput)
	{
		bIsMovingInput = false;
		OnWalkChanged.Broadcast(false);
	}
}

void APlayerCharacter::StartAttack()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!bWeaponEquipped)
	{
		return;
	}

	if (IsEquip)
	{
		return;
	}

	if (bIsDead)
	{
		return;
	}

	if (bIsRolling)
	{
		return;
	}

	bIsFiringRecoil = true;

	if (IsValid(GunActor))
	{
		GunActor->FireStart();
	}
}

void APlayerCharacter::EndAttack()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!bWeaponEquipped)
	{
		return;
	}

	bIsFiringRecoil = false;

	if (IsValid(GunActor))
	{
		GunActor->FireEnd();
	}
}

void APlayerCharacter::StartSprint()
{
	bSprintInputHeld = true;

	// 조준 중에는 스프린트 불가
	if (bIsAiming)
	{
		return;
	}

	// 로컬에서 입력 눌렀을 때
	if (Stamina < MinStaminaToSprint)
	{
		return;
	}

	Server_SetSprinting(true);

	if (IsValid(GunActor) && IsLocallyControlled())
	{
		const float DisplaySpread = GunActor->CurrentSpreadDeg * GunActor->SprintSpreadMultiplier;
		OnSpreadChanged.Broadcast(DisplaySpread);
	}

	// 이동 중이면 Sprint 상태로 갱신
	if (bIsMovingInput)
		OnWalkChanged.Broadcast(true);
}

void APlayerCharacter::StopSprint()
{
	bSprintInputHeld = false;

	Server_SetSprinting(false);

	if (bIsAiming)
	{
		return;
	}

	if (IsValid(GunActor) && IsLocallyControlled())
	{
		const float DisplaySpread = GunActor->CurrentSpreadDeg * GunActor->IdleSpreadMultiplier;
		OnSpreadChanged.Broadcast(DisplaySpread);
	}

	// 이동 중이면 Walk 상태로 갱신
	if (bIsMovingInput)
		OnWalkChanged.Broadcast(true);
}

void APlayerCharacter::ApplySprintSpeed()
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		// 개발자 모드면 최우선 적용
		if (bDevGodMode)
		{
			Move->MaxWalkSpeed = DevGodModeWalkSpeed;
			return;
		}

		// 조준 중이면 가장 먼저 조준 속도 적용
		if (bIsAiming)
		{
			Move->MaxWalkSpeed = AimModeSpeed;
		}
		else
		{
			Move->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
		}
	}
}

void APlayerCharacter::ToggleWeapon()
{
	if (IsEquip || bIsThrowingGrenade)
	{
		return;
	}

	if (!HasAuthority())
	{
		Server_SetWeaponEquipped(!bWeaponEquipped);
	}
	else
	{
		Server_SetWeaponEquipped(!bWeaponEquipped);
	}
}

void APlayerCharacter::EquipWeapon()
{
	if (!GunActorComp)
	{
		return;
	}

	GunActorComp->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("weapon_r"));

	// ChildActor가 없으면 생성
	AActor* Child = GunActorComp->GetChildActor();
	if (!Child)
	{
		GunActorComp->CreateChildActor();
		Child = GunActorComp->GetChildActor();
	}

	// 다시 장착할 때 안 보이는 케이스 방지
	if (Child)
	{
		Child->SetActorHiddenInGame(false);
		Child->SetActorEnableCollision(true);
		Child->SetActorTickEnabled(true);
	}

	GunActor = Cast<AGunActor>(Child);
	if (GunActor)
	{
		GunActor->OwnerCharacter = this;
		GunActor->SetOwner(this);

		// 처음에만 초기화
		if (!GunActor->IsWeaponDataInitialized())
		{
			GunActor->EquipWeapon(CurrentWeaponType);
		}
		else
		{
			GunActor->EquipWeapon(CurrentWeaponType);
		}

		if (GunActor->GunMesh)
		{
			GunActor->GunMesh->SetVisibility(true, true);
		}
	}

	// 무기별 회전, 위치, 스케일 설정
	if (GunActor && GunActor->GunMesh && GunActor->WeaponDataAsset)
	{
		FVector AttachLocation;
		FRotator AttachRotation;
		FVector AttachScale;

		if (GunActor->WeaponDataAsset->GetWeaponAttachTransform(CurrentWeaponType, AttachLocation, AttachRotation, AttachScale))
		{
			GunActor->GunMesh->SetRelativeLocation(AttachLocation);
			GunActor->GunMesh->SetRelativeRotation(AttachRotation);
			GunActor->GunMesh->SetRelativeScale3D(AttachScale);
		}
	}

	//bWeaponEquipped = true;
}

void APlayerCharacter::UnequipWeapon()
{
	if (!GunActorComp)
	{
		return;
	}

	TSubclassOf<UAnimInstance> DefaultChrAnim;

	// ChildActor 가져오기
	if (GunActorComp)
	{
		if (AActor* Child = GunActorComp->GetChildActor())
		{
			Child->SetActorHiddenInGame(true);
			Child->SetActorEnableCollision(false);
			Child->SetActorTickEnabled(false);

			if (AGunActor* Gun = Cast<AGunActor>(Child))
			{
				if (Gun->GunMesh)
				{
					Gun->GunMesh->SetVisibility(false, true);
				}
			}
		}
	}

	bWeaponEquipped = false;
}

void APlayerCharacter::Reload()
{
	if (IsReload)
	{
		return;
	}

	if (IsEquip)
	{
		return;
	}

	if (bIsDead)
	{
		return;
	}

	if (bIsRolling)
	{
		return;
	}

	if (!bWeaponEquipped)
	{
		return;
	}

	ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	UNInventoryComponent* Inventory = nullptr;

	if (IsValid(PS))
	{
		Inventory = PS->Inventory;
	}

	if (!IsValid(Inventory))
	{
		//CUSTOM_LOG("No PlayerState or Inventory");
		return;
	}

	if (!IsValid(GunActor))
	{
		return;
	}

	// 현재 탄창 상태에 맞는 같은 등급 탄약이 없고, 새 탄창 후보도 없으면 장전 시작 불가
	if (!GunActor->HasCompatibleAmmoInInventory())
	{
		return;
	}

	if (GunActor->GetWeaponCurAmmo() != GunActor->GetWeaponMaxAmmo())
	{
		// 조준 중이면 장전 시작 전에 조준 해제
		if (bIsAiming)
		{
			StopAim();
		}

		Server_Reload();
	}
}

void APlayerCharacter::StartAim()
{

	// 로컬 플레이어만 입력 처리
	if (!IsLocallyControlled())
	{
		return;
	}

	// 죽었으면 조준 불가
	if (bIsDead)
	{
		return;
	}

	// 장착 안 했으면 조준 불가
	if (!bWeaponEquipped)
	{
		return;
	}

	// 장착 중 애니메이션 중이면 조준 막기
	if (IsEquip)
	{
		return;
	}

	// 장전중이면 조준 막기
	if (IsReload)
	{
		return;
	}

	// 구르기 중이면 조준 막기
	if (bIsRolling)
	{
		return;
	}

	// 이동 예측과 서버 권한 이동 속도를 맞추기 위해 로컬에서도 즉시 반영
	bIsAiming = true;
	bIsSprinting = false;
	ApplySprintSpeed();
	OnAimingChanged.Broadcast(true);

	// ADS 진입 시 Spread를 ADS 배율로 즉시 브로드캐스트
	if (IsValid(GunActor) && IsLocallyControlled())
	{
		const float DisplaySpread = GunActor->CurrentSpreadDeg * GunActor->AimSpreadMultiplier;
		OnSpreadChanged.Broadcast(DisplaySpread);
	}

	Server_SetAiming(true);

}

void APlayerCharacter::StopAim()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	bIsAiming = false;
	AimRecoilCompensation = FVector2D::ZeroVector;
	ApplySprintSpeed();
	OnAimingChanged.Broadcast(false);

	Server_SetAiming(false);

	if (bSprintInputHeld)
	{
		StartSprint();
	}
}

void APlayerCharacter::OnOffHelpUI()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	OnToggleHelpUIRequested.Broadcast();
}

void APlayerCharacter::Server_SetSprinting_Implementation(bool bNewSprinting)
{
	// 서버에서 최종 검증
	if (bNewSprinting)
	{
		if (Stamina < MinStaminaToSprint)
		{
			bIsSprinting = false;
		}
		else
		{
			bIsSprinting = true;
		}
	}
	else
	{
		bIsSprinting = false;
	}

	ApplySprintSpeed(); // 서버도 즉시 적용
}

float APlayerCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	const bool bIsHideoutLevel = GetWorld()
		&& GetWorld()->PersistentLevel
		&& GetWorld()->PersistentLevel->GetOutermost()
		&& GetWorld()->PersistentLevel->GetOutermost()->GetPathName() == TEXT("/Game/Level/L_HideOut1");

	const ANPlayerState* PlayerSt = GetPlayerState<ANPlayerState>();
	if (bIsHideoutLevel || (IsValid(PlayerSt) && PlayerSt->IsHideoutPhase()))
	{
		return 0.f;
	}

	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// 서버에서만 실제 수치 변경
	if (!HasAuthority())
	{
		return DamageAmount;
	}

	// 개발자 모드시 무적
	if (bDevGodMode)
	{
		return 0.f;
	}

	// 구르기 상태중 무적
	if (bIsRollInvincible)
	{
		return 0.f;
	}

	const float EffectiveDefense = FMath::Max(0.f, Defense);

	// 방어력을 먼저 적용한 뒤 실드/HP에 남은 데미지를 반영
	float RemainingDamage = FMath::Max(0.f, DamageAmount - EffectiveDefense);
	const float AppliedDamage = RemainingDamage;
	if (RemainingDamage <= 0.f)
	{
		// 방어력이 아무리 높아도 최소데미지 설정
		RemainingDamage = 1.f;
	}

	if (const AAmmoActor* HitAmmo = Cast<AAmmoActor>(DamageCauser))
	{
		// 로그에 발사자 이름도 같이 남기기 위해 공격자 액터를 추적
		const AActor* AttackerActor = EventInstigator ? EventInstigator->GetPawn() : nullptr;
		if (!IsValid(AttackerActor))
		{
			AttackerActor = HitAmmo->GetInstigator();
		}
		if (!IsValid(AttackerActor))
		{
			AttackerActor = HitAmmo->GetOwner();
		}

		// 공격자가 이미 이동했더라도 총알에 저장된 발사 순간 좌표를 사용
		const FVector ShotOrigin = HitAmmo->GetShotOrigin();
		const FString AttackerName = IsValid(AttackerActor) ? AttackerActor->GetName() : TEXT("Unknown");
		//CUSTOM_LOG("Bullet hit by %s from X=%.1f Y=%.1f Z=%.1f", *AttackerName, ShotOrigin.X, ShotOrigin.Y, ShotOrigin.Z);

		Client_ShowDirectionIndicator(ShotOrigin);
	}

	// 피격시 보호막 리젠 차단
	StopShieldRegen();

	// 보호막이 먼저 데미지를 흡수
	if (Shield > 0.f)
	{
		// 보호막이 흡수할 수 있는 양 = 남은 데미지와 보호막 중 작은 값
		const float Absorb = FMath::Min(Shield, RemainingDamage);

		Shield -= Absorb;
		Shield = FMath::Max(0.f, Shield);

		RemainingDamage -= Absorb;
		RemainingDamage = FMath::Max(0.f, RemainingDamage);

		//쉴드 브로드캐스트(조준희)
		OnRep_Shield();
	}

	// 남은 데미지는 HP에 적용
	if (RemainingDamage > 0.f)
	{
		CurHP -= RemainingDamage;
		CurHP = FMath::Clamp(CurHP, 0.f, MaxHP);

		//브로드캐스트(조준희)
		OnRep_CurHP();
		// 히트이펙트는 실제 데미지 수치로 피격 본인에게만 전달 (Client RPC)
		Client_PlayHitEffect(RemainingDamage);


		// 사망 처리
		if (CurHP <= 0.f)
		{
			CurHP = 0.f;
			bIsDead = true;

			if (HasAuthority())
			{
				if (ANPlayerState* NeonPlayerState = GetPlayerState<ANPlayerState>())
				{
					NeonPlayerState->DropRaidCarriedInventoryAndEquipmentOnDeath(GetActorLocation(), GetActorRotation());
				}
			}

			UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] Death detected: Actor=%s Authority=%d Local=%d"),
				*GetNameSafe(this),
				HasAuthority() ? 1 : 0,
				IsLocallyControlled() ? 1 : 0);
			OnRep_IsDead();

			// Death 애니메이션 재생
			PlayDeathMontage();

			// 서버에서 전원 사망 여부 검사
			CheckAllPlayersDeadAndReturnToHideout();
		}
	}

	// 보호막이 조금이라도 깎였다면 5초 후 회복 시작
	if (Shield < MaxShield && ShieldRegenDelay > 0.f && !bIsDead)
	{
		// 기존 딜레이 타이머가 있으면 리셋하고 다시 5초로
		GetWorldTimerManager().ClearTimer(ShieldRegenDelayTimerHandle);

		GetWorldTimerManager().SetTimer(ShieldRegenDelayTimerHandle, this, &APlayerCharacter::StartShieldRegen, ShieldRegenDelay, false);
	}

	//CUSTOM_LOG("HP : %f", CurHP);
	//CUSTOM_LOG("Shield : %f", Shield);

	return AppliedDamage;
}

void APlayerCharacter::OnRep_IsSprinting()
{
	ApplySprintSpeed(); // 클라도 복제 받으면 적용
}

void APlayerCharacter::Client_NotifyShieldRegenProgress_Implementation(float Progress)
{
	OnShieldRegenProgress.Broadcast(Progress);
}

void APlayerCharacter::UpdateShieldRegenProgress()
{
	if (!GetWorldTimerManager().IsTimerActive(ShieldRegenDelayTimerHandle))
	{
		GetWorldTimerManager().ClearTimer(ShieldRegenProgressTimerHandle);
		return;
	}

	const float Remaining = GetWorldTimerManager().GetTimerRemaining(ShieldRegenDelayTimerHandle);
	const float Progress = 1.f - (Remaining / ShieldRegenDelay);
	Client_NotifyShieldRegenProgress(FMath::Clamp(Progress, 0.f, 1.f));
}

bool APlayerCharacter::IsMovingEnoughToDrainSprintStamina() const
{
	const FVector HorizontalVelocity = FVector(GetVelocity().X, GetVelocity().Y, 0.f);
	return HorizontalVelocity.SizeSquared() > FMath::Square(10.f);
}

void APlayerCharacter::UpdateStamina(float DeltaTime)
{
	if (bIsDead)
	{
		return;
	}

	// 개발자 모드면 스테미너 무제한
	if (bDevGodMode)
	{
		Stamina = MaxStamina;

		if (HasAuthority())
		{
			OnRep_Stamina();
		}
		return;
	}

	const bool bShouldDrainSprintStamina = bIsSprinting && IsMovingEnoughToDrainSprintStamina();

	if (bShouldDrainSprintStamina || bIsRolling)
	{
		if (bShouldDrainSprintStamina)
		{
			Stamina -= StaminaDrainPerSec * DeltaTime;
		}

		if (Stamina <= 0.f)
		{
			Stamina = 0.f;

			// 스태미너 바닥나면 자동 스프린트 종료
			bIsSprinting = false;
			ApplySprintSpeed();

			// 회복 잠금 시작
			bStaminaRegenLocked = true;
			Client_NotifyStaminaRegenProgress(0.f);
			GetWorldTimerManager().ClearTimer(StaminaRegenLockTimerHandle);
			GetWorldTimerManager().ClearTimer(StaminaRegenProgressTimerHandle);
			GetWorldTimerManager().SetTimer(
				StaminaRegenProgressTimerHandle,
				this,
				&APlayerCharacter::UpdateStaminaRegenProgress,
				0.05f,
				true
			);

			GetWorldTimerManager().SetTimer(StaminaRegenLockTimerHandle, this, &APlayerCharacter::UnlockStaminaRegen, StaminaRegenLockTime, false);
		}
	}
	else
	{
		// 회복 잠금 중이면 회복하지 않음
		if (!bStaminaRegenLocked)
		{
			Stamina += StaminaRegenPerSec * DeltaTime;
			Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);
		}
	}

	//서버용 스테미나 브로드캐스트(조준희)
	if (HasAuthority())
	{
		OnRep_Stamina();
	}
}

void APlayerCharacter::Server_SetWeaponEquipped_Implementation(bool bNewEquipped)
{
	if (bIsDead || bIsThrowingGrenade)
	{
		return;
	}

	if (IsReload)
	{
		return;
	}

	// 해제 요청이면 타입도 None으로 정리
	if (!bNewEquipped)
	{
		CurrentWeaponType = EWeaponType::None;
	}

	bWeaponEquipped = bNewEquipped;

	// 서버도 바로 표현 업데이트
	OnRep_WeaponEquipped();

	// 장착할 때만 몽타주를 서버에서 멀티캐스트
	if (bWeaponEquipped)
	{
		Multicast_PlayEquipMontage(CurrentWeaponType);
	}
}

void APlayerCharacter::OnRep_WeaponEquipped()
{
	if (!bWeaponEquipped && bIsAiming)
	{
		bIsAiming = false;
		AimRecoilCompensation = FVector2D::ZeroVector;
		OnAimingChanged.Broadcast(false);
	}

	if (bWeaponEquipped)
	{
		if (CurrentWeaponType == EWeaponType::None)
		{
			return;
		}

		EquipWeapon();
	}
	else
	{
		UnequipWeapon();

		if (Controller)
		{
			FRotator R = GetActorRotation();
			R.Yaw = Controller->GetControlRotation().Yaw;
			SetActorRotation(R);
		}
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UPlayerAnimInstance* AnimInst = Cast<UPlayerAnimInstance>(MeshComp->GetAnimInstance()))
		{
			AnimInst->SetWeaponType(CurrentWeaponType);
		}
	}

	BroadcastCurrentAmmoToHUD();

	// 커서 변경(로컬만)
	if (IsLocallyControlled())
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			if (ANPlayerController* MyPC = Cast<ANPlayerController>(PC))
			{
				MyPC->UpdateWeaponCursor(bWeaponEquipped);
			}
		}
	}
}

void APlayerCharacter::OnRep_CurrentWeaponType()
{
	// 1) 애님에 무기 타입 반영
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UPlayerAnimInstance* AnimInst = Cast<UPlayerAnimInstance>(MeshComp->GetAnimInstance()))
		{
			AnimInst->SetWeaponType(CurrentWeaponType);
		}
	}

	// 2) 타입이 None이면 여기서 끝 (해제 상태)
	if (CurrentWeaponType == EWeaponType::None)
	{
		BroadcastCurrentAmmoToHUD();
		return;
	}

	// 3) 무기 타입이 왔다는 건 장착될 총 데이터가 확정된 것
	// 클라에서는 bWeaponEquipped OnRep보다 늦게 올 수 있으니 방어적으로 장착 상태를 맞춰줌
	bWeaponEquipped = true;

	// 4) GunActor에 무기 데이터 재적용
	if (IsValid(GunActorComp))
	{
		AActor* Child = GunActorComp->GetChildActor();
		if (!Child)
		{
			GunActorComp->CreateChildActor();
			Child = GunActorComp->GetChildActor();
		}

		AGunActor* LocalGun = Cast<AGunActor>(Child);
		if (IsValid(LocalGun))
		{
			GunActor = LocalGun;

			// 서버에서 이미 SetOwner 했어도, 클라쪽 인스턴스에 안정성 보강
			GunActor->OwnerCharacter = this;
			GunActor->SetOwner(this);

			// 무기 데이터 재적용
			GunActor->EquipWeapon(CurrentWeaponType);
		}
	}

	BroadcastCurrentAmmoToHUD();
}

void APlayerCharacter::SelectRifle()
{
	HandleWeaponSlotInput(0);
}

void APlayerCharacter::SelectPistol()
{
	HandleWeaponSlotInput(1);
}

void APlayerCharacter::SelectShotgun()
{
	HandleWeaponSlotInput(2);
}

void APlayerCharacter::SelectSniper()
{
	HandleWeaponSlotInput(3);
}

bool APlayerCharacter::CanProcessWeaponSlotInput() const
{
	return !bIsDead && !IsReload && !IsEquip && !bIsRolling && !bIsThrowingGrenade;
}

EWeaponType APlayerCharacter::GetWeaponTypeFromStableId(FName ItemId) const
{
	// 장비 슬롯에 들어있는 stable id를 실제 장착 무기 타입으로 변환한다.
	static const FName RifleId(TEXT("item_common_m4x"));
	static const FName PistolId(TEXT("item_common_model11"));
	static const FName ShotgunId(TEXT("item_common_rs12"));
	static const FName SniperId(TEXT("item_common_n700"));

	if (ItemId == RifleId)
	{
		return EWeaponType::Rifle;
	}

	if (ItemId == PistolId)
	{
		return EWeaponType::Pistol;
	}

	if (ItemId == ShotgunId)
	{
		return EWeaponType::Shotgun;
	}

	if (ItemId == SniperId)
	{
		return EWeaponType::Sniper;
	}

	return EWeaponType::None;
}

void APlayerCharacter::HandleWeaponSlotInput(int32 SlotIndex)
{
	if (!CanProcessWeaponSlotInput())
	{
		return;
	}

	const ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	if (!IsValid(PS))
	{
		return;
	}

	// 1,2번 입력은 고정 무기 타입이 아니라 "현재 해당 장비 슬롯에 들어있는 무기"를 따라간다.
	const EWeaponType SlotWeaponType = GetWeaponTypeFromStableId(PS->GetEquippedWeaponIdBySlot(SlotIndex));
	if (SlotWeaponType == EWeaponType::None)
	{
		return;
	}

	// 같은 슬롯 무기를 다시 누르면 장착 해제 토글처럼 동작시킨다.
	if (bWeaponEquipped && CurrentWeaponType == SlotWeaponType)
	{
		Server_SetWeaponEquipped(false);
		return;
	}

	Server_SelectWeapon(SlotWeaponType);
}

void APlayerCharacter::RefreshWeaponEquipStateFromEquipment()
{
	const ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	if (!IsValid(PS))
	{
		return;
	}

	const TArray<FName>& EquippedWeaponIds = PS->GetEquippedWeaponSlots();

	bool bCurrentWeaponStillAvailable = false;
	for (const FName EquippedWeaponId : EquippedWeaponIds)
	{
		// 현재 들고 있는 무기가 장비 슬롯 어디에라도 남아있는지 확인한다.
		if (GetWeaponTypeFromStableId(EquippedWeaponId) == CurrentWeaponType)
		{
			bCurrentWeaponStillAvailable = true;
			break;
		}
	}

	// 인벤토리/장비 조작으로 현재 무기가 슬롯에서 빠졌다면 캐릭터도 강제로 장착 해제한다.
	if (!bCurrentWeaponStillAvailable && (bWeaponEquipped || CurrentWeaponType != EWeaponType::None))
	{
		if (HasAuthority())
		{
			CurrentWeaponType = EWeaponType::None;
			bWeaponEquipped = false;
			OnRep_WeaponEquipped();
		}
		else
		{
			Server_SetWeaponEquipped(false);
		}
	}
}

void APlayerCharacter::Server_SelectWeapon_Implementation(EWeaponType NewType)
{
	if (bIsDead || IsReload || bIsThrowingGrenade)
	{
		return;
	}

	if (!IsValid(GunActorComp))
	{
		return;
	}

	AActor* Child = GunActorComp->GetChildActor();
	if (!Child)
	{
		GunActorComp->CreateChildActor();
		Child = GunActorComp->GetChildActor();
	}

	AGunActor* NewGun = Cast<AGunActor>(Child);
	if (!IsValid(NewGun))
	{
		return;
	}

	const ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	if (!IsValid(PS))
	{
		return;
	}

	// 서버에서도 실제로 장비 슬롯에 있는 무기만 장착 가능하게 한 번 더 검증한다.
	bool bHasRequestedWeaponEquipped = false;
	for (const FName EquippedWeaponId : PS->GetEquippedWeaponSlots())
	{
		if (GetWeaponTypeFromStableId(EquippedWeaponId) == NewType)
		{
			bHasRequestedWeaponEquipped = true;
			break;
		}
	}

	if (!bHasRequestedWeaponEquipped)
	{
		return;
	}

	GunActor = NewGun;
	GunActor->OwnerCharacter = this;
	GunActor->SetOwner(this);

	// 무기 타입 확정
	CurrentWeaponType = NewType;

	// 장착 상태도 확정
	bWeaponEquipped = true;

	// 데이터 에셋 적용(총알/발사속도/몽타주/메시 등)
	GunActor->EquipWeapon(NewType);

	OnRep_WeaponEquipped();

	// 장착 몽타주 전체에게 재생
	Multicast_PlayEquipMontage(NewType);
}

void APlayerCharacter::OnRep_AimYaw()
{
	if (IsLocallyControlled())
	{
		return;
	}

	ApplyAimYaw(ReplicatedAimYaw);
}

void APlayerCharacter::Server_SetAimYaw_Implementation(float NewYaw)
{
	if (bIsDead)
	{
		return;
	}

	// 무기 없으면 무시 (서버 권한 체크)
	if (!bWeaponEquipped)
	{
		return;
	}

	ReplicatedAimYaw = NewYaw;

	// 서버도 즉시 적용 (서버 월드에서 보이는 값 확정)
	ApplyAimYaw(ReplicatedAimYaw);
}

void APlayerCharacter::UpdateAimYaw_LocalAndSend()
{
	FVector AimWorldPoint;
	if (!GetAimWorldPoint(AimWorldPoint, true))
	{
		return;
	}

	const FVector MyLoc = GetActorLocation();
	const FVector Target = AimWorldPoint;

	// Z는 무시하고 평면 회전만
	FVector ToTarget = Target - MyLoc;
	ToTarget.Z = 0.f;

	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	const float NewYaw = ToTarget.Rotation().Yaw;

	// 로컬은 즉시 적용해서 딜레이 줄이기
	ApplyAimYaw(NewYaw);

	// 서버로 전달 (리슨서버 로컬도 RPC 써도 되고, HasAuthority 분기해도 됨)
	Server_SetAimYaw(NewYaw);
}

void APlayerCharacter::ApplyAimYaw(float NewYaw)
{
	if (bIsDead)
	{
		return;
	}

	// 무기 들고 있을 때만 회전
	if (!bWeaponEquipped)
	{
		return;
	}

	FRotator Cur = GetActorRotation();
	Cur.Yaw = NewYaw;
	SetActorRotation(Cur);
}

void APlayerCharacter::OnRep_bIsAiming()
{
	ApplySprintSpeed();

	if (!bIsAiming)
	{
		AimRecoilCompensation = FVector2D::ZeroVector;
	}

	OnAimingChanged.Broadcast(bIsAiming);
}

void APlayerCharacter::Server_CompleteReload_Implementation()
{
	// 이미 죽었거나 총이 없으면 무시
	if (bIsDead)
	{
		return;
	}

	// GunActor 유효성 체크
	if (!IsValid(GunActor))
	{
		return;
	}

	GunActor->WeaponReloadProcess();

	IsReload = false;
}

void APlayerCharacter::Server_Reload_Implementation()
{
	// 조준 상태 강제 해제
	if (bIsAiming)
	{
		bIsAiming = false;
	}

	// 플레이어 상태값 재장전으로 변경
	IsReload = true;

	// 총기 재장전 시작
	GunActor->StartReload();
}

//2026-03-12 캐릭터 상호작용
void APlayerCharacter::InputInteract()
{
	if (!CurrentInteractActor)
		return;

	// 잠긴 액터면 홀드 시작 (키 없어도 락 위젯 표시용으로 진입)
	if (ANInteractableBase* Base = Cast<ANInteractableBase>(CurrentInteractActor))
	{
		if (Base->IsLocked())
		{
			// 락 위젯 표시
			OnInteractLocked.Broadcast();
			// 홀드 시작 (Triggered에서 처리)
			bIsHoldingInteract = true;
			HoldInteractProgress = 0.f;
			return;
		}
	}

	// 잠기지 않은 일반 액터 — 기존 탭 로직
	Server_Interact(CurrentInteractActor);
}

void APlayerCharacter::InputInteractHold()
{
	if (!bIsHoldingInteract || !CurrentInteractActor)
		return;

	ANInteractableBase* Base = Cast<ANInteractableBase>(CurrentInteractActor);
	if (!Base || !Base->IsLocked())
	{
		bIsHoldingInteract = false;
		return;
	}

	// 키 있는지 확인
	ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	if (!PS || !PS->Inventory)
		return;

	FName RequiredKey = Base->GetRequiredKeyID();
	if (!PS->Inventory->HasItemAtLeast(RequiredKey, 1))
	{
		// 키 없으면 락 위젯 빨간 상태 유지 (매 프레임 브로드캐스트)
		OnInteractLocked.Broadcast();
		return;
	}

	// 진행도 증가 (GetWorld()->GetDeltaSeconds() 사용)
	HoldInteractProgress += GetWorld()->GetDeltaSeconds() / HoldInteractDuration;
	HoldInteractProgress = FMath::Clamp(HoldInteractProgress, 0.f, 1.f);

	// 프로그레스 브로드캐스트 (주황)
	OnInteractUnlocking.Broadcast(HoldInteractProgress);

	// 완료
	if (HoldInteractProgress >= 1.f)
	{
		bIsHoldingInteract = false;
		HoldInteractProgress = 0.f;

		// 해제 완료 브로드캐스트 (초록)
		OnInteractUnlocked.Broadcast();

		// 서버에 실제 상호작용 전달
		Server_Interact(CurrentInteractActor);
	}
}

void APlayerCharacter::InputInteractReleased()
{
	if (bIsHoldingInteract)
	{
		bIsHoldingInteract = false;
		HoldInteractProgress = 0.f;
		// 홀드 중단 시 빨간 상태로 복귀
		OnInteractLocked.Broadcast();
	}
}

void APlayerCharacter::Server_Interact_Implementation(AActor* TargetActor)
{
	if (!TargetActor)
		return;

	if (INInteractable* Interactable = Cast<INInteractable>(TargetActor))
	{
		Interactable->Interact(this);
	}
}

bool APlayerCharacter::GetMouseWorldPoint(FVector& OutWorldPoint) const
{
	return GetAimWorldPoint(OutWorldPoint, false);
}

bool APlayerCharacter::GetAimWorldPoint(FVector& OutWorldPoint, bool bApplyRecoilCompensation) const
{
	FVector2D ScreenPosition;
	if (!GetMouseScreenPosition(ScreenPosition))
	{
		return false;
	}

	if (bApplyRecoilCompensation)
	{
		ScreenPosition -= AimRecoilCompensation;
	}

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		int32 ViewSizeX = 0;
		int32 ViewSizeY = 0;
		PC->GetViewportSize(ViewSizeX, ViewSizeY);
		if (ViewSizeX > 0 && ViewSizeY > 0)
		{
			ScreenPosition.X = FMath::Clamp(ScreenPosition.X, 0.f, static_cast<float>(ViewSizeX));
			ScreenPosition.Y = FMath::Clamp(ScreenPosition.Y, 0.f, static_cast<float>(ViewSizeY));
		}
	}

	return GetWorldPointFromScreenPosition(ScreenPosition, OutWorldPoint);
}

bool APlayerCharacter::GetMouseScreenPosition(FVector2D& OutScreenPosition) const
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return false;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	OutScreenPosition = FVector2D(MouseX, MouseY);
	return true;
}

bool APlayerCharacter::GetWorldPointFromScreenPosition(const FVector2D& ScreenPosition, FVector& OutWorldPoint) const
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	UWorld* World = GetWorld();
	if (!PC || !World)
	{
		return false;
	}

	FVector RayOrigin;
	FVector RayDirection;
	if (!PC->DeprojectScreenPositionToWorld(ScreenPosition.X, ScreenPosition.Y, RayOrigin, RayDirection))
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PlayerAimScreenTrace), false, this);
	QueryParams.AddIgnoredActor(this);
	if (IsValid(GunActor))
	{
		QueryParams.AddIgnoredActor(GunActor);
	}

	FHitResult Hit;
	const FVector TraceEnd = RayOrigin + (RayDirection * 50000.f);
	const bool bHit = World->LineTraceSingleByChannel(Hit, RayOrigin, TraceEnd, ECC_GameTraceChannel2, QueryParams);

	if (!bHit)
	{
		return false;
	}

	OutWorldPoint = Hit.Location;
	return true;
}

void APlayerCharacter::ApplyShotRecoil()
{
	if (!IsLocallyControlled() || !bWeaponEquipped) return;

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	float MouseX, MouseY;
	if (!PC->GetMousePosition(MouseX, MouseY)) return;

	int32 ViewW, ViewH;
	PC->GetViewportSize(ViewW, ViewH);

	if (!bRecoilActive)
	{
		RecoilOrigin = FVector2D(MouseX, MouseY);
		RecoilTargetPos = FVector2D(MouseX, MouseY);
		PrevMousePos = FVector2D::ZeroVector;
		bRecoilActive = true;
	}

	const FVector2D ScreenCenter(ViewW * 0.5f, ViewH * 0.5f);
	const FVector2D CursorPos(MouseX, MouseY);

	FVector2D FromCenter = CursorPos - ScreenCenter;
	const float DistToCenter = FromCenter.Size();

	FVector2D RecoilDir;
	if (DistToCenter < 50.f)
	{
		RecoilDir = FVector2D(0.f, -1.f); // 중심 근처면 위로
	}
	else
	{
		RecoilDir = FromCenter.GetSafeNormal(); // 중심에서 커서 방향 그대로
	}

	const FVector2D RecoilDelta = RecoilDir * RecoilPitchPixelsPerShot;

	RecoilTargetPos.X = FMath::Clamp(RecoilTargetPos.X + RecoilDelta.X,
		RecoilScreenEdgePadding, (float)ViewW - RecoilScreenEdgePadding);
	RecoilTargetPos.Y = FMath::Clamp(RecoilTargetPos.Y + RecoilDelta.Y,
		RecoilScreenEdgePadding, (float)ViewH - RecoilScreenEdgePadding);
}

void APlayerCharacter::UpdateAimRecoil(float DeltaTime)
{
	if (!bRecoilActive || !IsLocallyControlled()) return;

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	float MouseX, MouseY;
	if (!PC->GetMousePosition(MouseX, MouseY)) return;

	const FVector2D CurrentPos(MouseX, MouseY);

	// 플레이어가 마우스를 움직이면 원점 복귀 취소
	if (!PrevMousePos.IsZero() && !CurrentPos.Equals(PrevMousePos, 1.f))
	{
		bRecoilActive = false;
		RecoilTargetPos = FVector2D::ZeroVector;
		PrevMousePos = FVector2D::ZeroVector;
		return;
	}

	PrevMousePos = CurrentPos;

	if (bIsFiringRecoil)
	{
		// 발사 중 → 목표로 보간
		const FVector2D ToTarget = RecoilTargetPos - CurrentPos;
		if (ToTarget.SizeSquared() < 0.5f) return;

		const float MoveDist = RecoilInterpSpeed * DeltaTime;
		const FVector2D NewPos = CurrentPos + ToTarget.GetSafeNormal()
			* FMath::Min(MoveDist, ToTarget.Size());

		PC->SetMouseLocation(FMath::RoundToInt(NewPos.X), FMath::RoundToInt(NewPos.Y));
		PrevMousePos = NewPos;
	}
	else
	{
		// 손 뗀 후 → 원점으로 복귀
		const FVector2D ToOrigin = RecoilOrigin - CurrentPos;
		if (ToOrigin.SizeSquared() < 0.5f)
		{
			bRecoilActive = false;
			RecoilTargetPos = FVector2D::ZeroVector;
			PrevMousePos = FVector2D::ZeroVector;
			return;
		}

		const float MoveDist = RecoilInterpSpeed * DeltaTime;
		const FVector2D NewPos = CurrentPos + ToOrigin.GetSafeNormal()
			* FMath::Min(MoveDist, ToOrigin.Size());

		PC->SetMouseLocation(FMath::RoundToInt(NewPos.X), FMath::RoundToInt(NewPos.Y));
		PrevMousePos = NewPos;
	}
}

void APlayerCharacter::UpdateAimCameraOffset()
{
	// 로컬 플레이어 카메라만 움직여야 함
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!IsValid(SpringArm))
	{
		return;
	}

	// 조준 중이 아니면 원위치
	if (!bIsAiming)
	{
		TargetCameraOffset = FVector::ZeroVector;
		return;
	}

	FVector MouseWorldPoint;
	if (!GetAimWorldPoint(MouseWorldPoint, true))
	{
		TargetCameraOffset = FVector::ZeroVector;
		return;
	}

	const FVector MyLoc = GetActorLocation();

	// 캐릭터 -> 커서 방향
	FVector ToMouse = MouseWorldPoint - MyLoc;
	ToMouse.Z = 0.f;

	const float Dist2D = ToMouse.Size2D();

	// 너무 가까우면 카메라 이동 안 함
	const float MinOffsetDeadZone = 50.f;
	if (Dist2D < MinOffsetDeadZone)
	{
		TargetCameraOffset = FVector::ZeroVector;
		return;
	}

	const FVector Dir2D = ToMouse.GetSafeNormal();

	// 가까우면 적게, 멀면 많이, 최대는 AimCameraOffsetDistance
	const float CameraOffsetDist = FMath::Clamp(Dist2D - MinOffsetDeadZone, 0.f, AimCameraOffsetDistance);

	TargetCameraOffset = Dir2D * CameraOffsetDist;
}

void APlayerCharacter::OnRep_IsDead()
{
	if (!bIsDead)
	{
		return;
	}

	// 무기 발사 트리거 끊기(로컬/서버/클라 모두)
	if (IsValid(GunActor))
	{
		GunActor->FireEnd();
	}

	AimRecoilCompensation = FVector2D::ZeroVector;

	// 로컬 입력 차단(클라 본인 캐릭이면)
	if (IsLocallyControlled())
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			DisableInput(PC);
		}

		// 죽은 플레이어 본인만 5초 뒤 생존 플레이어 관전으로 넘긴다.
		if (ANPlayerController* NPC = Cast<ANPlayerController>(GetController()))
		{
			NPC->BeginDeathSpectating();
		}
	}

	// 충돌 꺼주기
	DisableDeathCollision();

	// Death 애니메이션 재생
	PlayDeathMontage();

	bIsAiming = false;
}

void APlayerCharacter::PlayDeathMontage()
{
	if (bDeathMontagePlayed)
	{
		return;
	}

	bDeathMontagePlayed = true;

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!IsValid(MeshComp))
	{
		DisableDeathCollision();
		return;
	}

	UAnimInstance* AnimInst = MeshComp->GetAnimInstance();
	if (!IsValid(AnimInst))
	{
		DisableDeathCollision();
		return;
	}

	if (!IsValid(DeathMontage))
	{
		DisableDeathCollision();
		return;
	}

	// 이동은 먼저 막아준다
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}

	if (IsValid(DeathSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), 1.f, 1.f, 0.f, DeathSoundAttenuation);
	}

	// 총 발사 중지
	if (IsValid(GunActor))
	{
		GunActor->FireEnd();
	}

	AnimInst->Montage_Play(DeathMontage);
}

void APlayerCharacter::DisableDeathCollision()
{
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	if (IsValid(RifleFireMesh))
	{
		RifleFireMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RifleFireMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	//if (IsValid(GunActorComp))
	//{
	//	GunActorComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	//}

	if (IsValid(GunActor))
	{
		GunActor->SetActorEnableCollision(false);

		if (IsValid(GunActor->GunMesh))
		{
			GunActor->GunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			GunActor->GunMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		}
	}
}

void APlayerCharacter::PlayEquipMontageLocal(EWeaponType InWeaponType)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!IsValid(MeshComp))
	{
		return;
	}

	UAnimInstance* AnimInst = MeshComp->GetAnimInstance();
	if (!IsValid(AnimInst))
	{
		return;
	}

	UAnimMontage* MontageToPlay = nullptr;

	if (InWeaponType == EWeaponType::Rifle)
	{
		MontageToPlay = RifleEquipMontage;
	}
	else if (InWeaponType == EWeaponType::Pistol)
	{
		MontageToPlay = PistolEquipMontage;
	}
	else if (InWeaponType == EWeaponType::Shotgun)
	{
		MontageToPlay = RifleEquipMontage;
	}
	else if (InWeaponType == EWeaponType::Sniper)
	{
		MontageToPlay = RifleEquipMontage;
	}

	if (!IsValid(MontageToPlay))
	{
		return;
	}

	// 이미 재생 중이면 중복 재생 방지
	if (AnimInst->Montage_IsPlaying(MontageToPlay))
	{
		return;
	}

	// 장착 중 상태 ON
	IsEquip = true;

	// AnimNotify가 안 떠도, 몽타주가 끝나면 반드시 IsEquip을 풀어줌
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &APlayerCharacter::OnEquipMontageEnded);
	AnimInst->Montage_SetEndDelegate(EndDelegate, MontageToPlay);

	AnimInst->Montage_Play(MontageToPlay);
}

void APlayerCharacter::Server_SetAiming_Implementation(bool bNewAiming)
{
	// 죽었으면 강제로 해제
	if (bIsDead)
	{
		bIsAiming = false;
		AimRecoilCompensation = FVector2D::ZeroVector;
		ApplySprintSpeed();
		return;
	}

	// 총을 안 들고 있으면 강제로 해제
	if (!bWeaponEquipped)
	{
		bIsAiming = false;
		AimRecoilCompensation = FVector2D::ZeroVector;
		ApplySprintSpeed();
		return;
	}

	bIsAiming = bNewAiming;

	// 조준 시작하면 스프린트 강제 해제
	if (bIsAiming)
	{
		bIsSprinting = false;
	}

	if (!bIsAiming)
	{
		AimRecoilCompensation = FVector2D::ZeroVector;
	}

	// 조준 상태에 맞게 이동속도 즉시 반영
	ApplySprintSpeed();

	OnAimingChanged.Broadcast(bIsAiming);
	UE_LOG(LogTemp, Warning, TEXT("[Server_SetAiming] bNewAiming=%d, bIsDead=%d, bWeaponEquipped=%d"), bNewAiming, bIsDead, bWeaponEquipped);
}

void APlayerCharacter::OnEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	IsEquip = false;

	if (!HasAuthority())
	{
		Server_SetEquipState(false);
	}
}

void APlayerCharacter::Server_SetEquipState_Implementation(bool bNewIsEquip)
{
	IsEquip = bNewIsEquip;
}

void APlayerCharacter::Multicast_PlayEquipMontage_Implementation(EWeaponType InWeaponType)
{
	PlayEquipMontageLocal(InWeaponType);
	ScheduleEquipSoundLocal();
}

void APlayerCharacter::ScheduleEquipSoundLocal()
{
	if (!IsLocallyControlled() || !IsValid(EquipSound))
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(EquipSoundTimerHandle);
	GetWorldTimerManager().SetTimer(
		EquipSoundTimerHandle,
		this,
		&APlayerCharacter::PlayEquipSoundLocal,
		FMath::Max(0.f, EquipSoundDelay),
		false
	);
}

void APlayerCharacter::PlayEquipSoundLocal()
{
	if (!IsLocallyControlled() || bIsDead || !bWeaponEquipped || CurrentWeaponType == EWeaponType::None || !IsValid(EquipSound))
	{
		return;
	}

	UGameplayStatics::PlaySound2D(this, EquipSound);
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PlayerController = Cast<APlayerController>(Controller);

	if (IsValid(PlayerController))
	{
		UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());
		if (IsValid(InputSubsystem) && CharacterMappingContext)
		{
			InputSubsystem->AddMappingContext(CharacterMappingContext, 0);
		}
	}

	// UI 초기화
	if (IsLocallyControlled())
	{
		BroadcastHPChanged();
		BroadcastStaminaChanged();
		BroadcastShieldChanged();
	}

	if (HasAuthority())
	{
		if (const ANPlayerState* PS = GetPlayerState<ANPlayerState>())
		{
			// 저장된 장비 상태가 있어도 BeginPlay 시점에 바로 최종 스탯을 맞춘다.
			ApplyEquipmentStatSummary(PS->GetEquipmentSummary());
			// 저장 데이터는 장착 상태만 복원하므로 시작 시 현재 체력/실드/스태미나는 최대로 맞춘다.
			RestoreVitalsToMax();
		}
	}

	TryBindInventoryAmmoDelegate();
}

void APlayerCharacter::ForceEndRoll()
{
	bIsRolling = false;
	bIsRollInvincible = false;
}

float APlayerCharacter::GetCriticalChance() const
{
	// 혹시 값이 잘못 들어가도 0~1 범위로 제한
	return FMath::Clamp(CriticalChance, 0.0f, 1.0f);
}

float APlayerCharacter::GetCriticalDamageMultiplier() const
{
	// 최소 1배 이상 보장
	return FMath::Max(CriticalDamageMultiplier, 1.0f);
}

void APlayerCharacter::AddCriticalChance(float AddValue)
{
	CriticalChance = FMath::Clamp(CriticalChance + AddValue, 0.0f, 1.0f);
}

void APlayerCharacter::SetCriticalChance(float NewValue)
{
	CriticalChance = FMath::Clamp(NewValue, 0.0f, 1.0f);
}

void APlayerCharacter::Server_AddExp_Implementation(int32 ExpAmount)
{
	if (ExpAmount <= 0)
	{
		return;
	}

	CurrentExp += ExpAmount;

	// 한 번에 여러 레벨업이 가능하도록 while 사용
	while (CurrentExp >= ExpToNextLevel)
	{
		CurrentExp -= ExpToNextLevel;
		HandleLevelUp();
	}

	UE_LOG(LogTemp, Warning, TEXT("[XP] %s gained %d exp. CurrentExp=%d"),
		*GetNameSafe(this),
		ExpAmount,
		CurrentExp);

	OnXPStat.Broadcast(static_cast<float>(CurrentExp));
}

void APlayerCharacter::HandleLevelUp()
{
	Level++;

	ApplyLevelUpStatBonus();
	UpdateNextLevelExp();

	OnLevelStat.Broadcast(static_cast<float>(Level));
	Client_NotifyLevelUp(Level);

	//CUSTOM_LOG("Level Up! Current Level : %d", Level);
}

void APlayerCharacter::Client_NotifyLevelUp_Implementation(int32 NewLevel)
{
	OnLevelUp.Broadcast(NewLevel);
}

void APlayerCharacter::ApplyLevelUpStatBonus()
{
	// 레벨업 보너스는 장비 효과와 별개인 기본 스탯에 더한다.
	BaseMaxHP += LevelUpMaxHPBonus;
	BaseMaxHP = FMath::Max(1.f, BaseMaxHP);

	BaseMaxStamina += LevelUpMaxStaminaBonus;
	BaseMaxStamina = FMath::Max(0.f, BaseMaxStamina);

	//BaseMaxShield += LevelUpMaxShieldBonus;
	//BaseMaxShield = FMath::Max(0.f, BaseMaxShield);

	// 크리티컬 확률 증가
	AddCriticalChance(LevelUpCriticalChanceBonus);
	OnCritRateStat.Broadcast(GetCriticalChance());

	RefreshDerivedStatsFromEquipment();
}

void APlayerCharacter::RefreshDerivedStatsFromEquipment()
{
	const float PreviousMaxShield = MaxShield;
	const bool bWasShieldFullBeforeRefresh = Shield >= PreviousMaxShield;

	// 최종 스탯은 항상 기본값 + 장비 보너스로 재계산한다.
	MaxHP = FMath::Max(1.f, BaseMaxHP + EquipmentBonusMaxHP);
	MaxShield = FMath::Max(0.f, BaseMaxShield + EquipmentBonusMaxShield);
	MaxStamina = FMath::Max(0.f, BaseMaxStamina + EquipmentBonusMaxStamina);
	Defense = FMath::Max(0.f, BaseDefense + EquipmentBonusDefense);

	// 장착/해제로 현재 수치가 회복되면 안 되므로 최대치 초과분만 잘라낸다.
	CurHP = FMath::Clamp(CurHP, 0.f, MaxHP);
	Shield = FMath::Clamp(Shield, 0.f, MaxShield);
	Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);

	BroadcastHPChanged();
	BroadcastStaminaChanged();
	BroadcastShieldChanged();
	OnRep_Defense();

	if (HasAuthority()
		&& !bIsDead
		&& MaxShield > PreviousMaxShield
		&& bWasShieldFullBeforeRefresh
		&& Shield < MaxShield)
	{
		GetWorldTimerManager().ClearTimer(ShieldRegenDelayTimerHandle);
		GetWorldTimerManager().ClearTimer(ShieldRegenProgressTimerHandle);
		StartShieldRegen();
	}
}

void APlayerCharacter::UpdateNextLevelExp()
{
	// 다음 레벨 경험치를 20%씩 증가
	ExpToNextLevel = FMath::RoundToInt(static_cast<float>(ExpToNextLevel) * 1.2f);

	if (ExpToNextLevel < 1)
	{
		ExpToNextLevel = 1;
	}

	OnMaxXPStat.Broadcast(static_cast<float>(ExpToNextLevel));
}

bool APlayerCharacter::AreAllPlayersDead() const
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	for (TActorIterator<APlayerCharacter> It(World); It; ++It)
	{
		APlayerCharacter* PlayerChr = *It;
		if (!IsValid(PlayerChr))
		{
			continue;
		}

		// 아직 살아있는 플레이어가 한 명이라도 있으면 false
		if (!PlayerChr->bIsDead)
		{
			return false;
		}
	}

	// 월드에 플레이어 캐릭터가 있고, 전부 죽은 상태
	return true;
}

void APlayerCharacter::CheckAllPlayersDeadAndReturnToHideout()
{
	if (!HasAuthority())
	{
		UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] CheckAllPlayersDead skipped: no authority. Actor=%s"), *GetNameSafe(this));
		return;
	}

	UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] CheckAllPlayersDead start. Actor=%s"), *GetNameSafe(this));

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	for (TActorIterator<APlayerCharacter> It(World); It; ++It)
	{
		APlayerCharacter* PlayerChr = *It;
		if (!IsValid(PlayerChr))
		{
			continue;
		}

		UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] PlayerStateCheck: %s Dead=%d"),
			*GetNameSafe(PlayerChr),
			PlayerChr->bIsDead ? 1 : 0);
	}

	if (!AreAllPlayersDead())
	{
		UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] CheckAllPlayersDead result: false"));
		return;
	}

	UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] CheckAllPlayersDead result: true"));

	UE_LOG(PlayerCharacter, Warning, TEXT("All players are dead. Return to Hideout after delay."));

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		ANPlayerController_Raid* RaidPC = Cast<ANPlayerController_Raid>(It->Get());
		if (!RaidPC)
		{
			continue;
		}

		UE_LOG(PlayerCharacter, Warning, TEXT("[RaidResult] All players dead -> notifying %s"), *GetNameSafe(RaidPC));
		RaidPC->Client_ShowRaidResult(false);
	}
}

void APlayerCharacter::StartGrenadeThrow()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (bIsDead || bIsRolling || IsReload || IsEquip || bIsThrowingGrenade)
	{
		return;
	}

	if (!HasAuthority())
	{
		Server_StartGrenadeThrow();
		return;
	}

	const ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	const UNInventoryComponent* Inventory = IsValid(PS) ? PS->Inventory : nullptr;
	int32 GrenadeSlotIndex = INDEX_NONE;
	FName GrenadeItemDefId = NAME_None;
	float GrenadeDamageMultiplier = 1.f;
	int32 TotalGrenadeQuantity = 0;

	// 입력 시점에도 실제 인벤토리를 기준으로 던질 수 있는지 먼저 판정한다.
	const bool bHasGrenade = FindGrenadeSelection(Inventory, GrenadeSlotIndex, GrenadeItemDefId, GrenadeDamageMultiplier, TotalGrenadeQuantity);
	GrenadeCount = TotalGrenadeQuantity;

	if (!bHasGrenade)
	{
		return;
	}

	OnAmmoChanged.Broadcast(GrenadeCount, GrenadeCount, EWeaponType::Grenade);
	Server_StartGrenadeThrow();
}

void APlayerCharacter::Server_StartGrenadeThrow_Implementation()
{
	if (bIsDead || bIsRolling || IsReload || IsEquip || bIsThrowingGrenade)
	{
		return;
	}

	ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	UNInventoryComponent* Inventory = IsValid(PS) ? PS->Inventory : nullptr;
	int32 GrenadeSlotIndex = INDEX_NONE;
	FName GrenadeItemDefId = NAME_None;
	float GrenadeDamageMultiplier = 1.f;
	int32 TotalGrenadeQuantity = 0;

	// 서버에서도 같은 기준으로 다시 검사해 클라 예측과 실제 권한 상태를 맞춘다.
	const bool bHasGrenade = FindGrenadeSelection(Inventory, GrenadeSlotIndex, GrenadeItemDefId, GrenadeDamageMultiplier, TotalGrenadeQuantity);
	GrenadeCount = TotalGrenadeQuantity;

	if (!bHasGrenade)
	{
		return;
	}

	// 서버에서 직접 무기 해제
	if (bWeaponEquipped)
	{
		Server_SetWeaponEquipped(false);
	}

	Client_NotifyAmmoChanged(GrenadeCount, GrenadeCount, EWeaponType::Grenade);

	bIsThrowingGrenade = true;
	Multicast_PlayGrenadeThrowMontage();
}

void APlayerCharacter::Multicast_PlayGrenadeThrowMontage_Implementation()
{
	bIsThrowingGrenade = true;

	if (!GrenadeThrowMontage)
	{
		ClearGrenadeThrowSafetyTimer();
		bIsThrowingGrenade = false;
		return;
	}

	const float PlayedDuration = PlayAnimMontage(GrenadeThrowMontage);
	const float SafetyDuration = PlayedDuration > 0.f
		? FMath::Max(GrenadeThrowSafetyTimeout, PlayedDuration + 0.25f)
		: GrenadeThrowSafetyTimeout;

	StartGrenadeThrowSafetyTimer(SafetyDuration);
}

void APlayerCharacter::SpawnGrenadeFromSocket()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	Server_SpawnGrenadeFromSocket();
}

void APlayerCharacter::Server_SpawnGrenadeFromSocket_Implementation()
{
	if (!GrenadeClass)
	{
		return;
	}

	ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	UNInventoryComponent* Inventory = IsValid(PS) ? PS->Inventory : nullptr;
	int32 GrenadeSlotIndex = INDEX_NONE;
	FName GrenadeItemDefId = NAME_None;
	float GrenadeDamageMultiplier = 1.f;
	int32 TotalGrenadeQuantity = 0;

	// 애님 노티파이로 실제 생성되기 직전에도 다시 확인해서
	// 중간에 인벤토리가 바뀐 경우 잘못 소모/생성되지 않게 막는다.
	const bool bHasGrenade = FindGrenadeSelection(Inventory, GrenadeSlotIndex, GrenadeItemDefId, GrenadeDamageMultiplier, TotalGrenadeQuantity);
	GrenadeCount = TotalGrenadeQuantity;

	if (!bHasGrenade)
	{
		return;
	}

	if (!GetMesh())
	{
		return;
	}

	if (!GetMesh()->DoesSocketExist(GrenadeSocketName))
	{
		UE_LOG(PlayerCharacter, Warning, TEXT("Grenade socket does not exist: %s"), *GrenadeSocketName.ToString());
		return;
	}

	const FVector SpawnLocation = GetMesh()->GetSocketLocation(GrenadeSocketName);
	const FRotator SpawnRotation = GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AGrenadeActor* Grenade = GetWorld()->SpawnActor<AGrenadeActor>(
		GrenadeClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (!Grenade)
	{
		return;
	}

	// 캐릭터 전방 기준 + 위쪽 힘 추가
	FVector ThrowVelocity = GetActorForwardVector() * GrenadeThrowStrength;
	ThrowVelocity.Z += GrenadeThrowUpwardStrength;

	// 생성된 수류탄에 던진 주체와 rarity 기반 최종 데미지를 반영한다.
	Grenade->SetOwner(this);
	Grenade->SetOwnerPawn(this);
	Grenade->SetExplosionDamage(70.f * GrenadeDamageMultiplier);
	Grenade->ThrowInDirection(ThrowVelocity);

	// 실제 사용이 확정된 시점에만 인벤토리에서 1개 차감한다.
	if (IsValid(PS))
	{
		PS->Server_RemoveItemBySlotToInven(GrenadeSlotIndex, 1);
	}

	// 기존 UI/복제 흐름과의 호환을 위해 캐시 카운트도 함께 갱신한다.
	GrenadeCount = FMath::Max(0, TotalGrenadeQuantity - 1);
	Client_NotifyAmmoChanged(GrenadeCount, GrenadeCount, EWeaponType::Grenade);
}

bool APlayerCharacter::FindGrenadeSelection(const UNInventoryComponent* Inventory, int32& OutSlotIndex, FName& OutItemDefId, float& OutDamageMultiplier, int32& OutTotalQuantity) const
{
	OutSlotIndex = INDEX_NONE;
	OutItemDefId = NAME_None;
	OutDamageMultiplier = 1.f;
	OutTotalQuantity = 0;

	if (!Inventory)
	{
		return false;
	}

	// 총알과 동일하게 앞 슬롯 우선 규칙을 유지해서
	// 인벤토리에 먼저 들어있는 수류탄부터 사용되도록 한다.
	for (const FItemSlot& Slot : Inventory->Slots)
	{
		if (Slot.IsEmpty())
		{
			continue;
		}

		const UNItemDefinition* ItemDef = Inventory->ResolveDef(Slot.Item.DefId);
		if (!ItemDef || !ItemDef->bIsGrenade)
		{
			continue;
		}

		OutTotalQuantity += FMath::Max(0, Slot.Item.Quantity);

		if (OutSlotIndex == INDEX_NONE)
		{
			// 첫 번째로 발견한 수류탄이 실제로 던질 아이템이다.
			OutSlotIndex = Slot.SlotIndex;
			OutItemDefId = Slot.Item.DefId;
			OutDamageMultiplier = GetGrenadeDamageMultiplier(ItemDef);
		}
	}

	return OutSlotIndex != INDEX_NONE && !OutItemDefId.IsNone();
}

float APlayerCharacter::GetGrenadeDamageMultiplier(const UNItemDefinition* ItemDef) const
{
	if (!ItemDef)
	{
		return 1.f;
	}

	switch (ItemDef->ItemRarity)
	{
	case ENItemRarity::Common:
		return 1.f;
	case ENItemRarity::Rare:
		return 1.2f;
	case ENItemRarity::Unique:
		return 1.5f;
	case ENItemRarity::Epic:
		return 2.f;
	default:
		return 1.f;
	}
}

void APlayerCharacter::EndGrenadeThrow()
{
	ClearGrenadeThrowSafetyTimer();
	bIsThrowingGrenade = false;

	// 클라에서 끝났다면 서버에도 끝났다고 알려줌
	if (!HasAuthority())
	{
		Server_EndGrenadeThrow();
	}
}

void APlayerCharacter::Server_EndGrenadeThrow_Implementation()
{
	ClearGrenadeThrowSafetyTimer();
	bIsThrowingGrenade = false;
}

void APlayerCharacter::StartGrenadeThrowSafetyTimer(float OverrideDuration)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float SafetyDuration = OverrideDuration > 0.f ? OverrideDuration : GrenadeThrowSafetyTimeout;
	if (SafetyDuration <= 0.f)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(GrenadeThrowSafetyTimerHandle);
	World->GetTimerManager().SetTimer(
		GrenadeThrowSafetyTimerHandle,
		this,
		&APlayerCharacter::ResetGrenadeThrowStateSafely,
		SafetyDuration,
		false
	);
}

void APlayerCharacter::ClearGrenadeThrowSafetyTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(GrenadeThrowSafetyTimerHandle);
}

void APlayerCharacter::ResetGrenadeThrowStateSafely()
{
	ClearGrenadeThrowSafetyTimer();
	bIsThrowingGrenade = false;
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bInventoryAmmoDelegateBound)
	{
		TryBindInventoryAmmoDelegate();
	}

	// 무기 들었을 때만 마우스 커서 따라 회전, 캐릭터가 살아있을때만
	if (!bIsDead && bWeaponEquipped && IsLocallyControlled())
	{
		UpdateAimYaw_LocalAndSend();
	}

	if (IsLocallyControlled())
	{
		UpdateAimRecoil(DeltaTime);
	}

	// 조준 카메라 목표 오프셋 갱신
	UpdateAimCameraOffset();

	// 카메라 오프셋 부드럽게 변경
	// FInterpTo - 현재값에서 목표값까지 일정한 속도로 보간해주는 함수
	// VInterpTo - 현재 오프셋에서 목표 오프셋까지 부드럽게 보간
	if (IsValid(SpringArm))
	{
		SpringArm->TargetOffset = FMath::VInterpTo(
			SpringArm->TargetOffset,		// 현재 거리
			TargetCameraOffset,				// 목표 거리
			DeltaTime,						// 프레임 시간
			CameraOffsetInterpSpeed		    // 보간 속도
		);
	}

	if (HasAuthority())
	{
		UpdateStamina(DeltaTime);
		UpdateShieldRegen(DeltaTime);
	}
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast< UEnhancedInputComponent>(PlayerInputComponent);

	if (EnhancedInputComponent)
	{
		if (IsValid(MoveAction))
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &APlayerCharacter::MoveEnd);

		}

		if (IsValid(SprintAction))
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &APlayerCharacter::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &APlayerCharacter::StopSprint);
		}

		if (IsValid(AttackAction))
		{
			EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &APlayerCharacter::StartAttack);
			EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Completed, this, &APlayerCharacter::EndAttack);
		}

		if (IsValid(ReloadAction))
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &APlayerCharacter::Reload);
		}

		if (IsValid(InteractAction))
		{
			// 탭 — 일반 상호작용 or 잠긴 액터 홀드 시작
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &APlayerCharacter::InputInteract);
			// 홀드 중 매 프레임 — 잠긴 액터 진행도 처리
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Triggered, this, &APlayerCharacter::InputInteractHold);
			// 키 뗄 때 — 홀드 중단
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &APlayerCharacter::InputInteractReleased);
		}

		if (IsValid(WeaponSlot1Action))
		{
			EnhancedInputComponent->BindAction(WeaponSlot1Action, ETriggerEvent::Started, this, &APlayerCharacter::SelectRifle);
		}

		if (IsValid(WeaponSlot2Action))
		{
			EnhancedInputComponent->BindAction(WeaponSlot2Action, ETriggerEvent::Started, this, &APlayerCharacter::SelectPistol);
		}

		if (IsValid(AimModeAction))
		{
			EnhancedInputComponent->BindAction(AimModeAction, ETriggerEvent::Started, this, &APlayerCharacter::StartAim);
			EnhancedInputComponent->BindAction(AimModeAction, ETriggerEvent::Completed, this, &APlayerCharacter::StopAim);
		}

		if (IsValid(RollingAction))
		{
			EnhancedInputComponent->BindAction(RollingAction, ETriggerEvent::Started, this, &APlayerCharacter::StartRoll);
		}

		if (IsValid(GrenadeAction))
		{
			EnhancedInputComponent->BindAction(GrenadeAction, ETriggerEvent::Started, this, &APlayerCharacter::StartGrenadeThrow);
		}

		if (IsValid(OnOffHelpAction))
		{
			EnhancedInputComponent->BindAction(OnOffHelpAction, ETriggerEvent::Started, this, &APlayerCharacter::OnOffHelpUI);
		}

	}
}

//클라RPC 구현(조준희)
void APlayerCharacter::Client_PlayHitEffect_Implementation(float DamageStrength)
{
	OnPlayerHit.Broadcast(DamageStrength);
}

//클라 RPC
void APlayerCharacter::Client_ShowDirectionIndicator_Implementation(FVector ShotOrigin)
{
	OnDirectionalHit.Broadcast(ShotOrigin);
}

void APlayerCharacter::Client_PlayUISound_Implementation(USoundBase* Sound)
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

int32 APlayerCharacter::GetCurrentAmmo() const
{
	return IsValid(GunActor) ? GunActor->GetWeaponCurAmmo() : 0;
}

int32 APlayerCharacter::GetCurrentMaxAmmo() const
{
	return IsValid(GunActor) ? GunActor->GetWeaponMaxAmmo() : 0;
}

int32 APlayerCharacter::GetCurrentReserveAmmo() const
{
	if (bIsThrowingGrenade)
	{
		return GetGrenadeInventoryCount();
	}

	return IsValid(GunActor) ? GunActor->GetCompatibleAmmoCountInInventory() : 0;
}

void APlayerCharacter::Client_NotifyAmmoChanged_Implementation(int32 CurrentAmmo, int32 MaxAmmo, EWeaponType WeaponType)
{
	OnAmmoChanged.Broadcast(CurrentAmmo, MaxAmmo, WeaponType);
}

void APlayerCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APlayerCharacter, bIsSprinting);
	DOREPLIFETIME(APlayerCharacter, Stamina);
	DOREPLIFETIME(APlayerCharacter, Shield);
	DOREPLIFETIME(APlayerCharacter, bWeaponEquipped);
	DOREPLIFETIME(APlayerCharacter, ReplicatedAimYaw);
	DOREPLIFETIME(APlayerCharacter, GunActor);
	DOREPLIFETIME(APlayerCharacter, bIsDead);
	DOREPLIFETIME(APlayerCharacter, IsReload);
	DOREPLIFETIME(APlayerCharacter, CurrentWeaponType);
	DOREPLIFETIME(APlayerCharacter, bIsAiming);
	//HP위젯으로갈 복제변수추가(조준희)
	DOREPLIFETIME(APlayerCharacter, CurHP);
	DOREPLIFETIME(APlayerCharacter, MaxHP);
	DOREPLIFETIME(APlayerCharacter, MaxStamina);
	DOREPLIFETIME(APlayerCharacter, MaxShield);
	DOREPLIFETIME(APlayerCharacter, Defense);
	DOREPLIFETIME(APlayerCharacter, bIsRolling);
	DOREPLIFETIME(APlayerCharacter, bIsRollInvincible);
	DOREPLIFETIME(APlayerCharacter, IsEquip);
	DOREPLIFETIME(APlayerCharacter, bDevGodMode);
	DOREPLIFETIME(APlayerCharacter, CriticalChance);
	DOREPLIFETIME(APlayerCharacter, Level);
	DOREPLIFETIME(APlayerCharacter, CurrentExp);
	DOREPLIFETIME(APlayerCharacter, ExpToNextLevel);
	DOREPLIFETIME(APlayerCharacter, GrenadeCount);
	DOREPLIFETIME(APlayerCharacter, bIsThrowingGrenade);
}

void APlayerCharacter::StartRoll()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (bIsDead || IsReload || IsEquip || bIsRolling || bIsThrowingGrenade)
	{
		return;
	}

	// 스테미너 코스트보다 작으면 구르기 못함
	if (Stamina < RollStaminaCost)
	{
		return;
	}

	ERollDirection RollDirection = ERollDirection::Forward;

	// 무기 장착 중일 때만 입력 방향 기반 구르기
	if (bWeaponEquipped)
	{
		RollDirection = GetRollDirectionFromInput(LastMoveInput);
	}
	else
	{
		// 무기 없으면 무조건 앞구르기
		RollDirection = ERollDirection::Forward;
	}

	// 오너는 즉시 재생
	PlayRollMontageByDirection(RollDirection);

	// 서버로 요청
	Server_StartRoll(RollDirection);
}

void APlayerCharacter::Server_StartRoll_Implementation(ERollDirection RollDirection)
{
	if (bIsDead || bIsThrowingGrenade)
	{
		return;
	}

	if (IsReload || bIsRolling)
	{
		return;
	}

	bIsRolling = true;

	// 스프린트 중이면 해제
	//bIsSprinting = false;
	//ApplySprintSpeed();

	// 스테미너 감소
	Stamina -= RollStaminaCost;

	// 스테미너가 0보다 작아지는 경우 0으로 보정
	if (Stamina < 0.f)
	{
		Stamina = 0.f;
	}

	BroadcastStaminaChanged();

	// 조준모드이면 해제
	StopAim();

	// 롤 최대 시간 보정 타이머
	GetWorldTimerManager().ClearTimer(RollEndTimerHandle);
	GetWorldTimerManager().SetTimer(
		RollEndTimerHandle,
		this,
		&APlayerCharacter::ForceEndRoll,
		0.8f,   // 롤 몽타주 길이에 맞춰 조절
		false
	);

	// 서버 포함 전체 클라이언트에게 재생
	Multicast_PlayRollMontage(RollDirection);
}

void APlayerCharacter::Multicast_PlayRollMontage_Implementation(ERollDirection RollDirection)
{
	// 오너 클라는 이미 로컬에서 재생했으니 중복 방지
	if (IsLocallyControlled())
	{
		return;
	}

	PlayRollMontageByDirection(RollDirection);
}

ERollDirection APlayerCharacter::GetRollDirectionFromInput(const FVector2D& InputAxis) const
{
	if (InputAxis.SizeSquared() < 0.01f)
	{
		return ERollDirection::Forward;
	}

	if (!Controller)
	{
		return ERollDirection::Forward;
	}

	// 이동 입력을 현재 컨트롤러 기준의 월드 방향으로 변환
	const FRotator ControlRot = Controller->GetControlRotation();
	const FRotator YawOnlyRot(0.f, ControlRot.Yaw, 0.f);

	const FVector WorldForward = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::X);
	const FVector WorldRight = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::Y);

	FVector MoveWorldDir = (WorldForward * InputAxis.Y) + (WorldRight * InputAxis.X);
	MoveWorldDir.Z = 0.f;

	if (MoveWorldDir.IsNearlyZero())
	{
		return ERollDirection::Forward;
	}

	MoveWorldDir.Normalize();

	// 현재 캐릭터가 보고 있는 방향 기준으로 로컬 방향 계산
	FVector ActorForward = GetActorForwardVector();
	FVector ActorRight = GetActorRightVector();

	ActorForward.Z = 0.f;
	ActorRight.Z = 0.f;

	ActorForward.Normalize();
	ActorRight.Normalize();

	const float ForwardValue = FVector::DotProduct(MoveWorldDir, ActorForward);
	const float RightValue = FVector::DotProduct(MoveWorldDir, ActorRight);

	// X = 우측, Y = 전방
	const FVector2D LocalDir(RightValue, ForwardValue);

	float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(LocalDir.Y, LocalDir.X));

	if (AngleDeg < 0.f)
	{
		AngleDeg += 360.f;
	}

	if (AngleDeg >= 337.5f || AngleDeg < 22.5f)
	{
		return ERollDirection::Right;
	}
	else if (AngleDeg >= 22.5f && AngleDeg < 67.5f)
	{
		return ERollDirection::ForwardRight;
	}
	else if (AngleDeg >= 67.5f && AngleDeg < 112.5f)
	{
		return ERollDirection::Forward;
	}
	else if (AngleDeg >= 112.5f && AngleDeg < 157.5f)
	{
		return ERollDirection::ForwardLeft;
	}
	else if (AngleDeg >= 157.5f && AngleDeg < 202.5f)
	{
		return ERollDirection::Left;
	}
	else if (AngleDeg >= 202.5f && AngleDeg < 247.5f)
	{
		return ERollDirection::BackwardLeft;
	}
	else if (AngleDeg >= 247.5f && AngleDeg < 292.5f)
	{
		return ERollDirection::Backward;
	}
	else
	{
		return ERollDirection::BackwardRight;
	}
}

void APlayerCharacter::PlayRollMontageByDirection(ERollDirection RollDirection)
{
	UAnimMontage* MontageToPlay = nullptr;

	switch (RollDirection)
	{
	case ERollDirection::Forward:
		MontageToPlay = RollForwardMontage;
		break;

	case ERollDirection::ForwardRight:
		MontageToPlay = RollForwardRightMontage;
		break;

	case ERollDirection::Right:
		MontageToPlay = RollRightMontage;
		break;

	case ERollDirection::BackwardRight:
		MontageToPlay = RollBackwardRightMontage;
		break;

	case ERollDirection::Backward:
		MontageToPlay = RollBackwardMontage;
		break;

	case ERollDirection::BackwardLeft:
		MontageToPlay = RollBackwardLeftMontage;
		break;

	case ERollDirection::Left:
		MontageToPlay = RollLeftMontage;
		break;

	case ERollDirection::ForwardLeft:
		MontageToPlay = RollForwardLeftMontage;
		break;

	default:
		MontageToPlay = RollForwardMontage;
		break;
	}

	if (MontageToPlay)
	{
		if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &APlayerCharacter::OnRollMontageEnded);
			AnimInstance->Montage_SetEndDelegate(EndDelegate, MontageToPlay);
		}

		PlayAnimMontage(MontageToPlay);
	}
}

void APlayerCharacter::SetRollInvincible(bool bNewInvincible)
{
	if (HasAuthority())
	{
		bIsRollInvincible = bNewInvincible;
		return;
	}

	Server_SetRollInvincible(bNewInvincible);
}

void APlayerCharacter::SetRollingState(bool bNewRolling)
{
	if (HasAuthority())
	{
		bIsRolling = bNewRolling;
		return;
	}

	Server_SetRollingState(bNewRolling);
}

void APlayerCharacter::Server_SetRollingState_Implementation(bool bNewRolling)
{
	bIsRolling = bNewRolling;
}

void APlayerCharacter::Server_SetRollInvincible_Implementation(bool bNewInvincible)
{
	bIsRollInvincible = bNewInvincible;
}

void APlayerCharacter::OnRollMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	SetRollingState(false);
	SetRollInvincible(false);
}

void APlayerCharacter::BroadcastCrosshairKick(float KickAmount)
{
	if (!IsLocallyControlled()) return;
	OnCrosshairKick.Broadcast(KickAmount);
}

void APlayerCharacter::ToggleGodMode()
{
	ToggleDevGodMode();
}

void APlayerCharacter::ToggleDevGodMode()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	const bool bNewValue = !bDevGodMode;

	// 로컬 즉시 반영
	bDevGodMode = bNewValue;
	OnRep_DevGodMode();

	Server_SetDevGodMode(bNewValue);
}

void APlayerCharacter::Server_SetDevGodMode_Implementation(bool bEnable)
{
	bDevGodMode = bEnable;
	OnRep_DevGodMode();
}

void APlayerCharacter::OnRep_DevGodMode()
{
	if (bDevGodMode)
	{
		// 개발자 무적 켜지면 모두 즉시 최대로
		Stamina = MaxStamina;
		CurHP = MaxHP;
		Shield = MaxShield;
		OnRep_CurHP();
		OnRep_Shield();
		OnRep_Stamina();
	}

	// 켜든 끄든 현재 상태 기준으로 속도 다시 적용
	ApplySprintSpeed();

	if (bDevGodMode)
	{
		//CUSTOM_LOG("DevGodMode ON");
	}
	else
	{
		//CUSTOM_LOG("DevGodMode OFF");
	}
}

void APlayerCharacter::BroadcastCurrentAmmoToHUD()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (bIsThrowingGrenade)
	{
		const int32 CurrentGrenadeCount = GetGrenadeInventoryCount();
		OnAmmoChanged.Broadcast(CurrentGrenadeCount, CurrentGrenadeCount, EWeaponType::Grenade);
		return;
	}

	if (!bWeaponEquipped || CurrentWeaponType == EWeaponType::None)
	{
		OnAmmoChanged.Broadcast(0, 0, EWeaponType::None);
		return;
	}

	OnAmmoChanged.Broadcast(GetCurrentAmmo(), GetCurrentReserveAmmo(), CurrentWeaponType);
}

void APlayerCharacter::TryBindInventoryAmmoDelegate()
{
	if (bInventoryAmmoDelegateBound)
	{
		return;
	}

	const ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	if (!IsValid(PS) || !IsValid(PS->Inventory))
	{
		return;
	}

	PS->Inventory->OnUpdateInvenUI.AddUObject(this, &APlayerCharacter::HandleInventoryAmmoUpdated);
	bInventoryAmmoDelegateBound = true;
}

void APlayerCharacter::HandleInventoryAmmoUpdated()
{
	BroadcastCurrentAmmoToHUD();
}

int32 APlayerCharacter::GetGrenadeInventoryCount() const
{
	const ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	const UNInventoryComponent* Inventory = IsValid(PS) ? PS->Inventory : nullptr;
	if (!IsValid(Inventory))
	{
		return 0;
	}

	int32 GrenadeSlotIndex = INDEX_NONE;
	FName GrenadeItemDefId = NAME_None;
	float GrenadeDamageMultiplier = 1.f;
	int32 TotalGrenadeQuantity = 0;

	FindGrenadeSelection(Inventory, GrenadeSlotIndex, GrenadeItemDefId, GrenadeDamageMultiplier, TotalGrenadeQuantity);
	return TotalGrenadeQuantity;
}
