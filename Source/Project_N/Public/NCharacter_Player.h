// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "NCharacter_Player.generated.h"

class USpringArmComponent;
class UCameraComponent;

UCLASS()
class PROJECT_N_API ANCharacter_Player : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ANCharacter_Player();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
   

	//2026-02-04 상호작용 시 실행
	void InputInteract();
	//2026-02-04 패널 상호 작용 여부 함수
	UPROPERTY(BlueprintReadWrite, Category = "Interact")
	bool bCanInteract = false;

	//2026-02-04 패널 추가
	UPROPERTY(BlueprintReadWrite, Category = "Interact")
	TObjectPtr<ANControlPanel> ControlPanel;

	//Input 관련
	//Input Mapping Context IMC
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Input")
	class UInputMappingContext* DefaultMappingContext;

	//InputAction
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Input")
	class UInputAction* InteractAction;
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	//2026-02-04 컨트롤 패널 사용
	UFUNCTION(Server, Reliable)
	void ServerUseControlPanel(ANControlPanel* Panel);
private:
	//컴포넌드
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> FollowCamera;

	//회전값 변수
	float TargetAimYaw = 0.f; // 수신된 목표 yaw
	float CurrentAimYaw = 0.f; // 보간 적용 중인 yaw

	//보간 속도
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Aim")
	float AimInterpSpeed = 6.f;

	// 전송 제한 체크
	float SendAcc = 0.f;

	//전송 간격
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Aim")
	float SendInterval = 0.05f; // 20Hz

	//최소 이동 회전값
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Aim")
	float MinSendAngleDelta = 1.0f;

	//마지막 전송된 회전값 (최소값 계산용)
	float LastSentYaw = 0.f;

	//걷기, 달리기 속도
	float WalkSpeed = 450.f;
	float SprintSpeed = 650.f;

public:
	// 로컬 입력 처리: 즉시 반영 + 서버 전송(내부에서 HasAuthority 분기)
	void SendAimYaw(float AimYawDeg);
	
	// yaw 저장(원격용)
	void SetTargetAimYaw(float NewYaw);

	// 원격으로 받은 회전값 보간함수
	void InterpAimYaw(float DeltaSeconds);

	//입력 대응 함수
	void Input_Move(const FInputActionValue& Value);
	void Input_SprintPressed();
	void Input_SprintReleased();

private:
	// ===== RPC ===== 
	//클라에서 호출
	UFUNCTION(Server, Reliable)
	void ServerSetAimYawPacked(uint16 PackedYaw);

	//호스트가 전파
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetAimYawPacked(uint16 PackedYaw);

	//패킹 유틸
	static uint16 PackYawToUInt16(float YawDeg);
	static float  UnpackYawFromUInt16(uint16 Packed);
};
