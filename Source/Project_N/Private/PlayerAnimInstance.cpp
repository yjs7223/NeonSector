// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerAnimInstance.h"

#include "PlayerCharacter.h"
#include "../Actor/GunActor.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Project_N/Actor/AmmoActor.h"
#include "Project_N/AI/DroneAICharacter.h"
#include "Project_N/AI/MechBossAICharacter.h"
#include "Project_N/AI/MechBossAIController.h"
#include "Project_N/AI/NAICharacter.h"
#include "Project_N/AI/ShortRangeAICharacter.h"
#include "Project_N/AI/ShortRangeAIController.h"
#include "Project_N/AI/SpikanAICharacter.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundCue.h"

DEFINE_LOG_CATEGORY(PlayerCharacterAnimInst)

#define CUSTOM_LOG(FMT, ...) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT(FMT), ##__VA_ARGS__)); UE_LOG(PlayerCharacterAnimInst, Warning, TEXT(FMT), ##__VA_ARGS__);

void UPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	PlayerChar = Cast<APlayerCharacter>(TryGetPawnOwner());

	// 애니메이션에서 캐릭터를 가져오는 방법
	APawn* OwnerPawn = TryGetPawnOwner();

	if (IsValid(OwnerPawn))
	{
		// 애니메이션을 가지고있는 폰을 가져오고
		PlayerCharacter = Cast<ACharacter>(OwnerPawn);
	}
}

void UPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!IsValid(PlayerCharacter))
	{
		PlayerCharacter = Cast<ACharacter>(TryGetPawnOwner());
	}

	if (!IsValid(PlayerChar))
	{
		PlayerChar = Cast<APlayerCharacter>(TryGetPawnOwner());
	}

	// 스피드 -> 무브먼트의 Velocity
	Speed = PlayerCharacter ? PlayerCharacter->GetVelocity().Size() : 0.f;

	// Forward 정면 속도
	// 앞으로 이동하는 스피드
	ForwardSpeed = PlayerCharacter ? FVector::DotProduct(PlayerCharacter->GetVelocity(), PlayerCharacter->GetActorForwardVector()) : 0;

	// 옆으로 이동하는 스피드
	RightSpeed = PlayerCharacter ? FVector::DotProduct(PlayerCharacter->GetVelocity(), PlayerCharacter->GetActorRightVector()) : 0;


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

void UPlayerAnimInstance::SetWeaponType(EWeaponType NewType)
{
	bHasRifle = false;
	bHasPistol = false;
	bHasShotgun = false;
	bHasSniper = false;

	switch (NewType)
	{
	case EWeaponType::Rifle:
		bHasRifle = true;
		break;

	case EWeaponType::Pistol:
		bHasPistol = true;
		break;

	case EWeaponType::Shotgun:
		bHasShotgun = true;
		break;

	case EWeaponType::Sniper:
		bHasSniper = true;
		break;

	default:
		break;
	}
}

void UPlayerAnimInstance::PlayFootStepSound(USoundCue* FootStepSound)
{
	if (!IsValid(FootStepSound))
	{
		return;
	}

	APawn* OwnerPawn = TryGetPawnOwner();
	if (!IsValid(OwnerPawn))
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		OwnerPawn,
		FootStepSound,
		OwnerPawn->GetActorLocation(),
		FootStepVolume,
		FootStepPitch,
		0.f,
		FootStepSoundAttenuation
	);
}

void UPlayerAnimInstance::AnimNotify_ChrStartEquip()
{
}

void UPlayerAnimInstance::AnimNotify_ChrEndEquip()
{
	APlayerCharacter* Chr = Cast<APlayerCharacter>(TryGetPawnOwner());

	if (Chr)
	{
		Chr->IsEquip = false;
		if (!Chr->HasAuthority())
		{
			Chr->Server_SetEquipState(false);
		}
	}

	//CUSTOM_LOG("EndEquipNotify")
}

void UPlayerAnimInstance::AnimNotify_ChrStartReload()
{
}

void UPlayerAnimInstance::AnimNotify_ChrEndReload()
{
	// PlayerChar 먼저 안전 체크
	if (!IsValid(PlayerChar))
	{
		PlayerChar = Cast<APlayerCharacter>(TryGetPawnOwner());
	}

	if (!IsValid(PlayerChar))
	{
		return;
	}

	// 장전 완료는 서버에서 확정
	if (PlayerChar->HasAuthority())
	{
		PlayerChar->Server_CompleteReload();
	}
	else
	{
		PlayerChar->Server_CompleteReload();
	}
}

void UPlayerAnimInstance::AnimNotify_ChrDeath()
{
	APlayerCharacter* Chr = Cast<APlayerCharacter>(TryGetPawnOwner());

	if (Chr)
	{
		Chr->DisableDeathCollision();
	}
}

void UPlayerAnimInstance::AnimNotify_ChrStartRolling()
{
	APlayerCharacter* Chr = Cast<APlayerCharacter>(TryGetPawnOwner());

	if (Chr)
	{
		Chr->SetRollInvincible(true);
	}
}

void UPlayerAnimInstance::AnimNotify_ChrEndRolling()
{
	APlayerCharacter* Chr = Cast<APlayerCharacter>(TryGetPawnOwner());

	if (Chr)
	{
		Chr->SetRollInvincible(false);
		Chr->SetRollingState(false);
	}
}

void UPlayerAnimInstance::AnimNotify_SpawnGrenade()
{
	APlayerCharacter* Chr = Cast<APlayerCharacter>(TryGetPawnOwner());
	if (!Chr)
	{
		return;
	}

	Chr->SpawnGrenadeFromSocket();
}

void UPlayerAnimInstance::AnimNotify_GrenadeThrowEnd()
{
	APlayerCharacter* Chr = Cast<APlayerCharacter>(TryGetPawnOwner());
	if (!Chr)
	{
		return;
	}

	Chr->EndGrenadeThrow();
}

void UPlayerAnimInstance::AnimNotify_FootStep1()
{
	PlayFootStepSound(FootStepSound1);
}

void UPlayerAnimInstance::AnimNotify_FootStep2()
{
	PlayFootStepSound(FootStepSound2);
}

void UPlayerAnimInstance::AnimNotify_ShortAI_FootStep1()
{
	if (AShortRangeAICharacter* AICharacter = Cast<AShortRangeAICharacter>(TryGetPawnOwner()))
	{
		AICharacter->PlayFootStepSound(AICharacter->FootStepSound1);
		return;
	}

	if (ANAICharacter* AICharacter = Cast<ANAICharacter>(TryGetPawnOwner()))
	{
		AICharacter->PlayFootStepSound(AICharacter->FootStepSound1);
	}
}

void UPlayerAnimInstance::AnimNotify_ShortAI_FootStep2()
{
	if (AShortRangeAICharacter* AICharacter = Cast<AShortRangeAICharacter>(TryGetPawnOwner()))
	{
		AICharacter->PlayFootStepSound(AICharacter->FootStepSound2);
		return;
	}

	if (ANAICharacter* AICharacter = Cast<ANAICharacter>(TryGetPawnOwner()))
	{
		AICharacter->PlayFootStepSound(AICharacter->FootStepSound2);
	}
}

void UPlayerAnimInstance::AnimNotify_GrenadePin()
{
	if (!IsValid(PlayerChar))
	{
		return;
	}

	APawn* OwnerPawn = TryGetPawnOwner();
	if (!IsValid(OwnerPawn))
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		OwnerPawn,
		GrenadePinSound,
		OwnerPawn->GetActorLocation(),
		1.f,
		1.f,
		0.f,
		FootStepSoundAttenuation
	);
}

void UPlayerAnimInstance::AnimNotify_ChrKnifeSound_Implementation()
{
	if (AShortRangeAICharacter* AICharacter = Cast<AShortRangeAICharacter>(TryGetPawnOwner()))
	{
		AICharacter->PlayKnifeSound();
	}
}

void UPlayerAnimInstance::AnimNotify_MechAttack1_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	// 데미지 판정은 서버에서만
	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AMechBossAIController* AIController = Cast<AMechBossAIController>(AICharacter->GetController());
	if (!AIController)
	{
		return;
	}

	FVector Start = AICharacter->GetActorLocation();
	FVector End = Start + AICharacter->GetActorForwardVector() * AIController->AttackRange;
	FVector HalfSize = FVector(150.f, 40.f, 20.f);

	TArray<AActor*> ActorIgnores;
	ActorIgnores.Add(AICharacter);

	FHitResult HitResult;

	bool IsHit = UKismetSystemLibrary::BoxTraceSingleByProfile(GetWorld(), Start, End, HalfSize, FRotator(0.f, 0.f, 0.f), FName("Shoot"), false, ActorIgnores, EDrawDebugTrace::None, HitResult, true);

	if (IsHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// 같은 AI 계열은 공격하지 않음
		if (HitActor->IsA(AShortRangeAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ANAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ASpikanAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ADroneAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(AMechBossAICharacter::StaticClass()))
		{
			return;
		}

		// 데미지 주기
		UGameplayStatics::ApplyDamage(HitActor, AIController->AttackDamage, AIController, AICharacter, UDamageType::StaticClass());
	}

	// 2페이즈 전용 패턴
	if (!AICharacter->bIsPhase2)
	{
		return;
	}

	AICharacter->Server_StartLightningPattern(1);
}

void UPlayerAnimInstance::AnimNotify_MechAttack2_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	// 데미지 판정은 서버에서만
	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AMechBossAIController* AIController = Cast<AMechBossAIController>(AICharacter->GetController());
	if (!AIController)
	{
		return;
	}

	FVector Start = AICharacter->GetActorLocation();
	FVector End = Start + AICharacter->GetActorForwardVector() * AIController->AttackRange;
	FVector HalfSize = FVector(150.f, 40.f, 20.f);

	TArray<AActor*> ActorIgnores;
	ActorIgnores.Add(AICharacter);

	FHitResult HitResult;

	bool IsHit = UKismetSystemLibrary::BoxTraceSingleByProfile(GetWorld(), Start, End, HalfSize, FRotator(0.f, 0.f, 0.f), FName("Shoot"), false, ActorIgnores, EDrawDebugTrace::None, HitResult, true);

	if (IsHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// 같은 AI 계열은 공격하지 않음
		if (HitActor->IsA(AShortRangeAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ANAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ASpikanAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ADroneAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(AMechBossAICharacter::StaticClass()))
		{
			return;
		}

		// 데미지 주기
		UGameplayStatics::ApplyDamage(HitActor, AIController->AttackDamage, AIController, AICharacter, UDamageType::StaticClass());
	}

	// 2페이즈 전용 패턴
	if (!AICharacter->bIsPhase2)
	{
		return;
	}

	AICharacter->Server_StartLightningPattern(2);
}

void UPlayerAnimInstance::AnimNotify_MechAttackEnd_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AICharacter->ChangeTargetAfterAttack();
}

void UPlayerAnimInstance::AnimNotify_MechStartAttack6_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AICharacter->Server_BeginAttack6Mode();
	AICharacter->Server_StartAutoFire();
}

void UPlayerAnimInstance::AnimNotify_MechEndAttack6_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AICharacter->Server_EndAttack6Mode();
	AICharacter->Server_StopAutoFire();
	AICharacter->ChangeTargetAfterAttack();
}

void UPlayerAnimInstance::AnimNotify_MechFootStepSound_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->PlayFootStepSound();
	}
}

void UPlayerAnimInstance::AnimNotify_MechAttackSound_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->PlayAttackSound();
	}
}

void UPlayerAnimInstance::AnimNotify_MechReloadSound_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->PlayReloadSound();
	}
}

void UPlayerAnimInstance::AnimNotify_MechKnockSound_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->PlayKnockSound();
	}
}

void UPlayerAnimInstance::AnimNotify_MechDefaultAttack_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	// 데미지 판정은 서버에서만
	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AMechBossAIController* AIController = Cast<AMechBossAIController>(AICharacter->GetController());
	if (!AIController)
	{
		return;
	}

	FVector Start = AICharacter->GetActorLocation();
	FVector End = Start + AICharacter->GetActorForwardVector() * AIController->AttackRange;
	FVector HalfSize = FVector(150.f, 40.f, 20.f);

	TArray<AActor*> ActorIgnores;
	ActorIgnores.Add(AICharacter);

	FHitResult HitResult;

	bool IsHit = UKismetSystemLibrary::BoxTraceSingleByProfile(GetWorld(), Start, End, HalfSize, FRotator(0.f, 0.f, 0.f), FName("Shoot"), false, ActorIgnores, EDrawDebugTrace::None, HitResult, true);

	if (IsHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// 같은 AI 계열은 공격하지 않음
		if (HitActor->IsA(AShortRangeAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ANAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ASpikanAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ADroneAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(AMechBossAICharacter::StaticClass()))
		{
			return;
		}

		// 데미지 주기
		UGameplayStatics::ApplyDamage(HitActor, AIController->AttackDamage, AIController, AICharacter, UDamageType::StaticClass());
	}
}

void UPlayerAnimInstance::AnimNotify_MechAttack3_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	// 데미지 판정은 서버에서만
	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AMechBossAIController* AIController = Cast<AMechBossAIController>(AICharacter->GetController());
	if (!AIController)
	{
		return;
	}

	FVector Start = AICharacter->GetActorLocation();
	FVector End = Start + AICharacter->GetActorForwardVector() * AIController->AttackRange;
	FVector HalfSize = FVector(150.f, 40.f, 20.f);

	TArray<AActor*> ActorIgnores;
	ActorIgnores.Add(AICharacter);

	FHitResult HitResult;

	bool IsHit = UKismetSystemLibrary::BoxTraceSingleByProfile(GetWorld(), Start, End, HalfSize, FRotator(0.f, 0.f, 0.f), FName("Shoot"), false, ActorIgnores, EDrawDebugTrace::None, HitResult, true);

	if (IsHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// 같은 AI 계열은 공격하지 않음
		if (HitActor->IsA(AShortRangeAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ANAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ASpikanAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ADroneAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(AMechBossAICharacter::StaticClass()))
		{
			return;
		}

		// 데미지 주기
		UGameplayStatics::ApplyDamage(HitActor, AIController->AttackDamage, AIController, AICharacter, UDamageType::StaticClass());
	}

	// 2페이즈 전용 패턴
	if (!AICharacter->bIsPhase2)
	{
		return;
	}

	AICharacter->Server_StartLightningPattern(3);
}

void UPlayerAnimInstance::AnimNotify_MechAttack4_Implementation()
{
	AMechBossAICharacter* AICharacter = Cast<AMechBossAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	// 데미지 판정은 서버에서만
	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AMechBossAIController* AIController = Cast<AMechBossAIController>(AICharacter->GetController());
	if (!AIController)
	{
		return;
	}

	FVector Start = AICharacter->GetActorLocation();
	FVector End = Start + AICharacter->GetActorForwardVector() * AIController->AttackRange;
	FVector HalfSize = FVector(150.f, 40.f, 20.f);

	TArray<AActor*> ActorIgnores;
	ActorIgnores.Add(AICharacter);

	FHitResult HitResult;

	bool IsHit = UKismetSystemLibrary::BoxTraceSingleByProfile(GetWorld(), Start, End, HalfSize, FRotator(0.f, 0.f, 0.f), FName("Shoot"), false, ActorIgnores, EDrawDebugTrace::None, HitResult, true);

	if (IsHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// 같은 AI 계열은 공격하지 않음
		if (HitActor->IsA(AShortRangeAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ANAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ASpikanAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ADroneAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(AMechBossAICharacter::StaticClass()))
		{
			return;
		}

		// 데미지 주기
		UGameplayStatics::ApplyDamage(HitActor, AIController->AttackDamage, AIController, AICharacter, UDamageType::StaticClass());
	}
	
	// 2페이즈 전용 패턴
	if (!AICharacter->bIsPhase2)
	{
		return;
	}

	AICharacter->Server_SpawnAttack4DamageZones();
}

void UPlayerAnimInstance::AnimNotify_StartBreath_Implementation()
{
	ASpikanAICharacter* AICharacter = Cast<ASpikanAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->StartBreathEffect();
	}
}

void UPlayerAnimInstance::AnimNotify_EndBreath_Implementation()
{
	ASpikanAICharacter* AICharacter = Cast<ASpikanAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->StopBreathEffect();
	}
}

void UPlayerAnimInstance::AnimNotify_SpikanAttackSound_Implementation()
{
	ASpikanAICharacter* AICharacter = Cast<ASpikanAICharacter>(TryGetPawnOwner());
	if (AICharacter)
	{
		AICharacter->PlayAttackSound();
	}
}

void UPlayerAnimInstance::AnimNotify_ChrKnifeAttack_Implementation()
{
	AShortRangeAICharacter* AICharacter = Cast<AShortRangeAICharacter>(TryGetPawnOwner());
	if (!AICharacter)
	{
		return;
	}

	// 데미지 판정은 서버에서만
	if (!AICharacter->HasAuthority())
	{
		return;
	}

	AShortRangeAIController* AIController = Cast<AShortRangeAIController>(AICharacter->GetController());
	if (!AIController)
	{
		return;
	}

	FVector Start = AICharacter->GetActorLocation();
	FVector End = Start + AICharacter->GetActorForwardVector() * AIController->AttackRange;
	FVector HalfSize = FVector(20.f, 40.f, 20.f);

	TArray<AActor*> ActorIgnores;
	ActorIgnores.Add(AICharacter);

	FHitResult HitResult;

	bool IsHit = UKismetSystemLibrary::BoxTraceSingleByProfile(GetWorld(), Start, End, HalfSize, FRotator(0.f, 0.f, 0.f), FName("Shoot"), false, ActorIgnores, EDrawDebugTrace::None, HitResult, true);

	if (IsHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// 같은 AI 계열은 공격하지 않음
		if (HitActor->IsA(AShortRangeAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ANAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ASpikanAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(ADroneAICharacter::StaticClass()))
		{
			return;
		}

		if (HitActor->IsA(AMechBossAICharacter::StaticClass()))
		{
			return;
		}

		// 데미지 주기
		UGameplayStatics::ApplyDamage(HitActor, AIController->AttackDamage, AIController, AICharacter, UDamageType::StaticClass());
	}
}
