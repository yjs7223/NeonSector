// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "PlayerAnimInstance.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(PlayerCharacterAnimInst, Log, All);

/**
 * 
 */
UCLASS()
class PROJECT_N_API UPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	// Actor에 BeginPlay에 해당하는 초기화 함수
	virtual void NativeInitializeAnimation() override;

	// Actor에 Tick에 해당하는 함수 (매 프레임 업데이트 로직 구현)
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(BlueprintReadWrite, Category = "Animation")
	TObjectPtr<class ACharacter> PlayerCharacter;

	UPROPERTY(BlueprintReadWrite, Category = "WeaponAnim")
	class APlayerCharacter* PlayerChar = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Animation")
	float Speed;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	float ForwardSpeed;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	float RightSpeed;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bHasRifle = false;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bHasPistol = false;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bHasShotgun = false;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bHasSniper = false;

	UPROPERTY(BlueprintReadWrite)
	class AGunActor* GunActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound|Footstep")
	class USoundCue* FootStepSound1 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound|Footstep")
	class USoundCue* FootStepSound2 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound|Footstep")
	class USoundAttenuation* FootStepSoundAttenuation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound|Footstep")
	float FootStepVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound|Footstep")
	float FootStepPitch = 1.f;

	void PlayFootStepSound(class USoundCue* FootStepSound);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound|Grenade")
	class USoundCue* GrenadePinSound = nullptr;

public:
	// 외부에서 호출용
	UFUNCTION(BlueprintCallable)
	void SetWeaponType(EWeaponType NewType);

	// 노티파이
	// 캐릭터 장착
	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrStartEquip();
	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrEndEquip();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrStartReload();
	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrEndReload();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrDeath();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrStartRolling();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_ChrEndRolling();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_SpawnGrenade();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_GrenadeThrowEnd();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_FootStep1();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_FootStep2();

	UFUNCTION(BlueprintCallable, Category = "ChrAIAnim")
	void AnimNotify_ShortAI_FootStep1();

	UFUNCTION(BlueprintCallable, Category = "ChrAIAnim")
	void AnimNotify_ShortAI_FootStep2();

	UFUNCTION(BlueprintCallable, Category = "ChrAnim")
	void AnimNotify_GrenadePin();

public:
	// 근접 AI 공격
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ChrAIAnim")
	void AnimNotify_ChrKnifeAttack();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ChrAIAnim")
	void AnimNotify_ChrKnifeSound();

public:
	// 스피칸
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpikanAnim")
	void AnimNotify_StartBreath();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpikanAnim")
	void AnimNotify_EndBreath();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpikanAnim")
	void AnimNotify_SpikanAttackSound();

public:
	// 메크 보스
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechDefaultAttack();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechAttackEnd();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechAttack1();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechAttack2();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechAttack3();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechAttack4();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechStartAttack6();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechEndAttack6();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechFootStepSound();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechAttackSound();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechReloadSound();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MechBossAnim")
	void AnimNotify_MechKnockSound();
};
