// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerController/NPlayerController_Hideout.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Blueprint/UserWidget.h"
#include "System/NCoopSubsystem.h"
#include "System/NHideoutLocalPlayerSubsystem.h"
#include "NPlayerState.h"
#include "NGameState.h"
#include "NHideoutRaidStartZone.h"
#include "PlayerCharacter.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/KismetMathLibrary.h"
#include "NHideoutModuleBase.h"
#include "System/NGameInstance_Neon.h"


ANPlayerController_Hideout::ANPlayerController_Hideout()
{
	bEnableClickEvents = false;
//	bEnableMouseOverEvents = true;
//	bShowMouseCursor = true;
	bReplicates = true;
}

void ANPlayerController_Hideout::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController()) return;

	RefreshCursorVisibilityForUIState();

	if (HideoutWidgetClass)
	{
		HideoutWidget = CreateWidget<UUserWidget>(this, HideoutWidgetClass);
		if (HideoutWidget)
		{
			HideoutWidget->AddToViewport();
		}
	}

	if (RaidStartLobbyWidgetClass)
	{
		RaidStartLobbyWidget = CreateWidget<UUserWidget>(this, RaidStartLobbyWidgetClass);
		if (RaidStartLobbyWidget)
		{
			RaidStartLobbyWidget->AddToViewport();
			RaidStartLobbyWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	/*UE_LOG(LogTemp, Log, TEXT("[PC_Hide]BeginPlay: PCName = %s NetMode = %d NetRole = %d"),
		*GetName(), (int32)GetNetMode(), (int32)GetLocalRole());*/
	//SetInitTimer();
	//RequestChangeGamePhase(ENGamePhase::Hideout);
	//UE_LOG(LogTemp, Warning, TEXT("PC BeginPlay"));
	//ServerUIUpdate();
}

void ANPlayerController_Hideout::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC) return;

	if (IA_Interact)
	{
		EIC->BindAction(IA_Interact, ETriggerEvent::Triggered, this, &ANPlayerController_Hideout::DebugFunc);
	}

	if (IA_OpenSteamInvite)
	{
		EIC->BindAction(IA_OpenSteamInvite, ETriggerEvent::Started, this, &ANPlayerController_Hideout::HandleSteamInviteInput);
	}

	//2026-02-19  하이드아웃 모듈 설치 임시 테스트용
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ANPlayerController_Hideout::HideOutBuildModule);
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ANPlayerController_Hideout::OnLeftClick);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ANPlayerController_Hideout::RotateLeft);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ANPlayerController_Hideout::RotateRight);
	//InputComponent->BindAction("Build", IE_Pressed, this, &ANPlayerController_Hideout::HideOutBuildModule);
	//InputComponent->BindAction("ConfirmBuild", IE_Pressed, this, &ANPlayerController_Hideout::ConfirmBuild);
	//InputComponent->BindAction(RotateLeftAction, ETriggerEvent::Triggered, this, &ThisClass::RotateLeft);
	//InputComponent->BindAction(RotateRightAction, ETriggerEvent::Triggered, this, &ThisClass::RotateRight);
}

bool ANPlayerController_Hideout::CanHandleMenuHotkeys() const
{
	return Super::CanHandleMenuHotkeys() && !bIsBuildMode;
}

void ANPlayerController_Hideout::RestoreGameIMC()
{
	Super::RestoreGameIMC();

	if (!IsLocalController())
	{
		return;
	}

	ApplyHideoutInteractiveInputMode();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HideoutInputModeRefreshHandle);
		World->GetTimerManager().SetTimerForNextTick(this, &ANPlayerController_Hideout::ApplyHideoutInteractiveInputModeDeferred);
	}
}

void ANPlayerController_Hideout::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (!IsLocalController()) return;

	if (!bCompleteInit)
	{
		bCompleteInit = Request_RegisterHideoutData();
	}
}

void ANPlayerController_Hideout::ApplyHideoutInteractiveInputMode()
{
	FInputModeGameOnly InputMode;
	InputMode.SetConsumeCaptureMouseDown(false);
	SetInputMode(InputMode);

	SetShowMouseCursor(false);
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	//FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
	FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::WindowActivate);

	UE_LOG(LogTemp, Log, TEXT("[HideoutPC]ApplyHideoutInteractiveInputMode: ShowCursor=%d ClickEvents=%d"),
		bShowMouseCursor ? 1 : 0,
		bEnableClickEvents ? 1 : 0);
}

void ANPlayerController_Hideout::ApplyHideoutInteractiveInputModeDeferred()
{
	RefreshCursorVisibilityForUIState();
}

void ANPlayerController_Hideout::ApplyCursorHiddenInputMode()
{
	ApplyHideoutInteractiveInputMode();
}

void ANPlayerController_Hideout::ApplyCursorVisibleInputMode()
{
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	SetShowMouseCursor(true);
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	UE_LOG(LogTemp, Log, TEXT("[HideoutPC]ApplyCursorVisibleInputMode: ShowCursor=%d ClickEvents=%d"),
		bShowMouseCursor ? 1 : 0,
		bEnableClickEvents ? 1 : 0);
}

void ANPlayerController_Hideout::DebugFunc()
{
	if (!IsLocalController()) return;

	ANGameState* gs = GetWorld()->GetGameState<ANGameState>();
	if (!gs) return;

	gs->TestFunc();
}

bool ANPlayerController_Hideout::Request_RegisterHideoutData()
{
	ANPlayerState* ps = GetPlayerState<ANPlayerState>();
	if (ps)
	{
		Server_RegisterHideoutData();
		return true;
	}

	return false;
}

void ANPlayerController_Hideout::Server_RegisterHideoutData_Implementation()
{
	if (!HasAuthority()) return;

	UGameInstance* gi = GetGameInstance();
	if (!gi) return;

	UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
	if (!cs) return;

	UWorld* world = GetWorld();
	if (!world) return;

	ANGameState* gs = world->GetGameState<ANGameState>();
	if (!gs) return;

	const TArray<FPlayerProfileData>& mHideoutData = cs->GetAllPlayerDatas();
	for (auto player : gs->PlayerArray)
	{
		ANPlayerController_Hideout* PC = Cast<ANPlayerController_Hideout>(player->GetPlayerController());
		if (PC)
		{
			PC->Client_RegisterHideoutData(mHideoutData);
		}
	}
}

void ANPlayerController_Hideout::Client_RegisterHideoutData_Implementation(const TArray<FPlayerProfileData>& p_HideoutDatas)
{
	UGameInstance* gi = GetGameInstance();
	if (!gi) return;

	UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
	if (!cs) return;

	for (int i = 0; i < p_HideoutDatas.Num(); i++)
	{
		FPlayerProfileData data = p_HideoutDatas[i];
		cs->AddPlayerProfile(data);

	}

	OnUpdateReadyChanged.Broadcast(p_HideoutDatas);
}

void ANPlayerController_Hideout::Request_SetReady(bool p_bIsReady)
{
	UGameInstance* gi = GetGameInstance();
	if (!gi) return;

	UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
	if (!cs) return;

	ANPlayerState* ps = GetPlayerState<ANPlayerState>();
	if (!ps) return;


	//서버 데이터 변경
	Server_SetReady(p_bIsReady);
}

void ANPlayerController_Hideout::Request_OpenSteamInviteOverlay()
{
	if (!IsLocalController())
	{
		return;
	}

	if (!HasAuthority())
	{
		OnHideoutInviteStatusChanged.Broadcast(TEXT("Host only."));
		return;
	}

	UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance());
	if (!GI)
	{
		OnHideoutInviteStatusChanged.Broadcast(TEXT("Invite unavailable."));
		return;
	}

	if (GI->OpenSessionInviteOverlay())
	{
		OnHideoutInviteStatusChanged.Broadcast(TEXT("Steam invite opened."));
	}
	else
	{
		OnHideoutInviteStatusChanged.Broadcast(TEXT("Failed to open Steam invite."));
	}
}

void ANPlayerController_Hideout::Server_SpawnHideoutModule_Implementation(FVector Location, FRotator Rotation)
{
	if (!HasAuthority())
		return;
	
	//Spawn할때 사용할 설정 구조체
	FActorSpawnParameters Params;

	Params.Owner = this;

	//스폰 위치에 충돌이 있을땐 살짝 밀어서 스폰
	Params.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	//해당 지점에 원본 액터 스폰
	GetWorld()->SpawnActor<ANHideoutModuleBase>(HideOutModuleClass, Location, Rotation, Params);

}

void ANPlayerController_Hideout::HandleSteamInviteInput()
{
	Request_OpenSteamInviteOverlay();
}

//하이드아웃 설치 모드 
void ANPlayerController_Hideout::HideOutBuildModule()
{

	if (!HasAuthority())
		return;

	ANPlayerState* PS = GetPlayerState<ANPlayerState>();
	if (!PS)
		return;

	UNInventoryComponent* InVentoryComponent = PS->Inventory;
	if (!InVentoryComponent)
		return;

	//임시로 나무,돌 갯수 정하기
	const int32 NeedWood = 10;
	const int32 NeedStone = 5;

	
	if (!HasEnoughItem(TEXT("item_Wood"), NeedWood) ||
		!HasEnoughItem(TEXT("item_Stone"), NeedStone))
	{
		UE_LOG(LogTemp, Warning, TEXT("Not Enough Item - Can't Build"));
		return;
	}
	// 상태 토글
	bIsBuildMode = !bIsBuildMode;

	if (bIsBuildMode)
	{
		// 설치 모드 시작
		if (!HideOutPreviewClass) return;

		FActorSpawnParameters Params;
		Params.Owner = this;

		HideOutPreview = GetWorld()->SpawnActor<ANHideOutPreviewBase>(
			HideOutPreviewClass,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			Params);
	}
	else
	{
		// 설치 모드 종료
		if (HideOutPreview)
		{
			HideOutPreview->Destroy();
			HideOutPreview = nullptr;
		}
	}

}

void ANPlayerController_Hideout::SelectModule()
{
	if (!HasAuthority())
		return;

	FHitResult Hit;
	GetHitResultUnderCursor(ECC_Visibility, false, Hit);

	if (!Hit.GetActor()) return;

	if (ANHideoutModuleBase* Module = Cast<ANHideoutModuleBase>(Hit.GetActor()))
	{
		ReLocateMode(Module);
	}
}
bool ANPlayerController_Hideout::HasEnoughItem(FName DefId, int32 RequiredQuantity)
{
	//Player 인벤토리 가져오기
	ANPlayerState* 
		PS = GetPlayerState<ANPlayerState>();

	if (!PS)
		return false;

	UNInventoryComponent* InVentoryComponent = PS->Inventory;

	if (!InVentoryComponent)
		return false;

	int32 Total = 0;
	for (const FItemSlot& Slot : InVentoryComponent->Slots)
	{
		if (!Slot.IsEmpty() && Slot.Item.DefId == DefId)
		{
			Total += Slot.Item.Quantity;
		}
	}

	return Total >= RequiredQuantity;
}

bool ANPlayerController_Hideout::UseItem(FName DefId, int32 QuantityToUse)
{
	if (!HasAuthority())
		return false;

	//Player 인벤토리 가져오기
	ANPlayerState* PS = GetPlayerState<ANPlayerState>();

	if (!PS)
		return false;

	UNInventoryComponent* InVentoryComponent = PS->Inventory;

	if (!InVentoryComponent)
		return false;

	int32 Remaining = QuantityToUse;

	for (FItemSlot& Slot : InVentoryComponent->Slots)
	{
		if (!Slot.IsEmpty() && Slot.Item.DefId == DefId)
		{
			int32 Deduct = FMath::Min(Slot.Item.Quantity, Remaining);

			Slot.Item.Quantity -= Deduct;
			Remaining -= Deduct;

			if (Slot.Item.Quantity <= 0)
			{
				Slot.Clear();
			}

			if (Remaining <= 0)
				break;
		}
	}

	if (Remaining > 0)
		return false;

	InVentoryComponent->OnUpdateInvenUI.Broadcast(); // UI 갱신용
	return true;
}

void ANPlayerController_Hideout::OnLeftClick()
{
	if (bIsBuildMode)
	{
		//모듈 설치
		ConfirmBuild();
	}
	else
	{
		//설치한 모듈 이동시키기
		SelectModule();
	}
}
//설치 모드에서 프리뷰 상태에서 설치 확정
void ANPlayerController_Hideout::ConfirmBuild()
{
	if (!HideOutPreview) 
		return;

	//필요 재료 갯수
	if (!HasEnoughItem(TEXT("item_Wood"), 10) ||
		!HasEnoughItem(TEXT("item_Stone"), 5))
	{
		return;
	} 
	else
	{
		//재료 소모 갯수
		UseItem(TEXT("item_Wood"), 10);
		UseItem(TEXT("item_Stone"), 5);

	}

	if (HideOutPreview->bCanBuild)
	{
		Server_SpawnHideoutModule(
			HideOutPreview->GetActorLocation(),
			HideOutPreview->GetActorRotation());

		HideOutPreview->Destroy();
		HideOutPreview = nullptr;

		bIsBuildMode = false;
	}

}

//프리뷰 회전시키는 함수
void ANPlayerController_Hideout::RotatePreview(float Direction)
{
	if (HideOutPreview)
	{
		HideOutPreview->RotatePreview(Direction);
	}


}

void ANPlayerController_Hideout::RotateLeft()
{
	if (!bIsBuildMode)
	{
		return;
	}

	RotatePreview(-1.f);
}

void ANPlayerController_Hideout::RotateRight()
{
	if (!bIsBuildMode)
	{
		return;
	}

	RotatePreview(1.f);
}

void ANPlayerController_Hideout::ReLocateMode(ANHideoutModuleBase* TargetModule)
{

	if (!TargetModule) 
		return;

	// 기존 모듈 클래스 저장
	TSubclassOf<ANHideoutModuleBase> MoveClass = TargetModule->GetClass();


	FVector OldLocation = TargetModule->GetActorLocation();
	FRotator OldRotation = TargetModule->GetActorRotation();

	// 기존 액터 제거
	TargetModule->SetActorHiddenInGame(true);
	TargetModule->SetActorEnableCollision(false);

	bIsBuildMode = true;

	FActorSpawnParameters Params;
	Params.Owner = this;

	HideOutPreview = GetWorld()->SpawnActor<ANHideOutPreviewBase>(
		HideOutPreviewClass,
		OldLocation,
		OldRotation,
		Params
	);
}

void ANPlayerController_Hideout::Server_SetReady_Implementation(bool p_bIsReady)
{
	UGameInstance* gi = GetGameInstance();
	if (!gi) return;

	UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
	if (!cs) return;

	ANPlayerState* ps = GetPlayerState<ANPlayerState>();
	if (!ps) return;

	UWorld* world = GetWorld();
	if (!world) return;

	ANGameState* gs = world->GetGameState<ANGameState>();
	if (!gs) return;

	cs->SetReady(ps->GetLocalPlayerId(), p_bIsReady);
	ps->SetIsReady(p_bIsReady);

	const TArray<FPlayerProfileData>& mHideoutData = cs->GetAllPlayerDatas();

	for (auto player : gs->PlayerArray)
	{
		ANPlayerController_Hideout* PC = Cast<ANPlayerController_Hideout>(player->GetPlayerController());
		if (PC)
		{
			PC->Client_SetReady(mHideoutData);
		}
	}
}


void ANPlayerController_Hideout::Client_SetReady_Implementation(const TArray<FPlayerProfileData>& p_HideoutDatas)
{
	UGameInstance* gi = GetGameInstance();
	if (!gi) return;

	UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
	if (!cs) return;

	for (int i = 0; i < p_HideoutDatas.Num(); i++)
	{
		FPlayerProfileData data = p_HideoutDatas[i];
		cs->SetReady(data.PlayerId, data.bIsReady);
	}

	ANPlayerState* ps = GetPlayerState<ANPlayerState>();
	if (!ps) return;

	OnUpdateReadyChanged.Broadcast(p_HideoutDatas);
}

void ANPlayerController_Hideout::Client_OpenRaidStartLobby_Implementation(ANHideoutRaidStartZone* RaidStartZone, const FHideoutRaidLobbySnapshot& Snapshot)
{
	SetCursorUIReason(ECursorUIReason::RaidStartLobby, true);
	const FString ZoneName = RaidStartZone ? RaidStartZone->GetName() : TEXT("None");
	UE_LOG(LogTemp, Log,
		TEXT("[HideoutPC]Client_OpenRaidStartLobby: Zone=%s RaidId=%s Players=%d"),
		*ZoneName,
		*Snapshot.RaidId.ToString(),
		Snapshot.Players.Num());
	OnOpenRaidStartLobby.Broadcast(RaidStartZone);
	OnUpdateRaidStartLobby.Broadcast(Snapshot);
}

void ANPlayerController_Hideout::Client_UpdateRaidStartLobby_Implementation(const FHideoutRaidLobbySnapshot& Snapshot)
{
	const FString ZoneName = Snapshot.Zone ? Snapshot.Zone->GetName() : TEXT("None");
	UE_LOG(LogTemp, Log,
		TEXT("[HideoutPC]Client_UpdateRaidStartLobby: Zone=%s RaidId=%s Players=%d"),
		*ZoneName,
		*Snapshot.RaidId.ToString(),
		Snapshot.Players.Num());
	OnUpdateRaidStartLobby.Broadcast(Snapshot);
}

void ANPlayerController_Hideout::Client_CloseRaidStartLobby_Implementation(ANHideoutRaidStartZone* RaidStartZone)
{
	SetCursorUIReason(ECursorUIReason::RaidStartLobby, false);
	const FString ZoneName = RaidStartZone ? RaidStartZone->GetName() : TEXT("None");
	UE_LOG(LogTemp, Log,
		TEXT("[HideoutPC]Client_CloseRaidStartLobby: Zone=%s"),
		*ZoneName);
	OnCloseRaidStartLobby.Broadcast(RaidStartZone);
}
