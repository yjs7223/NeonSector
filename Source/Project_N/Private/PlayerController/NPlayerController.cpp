#include "PlayerController/NPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "NCharacter_Player.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Blueprint/UserWidget.h"
#include "System/NCoopSubsystem.h"
#include "NPlayerState.h"
#include "NGameState.h"
#include "NSaveGame_Profile.h"
#include "Kismet/GameplayStatics.h"
#include "NInventoryComponent.h"
#include "PlayerCharacter.h"
#include "System/ItemDefinitionSubsystem.h"
#include "System/ItemManagementSubsystem.h"
#include "System/NGameInstance_Neon.h"
#include "GameFramework/GameStateBase.h"
#include "Framework/Application/SlateApplication.h"
#include "System/QuestManagementSubsystem.h"
#include "Modules/ModuleManager.h"


ANPlayerController::ANPlayerController()
{
    bShowMouseCursor = false;
    bReplicates = true;
    DefaultMouseCursor = EMouseCursor::Default;
}

void ANPlayerController::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();
    TryInitializeOwnedPlayerState();
    LogCursorState(TEXT("BeginPlay"));
}

void ANPlayerController::BeginPlay()
{
    Super::BeginPlay();

    //델리게이트 연결
    OnOpenQuestUI.AddUObject(this, &ANPlayerController::HandleOpenQuestUI);

    if (!IsLocalController()) return;

    if (ULocalPlayer* LP = GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsys =
            LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (IMC_Player)
            {
                Subsys->AddMappingContext(IMC_Player, 0);
            }
        }
    }

    /*if (RaidDebugHUDClass)
    {
        RaidDebugHUD = CreateWidget<UUserWidget>(this, RaidDebugHUDClass);
        if (RaidDebugHUD)
        {
            RaidDebugHUD->AddToViewport(1000);
        }
    }*/

    ACharacter* C = GetCharacter();
    if (C)
    {
        APlayerCharacter* PCChar = Cast<APlayerCharacter>(GetCharacter());
        if (PCChar)
        {
            IMC_Character = PCChar->CharacterMappingContext;
            if (IMC_Character)
            {
                UE_LOG(LogTemp, Log, TEXT("[PC]BeginPlay: IMC_Character Assigned"));
            }
            else
            {
                UE_LOG(LogTemp, Log, TEXT("[PC]BeginPlay: IMC_Character Not Assigned"));
            }
        }
    }

    TryInitializeOwnedPlayerState();
    LogCursorState(TEXT("BeginPlay"));
}

void ANPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (!IsLocalController()) return;

    RefreshCursorVisibilityForUIState();

    TryInitializeOwnedPlayerState();
    LogCursorState(TEXT("OnPossess"));
}

void ANPlayerController::PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel)
{
    Super::PreClientTravel(PendingURL, TravelType, bIsSeamlessTravel);

    if (!IsLocalController())
    {
        return;
    }

    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        if (GI->ConsumeSuppressedClientTravelLoading())
        {
            return;
        }

        GI->StartClientTravelLoading(PendingURL);
    }
}

void ANPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);

    if (!IsLocalController()) return;

    // Direct-connect joins can arrive before the local profile key is ready.
    // Keep retrying owned PlayerState initialization until the request succeeds.
    TryInitializeOwnedPlayerState();

    DetectUnexpectedCursorStateChange();
    UpdateAimYaw(DeltaTime);
}

void ANPlayerController::ShowGlobalMessage(const FString& InMessage)
{
    if (!IsLocalController() || InMessage.IsEmpty())
    {
        return;
    }

    OnShowGlobalMessage.Broadcast(InMessage);
}

void ANPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
    if (!EIC) return;

    if (IA_Move)
    {
        //EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ANPlayerController::OnMove);
    }

    if (IA_Sprint)
    {
        //EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &ANPlayerController::OnSprintPressed);
        //EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &ANPlayerController::OnSprintReleased);
    }

    if (IA_OpenInven)
    {
        // 인벤토리 토글은 M/C와 동일하게 raw key 바인딩만 사용한다.
    }

    if (IA_CloseInven)
    {
        // 인벤토리 토글은 M/C와 동일하게 raw key 바인딩만 사용한다.
    }

    if (IA_UseItem)
    {
        // EIC->BindAction(IA_UseItem, ETriggerEvent::Started, this, &ANPlayerController::Request_UseSelectedItem);
    }

    if (IA_QuickSlot1)
    {
        EIC->BindAction(IA_QuickSlot1, ETriggerEvent::Started, this, &ANPlayerController::UseQuickSlot0);
    }

    if (IA_QuickSlot2)
    {
        EIC->BindAction(IA_QuickSlot2, ETriggerEvent::Started, this, &ANPlayerController::UseQuickSlot1);
    }

    if (IA_QuickSlot3)
    {
        EIC->BindAction(IA_QuickSlot3, ETriggerEvent::Started, this, &ANPlayerController::UseQuickSlot2);
    }

    if (IA_QuickSlot4)
    {
        EIC->BindAction(IA_QuickSlot4, ETriggerEvent::Started, this, &ANPlayerController::UseQuickSlot3);
    }

    if (IA_OpenMap)
    {
        // M/C 토글은 raw key 바인딩으로 통일
    }

    if (IA_CloseMap)
    {
        // Character/MenuRoot 토글은 raw key와 Escape 경로만 사용
    }

    if (IA_OpenCharacter)
    {
        // M/C 토글은 raw key 바인딩으로 통일
    }

    if (IA_CloseCharacter)
    {
        // Character/MenuRoot 토글은 raw key와 Escape 경로만 사용
    }

    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ANPlayerController::ToggleCharacterUI);
        InputComponent->BindKey(EKeys::M, IE_Pressed, this, &ANPlayerController::ToggleMapUI);
        InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ANPlayerController::ToggleQuestUI);
        InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ANPlayerController::ToggleInventoryMenu);
        InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANPlayerController::HandleEscapeMenuHotkey);
    }
}

ANCharacter_Player* ANPlayerController::GetPlayerCharacter() const
{
    return Cast<ANCharacter_Player>(GetPawn());
}

void ANPlayerController::ToggleGodMode()
{
    if (!IsLocalController())
    {
        return;
    }

    if (APlayerCharacter* PlayerChr = Cast<APlayerCharacter>(GetPawn()))
    {
        PlayerChr->ToggleDevGodMode();
    }
}

void ANPlayerController::OnMove(const FInputActionValue& Value)
{
    if (!IsLocalController()) return;

    if (ANCharacter_Player* Ch = GetPlayerCharacter())
    {
        Ch->Input_Move(Value);
    }
}

void ANPlayerController::OnSprintPressed()
{
    if (!IsLocalController()) return;

    if (ANCharacter_Player* Ch = GetPlayerCharacter())
    {
        Ch->Input_SprintPressed();
    }
}

void ANPlayerController::OnSprintReleased()
{
    if (!IsLocalController()) return;

    if (ANCharacter_Player* Ch = GetPlayerCharacter())
    {
        Ch->Input_SprintReleased();
    }
}

void ANPlayerController::UpdateAimYaw(float DeltaTime)
{
    ANCharacter_Player* Ch = Cast<ANCharacter_Player>(GetPawn());
    if (!Ch) return;

    FHitResult Hit;
    if (!GetHitResultUnderCursorByChannel(
        UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit))
        return;

    const FVector From = Ch->GetActorLocation();
    FVector To = Hit.ImpactPoint;
    To.Z = From.Z;

    FVector Dir = To - From;
    if (Dir.IsNearlyZero())
        return;

    const float AimYaw = Dir.Rotation().Yaw;
    Ch->SendAimYaw(AimYaw);
}

void ANPlayerController::TryInitializeOwnedPlayerState()
{
    if (!IsLocalController())
    {
        return;
    }

    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS)
    {
        return;
    }

    PS->Request_InitializePlayerData();
}

void ANPlayerController::UseQuickSlot0()
{
    HandleQuickSlotInput(0);
}

void ANPlayerController::UseQuickSlot1()
{
    HandleQuickSlotInput(1);
}

void ANPlayerController::UseQuickSlot2()
{
    HandleQuickSlotInput(2);
}

void ANPlayerController::UseQuickSlot3()
{
    HandleQuickSlotInput(3);
}

void ANPlayerController::HandleQuickSlotInput(int32 QuickSlotIndex)
{
    if (OnQuickSlotUseRequested.IsBound() && OnQuickSlotUseRequested.Execute(QuickSlotIndex))
    {
        return;
    }

    Request_UseQuickSlot(QuickSlotIndex);
}

bool ANPlayerController::TryUseInventoryItemAtIndex_Server(int32 InventoryIndex)
{
    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS || !PS->Inventory || !PS->Inventory->IsValidSlotIndex(InventoryIndex))
    {
        return false;
    }

    APlayerCharacter* PChar = Cast<APlayerCharacter>(GetCharacter());
    if (!PChar) return false;

    UItemDefinitionSubsystem* IDS = GetGameInstance()->GetSubsystem<UItemDefinitionSubsystem>();
    if (!IDS) return false;

    FItemSlot Slot = PS->Inventory->Slots[InventoryIndex];
    const UNItemDefinition* Item = IDS->FindItemDefinition(Slot.GetDefId());
    if (!Item)
    {
        return false;
    }

    float Amount = Item->ItemUseValue;

    switch (Item->UsableType)
    {
    case ENUsableType::HpRecover:
        PChar->Server_RecoverHP(Amount);
        break;
    case ENUsableType::ShieldRecover:
        PChar->Server_RecoverShield(Amount);
        break;
    case ENUsableType::ShieldRegenRate:
        PChar->Server_IncreaseShieldRegenRate(Amount);
        break;
    case ENUsableType::StRecover:
        PChar->Server_RecoverStamina(Amount);
        break;
    case ENUsableType::StRegenRate:
        PChar->Server_IncreaseStaminaRegenRate(Amount);
        break;
    default:
        return false;
    }

    PS->Request_RemoveItemBySlotToInven(InventoryIndex, 1);
    OnUseSelectedItem.Broadcast();
    return true;
}

void ANPlayerController::RequestPlayerUIUpdate()
{
    if (HasAuthority())
    {
        MultiCastUIUpdate();
    }
    else
    {
        ServerUIUpdate();
    }
}

void ANPlayerController::Debug_SaveGameString()
{
    UNSaveGame_Profile* SaveObj = Cast<UNSaveGame_Profile>
        (UGameplayStatics::CreateSaveGameObject(UNSaveGame_Profile::StaticClass()));

    if (SaveObj)
    {
        SaveObj->PlayerDisplayName = "pcname";
        UGameplayStatics::SaveGameToSlot(SaveObj, "profile", 0);
    }
}

void ANPlayerController::Debug_LoadGameString()
{
    if (!UGameplayStatics::DoesSaveGameExist("profile", 0))
    {
        return;
    }

    UNSaveGame_Profile* LoadObj = Cast<UNSaveGame_Profile>(UGameplayStatics::LoadGameFromSlot("profile", 0));
    if (!LoadObj) return;

    UE_LOG(LogTemp, Log, TEXT("[PC]Debug_LoadGameString : Name = %s"),
        *LoadObj->PlayerDisplayName);
}

void ANPlayerController::UpdateWeaponCursor(bool bWeaponEquipped)
{
    if (!IsLocalController())
    {
        return;
    }

    if (bWeaponEquipped)
    {
        CurrentMouseCursor = EMouseCursor::Crosshairs;
    }
    else
    {
        CurrentMouseCursor = EMouseCursor::Default;
    }
}

void ANPlayerController::ServerUIUpdate_Implementation()
{
    if (!HasAuthority()) return;

    if (UGameInstance* GI = GetGameInstance())
    {
        UNCoopSubsystem* SS = GI->GetSubsystem<UNCoopSubsystem>();
        if (!SS) return;

        ANPlayerState* PS = GetPlayerState<ANPlayerState>();
        if (!PS) return;

        if (!SS->ValidatePlayerData(PS->GetLocalPlayerId()))
        {
            return;
        }
    }
}

void ANPlayerController::MultiCastUIUpdate_Implementation()
{
    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS) return;

    FString Name = PS->ProfileData.DisplayName;
}

void ANPlayerController::OpenPlayerInven()
{
    OnCloseItemBox.Broadcast();
    OpenManagedMenu(EManagedMenuTab::Inventory);
}

void ANPlayerController::ClosePlayerInven()
{
    if (CurrentManagedMenuTab == EManagedMenuTab::Inventory)
    {
        CloseManagedMenu();
    }
}

void ANPlayerController::OpenPlayerInvenWithItemBox()
{
    OpenManagedMenu(EManagedMenuTab::Inventory);
    OnOpenItemBox.Broadcast();
}

void ANPlayerController::Server_CloseCurrentCrate_Implementation()
{
    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS || !PS->ItemBox)
    {
        return;
    }

    if (ANInteractCrate* Crate = Cast<ANInteractCrate>(PS->ItemBox->GetOwner()))
    {
        Crate->CloseCrate();
    }

    PS->ItemBox = nullptr;
}

void ANPlayerController::Request_UseSelectedItem(ENSlotType p_SlotType, int32 p_Index)
{
    Server_UseSelectedItem(p_SlotType, p_Index);
}

void ANPlayerController::Request_UseQuickSlot(int32 QuickSlotIndex)
{
    Server_UseQuickSlot(QuickSlotIndex);
}

void ANPlayerController::Server_UseSelectedItem_Implementation(ENSlotType p_SlotType, int32 p_Index)
{
    if (p_SlotType == ENSlotType::Inventory)
    {
        TryUseInventoryItemAtIndex_Server(p_Index);
    }
}

void ANPlayerController::Server_UseQuickSlot_Implementation(int32 QuickSlotIndex)
{
    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS || !PS->Inventory)
    {
        return;
    }

    const int32 InventoryIndex = PS->GetQuickSlotInventoryIndex(QuickSlotIndex);
    if (!PS->Inventory->IsValidSlotIndex(InventoryIndex))
    {
        return;
    }

    TryUseInventoryItemAtIndex_Server(InventoryIndex);
}

void ANPlayerController::Client_UseSelectedItem_Implementation(ENSlotType p_SlotType, int32 p_Index)
{

}

void ANPlayerController::SwitchToUIIMC()
{
    if (ULocalPlayer* LP = GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsys =
            LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (IMC_Player)
            {
                Subsys->RemoveMappingContext(IMC_Player);
            }

            if (IMC_Character)
            {
                Subsys->RemoveMappingContext(IMC_Character);
            }

            if (IMC_UI)
            {
                Subsys->AddMappingContext(IMC_UI, 1);
            }
        }
    }

    SetCursorUIReason(ECursorUIReason::ManagedMenu, true);
}

void ANPlayerController::RestoreGameIMC()
{
    if (ULocalPlayer* LP = GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsys =
            LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (IMC_Player)
            {
                Subsys->AddMappingContext(IMC_Player, 0);
            }

            if (IMC_Character)
            {
                Subsys->AddMappingContext(IMC_Character, 0);
            }

            if (IMC_UI)
            {
                Subsys->RemoveMappingContext(IMC_UI);
            }
        }
    }

    SetCursorUIReason(ECursorUIReason::ManagedMenu, false);
}

void ANPlayerController::OpenMapUI()
{
    OpenManagedMenu(EManagedMenuTab::Map);
}

void ANPlayerController::CloseMapUI()
{
    if (CurrentManagedMenuTab == EManagedMenuTab::Map)
    {
        CloseManagedMenu();
    }
}

void ANPlayerController::ToggleCharacterUI()
{
    HandleCharacterMenuHotkey();
}

void ANPlayerController::ToggleMapUI()
{
    HandleMapMenuHotkey();
}

void ANPlayerController::StartGen(float rate, int32 index)
{
    OnStartGenItemSlotUI.Broadcast(rate, index);
}

void ANPlayerController::OpenCharacterUI()
{
    OpenManagedMenu(EManagedMenuTab::Character);
}

void ANPlayerController::CloseCharacterUI()
{
    if (CurrentManagedMenuTab == EManagedMenuTab::Character)
    {
        CloseManagedMenu();
    }
}

void ANPlayerController::OpenQuestUI()
{
    OpenManagedMenu(EManagedMenuTab::Quest);
}

void ANPlayerController::CloseQuestUI()
{
    if (CurrentManagedMenuTab == EManagedMenuTab::Quest)
    {
        CloseManagedMenu();
    }
}

void ANPlayerController::NormalizeMenuUIState()
{
    SyncLegacyMenuFlags();

    if (IsManagedMenuOpen() && !HasCursorUIReason(ECursorUIReason::ManagedMenu))
    {
        UE_LOG(LogTemp, Warning, TEXT("[PC] NormalizeMenuUIState: managed menu remained open without managed cursor reason. Forcing reset."));
        ForceCloseMenuUIState();
        return;
    }

    if (!IsManagedMenuOpen() && HasCursorUIReason(ECursorUIReason::ManagedMenu))
    {
        UE_LOG(LogTemp, Warning, TEXT("[PC] NormalizeMenuUIState: managed cursor reason remained while no managed menu was open. Restoring game input."));
        ForceCloseMenuUIState();
        return;
    }

    RefreshCursorVisibilityForUIState();
}

void ANPlayerController::ForceCloseMenuUIState()
{
    if (IsManagedMenuOpen())
    {
        BroadcastManagedMenuClosed(CurrentManagedMenuTab);
    }

    CurrentManagedMenuTab = EManagedMenuTab::None;
    SyncLegacyMenuFlags();
    RestoreGameIMC();
}

void ANPlayerController::SetCursorUIReason(ECursorUIReason Reason, bool bActive)
{
    const uint8 ReasonBit = static_cast<uint8>(Reason);
    const bool bWasActive = (ActiveCursorUIReasonMask & ReasonBit) != 0;
    if (bWasActive == bActive)
    {
        RefreshCursorVisibilityForUIState();
        return;
    }

    if (bActive)
    {
        ActiveCursorUIReasonMask |= ReasonBit;
    }
    else
    {
        ActiveCursorUIReasonMask &= ~ReasonBit;
    }

    UE_LOG(LogTemp, Log,
        TEXT("[PC] SetCursorUIReason: PC=%s Reason=%u Active=%d Mask=%u"),
        *GetNameSafe(this),
        static_cast<uint8>(Reason),
        bActive ? 1 : 0,
        ActiveCursorUIReasonMask);

    RefreshCursorVisibilityForUIState();
}

void ANPlayerController::RefreshCursorVisibilityForUIState()
{
    if (!IsLocalController())
    {
        return;
    }

    if (HasAnyCursorUIReason())
    {
        ApplyCursorVisibleInputMode();
    }
    else
    {
        ApplyCursorHiddenInputMode();
    }
}

void ANPlayerController::ApplyCursorVisibleInputMode()
{
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(InputMode);

    SetShowMouseCursor(true);
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;
    LogCursorState(TEXT("ApplyCursorVisibleInputMode"));
}

void ANPlayerController::ApplyCursorHiddenInputMode()
{
    FInputModeGameOnly InputMode;
    InputMode.SetConsumeCaptureMouseDown(false);
    SetInputMode(InputMode);

    SetShowMouseCursor(false);
    bEnableClickEvents = false;
    bEnableMouseOverEvents = false;
    FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
    LogCursorState(TEXT("ApplyCursorHiddenInputMode"));
}

bool ANPlayerController::HasCursorUIReason(ECursorUIReason Reason) const
{
    return (ActiveCursorUIReasonMask & static_cast<uint8>(Reason)) != 0;
}

bool ANPlayerController::HasAnyCursorUIReason() const
{
    return ActiveCursorUIReasonMask != 0;
}

void ANPlayerController::LogCursorState(const TCHAR* Context) const
{
    UE_LOG(LogTemp, Log,
        TEXT("[CursorTrace] Context=%s PC=%s Class=%s ShowCursor=%d Click=%d MouseOver=%d ManagedTab=%d ReasonMask=%u"),
        Context,
        *GetNameSafe(this),
        *GetClass()->GetName(),
        bShowMouseCursor ? 1 : 0,
        bEnableClickEvents ? 1 : 0,
        bEnableMouseOverEvents ? 1 : 0,
        static_cast<int32>(CurrentManagedMenuTab),
        ActiveCursorUIReasonMask);

    bLastLoggedShowMouseCursor = bShowMouseCursor;
    bHasLoggedInitialCursorState = true;
}

void ANPlayerController::DetectUnexpectedCursorStateChange()
{
    if (!bHasLoggedInitialCursorState)
    {
        LogCursorState(TEXT("InitialTick"));
        return;
    }

    if (bLastLoggedShowMouseCursor == bShowMouseCursor)
    {
        return;
    }

    const bool bExpectedVisible = HasAnyCursorUIReason();
    UE_LOG(LogTemp, Warning,
        TEXT("[CursorTrace] UnexpectedChange PC=%s Class=%s ShowCursor=%d ExpectedVisible=%d ManagedTab=%d ReasonMask=%u"),
        *GetNameSafe(this),
        *GetClass()->GetName(),
        bShowMouseCursor ? 1 : 0,
        bExpectedVisible ? 1 : 0,
        static_cast<int32>(CurrentManagedMenuTab),
        ActiveCursorUIReasonMask);

    bLastLoggedShowMouseCursor = bShowMouseCursor;
}

void ANPlayerController::ToggleQuestUI()
{
    HandleQuestMenuHotkey();
}

void ANPlayerController::ToggleInventoryMenu()
{
    HandleInventoryMenuHotkey();
}

void ANPlayerController::HandleMapMenuHotkey()
{
    HandleManagedMenuHotkey(EManagedMenuTab::Map);
}

void ANPlayerController::HandleCharacterMenuHotkey()
{
    HandleManagedMenuHotkey(EManagedMenuTab::Character);
}

void ANPlayerController::HandleQuestMenuHotkey()
{
    HandleManagedMenuHotkey(EManagedMenuTab::Quest);
}

void ANPlayerController::HandleInventoryMenuHotkey()
{
    HandleManagedMenuHotkey(EManagedMenuTab::Inventory);
}

void ANPlayerController::HandleEscapeMenuHotkey()
{
    if (IsQuestAcceptUIOpen())
    {
        return;
    }

    NormalizeMenuUIState();

    if (!IsManagedMenuOpen())
    {
        HandleManagedMenuHotkey(EManagedMenuTab::Settings);
        return;
    }

    CloseManagedMenu();
}

void ANPlayerController::RequestMenuTabFromUI(int32 TabIndex)
{
    EManagedMenuTab RequestedTab = EManagedMenuTab::None;

    switch (TabIndex)
    {
    case 0:
        RequestedTab = EManagedMenuTab::Inventory;
        break;
    case 1:
        RequestedTab = EManagedMenuTab::Map;
        break;
    case 2:
        RequestedTab = EManagedMenuTab::Character;
        break;
    case 3:
        RequestedTab = EManagedMenuTab::Quest;
        break;
    case 4:
        RequestedTab = EManagedMenuTab::Settings;
        break;
    default:
        return;
    }

    switch (RequestedTab)
    {
    case EManagedMenuTab::Inventory:
        OpenPlayerInven();
        break;
    case EManagedMenuTab::Map:
        OpenMapUI();
        break;
    case EManagedMenuTab::Character:
        OpenCharacterUI();
        break;
    case EManagedMenuTab::Quest:
        OpenQuestUI();
        break;
    default:
        OpenManagedMenu(RequestedTab);
        break;
    }
}

bool ANPlayerController::CanHandleMenuHotkeys() const
{
    return !IsQuestAcceptUIOpen();
}

bool ANPlayerController::IsQuestAcceptUIOpen() const
{
    if (QuestAcceptWidget && QuestAcceptWidget->IsVisible())
    {
        return true;
    }

    return HasCursorUIReason(ECursorUIReason::QuestAccept);
}

void ANPlayerController::HandleManagedMenuHotkey(EManagedMenuTab RequestedTab)
{
    if (!CanHandleMenuHotkeys())
    {
        return;
    }

    NormalizeMenuUIState();

    if (CurrentManagedMenuTab == RequestedTab)
    {
        switch (RequestedTab)
        {
        case EManagedMenuTab::Inventory:
            ClosePlayerInven();
            break;
        case EManagedMenuTab::Map:
            CloseMapUI();
            break;
        case EManagedMenuTab::Character:
            CloseCharacterUI();
            break;
        case EManagedMenuTab::Quest:
            CloseQuestUI();
            break;
        default:
            CloseManagedMenu();
            break;
        }
        return;
    }

    if (IsManagedMenuOpen())
    {
        UE_LOG(LogTemp, Log,
            TEXT("[MenuInput] Ignored menu hotkey: CurrentTab=%d RequestedTab=%d"),
            static_cast<int32>(CurrentManagedMenuTab),
            static_cast<int32>(RequestedTab));
        return;
    }

    switch (RequestedTab)
    {
    case EManagedMenuTab::Inventory:
        OpenPlayerInven();
        break;
    case EManagedMenuTab::Map:
        OpenMapUI();
        break;
    case EManagedMenuTab::Character:
        OpenCharacterUI();
        break;
    case EManagedMenuTab::Quest:
        OpenQuestUI();
        break;
    default:
        OpenManagedMenu(RequestedTab);
        break;
    }
}

void ANPlayerController::OpenManagedMenu(EManagedMenuTab Tab)
{
    if (Tab == EManagedMenuTab::None)
    {
        return;
    }

    if (IsQuestAcceptUIOpen())
    {
        return;
    }

    NormalizeMenuUIState();

    if (CurrentManagedMenuTab == Tab)
    {
        return;
    }

    if (IsManagedMenuOpen())
    {
        BroadcastManagedMenuClosed(CurrentManagedMenuTab);
    }

    CurrentManagedMenuTab = Tab;
    SyncLegacyMenuFlags();
    SwitchToUIIMC();
    BroadcastManagedMenuOpened(Tab);
}

void ANPlayerController::CloseManagedMenu()
{
    if (!IsManagedMenuOpen())
    {
        return;
    }

    const EManagedMenuTab ClosingTab = CurrentManagedMenuTab;
    BroadcastManagedMenuClosed(ClosingTab);
    CurrentManagedMenuTab = EManagedMenuTab::None;
    SyncLegacyMenuFlags();
    RestoreGameIMC();
}

void ANPlayerController::SwitchManagedMenuTab(EManagedMenuTab NextTab)
{
    if (NextTab == EManagedMenuTab::None)
    {
        return;
    }

    if (!IsManagedMenuOpen())
    {
        OpenManagedMenu(NextTab);
        return;
    }

    if (CurrentManagedMenuTab == NextTab)
    {
        return;
    }

    const EManagedMenuTab PreviousTab = CurrentManagedMenuTab;
    CurrentManagedMenuTab = NextTab;
    SyncLegacyMenuFlags();

    if (PreviousTab == EManagedMenuTab::Inventory)
    {
        OnCloseInven.Broadcast();
    }

    BroadcastManagedMenuOpened(NextTab);
}

void ANPlayerController::BroadcastManagedMenuOpened(EManagedMenuTab Tab)
{
    switch (Tab)
    {
    case EManagedMenuTab::Inventory:
        OnOpenInven.Broadcast();
        OnOpenMenuRootTab.Broadcast(0);
        break;
    case EManagedMenuTab::Map:
        OnOpenMapUI.Broadcast();
        OnOpenMenuRootTab.Broadcast(1);
        break;
    case EManagedMenuTab::Character:
        OnOpenCharacterUI.Broadcast();
        OnOpenMenuRootTab.Broadcast(2);
        break;
    case EManagedMenuTab::Quest:
        OnOpenMenuRootTab.Broadcast(3);
        break;
    case EManagedMenuTab::Settings:
        OnOpenMenuRootTab.Broadcast(4);
        break;
    default:
        break;
    }
}

void ANPlayerController::BroadcastManagedMenuClosed(EManagedMenuTab Tab)
{
    switch (Tab)
    {
    case EManagedMenuTab::Inventory:
        OnCloseItemBox.Broadcast();
        OnCloseInven.Broadcast();
        Server_CloseCurrentCrate();
        break;
    case EManagedMenuTab::Map:
        OnCloseMapUI.Broadcast();
        break;
    case EManagedMenuTab::Character:
        OnCloseCharacterUI.Broadcast();
        break;
    default:
        break;
    }

    OnCloseMenuRoot.Broadcast();
}

void ANPlayerController::SyncLegacyMenuFlags()
{
    bMapUIOpen = CurrentManagedMenuTab == EManagedMenuTab::Map;
    bCharacterUIOpen = CurrentManagedMenuTab == EManagedMenuTab::Character;
}

bool ANPlayerController::IsManagedMenuOpen() const
{
    return CurrentManagedMenuTab != EManagedMenuTab::None;
}

void ANPlayerController::BeginDeathSpectating()
{
    if (!IsLocalController())
    {
        return;
    }

    // 1인 플레이면 기존처럼 사망 상태만 유지하고 관전은 하지 않음
    if (!ShouldStartDeathSpectating())
    {
        return;
    }

    GetWorldTimerManager().ClearTimer(DeathSpectateTimerHandle);
    GetWorldTimerManager().SetTimer(
        DeathSpectateTimerHandle,
        this,
        &ANPlayerController::TryStartSpectatingAlivePlayer,
        DeathSpectateDelay,
        false);
}

bool ANPlayerController::ShouldStartDeathSpectating() const
{
    const UWorld* World = GetWorld();
    if (!IsValid(World))
    {
        return false;
    }

    const AGameStateBase* GameState = World->GetGameState();
    if (!IsValid(GameState))
    {
        return false;
    }

    // 게임 시작 인원이 2명 이상일 때만 관전 전환
    return GameState->PlayerArray.Num() > 1;
}

void ANPlayerController::TryStartSpectatingAlivePlayer()
{
    APlayerCharacter* SpectateTarget = FindAliveSpectateTarget();
    if (!IsValid(SpectateTarget))
    {
        return;
    }

    // 죽은 본인 시점 대신 살아있는 팀원의 카메라를 보게 만듦
    SetViewTargetWithBlend(SpectateTarget, 0.35f);
}

APlayerCharacter* ANPlayerController::FindAliveSpectateTarget() const
{
    UWorld* World = GetWorld();
    if (!IsValid(World))
    {
        return nullptr;
    }

    TArray<AActor*> FoundPlayers;
    UGameplayStatics::GetAllActorsOfClass(World, APlayerCharacter::StaticClass(), FoundPlayers);

    APawn* MyPawn = GetPawn();
    for (AActor* FoundActor : FoundPlayers)
    {
        APlayerCharacter* PlayerChr = Cast<APlayerCharacter>(FoundActor);
        if (!IsValid(PlayerChr))
        {
            continue;
        }

        if (PlayerChr == MyPawn)
        {
            continue;
        }

        if (PlayerChr->bIsDead)
        {
            continue;
        }

        return PlayerChr;
    }

    return nullptr;
}

// 서버에서 받은 NPC 퀘스트 목록을 로컬에 저장한 뒤 퀘스트 수락 UI를 염
void ANPlayerController::Client_HandleOpenQuestUI_Implementation(const TArray<FName>& QuestIds)
{
    // 위젯이 InitQuestUI에서 읽을 수 있도록 먼저 퀘스트 목록을 저장
    PendingQuestIdsForUI = QuestIds;

    HandleOpenQuestUI(QuestIds);
}

// 로컬 플레이어에게 NPC 퀘스트 수락창을 생성/표시하고,
// InitQuestUI를 호출해 위젯이 PendingQuestIdsForUI를 읽도록 만듦
void ANPlayerController::HandleOpenQuestUI(const TArray<FName>& QuestIds)
{
    if (!IsLocalController())
    {
        return;
    }

    if (IsManagedMenuOpen())
    {
        CloseManagedMenu();
    }

    // 위젯은 한 번만 생성하고 이후에는 재사용
    /*if (!QuestAcceptWidgetClass)
    {
        FModuleManager::Get().LoadModule(TEXT("NeonUI"));
        QuestAcceptWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_QuestAcceptWidget.WBP_QuestAcceptWidget_C"));

        if (!QuestAcceptWidgetClass)
        {
            UE_LOG(LogTemp, Error, TEXT("QuestAcceptWidgetClass is NULL"));
            return;
        }
    }*/

    //처음 한번만 생성시킴.
    if (!QuestAcceptWidget)
    {
        QuestAcceptWidget = CreateWidget<UUserWidget>(this, QuestAcceptWidgetClass);

        if (!QuestAcceptWidget)
        {
            UE_LOG(LogTemp, Error, TEXT("CreateWidget Failed"));
            return;
        }

        QuestAcceptWidget->AddToViewport();

    }

    // 다시 열기 (핵심)
    QuestAcceptWidget->SetVisibility(ESlateVisibility::Visible);

    // 위젯 내부 InitQuestUI 호출로 현재 NPC 퀘스트 목록을 다시 세팅
    QuestAcceptWidget->CallFunctionByNameWithArguments( TEXT("InitQuestUI"), *GLog, nullptr, true);
    SetCursorUIReason(ECursorUIReason::QuestAccept, true);

    UE_LOG(LogTemp, Warning, TEXT("Quest UI Opened"));
}

// 퀘스트 수락 요청을 서버에서 처리
// 현재 구조에서는 서버가 공유 퀘스트를 생성하고,
// 생성된 퀘스트 진행도를 모든 플레이어 클라이언트에 동기화
void ANPlayerController::Server_RequestAcceptQuest_Implementation(FName QuestId)
{
    if (QuestId.IsNone())
    {
        return;
    }

    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS)
    {
        return;
    }

    UQuestManagementSubsystem* QS = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>()
        : nullptr;

    if (!QS || !QS->IsLoaded())
    {
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("[QuestAccept] Request by %s QuestId=%s"),
        *GetNameSafe(PS), *QuestId.ToString());

    // 서버 공유 퀘스트를 생성/갱신
    QS->AddQuest(PS, QuestId);

    FQuestProgressSyncData SyncData;
    if (QS->BuildQuestSyncData(PS, QuestId, SyncData))
    {
        for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        {
            ANPlayerController* OtherPC = Cast<ANPlayerController>(It->Get());
            if (!OtherPC)
                continue;

            // 생성된 공유 퀘스트 스냅샷을 모든 플레이어에게 전송
            OtherPC->Client_SyncAcceptedQuest(SyncData);
        }
    }
}

// 서버에서 내려준 공유 퀘스트 진행도 스냅샷을 로컬 퀘스트 서브시스템에 반영
void ANPlayerController::Client_SyncAcceptedQuest_Implementation(const FQuestProgressSyncData& QuestData)
{
    UQuestManagementSubsystem* QS = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>()
        : nullptr;
    if (!QS)
    {
        return;
    }

    QS->ApplyQuestSyncData(QuestData);

    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (PS)
    {
        QS->RefreshCollectObjectives(PS);
    }
}

// 퀘스트 수락 UI 초기화 시 사용할 NPC 퀘스트 목록 임시 저장값을 반환
TArray<FName> ANPlayerController::GetPendingQuestIdsForUI() const
{
    return PendingQuestIdsForUI;
}

void ANPlayerController::Server_RequestTurnInQuest_Implementation(FName QuestId)
{
    if (QuestId.IsNone())
    {
        return;
    }

    ANPlayerState* PS = GetPlayerState<ANPlayerState>();
    if (!PS)
    {
        return;
    }

    UQuestManagementSubsystem* QS = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>()
        : nullptr;
    if (!QS || !QS->IsLoaded())
    {
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("[Quest] Server_RequestTurnInQuest %s"), *QuestId.ToString());
    QS->TurnInQuest(PS, QuestId);
}

void ANPlayerController::Client_UnlockQuest_Implementation(FName QuestId)
{
    UQuestManagementSubsystem* QS = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>()
        : nullptr;
    if (!QS)
    {
        return;
    }

    QS->UnlockQuest(QuestId);
}
