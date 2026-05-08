// Fill out your copyright notice in the Description page of Project Settings.


#include "NCharacter_Player.h"

#include "Net/UnrealNetwork.h"
#include "Camera/CameraComponent.h"
#include "NControlPanel.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"


// Sets default values
ANCharacter_Player::ANCharacter_Player()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

    bReplicates = true;
    SetReplicateMovement(true);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    CameraBoom->TargetArmLength = 1000.0f;
    CameraBoom->bUsePawnControlRotation = false;
    CameraBoom->bInheritPitch = false;
    CameraBoom->bInheritYaw = false;
    CameraBoom->bInheritRoll = false;
    CameraBoom->SetRelativeRotation(FRotator(-58.f, 45.f, 0.f)); // 쿼터뷰 고정

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);

    
    bUseControllerRotationYaw = false;
    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->bOrientRotationToMovement = false;
        Move->bUseControllerDesiredRotation = false;
        Move->MaxWalkSpeed = WalkSpeed;
        
    }
}

// Called when the game starts or when spawned
void ANCharacter_Player::BeginPlay()
{
    Super::BeginPlay();

    //2026-02-04 입력 매핑 컨텍스트 사용 시 반드시 필요함.
    APlayerController* PlayerController = Cast<APlayerController>(Controller);

    if (IsValid(PlayerController))
    {
        UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());
        if (IsValid(InputSubsystem) && DefaultMappingContext)
        {
            InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
        }

    }

}

// Called every frame
void ANCharacter_Player::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    //InterpAimYaw(DeltaTime);
}

// Called to bind functionality to input
void ANCharacter_Player::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

    //2026-02-04 상호작용 추가
    UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (EnhancedInputComponent)
    {
        if (IsValid(InteractAction))
        {
            EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ANCharacter_Player::InputInteract);
        }
    }
}

//2026-02-04 상호작용 키 작동 시 여기서 실행시키면 됨
void ANCharacter_Player::InputInteract()
{


    //상호작용 상태가 아니라면 리턴
    if (!bCanInteract) return;

    //컨트롤 패널 상호작용
    if (ControlPanel)
    {
        ServerUseControlPanel(ControlPanel);
    }
}

//2026-02-04 패널 상호작용 
void ANCharacter_Player::ServerUseControlPanel_Implementation(ANControlPanel* Panel)
{

    if (!Panel) return;


  //   if (Panel)
  //      Panel->ActivatePanel();
}

void ANCharacter_Player::SendAimYaw(float AimYawDeg)
{
    const float Y = FRotator::NormalizeAxis(AimYawDeg);

    // 1) 로컬 즉시 회전(요구사항)
    if (IsLocallyControlled())
    {
        FRotator R = GetActorRotation();
        R.Yaw = Y;
        SetActorRotation(R);
    }

    // 2) 전송 제한(선택)
    const float DeltaSeconds = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f;
    SendAcc += DeltaSeconds;
    if (SendAcc < SendInterval) return;
    SendAcc = 0.f;

    const float Delta = FMath::Abs(FRotator::NormalizeAxis(Y - LastSentYaw));
    if (Delta < MinSendAngleDelta) return;
    LastSentYaw = Y;

    const uint16 Packed = PackYawToUInt16(Y);

    // 3) 서버로 전달(호스트는 서버라서 바로 배포 경로로)
    if (HasAuthority())
    {
        MulticastSetAimYawPacked(Packed);
    }
    else
    {
        ServerSetAimYawPacked(Packed);
    }
}

void ANCharacter_Player::ServerSetAimYawPacked_Implementation(uint16 PackedYaw)
{
    //클라에서 서버로 요청 -> 서버에서 값 확인 -> 모든 클라로 변경된값 전체 브로드캐스트
    const float Yaw = FRotator::NormalizeAxis(UnpackYawFromUInt16(PackedYaw));
    const uint16 CleanPacked = PackYawToUInt16(Yaw);

    MulticastSetAimYawPacked(CleanPacked);
}

void ANCharacter_Player::MulticastSetAimYawPacked_Implementation(uint16 PackedYaw)
{
    // 로컬(본인)은 이미 입력대로 즉시 회전했으니 되돌아온 값으로 덮지 않음
    if (IsLocallyControlled())
        return;

    const float Yaw = UnpackYawFromUInt16(PackedYaw);
    SetTargetAimYaw(Yaw);
}

void ANCharacter_Player::SetTargetAimYaw(float NewYaw)
{
    TargetAimYaw = FRotator::NormalizeAxis(NewYaw);

    FRotator R = GetActorRotation();
    R.Yaw = TargetAimYaw;
    SetActorRotation(R);
}


void ANCharacter_Player::InterpAimYaw(float DeltaSeconds)
{
    CurrentAimYaw = FMath::FixedTurn(
        CurrentAimYaw,
        TargetAimYaw,
        AimInterpSpeed * 90.f * DeltaSeconds
    );

    FRotator R = GetActorRotation();
    R.Yaw = CurrentAimYaw;
    SetActorRotation(R);
}

void ANCharacter_Player::Input_Move(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    if (Axis.IsNearlyZero()) return;

    FVector xa = { 1.0f,1.0f,0.0f };
    FVector ya = { -1.0f,1.0f,0.0f };
    AddMovementInput(ya, Axis.Y);
    AddMovementInput(xa, Axis.X);
}

void ANCharacter_Player::Input_SprintPressed()
{
    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->MaxWalkSpeed = SprintSpeed;
    }
}

void ANCharacter_Player::Input_SprintReleased()
{
    if (UCharacterMovementComponent* Move = GetCharacterMovement())
    {
        Move->MaxWalkSpeed = WalkSpeed;
    }
}

uint16 ANCharacter_Player::PackYawToUInt16(float YawDeg)
{
    const float Y = FRotator::NormalizeAxis(YawDeg); // -180~180
    const float N = (Y + 180.f) / 360.f;            // 0~1
    return (uint16)FMath::RoundToInt(N * 65535.f);
}

float ANCharacter_Player::UnpackYawFromUInt16(uint16 Packed)
{
    const float N = (float)Packed / 65535.f;
    return (N * 360.f) - 180.f;
}
