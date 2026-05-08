#include "NUI_HUDWidget.h"
#include "NUI_StatusWidget.h"        // ★ 세 위젯 대신 하나로
#include "NUI_CrossHairWidget.h"
#include "NUI_CursorDistanceWidget.h"
#include "NUI_HitEffectWidget.h"
#include "NUI_DirectionalVignetteWidget.h"
#include "NUI_MiniMapWidget.h"
#include "NUI_BulletCountWidget.h"
#include "NUI_EscapeWidget.h"
#include "NUI_InteractWidget.h"
#include "NUI_LockInteractWidget.h"
#include "NInteractableBase.h"
#include "NExtractZone.h"
#include "NInteractDoor.h"
#include "NInteractCrate.h"
#include "Inventory/NUI_InventoryWidget.h"
#include "NUI_ReloadBarWidget.h"
#include "NUI_BossZoneWidget.h"
#include "NBossZone.h"
#include "NUI_DamageNumberWidget.h"
#include "../AI/AICharacterBase.h"
#include "NUI_BossHPBarWidget.h"
#include "../AI/MechBossAICharacter.h"
#include "NUI_AIHPBarWidget.h"
#include "NUI_QuestAcceptWidget.h"
#include "NUI_Level_UPWidget.h"
#include "NUI_InfoWidget.h"
#include "PlayerController/NPlayerController.h"
#include "NPlayerState.h"

#include "Components/TextBlock.h"
#include "Components/CapsuleComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Animation/WidgetAnimation.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "PlayerCharacter.h"
#include "System/NCoopSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NGameState.h"
#include "NeonCoreTypes.h"

void UNUI_HUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    UpdateHideoutOnlyWidgetVisibility();

    CachedPC = GetOwningPlayer<ANPlayerController>();
    if (!CachedPC) return;

    CachedPC->OnOpenMenuRootTab.AddUObject(this, &UNUI_HUDWidget::HandleMenuRootOpened);
    CachedPC->OnCloseMenuRoot.AddUObject(this, &UNUI_HUDWidget::HandleMenuRootClosed);
    CachedPC->OnShowGlobalMessage.AddUObject(this, &UNUI_HUDWidget::HandleControllerGlobalMessage);

    if (GlobalMessageText)
    {
        GlobalMessageText->SetText(FText::GetEmpty());
        GlobalMessageText->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (GlobalMessageAnim)
    {
        FWidgetAnimationDynamicEvent GlobalMessageAnimFinishedEvent;
        GlobalMessageAnimFinishedEvent.BindDynamic(this, &UNUI_HUDWidget::HandleGlobalMessageAnimationFinished);
        BindToAnimationFinished(GlobalMessageAnim, GlobalMessageAnimFinishedEvent);
    }

    BindMessageOwnerState();

    EnsureLevelUpWidget();

    if (CachedPC->GetPawn())
        TryBindDelegates();

    CachedPC->OnPossessedPawnChanged.AddDynamic(this, &UNUI_HUDWidget::OnPossessedPawnChanged_HUD);

    GetWorld()->GetTimerManager().SetTimer(
        EscapeZoneTimerHandle,
        this,
        &UNUI_HUDWidget::TryBindEscapeZone,
        0.5f,
        false
    );
    GetWorld()->GetTimerManager().SetTimer(
        BossZoneTimerHandle,
        this,
        &UNUI_HUDWidget::TryBindBossZone,
        0.5f,
        false
    );
    GetWorld()->GetTimerManager().SetTimer(
        AIBindTimerHandle,
        this,
        &UNUI_HUDWidget::TryBindAIDamageEvents,
        1.f,   // 맵 로드 후 1초 뒤 첫 스캔
        false
    );
    GetWorld()->GetTimerManager().SetTimer(
        BossHPBindTimerHandle,
        this,
        &UNUI_HUDWidget::TryBindBossHP,
        0.5f,
        false
    );
}

void UNUI_HUDWidget::NativeDestruct()
{
    if (CachedPC)
    {
        CachedPC->OnShowGlobalMessage.RemoveAll(this);
        CachedPC->OnOpenMenuRootTab.RemoveAll(this);
        CachedPC->OnCloseMenuRoot.RemoveAll(this);
    }

    if (MessageOwnerState)
    {
        MessageOwnerState->OnInventoryActionMessage.RemoveAll(this);
    }

    Super::NativeDestruct();
}

void UNUI_HUDWidget::UpdateHideoutOnlyWidgetVisibility()
{
    if (!InfoWidget && !MiniMapWidget)
    {
        return;
    }

    const ENGamePhase CurrentGamePhase = ResolveCurrentGamePhase();
    const bool bShowInfoWidget = CurrentGamePhase == ENGamePhase::Hideout
        || CurrentGamePhase == ENGamePhase::Raid;
    const bool bIsHideout = CurrentGamePhase == ENGamePhase::Hideout;

    if (InfoWidget)
    {
        InfoWidget->SetVisibility((bShowInfoWidget && !bMenuRootOpen) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    }

    if (MiniMapWidget)
    {
        MiniMapWidget->SetVisibility(bIsHideout ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
    }
}

ENGamePhase UNUI_HUDWidget::ResolveCurrentGamePhase() const
{
    if (UGameInstance* GameInstance = GetGameInstance())
    {
        if (UNCoopSubsystem* CoopSubsystem = GameInstance->GetSubsystem<UNCoopSubsystem>())
        {
            const ENGamePhase SubsystemPhase = CoopSubsystem->GetGamePhase();
            if (SubsystemPhase != ENGamePhase::None)
            {
                return SubsystemPhase;
            }
        }
    }

    if (const UWorld* World = GetWorld())
    {
        if (const ANGameState* GameState = World->GetGameState<ANGameState>())
        {
            const ENGamePhase GameStatePhase = GameState->GetGamePhase();
            if (GameStatePhase != ENGamePhase::None)
            {
                return GameStatePhase;
            }
        }

        const FString MapName = World->GetMapName();
        if (MapName.Contains(TEXT("Hideout")))
        {
            return ENGamePhase::Hideout;
        }
    }

    return ENGamePhase::None;
}

void UNUI_HUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    UpdateHideoutOnlyWidgetVisibility();
    BindMessageOwnerState();

    if (!bGlobalMessageAnimationPlaying && GlobalMessageRemainingTime > 0.0f)
    {
        GlobalMessageRemainingTime -= InDeltaTime;
        if (GlobalMessageRemainingTime <= 0.0f && GlobalMessageText)
        {
            GlobalMessageRemainingTime = 0.0f;
            GlobalMessageText->SetVisibility(ESlateVisibility::Collapsed);
            GlobalMessageText->SetText(FText::GetEmpty());
        }
    }

    APawn* PlayerPawn = CachedPC->GetPawn();
    if (!PlayerPawn) return;

    FVector PlayerLocation = PlayerPawn->GetActorLocation();
    float   PlayerYaw = PlayerPawn->GetActorRotation().Yaw;
    const float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);

    if (CrosshairWidget)
    {
        float MouseX, MouseY;
        CachedPC->GetMousePosition(MouseX, MouseY);
        CrosshairWidget->SetCrosshairPosition(FVector2D(MouseX / DPIScale, MouseY / DPIScale));
    }

    if (MiniMapWidget)
        MiniMapWidget->SetPlayerData(PlayerLocation, PlayerYaw);

    UpdateLevelUpWidgetPosition();

    // 방향 인디케이터
    if (!DirectionIndicators.IsEmpty())
    {
        for (int32 i = DirectionIndicators.Num() - 1; i >= 0; i--)
        {
            FDirectionIndicator& Indicator = DirectionIndicators[i];
            if (!Indicator.Widget) { DirectionIndicators.RemoveAt(i); continue; }

            Indicator.LifeTime -= InDeltaTime;
            if (Indicator.LifeTime <= 0.f)
            {
                Indicator.Widget->RemoveFromParent();
                DirectionIndicators.RemoveAt(i);
                continue;
            }

            FVector2D PlayerScreen, AttackerScreen;
            bool bPlayer = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(CachedPC, PlayerLocation, PlayerScreen, false);
            bool bAttacker = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(CachedPC, Indicator.AttackerLocation, AttackerScreen, false);
            if (!bPlayer || !bAttacker) continue;

            FVector2D Dir = AttackerScreen - PlayerScreen;
            if (Dir.IsNearlyZero()) continue;
            Dir.Normalize();

            const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
            const float Rad = FMath::DegreesToRadians(Angle);
            const float Radius = 120.f;
            FVector2D FinalPos = PlayerScreen + FVector2D(FMath::Cos(Rad) * Radius, FMath::Sin(Rad) * Radius);

            Indicator.Widget->SetVisibility(ESlateVisibility::Visible);
            Indicator.Widget->SetPositionInViewport(FinalPos, false);
            Indicator.Widget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
            Indicator.Widget->SetDirection(Angle);
        }
    }

    // AI HP바 위치 갱신
    for (int32 i = AIHPBars.Num() - 1; i >= 0; --i)
    {
        FAIHPBarEntry& Entry = AIHPBars[i];

        if (!Entry.AI.IsValid())
        {
            if (Entry.Widget) Entry.Widget->RemoveFromParent();
            AIHPBars.RemoveAt(i);
            continue;
        }

        if (!Entry.Widget) { AIHPBars.RemoveAt(i); continue; }

        const FVector HeadWorld = Entry.AI->GetActorLocation() + FVector(0.f, 0.f, AIHPBarHeadZ);
        FVector2D ScreenPos;
        if (!CachedPC->ProjectWorldLocationToScreen(HeadWorld, ScreenPos, true))
            continue;

        Entry.Widget->SetPositionInViewport(
            ScreenPos / DPIScale - FVector2D(AIHPBarHalfW, AIHPBarHalfH),
            false
        );
    }
}
void UNUI_HUDWidget::UpdateHP(float CurrentHP, float MaxHP)
{
    if (StatusWidget) StatusWidget->SetHP(CurrentHP, MaxHP);
    if (TxtHealth) TxtHealth->SetText(FText::FromString(
        FString::Printf(TEXT("HP: %.0f / %.0f"), CurrentHP, MaxHP)));
}

void UNUI_HUDWidget::UpdateShield(float CurrentShield, float MaxShield)
{
    if (StatusWidget) StatusWidget->SetShield(CurrentShield, MaxShield);
}

void UNUI_HUDWidget::UpdateStamina(float CurrentStamina, float MaxStamina)
{
    if (StatusWidget) StatusWidget->SetStamina(CurrentStamina, MaxStamina);
}

void UNUI_HUDWidget::OnShieldRegenProgress(float Progress)
{
    if (StatusWidget)
    {
        if (APlayerCharacter* Player = CachedPC ? Cast<APlayerCharacter>(CachedPC->GetPawn()) : nullptr)
        {
            StatusWidget->SetShieldRegenDelayDuration(Player->ShieldRegenDelay);
        }

        StatusWidget->SetShieldRegenProgress(Progress);
    }
}

void UNUI_HUDWidget::OnStaminaRegenProgress(float Progress)
{
    if (StatusWidget)
    {
        if (APlayerCharacter* Player = CachedPC ? Cast<APlayerCharacter>(CachedPC->GetPawn()) : nullptr)
        {
            StatusWidget->SetStaminaRegenDelayDuration(Player->StaminaRegenLockTime);
        }

        StatusWidget->SetStaminaRegenProgress(Progress);
    }
}

void UNUI_HUDWidget::SetHealth(float Current, float Max)
{
    if (TxtHealth) TxtHealth->SetText(FText::FromString(
        FString::Printf(TEXT("HP: %.0f / %.0f"), Current, Max)));
}

void UNUI_HUDWidget::SetAmmo(int32 Current, int32 Max)
{
    if (TxtAmmo) TxtAmmo->SetText(FText::FromString(
        FString::Printf(TEXT("AMMO: %d / %d"), Current, Max)));
}

void UNUI_HUDWidget::UpdateAmmo(int32 CurrentAmmo, int32 MaxAmmo, EWeaponType WeaponType)
{
    if (BulletCountWidget)
    {
        BulletCountWidget->SetWeaponType(WeaponType);
        if (WeaponType != EWeaponType::None)
        {
            int32 ClipMaxAmmo = MaxAmmo;
            if (const APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
            {
                ClipMaxAmmo = Player->GetCurrentMaxAmmo();
            }

            BulletCountWidget->SetAmmo(CurrentAmmo, MaxAmmo, ClipMaxAmmo);
        }
    }
    SetAmmo(CurrentAmmo, MaxAmmo);
}

void UNUI_HUDWidget::SetCrosshairState(ECrosshairState NewState)
{
    if (CrosshairWidget) CrosshairWidget->SetCrosshairState(NewState);
}

void UNUI_HUDWidget::AddCrosshairKick(float Kick)
{
    if (CrosshairWidget) CrosshairWidget->AddShootKick(Kick);
}

void UNUI_HUDWidget::UpdateCrosshairPosition(FVector2D NewPos)
{
    if (CrosshairWidget) CrosshairWidget->SetCrosshairPosition(NewPos);
}

void UNUI_HUDWidget::TryBindBossZone()
{
    if (bBossZoneBound || !BossZoneWidget) return;

    TArray<AActor*> FoundZones;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANBossZone::StaticClass(), FoundZones);

    for (AActor* Actor : FoundZones)
    {
        if (ANBossZone* Zone = Cast<ANBossZone>(Actor))
        {
            Zone->OnBossZoneStateChanged.AddDynamic(BossZoneWidget, &UNUI_BossZoneWidget::OnBossZoneStateChanged);
            Zone->OnBossZoneStateChanged.AddDynamic(this, &UNUI_HUDWidget::OnBossZoneStateChanged);
            bBossZoneBound = true;
        }
    }
}

void UNUI_HUDWidget::PlayDamageFlash(float Strength)
{
    if (HitEffectWidget) HitEffectWidget->PlayDamageFlash(Strength);
}

void UNUI_HUDWidget::TryBindDelegates()
{
    if (!CachedPC) return;

    APlayerCharacter* Player = Cast<APlayerCharacter>(CachedPC->GetPawn());
    if (!Player) return;

    if (!bDelegateBound)
    {
        Player->OnHPChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerHPChanged);
        Player->OnStaminaChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerStaminaChanged);
        Player->OnShieldChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerShieldChanged);
        Player->OnPlayerHit.AddDynamic(this, &UNUI_HUDWidget::OnPlayerHit);
        Player->OnAimingChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerAimingChanged);
        Player->OnDirectionalHit.AddDynamic(this, &UNUI_HUDWidget::OnPlayerDirectionalHit);
        Player->OnAmmoChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerAmmoChanged);
        Player->OnLevelUp.AddDynamic(this, &UNUI_HUDWidget::OnPlayerLevelUp);
        Player->OnLevelStat.AddDynamic(this, &UNUI_HUDWidget::OnPlayerLevelChanged);
        Player->OnShieldRegenProgress.AddDynamic(this, &UNUI_HUDWidget::OnShieldRegenProgress);
        Player->OnStaminaRegenProgress.AddDynamic(this, &UNUI_HUDWidget::OnStaminaRegenProgress);
        Player->OnCrosshairKick.AddDynamic(this, &UNUI_HUDWidget::OnPlayerCrosshairKick);
        Player->OnSpreadChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerSpreadChanged);
        Player->OnFiringChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerFiringChanged);
        Player->OnReloadProgress.AddDynamic(this, &UNUI_HUDWidget::OnReloadProgress);
        // 이동 상태 변경 델리게이트 바인딩
        Player->OnWalkChanged.AddDynamic(this, &UNUI_HUDWidget::OnPlayerWalkChanged);
        Player->OnToggleHelpUIRequested.AddDynamic(this, &UNUI_HUDWidget::OnToggleHelpUIRequested);
        Player->OnCritRateStat.AddDynamic(this, &UNUI_HUDWidget::OnPlayerCritRateChanged);
        CachedCritRate = Player->CriticalChance;


        UpdateHP(Player->CurHP, Player->MaxHP);
        UpdateStamina(Player->Stamina, Player->MaxStamina);
        UpdateShield(Player->Shield, Player->MaxShield);
        if (StatusWidget)
        {
            StatusWidget->SetLevel(Player->Level);
            StatusWidget->SetShieldRegenDelayDuration(Player->ShieldRegenDelay);
            StatusWidget->SetStaminaRegenDelayDuration(Player->StaminaRegenLockTime);
        }
        SetDistanceWidgetVisible(true);

        if (BulletCountWidget && Player->bWeaponEquipped)
        {
            BulletCountWidget->SetWeaponType(Player->CurrentWeaponType);
            BulletCountWidget->SetAmmo(Player->GetCurrentAmmo(), Player->GetCurrentReserveAmmo(), Player->GetCurrentMaxAmmo());
        }
        else if (BulletCountWidget)
        {
            BulletCountWidget->SetWeaponType(EWeaponType::None);
        }

        bDelegateBound = true;
    }


    if (!bInteractBound)
    {
        Player->OnInteractFocus.AddDynamic(this, &UNUI_HUDWidget::OnInteractFocus);
        Player->OnInteractBlur.AddDynamic(this, &UNUI_HUDWidget::OnInteractBlur);
        Player->OnInteractLocked.AddDynamic(this, &UNUI_HUDWidget::OnInteractLocked);
        Player->OnInteractUnlocking.AddDynamic(this, &UNUI_HUDWidget::OnInteractUnlocking);
        Player->OnInteractUnlocked.AddDynamic(this, &UNUI_HUDWidget::OnInteractUnlocked);
        bInteractBound = true;
    }
}

void UNUI_HUDWidget::TryBindEscapeZone()
{
    if (bEscapeZoneBound || !EscapeWidget) return;

    TArray<AActor*> FoundZones;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANExtractZone::StaticClass(), FoundZones);

    for (AActor* Actor : FoundZones)
    {
        if (ANExtractZone* Zone = Cast<ANExtractZone>(Actor))
            EscapeWidget->BindToExtractZone(Zone);
    }

    if (FoundZones.Num() > 0)
        bEscapeZoneBound = true;
}

void UNUI_HUDWidget::SetDistanceWidgetVisible(bool bVisible)
{
    if (CursorDistanceWidget)
        CursorDistanceWidget->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}

void UNUI_HUDWidget::ShowDirectionIndicatorFromLocation(FVector AttackerLocation, FVector PlayerLocation)
{
    if (!DirectionWidgetClass) return;
    APlayerController* PC = GetOwningPlayer();
    if (!PC) return;

    constexpr float SameAttackerLocationTolerance = 200.0f;
    for (FDirectionIndicator& Indicator : DirectionIndicators)
    {
        if (!Indicator.Widget)
        {
            continue;
        }

        if (FVector::DistSquared2D(Indicator.AttackerLocation, AttackerLocation) <= FMath::Square(SameAttackerLocationTolerance))
        {
            Indicator.AttackerLocation = AttackerLocation;
            Indicator.LifeTime = 1.5f;
            return;
        }
    }

    UNUI_DirectionalVignetteWidget* NewWidget = CreateWidget<UNUI_DirectionalVignetteWidget>(PC, DirectionWidgetClass);
    if (!NewWidget) return;

    NewWidget->AddToViewport(999);

    FDirectionIndicator Indicator;
    Indicator.Widget = NewWidget;
    Indicator.AttackerLocation = AttackerLocation;
    Indicator.LifeTime = 1.5f;
    DirectionIndicators.Add(Indicator);
}

void UNUI_HUDWidget::ToggleInfoControllerText()
{
    if (UNUI_InfoWidget* InfoPanel = Cast<UNUI_InfoWidget>(InfoWidget))
    {
        InfoPanel->ToggleControllerText();
    }
}

void UNUI_HUDWidget::HandleMenuRootOpened(int32 TabIndex)
{
    bMenuRootOpen = true;
    UpdateHideoutOnlyWidgetVisibility();
}

void UNUI_HUDWidget::HandleMenuRootClosed()
{
    bMenuRootOpen = false;
    UpdateHideoutOnlyWidgetVisibility();
}

void UNUI_HUDWidget::BindMessageOwnerState()
{
    ANPlayerState* PlayerState = GetOwningPlayerState<ANPlayerState>();
    if (MessageOwnerState == PlayerState)
    {
        return;
    }

    if (MessageOwnerState)
    {
        MessageOwnerState->OnInventoryActionMessage.RemoveAll(this);
    }

    MessageOwnerState = PlayerState;
    if (MessageOwnerState)
    {
        MessageOwnerState->OnInventoryActionMessage.AddUObject(this, &UNUI_HUDWidget::HandleInventoryActionMessage);
    }
}

void UNUI_HUDWidget::HandleGlobalMessageAnimationFinished()
{
    bGlobalMessageAnimationPlaying = false;
    GlobalMessageRemainingTime = 0.0f;

    if (GlobalMessageText)
    {
        GlobalMessageText->SetVisibility(ESlateVisibility::Collapsed);
        GlobalMessageText->SetText(FText::GetEmpty());
    }
}

void UNUI_HUDWidget::HandleInventoryActionMessage(const FString& InMessage)
{
    ShowGlobalMessageInternal(InMessage);
}

void UNUI_HUDWidget::HandleControllerGlobalMessage(const FString& InMessage)
{
    ShowGlobalMessageInternal(InMessage);
}

void UNUI_HUDWidget::ShowGlobalMessageInternal(const FString& InMessage)
{
    if (!GlobalMessageText || InMessage.IsEmpty())
    {
        return;
    }

    if (GlobalMessageAnim && bGlobalMessageAnimationPlaying)
    {
        return;
    }

    GlobalMessageText->SetText(FText::FromString(InMessage));
    GlobalMessageText->SetVisibility(ESlateVisibility::HitTestInvisible);

    if (GlobalMessageAnim)
    {
        GlobalMessageRemainingTime = 0.0f;
        bGlobalMessageAnimationPlaying = true;
        StopAnimation(GlobalMessageAnim);
        PlayAnimation(GlobalMessageAnim);
        return;
    }

    bGlobalMessageAnimationPlaying = false;
    GlobalMessageRemainingTime = GlobalMessageDuration;
}

void UNUI_HUDWidget::OnPlayerHPChanged(float CurrentHP, float MaxHP) { UpdateHP(CurrentHP, MaxHP); }
void UNUI_HUDWidget::OnPlayerStaminaChanged(float CurrentStamina, float MaxStamina) { UpdateStamina(CurrentStamina, MaxStamina); }
void UNUI_HUDWidget::OnPlayerShieldChanged(float CurrentShield, float MaxShield) { UpdateShield(CurrentShield, MaxShield); }
void UNUI_HUDWidget::OnPlayerAimingChanged(bool bNewAiming)
{
    bIsAiming = bNewAiming;
    if (CrosshairWidget)
        CrosshairWidget->SetCrosshairState(bNewAiming ? ECrosshairState::ADS : ECrosshairState::Idle);
}
void UNUI_HUDWidget::OnPlayerHit(float DamageStrength)
{
    if (HitEffectWidget) HitEffectWidget->PlayDamageFlash(DamageStrength);
}
void UNUI_HUDWidget::OnPlayerDirectionalHit(FVector ShotOrigin)
{
    APawn* PlayerPawn = GetOwningPlayerPawn();
    if (!PlayerPawn) return;
    ShowDirectionIndicatorFromLocation(ShotOrigin, PlayerPawn->GetActorLocation());
}
void UNUI_HUDWidget::OnPlayerAmmoChanged(int32 CurrentAmmo, int32 MaxAmmo, EWeaponType WeaponType)
{
    UpdateAmmo(CurrentAmmo, MaxAmmo, WeaponType);
}

void UNUI_HUDWidget::OnPlayerLevelUp(int32 NewLevel)
{
    if (StatusWidget)
    {
        StatusWidget->SetLevel(NewLevel);
    }

    EnsureLevelUpWidget();

    if (!LevelUpWidget)
    {
        return;
    }

    LevelUpWidget->ShowLevelUp(NewLevel);
    UpdateLevelUpWidgetPosition();
}

void UNUI_HUDWidget::OnPlayerLevelChanged(float NewLevelValue)
{
    if (StatusWidget)
    {
        StatusWidget->SetLevel(FMath::RoundToInt(NewLevelValue));
    }
}

void UNUI_HUDWidget::OnReloadProgress(float Progress)
{
    if (CrosshairWidget)
        CrosshairWidget->SetReloadProgress(Progress);

    if (ReloadBarWidget)
        ReloadBarWidget->SetReloadProgress(Progress);
}

void UNUI_HUDWidget::OnInteractFocus(FString ActionName, FString ObjectName, bool bLocked)
{
    // 범위 진입 시 항상 일반 위젯 먼저 표시
    if (InteractWidget_Locked) InteractWidget_Locked->HideLockInteract();
    if (InteractWidget) InteractWidget->ShowInteract(ActionName, ObjectName, false);
}

void UNUI_HUDWidget::OnInteractBlur()
{
    if (InteractWidget) InteractWidget->HideInteract();
    if (InteractWidget_Locked) InteractWidget_Locked->HideLockInteract();
}

void UNUI_HUDWidget::OnInteractLocked()
{
    // F 눌렀는데 잠긴 상태 — 락 위젯으로 교체
    if (InteractWidget) InteractWidget->HideInteract();
    if (InteractWidget_Locked) InteractWidget_Locked->ShowLockInteract(TEXT(""));
}

void UNUI_HUDWidget::OnInteractUnlocking(float Progress)
{
    // 홀드 중 — 주황색 + 프로그레스바
    if (InteractWidget_Locked) InteractWidget_Locked->SetUnlockingState(Progress);
}

void UNUI_HUDWidget::OnInteractUnlocked()
{
    // 해제 완료 — 초록색
    if (InteractWidget_Locked) InteractWidget_Locked->SetUnlockedState();

    // 0.5초 후 숨기고 일반 위젯 복귀
    FTimerHandle UnlockHideTimer;
    GetWorld()->GetTimerManager().SetTimer(
        UnlockHideTimer,
        [this]()
        {
            if (InteractWidget_Locked) InteractWidget_Locked->HideLockInteract();

            APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwningPlayerPawn());
            if (PC && PC->CurrentInteractActor && InteractWidget)
            {
                if (ANInteractableBase* Base = Cast<ANInteractableBase>(PC->CurrentInteractActor))
                    InteractWidget->ShowInteract(Base->GetInteractActionName(), Base->GetInteractObjectName(), false);
            }
        },
        0.5f,
        false
    );
}

void UNUI_HUDWidget::OnPossessedPawnChanged_HUD(APawn* OldPawn, APawn* NewPawn)
{
    if (NewPawn)
        TryBindDelegates();
}

void UNUI_HUDWidget::OnPlayerSpreadChanged(float SpreadDeg)
{
    if (!CrosshairWidget) return;


    const float SpreadRadiusPx = FMath::GetMappedRangeValueClamped(
        FVector2f(0.f, 10.f), FVector2f(0.f, 60.f), SpreadDeg);

    CrosshairWidget->SetGunSpread(SpreadRadiusPx);

    
}

void UNUI_HUDWidget::OnPlayerCrosshairKick(float KickAmount)
{
    if (CrosshairWidget) CrosshairWidget->AddShootKick(KickAmount);
}

void UNUI_HUDWidget::OnPlayerFiringChanged(bool bIsFiring)
{
    if (CrosshairWidget) CrosshairWidget->SetIsFiring(bIsFiring);
}

void UNUI_HUDWidget::OnBossIntroFinished()
{
    if (BossHPBarWidget)
        BossHPBarWidget->ShowHPBar();
}

void UNUI_HUDWidget::TryBindBossHP()
{
    if (bBossHPBarBound || !BossHPBarWidget || !GetWorld()) return;

    TArray<AActor*> Found;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMechBossAICharacter::StaticClass(), Found);
    if (Found.Num() == 0)
    {
        // 아직 없으면 재시도
        GetWorld()->GetTimerManager().SetTimer(
            BossHPBindTimerHandle, this, &UNUI_HUDWidget::TryBindBossHP, 1.f, false);
        return;
    }

    AMechBossAICharacter* Boss = Cast<AMechBossAICharacter>(Found[0]);
    if (!Boss) return;

    CachedBoss = Boss;

    Boss->OnBossHPChanged.AddDynamic(this, &UNUI_HUDWidget::OnBossHPChanged);
    Boss->OnBossPhaseTransitionStarted.AddDynamic(this, &UNUI_HUDWidget::OnBossPhaseTransitionStarted);
    Boss->OnBossPhase2Activated.AddDynamic(this, &UNUI_HUDWidget::OnBossPhase2Activated);
    Boss->OnBossIntroFinished.AddDynamic(this, &UNUI_HUDWidget::OnBossIntroFinished);
    Boss->OnBossDied.AddDynamic(this, &UNUI_HUDWidget::OnBossDied);
    Boss->OnAIDamaged.AddDynamic(this, &UNUI_HUDWidget::OnAIDamagedAtLocation);

    // 초기 HP 세팅
    BossHPBarWidget->SetBossHP(Boss->HP, Boss->MaxHP);
    if (Boss->bIntroFinished)
        BossHPBarWidget->ShowHPBar();
    bBossHPBarBound = true;
}

void UNUI_HUDWidget::OnBossHPChanged(float CurrentHP, float MaxHP)
{
    if (BossHPBarWidget) BossHPBarWidget->SetBossHP(CurrentHP, MaxHP);
}

void UNUI_HUDWidget::OnBossPhaseTransitionStarted()
{
    if (BossHPBarWidget)
        BossHPBarWidget->StartPhaseTransition();
}

void UNUI_HUDWidget::OnBossPhase2Activated()
{
}

void UNUI_HUDWidget::OnBossDied()
{
    if (!BossHPBarWidget || !GetWorld())
    {
        return;
    }

    GetWorld()->GetTimerManager().ClearTimer(BossHPHideTimerHandle);
    GetWorld()->GetTimerManager().SetTimer(
        BossHPHideTimerHandle,
        [this]()
        {
            if (BossHPBarWidget)
            {
                BossHPBarWidget->HideHPBar();
            }
        },
        2.0f,
        false
    );
}

void UNUI_HUDWidget::OnBossZoneStateChanged(float HoldTime, int32 PlayerCount, EBossZoneType ZoneType)
{
    if (!BossHPBarWidget)
    {
        return;
    }


    // Exit 존은 실제 퇴장 완료 신호(-3)일 때만 보스 HP바를 숨긴다.
    // 단순 진입/이탈 신호(0, -1, -2)로는 숨기지 않아 경계를 스칠 때 사라지지 않게 한다.
    if (ZoneType == EBossZoneType::Exit)
    {
        if (HoldTime == -3.f)
        {
            BossHPBarWidget->HideHPBar();
        }
        return;
    }

    // 그 외 Enter가 아닌 존 타입은 HP바에 관여하지 않는다.
    if (ZoneType != EBossZoneType::Enter)
    {
        return;
    }

    if (!CachedBoss || CachedBoss->IsDie || !CachedBoss->bIntroFinished)
    {
        return;
    }

    const bool bBossFightActive = HoldTime >= 0.f || PlayerCount > 0;
    if (bBossFightActive)
    {
        BossHPBarWidget->ShowHPBar();
    }
}

void UNUI_HUDWidget::OnPlayerWalkChanged(bool bIsWalking)
{
    if (!CrosshairWidget) return;

    APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn());
    if (!Player) return;

    // ADS 중이면 크로스헤어 상태 건드리지 않음
    if (Player->bIsAiming) return;

    if (!bIsWalking)
    {
        // 이동 키 뗌 → Idle
        CrosshairWidget->SetCrosshairState(ECrosshairState::Idle);
    }
    else if (Player->bIsSprinting)
    {
        // 이동 중 + 스프린트 → Sprint
        CrosshairWidget->SetCrosshairState(ECrosshairState::Sprint);
    }
    else
    {
        // 이동 중 + 일반 걷기 → Walk
        CrosshairWidget->SetCrosshairState(ECrosshairState::Walk);
    }
}

void UNUI_HUDWidget::OnToggleHelpUIRequested()
{
    ToggleInfoControllerText();
}


void UNUI_HUDWidget::TryBindAIDamageEvents()
{
    if (!GetWorld()) return;

    TArray<AActor*> Found;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AAICharacterBase::StaticClass(), Found);

    for (AActor* A : Found)
    {
        AAICharacterBase* AI = Cast<AAICharacterBase>(A);
        if (!AI) continue;

        // 보스는 별도 BossHPBarWidget 사용 — AI HP바 제외
        if (Cast<AMechBossAICharacter>(AI)) continue;

        TWeakObjectPtr<AAICharacterBase> WeakAI(AI);
        if (BoundAIActors.Contains(WeakAI)) continue;

        // 데미지 숫자용 (기존)
        AI->OnAIDamaged.AddDynamic(this, &UNUI_HUDWidget::OnAIDamagedAtLocation);

        // HP바 위젯 생성 & 바인딩
        if (AIHPBarWidgetClass && CachedPC)
        {
            UNUI_AIHPBarWidget* Bar = CreateWidget<UNUI_AIHPBarWidget>(CachedPC, AIHPBarWidgetClass);
            if (Bar)
            {
                Bar->AddToViewport(10);
                AI->OnAIHPChanged.AddDynamic(Bar, &UNUI_AIHPBarWidget::OnHPChanged);
                AI->OnAIDamaged.AddDynamic(Bar, &UNUI_AIHPBarWidget::OnDamaged);

                FAIHPBarEntry Entry;
                Entry.AI = WeakAI;
                Entry.Widget = Bar;
                AIHPBars.Add(Entry);
            }
        }

        BoundAIActors.Add(WeakAI);
    }

    // 나중에 스폰되는 AI도 잡기 위해 재스캔
    GetWorld()->GetTimerManager().SetTimer(
        AIBindTimerHandle, this, &UNUI_HUDWidget::TryBindAIDamageEvents, 2.f, false);
}

void UNUI_HUDWidget::OnPlayerCritRateChanged(float NewCritRate)
{
    CachedCritRate = NewCritRate;
}

void UNUI_HUDWidget::OnAIDamagedAtLocation(float DamageAmount, FVector WorldLocation, bool bCritical)
{
    {
        if (!DamageNumberWidgetClass || !CachedPC) return;

        FVector2D ScreenPos;
        if (!CachedPC->ProjectWorldLocationToScreen(WorldLocation, ScreenPos, true)) return;

        const float DPI = UWidgetLayoutLibrary::GetViewportScale(this);
        ScreenPos /= DPI;

        // 랜덤 방향 (-150° ~ -30°, 위쪽 부채꼴)
        const float AngleRad = FMath::DegreesToRadians(FMath::RandRange(-150.f, -30.f));
        const float Dist = FMath::RandRange(30.f, 50.f);
        const float VelX = FMath::Cos(AngleRad) * Dist / 0.8f;
        const float VelY = (FMath::Sin(AngleRad) * Dist - FMath::RandRange(25.f, 50.f)) / 0.8f;

        const float FontSize = bCritical ? 34.f : 20.f;

        UNUI_DamageNumberWidget* W = CreateWidget<UNUI_DamageNumberWidget>(CachedPC, DamageNumberWidgetClass);
        if (!W) return;

        W->AddToViewport(150);
        W->Play(DamageAmount, ScreenPos, FVector2D(VelX, VelY), FontSize, bCritical);

    }
}

void UNUI_HUDWidget::OpenQuestAcceptWidget(const TArray<FName>& QuestIds)
{
	if (!QuestAcceptWidget) return;

	QuestAcceptWidget->SetNPCQuests(QuestIds);
	QuestAcceptWidget->OpenWidget();
}

void UNUI_HUDWidget::EnsureLevelUpWidget()
{
    if (LevelUpWidget || !CachedPC)
    {
        return;
    }

    if (!LevelUpWidgetClass)
    {
        static const TCHAR* LevelUpWidgetPath = TEXT("/Game/UI/WBP_Level_UPWidget.WBP_Level_UPWidget_C");
        LevelUpWidgetClass = StaticLoadClass(UNUI_Level_UPWidget::StaticClass(), nullptr, LevelUpWidgetPath);
    }

    if (!LevelUpWidgetClass)
    {
        return;
    }

    LevelUpWidget = CreateWidget<UNUI_Level_UPWidget>(CachedPC, LevelUpWidgetClass);
    if (!LevelUpWidget)
    {
        return;
    }

    LevelUpWidget->AddToViewport(300);
    LevelUpWidget->SetVisibility(ESlateVisibility::Hidden);
}

void UNUI_HUDWidget::UpdateLevelUpWidgetPosition()
{
    if (!LevelUpWidget || !LevelUpWidget->IsShowingLevelUp() || !CachedPC)
    {
        return;
    }

    APlayerCharacter* Player = Cast<APlayerCharacter>(CachedPC->GetPawn());
    if (!Player)
    {
        return;
    }

    float HeadOffsetZ = LevelUpHeadOffsetZ;
    if (const UCapsuleComponent* Capsule = Player->FindComponentByClass<UCapsuleComponent>())
    {
        HeadOffsetZ = Capsule->GetScaledCapsuleHalfHeight() + 40.f;
    }

    const FVector HeadWorld = Player->GetActorLocation() + FVector(0.f, 0.f, HeadOffsetZ);

    FVector2D ScreenPos;
    if (!CachedPC->ProjectWorldLocationToScreen(HeadWorld, ScreenPos, true))
    {
        return;
    }

    const float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);
    ScreenPos /= DPIScale;
    ScreenPos -= FVector2D(LevelUpHalfW, LevelUpHalfH);

    LevelUpWidget->SetScreenPosition(ScreenPos);
}
