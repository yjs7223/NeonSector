// Fill out your copyright notice in the Description page of Project Settings.


#include "GunActor.h"

#include "AmmoActor.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundCue.h"
#include "PlayerCharacter.h"
#include "NPlayerState.h"
#include "NInventoryComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "System/ItemDefinitionSubsystem.h"
#include "NItemDefinition.h"
#include "PlayerController/NPlayerController.h"

DEFINE_LOG_CATEGORY(GunActor)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(GunActor, Warning, TEXT(FMT), ##__VA_ARGS__);

// Sets default values
AGunActor::AGunActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	SetReplicateMovement(true);

	// 총 메시
	GunMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("GunMesh"));
	GunMesh->SetIsReplicated(true);

	GunMesh->SetupAttachment(RootComponent);
}

void AGunActor::Server_FireAmmo_Implementation(const FVector_NetQuantize& SpawnLoc, const FRotator& SpawnRot, EAmmoType AmmoType)
{
	if (!AmmoActorClass)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.Instigator = OwnerCharacter;

	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AAmmoActor* Ammo = GetWorld()->SpawnActor<AAmmoActor>(AmmoActorClass, SpawnLoc, SpawnRot, Params);
	if (!Ammo)
	{
		return;
	}

	Ammo->AddIgnoredActor(this);
	Ammo->ApplyAmmoData(AmmoType);

	// 최종 데미지는 무기 기본 데미지가 아니라 AmmoDataAsset에서 가져온 탄 데미지 기준이다.
	// 여기에 현재 장전된 탄약 아이템의 희귀도 배율만 추가 적용한다.
	Ammo->SetOverrideDamage(Ammo->AmmoStatData.Damage * GetAmmoDamageMultiplier(LoadedAmmoItemId));

	// 총구가 바라보는 방향으로 발사
	const FVector Dir = SpawnRot.Vector();

	APlayerCharacter* PlayerOwner = OwnerCharacter;
	if (!IsValid(PlayerOwner))
	{
		PlayerOwner = Cast<APlayerCharacter>(GetOwner());
	}

	if (IsValid(PlayerOwner) && IsValid(PlayerOwner->RifleFireMesh))
	{
		const FVector MuzzleLocation = PlayerOwner->RifleFireMesh->GetComponentLocation();
		const float RevealTravelDistance = FMath::Max(0.f, FVector::DotProduct(MuzzleLocation - SpawnLoc, Dir.GetSafeNormal()));
		Ammo->ConfigureDelayedVisualReveal(RevealTravelDistance);
	}

	Ammo->Fire(Dir);
}

void AGunActor::Server_FireCurAmmo_Implementation()
{
	--CurAmmo;
	// 한 발 쏠 때마다 저장값도 같이 줄여야 재장착 시 같은 탄 수가 복원됨
	SaveCurrentAmmoState();

	// 탄약 변경 → 클라이언트 HUD에 알림
	NotifyAmmoChanged();
}

// Called when the game starts or when spawned
void AGunActor::BeginPlay()
{
	Super::BeginPlay();

	// 탄 퍼짐 초기화
	CurrentSpreadDeg = BaseSpreadDeg;

	// OwnerCharacter 보정
	if (!IsValid(OwnerCharacter))
	{
		OwnerCharacter = Cast<APlayerCharacter>(GetOwner());
	}
}

void AGunActor::Fire()
{
	if (!GetWorld())
	{
		return;
	}

	if (IsValid(OwnerCharacter) && OwnerCharacter->bIsRolling)
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime < NextFireTime)
	{
		return;
	}

	//CUSTOM_LOG("Ammo : %d", GetWeaponCurAmmo());

	if (CurAmmo <= 0)
	{
		APlayerCharacter* LocalOwnerCharacter = ResolveOwnerCharacter();
		if (IsValid(LocalOwnerCharacter) && LocalOwnerCharacter->IsLocallyControlled() && !EmptyFireSound.IsNull())
		{
			UGameplayStatics::PlaySound2D(this, EmptyFireSound.LoadSynchronous());
		}

		if (CurAmmo <= 0 && IsValid(OwnerCharacter) && OwnerCharacter->IsLocallyControlled())
		{
			if (ANPlayerController* PlayerController = Cast<ANPlayerController>(OwnerCharacter->GetController()))
			{
				PlayerController->ShowGlobalMessage(TEXT("No ammo loaded."));
			}
		}

		return;
	}

	if (IsReload)
	{
		//CUSTOM_LOG("No Ammo or Reloading");
		return;
	}

	// 총알 소비
	Server_FireCurAmmo();

	// 몽타주 실행
	if (GunMesh->GetAnimInstance())
	{
		Server_GunFireMontage();
	}

	// 소유 캐릭터 가져오기
	ACharacter* OwnerPlayerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerPlayerCharacter)
	{
		return;
	}

	// 캐릭터의 RifleMesh 가져오기
	APlayerCharacter* Player = Cast<APlayerCharacter>(OwnerPlayerCharacter);
	if (!Player || !Player->RifleFireMesh)
	{
		return;
	}

	if (Player->IsLocallyControlled())
	{
		Player->ApplyShotRecoil();
	}

	//HUD 크로스헤어 반동 킥 전달
	if (IsValid(Player) && Player->IsLocallyControlled())
	{
		// HUDWidget을 직접 참조하지 않고 PlayerCharacter 통해 전달
		// PlayerCharacter에 래퍼 함수 하나 추가해서 처리
		Player->BroadcastCrosshairKick(Player->RecoilPitchPixelsPerShot);
	}

	// 총구 위치
	const FVector MuzzleLoc = Player->RifleFireMesh->GetComponentLocation();

	// 판정용 총알은 플레이어 메쉬 앞에서 시작하되, 높이는 총구와 맞춘다.
	FVector ProjectileSpawnLoc = Player->GetMesh()->GetComponentLocation();
	ProjectileSpawnLoc.Y = MuzzleLoc.Y;
	ProjectileSpawnLoc.Z = MuzzleLoc.Z;

	// 플레이어 컨트롤러 가져오기
	APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (!PC)
	{
		return;
	}

	// 이번 발사의 퍼짐 각도
	float FinalSpreadDeg = CurrentSpreadDeg;

	// 상태별 배율 적용 (크로스헤어와 동일한 배율)
	if (IsValid(OwnerCharacter))
	{
		if (OwnerCharacter->bIsAiming)
			FinalSpreadDeg *= AimSpreadMultiplier;
		else if (OwnerCharacter->bIsSprinting)
			FinalSpreadDeg *= SprintSpreadMultiplier;
		else if (OwnerCharacter->GetVelocity().SizeSquared2D() > 1.0f)
			FinalSpreadDeg *= WalkSpreadMultiplier;
		else
			FinalSpreadDeg *= IdleSpreadMultiplier;
	}

	// 커서 레이/데드존/fallback에서 계산된 방향을 실제 발사로 공통 처리
	auto FireWithComputedDirection = [&](const FVector& BaseDir)
		{
			const FVector SafeBaseDir = BaseDir.GetSafeNormal();
			if (SafeBaseDir.IsNearlyZero())
			{
				return;
			}

			if (CurrentWeaponType == EWeaponType::Shotgun)
			{
				const int32 PelletCount = FMath::Max(1, ShotgunPelletCount);
				for (int32 PelletIndex = 0; PelletIndex < PelletCount; ++PelletIndex)
				{
					const float PelletYaw = FMath::FRandRange(-ShotgunSpreadDeg, ShotgunSpreadDeg);
					const FVector PelletDir = SafeBaseDir.RotateAngleAxis(PelletYaw, FVector::UpVector).GetSafeNormal();
					Server_FireAmmo(ProjectileSpawnLoc, PelletDir.Rotation(), FireAmmoType);
				}
			}
			else
			{
				Server_FireAmmo(ProjectileSpawnLoc, SafeBaseDir.Rotation(), FireAmmoType);
			}

			CurrentSpreadDeg = FMath::Min(MaxSpreadDeg, CurrentSpreadDeg + SpreadPerShotDeg);

			if (IsValid(OwnerCharacter) && OwnerCharacter->IsLocallyControlled())
			{
				float StateMultiplier = 1.0f;

				if (OwnerCharacter->bIsAiming)
					StateMultiplier = AimSpreadMultiplier;
				else if (OwnerCharacter->bIsSprinting)
					StateMultiplier = SprintSpreadMultiplier;
				else if (OwnerCharacter->GetVelocity().SizeSquared2D() > 1.0f)
					StateMultiplier = WalkSpreadMultiplier;
				else
					StateMultiplier = IdleSpreadMultiplier;

				const float DisplaySpread = CurrentSpreadDeg * StateMultiplier;
				OwnerCharacter->OnSpreadChanged.Broadcast(DisplaySpread);
			}
		};

	// 커서 레이 얻기 (카메라에서 커서 방향으로 뻗는 레이)
	FVector RayOrigin;
	FVector RayDir;

	// 커서 위치에 원형 스프레드 오프셋 적용
	// 마우스 커서 = 원 중심, 총알은 그 원 안에서 랜덤하게 발사
	float MouseX, MouseY;
	int32 ViewW, ViewH;
	PC->GetMousePosition(MouseX, MouseY);
	PC->GetViewportSize(ViewW, ViewH);

	// 스프레드 반경 (픽셀) — SpreadDeg를 픽셀로 매핑
	const float SpreadRadiusPx = FMath::GetMappedRangeValueClamped(
		FVector2f(0.f, 10.f), FVector2f(0.f, 60.f), FinalSpreadDeg);

	// 원 안에서 균일 랜덤 (rejection sampling)
	FVector2D RandOffset = FVector2D::ZeroVector;
	for (int32 Try = 0; Try < 10; ++Try)
	{
		const float Rx = FMath::FRandRange(-SpreadRadiusPx, SpreadRadiusPx);
		const float Ry = FMath::FRandRange(-SpreadRadiusPx, SpreadRadiusPx);
		if (Rx * Rx + Ry * Ry <= SpreadRadiusPx * SpreadRadiusPx)
		{
			RandOffset = FVector2D(Rx, Ry);
			break;
		}
	}

	// 오프셋 적용된 스크린 좌표로 레이 계산
	if (!PC->DeprojectScreenPositionToWorld(
		MouseX + RandOffset.X, MouseY + RandOffset.Y, RayOrigin, RayDir))
	{
		return;
	}

	// 레이 방향이 수평에 너무 가까우면(분모 0 방지) fallback
	// fallback - 예비 처리(1순위 방법 실패 -> fallback 방법으로 발사)
	if (FMath::IsNearlyZero(RayDir.Z)) // IsNearlyZero() - 벡터의 길이가 거의 0인지 체크
	{
		// 그냥 레이 방향을 수평화해서 사용
		RayDir.Z = 0.f;
		RayDir.Normalize();
	}
	else
	{
		// Z = StartLoc.Z 평면과의 교점 t 계산
		const float T = (MuzzleLoc.Z - RayOrigin.Z) / RayDir.Z;

		FVector AimPoint;
		if (T > 0.f)
		{
			AimPoint = RayOrigin + RayDir * T;

			// 데드존 - 커서가 너무 가까우면 커서 무시하고 앞으로 발사
			const float DeadZoneDist = 150.f;
			const float Dist2D = FVector::Dist2D(AimPoint, Player->GetMesh()->GetComponentLocation());

			if (Dist2D < DeadZoneDist)
			{
				// 총구(RifleFireMesh) 전방을 사용
				FVector FallbackDir = Player->RifleFireMesh ? Player->RifleFireMesh->GetForwardVector() : Player->GetActorForwardVector();

				// 일반 총기는 기존처럼 수평면 기준으로 쏘고, 샷건은 총구의 기울기를 유지
				if (CurrentWeaponType != EWeaponType::Shotgun)
				{
					FallbackDir.Z = 0.f;
				}

				FireWithComputedDirection(FallbackDir);
				return;
			}

			// AimPoint - 커서가 가리키는 총구 높이 평면의 점
			FVector AimDir = (AimPoint - MuzzleLoc).GetSafeNormal(); // GetSafeNormal() - 벡터 정규화, 길이가 0이면 0벡터 반환
			if (AimDir.IsNearlyZero())
			{
				AimDir = Player->GetActorForwardVector();
			}

			// 커서가 가리키는 지점을 향하는 방향을 기준으로 실제 발사 처리
			FireWithComputedDirection(AimDir);
			return;
		}

		// fallback: 수평화
		RayDir.Z = 0.f;
		RayDir.Normalize();
	}

	// fallback 발사(레이를 수평화한 방향)
	FireWithComputedDirection(RayDir);
}

void AGunActor::Multicast_WeaponReload_Implementation()
{
	// GunMesh / AnimInstance 체크
	if (!IsValid(GunMesh))
	{
		//CUSTOM_LOG("Reload Fail: GunMesh null");
		return;
	}

	UAnimInstance* GunAnim = GunMesh->GetAnimInstance();
	if (!IsValid(GunAnim))
	{
		//CUSTOM_LOG("Reload Fail: GunAnim null");
		return;
	}

	// OwnerCharacter / Mesh / AnimInstance 체크
	APlayerCharacter* LocalOwnerCharacter = ResolveOwnerCharacter();
	if (!IsValid(LocalOwnerCharacter))
	{
		//CUSTOM_LOG("Reload Fail: OwnerCharacter null");
		return;
	}

	if (LocalOwnerCharacter->IsLocallyControlled() && !ReloadSound.IsNull())
	{
		UGameplayStatics::PlaySound2D(this, ReloadSound.LoadSynchronous());
	}

	USkeletalMeshComponent* CharMesh = LocalOwnerCharacter->GetMesh();
	if (!IsValid(CharMesh))
	{
		//CUSTOM_LOG("Reload Fail: CharMesh null");
		return;
	}

	UAnimInstance* CharAnim = CharMesh->GetAnimInstance();
	if (!IsValid(CharAnim))
	{
		//CUSTOM_LOG("Reload Fail: CharAnim null");
		return;
	}

	// 소프트 몽타주는 Get()이 nullptr일 수 있으니 로드(동기 로드)
	UAnimMontage* ChrReload = ChrReloadMontage.IsNull() ? nullptr : ChrReloadMontage.LoadSynchronous();
	UAnimMontage* WeaponReload = WeaponReloadMontage.IsNull() ? nullptr : WeaponReloadMontage.LoadSynchronous();
	UAnimMontage* WeaponReloadEmpty = WeaponReloadEmptyMontage.IsNull() ? nullptr : WeaponReloadEmptyMontage.LoadSynchronous();

	// 어떤 몽타주를 틀지 결정
	UAnimMontage* GunReloadMontageToPlay = nullptr;

	if (CurAmmo <= 0)
	{
		GunReloadMontageToPlay = WeaponReloadEmpty;
	}
	else
	{
		GunReloadMontageToPlay = WeaponReload;
	}

	// 몽타주 재생
	if (IsValid(GunReloadMontageToPlay))
	{
		GunAnim->Montage_Play(GunReloadMontageToPlay);
	}
	else
	{
		//CUSTOM_LOG("Reload Fail: GunReloadMontageToPlay null");
	}

	if (IsValid(ChrReload))
	{
		CharAnim->Montage_Play(ChrReload);

		// ── 재장전 링 타이머 시작 ──────────────────────────
		// IsLocallyControlled 체크: 자신의 클라이언트에서만 링 UI를 표시
		// 다른 클라이언트 화면에는 링이 뜨지 않도록 방지
		if (LocalOwnerCharacter->IsLocallyControlled())
		{
			// ChrReloadMontage 길이를 장전 시간으로 사용
			const float Duration = ChrReload->GetPlayLength();
			StartReloadProgressTimer(Duration);
		}
	}
	else
	{
		//CUSTOM_LOG("Reload Fail: ChrReload null");
	}
}

void AGunActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGunActor, OwnerCharacter);
	DOREPLIFETIME(AGunActor, WeaponStatData);
	DOREPLIFETIME(AGunActor, IsReload);
	DOREPLIFETIME(AGunActor, CurAmmo);
	DOREPLIFETIME(AGunActor, LoadedAmmoItemId);
	DOREPLIFETIME(AGunActor, SavedRifleAmmo);
	DOREPLIFETIME(AGunActor, SavedPistolAmmo);
	DOREPLIFETIME(AGunActor, SavedShotgunAmmo);
	DOREPLIFETIME(AGunActor, SavedSniperAmmo);
	DOREPLIFETIME(AGunActor, SavedRifleAmmoItemId);
	DOREPLIFETIME(AGunActor, SavedPistolAmmoItemId);
	DOREPLIFETIME(AGunActor, SavedShotgunAmmoItemId);
	DOREPLIFETIME(AGunActor, SavedSniperAmmoItemId);
}

void AGunActor::EquipWeapon(EWeaponType NewType)
{
	// 다른 무기로 넘어가기 전에 현재 무기의 탄 수를 먼저 저장
	SaveCurrentAmmoState();
	CurrentWeaponType = NewType;

	ApplyWeaponData(NewType);

	// 무기 교체 → 클라이언트 HUD에 탄약 갱신 알림
	NotifyAmmoChanged();
}

void AGunActor::FireStart()
{
	IsTrigger = true;
}

void AGunActor::FireEnd()
{
	IsTrigger = false;
}

void AGunActor::WeaponReloadProcess()
{
	APlayerCharacter* LocalOwnerCharacter = ResolveOwnerCharacter();
	if (!IsValid(LocalOwnerCharacter))
	{
		//CUSTOM_LOG("No OwnerCharacter (ReloadProcess)");
		return;
	}

	ANPlayerState* PS = LocalOwnerCharacter->GetPlayerState<ANPlayerState>();

	if (!IsValid(PS))
	{
		//CUSTOM_LOG("No PlayerState (ReloadProcess)");
		return;
	}

	// 클라에서 노티파이로 호출되면 서버에 한번만 요청하고 끝
	if (!PS->HasAuthority())
	{
		Server_WeaponReloadProcess();
		return;
	}

	// 서버에서 호출되면 서버 확정 로직 실행
	WeaponReloadProcess_ServerOnly();
}

EWeaponType AGunActor::GetWeaponType()
{
	return WeaponStatData.WeaponType;
}

float AGunActor::GetWeaponRPM()
{
	return WeaponStatData.RPM;
}

float AGunActor::GetWeaponDamage()
{
	return WeaponStatData.Damage;
}

int32 AGunActor::GetWeaponCurAmmo()
{
	return CurAmmo;
}

int32 AGunActor::GetWeaponMaxAmmo()
{
	return WeaponStatData.Ammo;
}

void AGunActor::ApplyWeaponData(EWeaponType NewType)
{
	WeaponStatData.WeaponType = NewType;

	if (!WeaponDataAsset)
	{
		//CUSTOM_LOG("DataAsset is Null");
		return;
	}

	// Ammo
	int32 Ammo = 0;
	if (WeaponDataAsset->GetWeaponAmmo(NewType, Ammo))
	{
		WeaponStatData.Ammo = Ammo;
		// 장착할 때마다 0발로 초기화하지 않고, 마지막으로 저장된 탄 수를 복원
		CurAmmo = FMath::Clamp(GetSavedAmmoForWeapon(NewType), 0, Ammo);
		// 남아 있던 탄약 종류/등급도 같이 복원해야 재장착 후에도 같은 탄창 상태가 유지된다.
		LoadedAmmoItemId = GetSavedLoadedAmmoForWeapon(NewType);
	}

	// AmmoType
	EAmmoType OutAmmoType = EAmmoType::None;
	if (WeaponDataAsset->GetWeaponAmmoType(NewType, OutAmmoType))
	{
		FireAmmoType = OutAmmoType;
	}
	else
	{
		FireAmmoType = EAmmoType::None;
	}

	// 무기 데이터 적용 후 현재 무기의 저장 슬롯도 같은 값으로 맞춰둠
	SaveCurrentAmmoState();

	// Damage
	float Damage = 0.f;
	if (WeaponDataAsset->GetWeaponDamage(NewType, Damage))
	{
		WeaponStatData.Damage = Damage;
	}

	// RPM -> FireInterval
	float RPM = 0.f;
	if (WeaponDataAsset->GetWeaponRPM(NewType, RPM) && RPM > 0.f)
	{
		WeaponStatData.RPM = RPM;
		FireInterval = 60.f / RPM;
	}
	else
	{
		WeaponStatData.RPM = 0.f;
		FireInterval = 0.f;
	}

	// Mesh / Anim
	if (GunMesh && NewType != EWeaponType::None)
	{
		if (USkeletalMesh* Mesh = WeaponDataAsset->GetWeaponMesh(NewType))
		{
			GunMesh->SetSkeletalMesh(Mesh);
		}

		TSubclassOf<UAnimInstance> WeaponAnimClass;
		if (WeaponDataAsset->GetWeaponAnimClass(NewType, WeaponAnimClass))
		{
			GunMesh->SetAnimInstanceClass(WeaponAnimClass);
		}
	}

	// 무기 발사 몽타주
	{
		TSoftObjectPtr<UAnimMontage> OutWeaponFireMontage;
		if (WeaponDataAsset->GetWeaponFireMontage(NewType, OutWeaponFireMontage))
		{
			FireMontage = OutWeaponFireMontage;
		}
		else
		{
			FireMontage = nullptr;
		}
	}

	// 캐릭터 발사 몽타주
	{
		TSoftObjectPtr<UAnimMontage> OutChrFireMontage;
		if (WeaponDataAsset->GetCharacterFireMontage(NewType, OutChrFireMontage))
		{
			FireChrMontage = OutChrFireMontage;
		}
		else
		{
			FireChrMontage = nullptr;
		}
	}

	// 총 장전 몽타주
	{
		TSoftObjectPtr<UAnimMontage> OutWeaponReloadMontage;
		if (WeaponDataAsset->GetWeaponReloadMontage(NewType, OutWeaponReloadMontage))
		{
			WeaponReloadMontage = OutWeaponReloadMontage;
		}
		else
		{
			WeaponReloadMontage = nullptr;
		}
	}

	// 총 장전 몽타주 empty
	{
		TSoftObjectPtr<UAnimMontage> OutWeaponReloadEmptyMontage;
		if (WeaponDataAsset->GetWeaponReloadEmptyMontage(NewType, OutWeaponReloadEmptyMontage))
		{
			WeaponReloadEmptyMontage = OutWeaponReloadEmptyMontage;
		}
		else
		{
			WeaponReloadEmptyMontage = nullptr;
		}
	}

	// 캐릭터 장전 몽타주
	{
		TSoftObjectPtr<UAnimMontage> OutChrReloadMontage;
		if (WeaponDataAsset->GetCharacterReloadMontage(NewType, OutChrReloadMontage))
		{
			ChrReloadMontage = OutChrReloadMontage;
		}
		else
		{
			ChrReloadMontage = nullptr;
		}
	}

	// 캐릭터 총 장착 몽타주
	{
		TSoftObjectPtr<UAnimMontage> OutChrEquipMontage;
		if (WeaponDataAsset->GetCharacterEquipMontage(NewType, OutChrEquipMontage))
		{
			ChrEquipMontage = OutChrEquipMontage;
		}
		else
		{
			ChrEquipMontage = nullptr;
		}
	}

	// 발사 사운드
	{
		TSoftObjectPtr<USoundCue> OutFireSound;
		if (WeaponDataAsset->GetWeaponFireSound(NewType, OutFireSound))
		{
			FireSound = OutFireSound;
		}
		else
		{
			FireSound = nullptr;
		}
	}

	bWeaponDataInitialized = true;
}

bool AGunActor::IsWeaponDataInitialized() const
{
	return bWeaponDataInitialized;
}

void AGunActor::Server_WeaponReloadProcess_Implementation()
{
	WeaponReloadProcess_ServerOnly();
}

void AGunActor::WeaponReloadProcess_ServerOnly()
{
	ANPlayerState* PS = nullptr;
	UNInventoryComponent* Inventory = nullptr;

	if (IsValid(OwnerCharacter))
	{
		PS = OwnerCharacter->GetPlayerState<ANPlayerState>();
		if (IsValid(PS))
		{
			Inventory = PS->Inventory;
		}
	}

	if (!IsValid(PS) || !IsValid(Inventory))
	{
		//CUSTOM_LOG("No PlayerState or Inventory");
		return;
	}

	// 서버에서만 실행
	if (!PS->HasAuthority())
	{
		return;
	}

	const int32 MaxAmmo = GetWeaponMaxAmmo();
	const int32 NeedAmmo = FMath::Max(0, MaxAmmo - CurAmmo);

	// 이미 풀탄이면 종료
	if (NeedAmmo <= 0)
	{
		IsReload = false;
		OwnerCharacter->IsReload = false;
		return;
	}

	// 이번 재장전에 실제 사용할 탄약 아이템 하나를 고른다.
	// 탄창에 남은 탄이 있으면 같은 아이템만 사용하고, 비어 있으면 앞 슬롯부터 찾는다.
	const FName ReloadAmmoItemId = FindAmmoItemIdForReload(Inventory);
	if (ReloadAmmoItemId.IsNone())
	{
		IsReload = false;
		OwnerCharacter->IsReload = false;
		return;
	}

	// 인벤에 남아있는 선택된 탄 총 수량
	const int32 HaveAmmo = Inventory->GetTotalItemQuantityById(ReloadAmmoItemId);

	// 실제로 장전할 탄 수(부분 장전도 가능)
	const int32 LoadAmmo = FMath::Min(NeedAmmo, HaveAmmo);
	if (LoadAmmo <= 0)
	{
		IsReload = false;
		OwnerCharacter->IsReload = false;
		return;
	}

	// 선택된 탄약 아이템에서만 차감한다.
	Inventory->RemoveItemById(ReloadAmmoItemId, LoadAmmo);

	// 탄창에도 이번에 선택된 같은 탄약 아이템만 채워 넣는다.
	CurAmmo = FMath::Clamp(CurAmmo + LoadAmmo, 0, MaxAmmo);
	LoadedAmmoItemId = ReloadAmmoItemId;
	// 장전 결과를 저장해둬야 해제 후 다시 들어도 장전된 탄 수가 유지됨
	SaveCurrentAmmoState();

	// 장전 완료 → 클라이언트 HUD에 탄약 갱신 알림
	NotifyAmmoChanged();

	IsReload = false;
	OwnerCharacter->IsReload = false;
}

void AGunActor::SaveAmmoForWeapon(EWeaponType WeaponType, int32 AmmoCount)
{
	// 무기 타입마다 따로 저장해야 라이플/권총 전환 시 서로 값이 섞이지 않음
	switch (WeaponType)
	{
	case EWeaponType::Rifle:
		SavedRifleAmmo = AmmoCount;
		break;
	case EWeaponType::Pistol:
		SavedPistolAmmo = AmmoCount;
		break;
	case EWeaponType::Shotgun:
		SavedShotgunAmmo = AmmoCount;
		break;
	case EWeaponType::Sniper:
		SavedSniperAmmo = AmmoCount;
		break;
	default:
		break;
	}
}

void AGunActor::SaveLoadedAmmoForWeapon(EWeaponType WeaponType, FName AmmoItemId)
{
	// 무기마다 서로 다른 탄종/등급 상태를 독립적으로 유지한다.
	switch (WeaponType)
	{
	case EWeaponType::Rifle:
		SavedRifleAmmoItemId = AmmoItemId;
		break;
	case EWeaponType::Pistol:
		SavedPistolAmmoItemId = AmmoItemId;
		break;
	case EWeaponType::Shotgun:
		SavedShotgunAmmoItemId = AmmoItemId;
		break;
	case EWeaponType::Sniper:
		SavedSniperAmmoItemId = AmmoItemId;
		break;
	default:
		break;
	}
}

int32 AGunActor::GetSavedAmmoForWeapon(EWeaponType WeaponType) const
{
	// 현재 장착하려는 무기 타입에 맞는 마지막 탄 수 반환
	switch (WeaponType)
	{
	case EWeaponType::Rifle:
		return SavedRifleAmmo;
	case EWeaponType::Pistol:
		return SavedPistolAmmo;
	case EWeaponType::Shotgun:
		return SavedShotgunAmmo;
	case EWeaponType::Sniper:
		return SavedSniperAmmo;
	default:
		return 0;
	}
}

FName AGunActor::GetSavedLoadedAmmoForWeapon(EWeaponType WeaponType) const
{
	// 현재 장착하려는 무기에 마지막으로 들어 있던 탄약 아이템 ID를 돌려준다.
	switch (WeaponType)
	{
	case EWeaponType::Rifle:
		return SavedRifleAmmoItemId;
	case EWeaponType::Pistol:
		return SavedPistolAmmoItemId;
	case EWeaponType::Shotgun:
		return SavedShotgunAmmoItemId;
	case EWeaponType::Sniper:
		return SavedSniperAmmoItemId;
	default:
		return NAME_None;
	}
}

void AGunActor::SaveCurrentAmmoState()
{
	// 지금 들고 있는 무기의 CurAmmo를 타입별 저장 슬롯에 그대로 반영
	SaveAmmoForWeapon(CurrentWeaponType, CurAmmo);
	SaveLoadedAmmoForWeapon(CurrentWeaponType, LoadedAmmoItemId);
}

void AGunActor::NotifyAmmoChanged()
{
	// 서버 권한이 있을 때만 호출
	if (!HasAuthority()) return;

	APlayerCharacter* OwnerChar = ResolveOwnerCharacter();
	if (!IsValid(OwnerChar)) return;

	// PlayerCharacter Client RPC를 통해 탄약 정보를 클라이언트 HUD로 전달
	// UI는 GunActor와 직접 연결하지 않으므로 반드시 이 경로를 통해야 함
	OwnerChar->Client_NotifyAmmoChanged(CurAmmo, GetCompatibleAmmoCountInInventory(), CurrentWeaponType);
}

APlayerCharacter* AGunActor::ResolveOwnerCharacter()
{
	// 이미 있으면 그대로 사용
	if (IsValid(OwnerCharacter))
	{
		return OwnerCharacter;
	}

	// 1순위: Owner
	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwner()))
	{
		OwnerCharacter = PC;
		return OwnerCharacter;
	}

	// 2순위: ParentActor (ChildActorComponent로 생성된 액터일 때 자주 유효)
	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetParentActor()))
	{
		OwnerCharacter = PC;
		return OwnerCharacter;
	}

	// 3순위: AttachParentActor
	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetAttachParentActor()))
	{
		OwnerCharacter = PC;
		return OwnerCharacter;
	}

	return nullptr;
}

const UNItemDefinition* AGunActor::ResolveItemDefinition(FName StableId) const
{
	if (StableId.IsNone())
	{
		return nullptr;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return nullptr;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return nullptr;
	}

	return ItemDefSys->FindItemDefinition(StableId);
}

bool AGunActor::IsAmmoCompatibleWithWeapon(EWeaponType WeaponType, const UNItemDefinition* ItemDef) const
{
	if (!ItemDef || ItemDef->ItemType != ENItemType::Ammo)
	{
		return false;
	}

	FString AmmoPrefix;
	// StableId 규칙으로 무기별 탄약 그룹을 구분한다.
	switch (WeaponType)
	{
	case EWeaponType::Rifle:
		AmmoPrefix = TEXT("item_medium_");
		break;
	case EWeaponType::Pistol:
		AmmoPrefix = TEXT("item_small_");
		break;
	case EWeaponType::Shotgun:
		AmmoPrefix = TEXT("item_buckshot_");
		break;
	case EWeaponType::Sniper:
		AmmoPrefix = TEXT("item_large_");
		break;
	default:
		return false;
	}

	const FString StableId = ItemDef->StableId.ToString();
	return StableId.StartsWith(AmmoPrefix) && StableId.EndsWith(TEXT("_ammo"));
}

FName AGunActor::FindFirstCompatibleAmmoItemId(UNInventoryComponent* Inventory) const
{
	if (!Inventory)
	{
		return NAME_None;
	}

	// 슬롯 순서대로 검사해서 인벤토리 앞에 있는 탄약부터 사용 규칙을 맞춘다.
	for (const FItemSlot& Slot : Inventory->Slots)
	{
		if (Slot.IsEmpty())
		{
			continue;
		}

		const UNItemDefinition* ItemDef = Inventory->ResolveDef(Slot.Item.DefId);
		if (IsAmmoCompatibleWithWeapon(CurrentWeaponType, ItemDef))
		{
			return Slot.Item.DefId;
		}
	}

	return NAME_None;
}

FName AGunActor::FindAmmoItemIdForReload(UNInventoryComponent* Inventory) const
{
	if (!Inventory)
	{
		return NAME_None;
	}

	// 탄창에 남은 탄이 있으면 같은 등급/같은 아이템 탄약으로만 이어서 장전한다.
	// 중간에 Rare, Common이 섞여 들어가는 상황을 막기 위한 규칙
	if (CurAmmo > 0 && !LoadedAmmoItemId.IsNone() && Inventory->GetTotalItemQuantityById(LoadedAmmoItemId) > 0)
	{
		return LoadedAmmoItemId;
	}

	// 탄창이 비었거나 기존 탄약이 더 없으면 앞 슬롯부터 새 탄약을 고른다.
	return FindFirstCompatibleAmmoItemId(Inventory);
}

float AGunActor::GetAmmoDamageMultiplier(FName AmmoItemId) const
{
	const UNItemDefinition* ItemDef = ResolveItemDefinition(AmmoItemId);
	if (!ItemDef)
	{
		return 1.f;
	}

	// 아이템 희귀도를 그대로 데미지 배율 테이블에 매핑한다.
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

void AGunActor::StartReload()
{
	if (IsReload)
	{
		return;
	}

	IsReload = true;
	Multicast_WeaponReload();
}

bool AGunActor::HasCompatibleAmmoInInventory() const
{
	const APlayerCharacter* OwnerChar = const_cast<AGunActor*>(this)->ResolveOwnerCharacter();
	if (!IsValid(OwnerChar))
	{
		return false;
	}

	const ANPlayerState* PS = OwnerChar->GetPlayerState<ANPlayerState>();
	if (!IsValid(PS) || !IsValid(PS->Inventory))
	{
		return false;
	}

	// 재장전 가능 여부도 실제 선택 규칙과 동일한 함수로 판정해야
	// 시작은 되는데 완료는 안 되는 불일치를 막을 수 있다.
	return !FindAmmoItemIdForReload(PS->Inventory).IsNone();
}

int32 AGunActor::GetCompatibleAmmoCountInInventory() const
{
	const APlayerCharacter* OwnerChar = const_cast<AGunActor*>(this)->ResolveOwnerCharacter();
	if (!IsValid(OwnerChar))
	{
		return 0;
	}

	const ANPlayerState* PS = OwnerChar->GetPlayerState<ANPlayerState>();
	const UNInventoryComponent* Inventory = IsValid(PS) ? PS->Inventory : nullptr;
	if (!IsValid(Inventory))
	{
		return 0;
	}

	int32 TotalCompatibleAmmo = 0;
	for (const FItemSlot& Slot : Inventory->Slots)
	{
		if (Slot.IsEmpty())
		{
			continue;
		}

		const UNItemDefinition* ItemDef = Inventory->ResolveDef(Slot.Item.DefId);
		if (IsAmmoCompatibleWithWeapon(CurrentWeaponType, ItemDef))
		{
			TotalCompatibleAmmo += FMath::Max(0, Slot.Item.Quantity);
		}
	}

	return TotalCompatibleAmmo;
}

void AGunActor::Server_GunFireMontage_Implementation()
{
	Multicast_GunFireMontage();
}

void AGunActor::Multicast_GunFireMontage_Implementation()
{
	if (!FireSound.IsNull())
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound.LoadSynchronous(), GetActorLocation(), 1.f, 1.f, 0.f, FireSoundAttenuation);
	}

	// GunMesh 안전 체크
	if (IsValid(GunMesh))
	{
		UAnimInstance* GunAnim = GunMesh->GetAnimInstance();
		if (IsValid(GunAnim) && IsValid(FireMontage.Get()))
		{
			GunAnim->Montage_Play(FireMontage.Get());
		}
	}

	// OwnerCharacter 안전 체크
	APlayerCharacter* LocalOwnerCharacter = ResolveOwnerCharacter();
	if (!IsValid(LocalOwnerCharacter))
	{
		return;
	}

	// 캐릭터 Mesh 체크
	USkeletalMeshComponent* CharMesh = LocalOwnerCharacter->GetMesh();
	if (!IsValid(CharMesh))
	{
		return;
	}

	// AnimInstance 체크
	UAnimInstance* CharAnim = CharMesh->GetAnimInstance();
	if (!IsValid(CharAnim))
	{
		return;
	}

	// 몽타주 체크
	UAnimMontage* ChrMontage = FireChrMontage.Get();
	if (!IsValid(ChrMontage))
	{
		return;
	}

	// 이미 재생 중이면 중복 재생 방지
	if (!CharAnim->Montage_IsPlaying(ChrMontage))
	{
		CharAnim->Montage_Play(ChrMontage);
	}
}

// Called every frame
void AGunActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 트리거를 놓으면 서서히 퍼짐 복구
	if (!IsTrigger)
	{
		const float PrevSpread = CurrentSpreadDeg;
		CurrentSpreadDeg = FMath::Max(BaseSpreadDeg, CurrentSpreadDeg - SpreadRecoveryDegPerSec * DeltaTime);

		// 값이 변했을 때만 브로드캐스트
		if (IsValid(OwnerCharacter) && OwnerCharacter->IsLocallyControlled()
			&& !HasAuthority()
			&& !FMath::IsNearlyEqual(PrevSpread, CurrentSpreadDeg, 0.01f)
			&& !OwnerCharacter->bIsAiming)
		{
			float StateMultiplier = 1.0f;

			if (OwnerCharacter->bIsAiming)
				StateMultiplier = AimSpreadMultiplier;
			else if (OwnerCharacter->bIsSprinting)
				StateMultiplier = SprintSpreadMultiplier;
			else if (OwnerCharacter->GetVelocity().SizeSquared2D() > 1.0f)
				StateMultiplier = WalkSpreadMultiplier;
			else
				StateMultiplier = IdleSpreadMultiplier;

			const float DisplaySpread = CurrentSpreadDeg * StateMultiplier;
			OwnerCharacter->OnSpreadChanged.Broadcast(DisplaySpread);
		}
	}

	// 총 발사하기
	if (!IsTrigger)
	{
		return;
	}

	if (!GetWorld())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime >= NextFireTime)
	{
		Fire();
		NextFireTime = CurrentTime + FireInterval;
	}
}

// ─────────────────────────────────────────
//  재장전 링 Progress 타이머
// ─────────────────────────────────────────

void AGunActor::StartReloadProgressTimer(float Duration)
{
	if (!GetWorld()) return;

	// 혹시 이전 타이머가 남아있으면 제거
	StopReloadProgressTimer();

	// 장전 시간 저장 (0 나누기 방지)
	ReloadDuration = FMath::Max(Duration, 0.05f);
	ReloadStartTime = GetWorld()->GetTimeSeconds();

	// 1/60초 간격으로 TickReloadProgress 호출
	GetWorld()->GetTimerManager().SetTimer(
		ReloadProgressTimerHandle,
		this,
		&AGunActor::TickReloadProgress,
		1.f / 60.f,
		true   // 반복
	);
}

void AGunActor::StopReloadProgressTimer()
{
	if (!GetWorld()) return;
	GetWorld()->GetTimerManager().ClearTimer(ReloadProgressTimerHandle);
}

void AGunActor::TickReloadProgress()
{
	if (!GetWorld())
	{
		StopReloadProgressTimer();
		return;
	}

	// 로컬 클라이언트 소유자만 처리 (다른 클라이언트는 스킵)
	APlayerCharacter* LocalOwnerChar = ResolveOwnerCharacter();
	if (!IsValid(LocalOwnerChar) || !LocalOwnerChar->IsLocallyControlled())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadProgressTimerHandle);
		return;
	}

	// 경과 시간으로 0.0 ~ 1.0 progress 계산
	const float Elapsed = GetWorld()->GetTimeSeconds() - ReloadStartTime;
	const float RawProgress = FMath::Clamp(Elapsed / ReloadDuration, 0.f, 1.f);
	const float Progress = FMath::InterpEaseInOut(0.f, 1.f, RawProgress, 2.f);

	// HUDWidget → CrosshairWidget 으로 전달
	LocalOwnerChar->OnReloadProgress.Broadcast(Progress);

	// 1.0 도달 시 타이머 종료 (완료 신호는 위에서 이미 Broadcast)
	if (Progress >= 1.f)
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadProgressTimerHandle);
	}
}
