#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_CrossHairWidget.h"
#include "Project_N/Data/WeaponDataAsset.h"
#include "NUI_HUDWidget.generated.h"

class UTextBlock;
class UWidgetAnimation;
class UNUI_HitEffectWidget;
class UNUI_StatusWidget;        // ★ 세 위젯 대신 하나로
class UNUI_CursorDistanceWidget;
class UNUI_CrossHairWidget;
class UNUI_DirectionalVignetteWidget;
class UNUI_MiniMapWidget;
class UNUI_BulletCountWidget;
class UNUI_EscapeWidget;
class UNUI_InteractWidget;
class UNUI_LockInteractWidget;
class ANExtractZone;
class ANInteractDoor;
class ANInteractCrate;
class ANPlayerController;
class APlayerCharacter;
class UNUI_ReloadBarWidget;
class UNUI_BossZoneWidget;
class ANBossZone;
class UNUI_DamageNumberWidget;
class AAICharacterBase;
class UNUI_BossHPBarWidget;
class AMechBossAICharacter;
class UNUI_AIHPBarWidget;
class UNUI_QuestAcceptWidget;
class UNUI_QuickSlotPanel;
class UNUI_Level_UPWidget;
class UUserWidget;
class ANPlayerState;
enum class ENGamePhase : uint8;
enum class EBossZoneType : uint8;

USTRUCT()
struct FDirectionIndicator
{
    GENERATED_BODY()

    UPROPERTY()
    TObjectPtr<UNUI_DirectionalVignetteWidget> Widget;

    FVector AttackerLocation;
    float LifeTime = 1.5f;
};

UCLASS()
class NEONUI_API UNUI_HUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual void NativeDestruct() override;
    /*virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;*/

    // ── 스탯 업데이트 ──────────────────────────
    UFUNCTION(BlueprintCallable)
    void UpdateHP(float CurrentHP, float MaxHP);

    UFUNCTION(BlueprintCallable)
    void UpdateShield(float CurrentShield, float MaxShield);

    UFUNCTION(BlueprintCallable)
    void UpdateStamina(float CurrentStamina, float MaxStamina);

    UFUNCTION()
    void OnShieldRegenProgress(float Progress);

    UFUNCTION()
    void OnStaminaRegenProgress(float Progress);

    // ── 탄약 ───────────────────────────────────
    UFUNCTION(BlueprintCallable)
    void SetAmmo(int32 Current, int32 Max);

    UFUNCTION(BlueprintCallable)
    void SetHealth(float Current, float Max);

    UFUNCTION(BlueprintCallable)
    void UpdateAmmo(int32 CurrentAmmo, int32 MaxAmmo, EWeaponType WeaponType = EWeaponType::None);

    // ── 크로스헤어 ─────────────────────────────
    UFUNCTION(BlueprintCallable)
    void SetCrosshairState(ECrosshairState NewState);

    UFUNCTION(BlueprintCallable)
    void AddCrosshairKick(float Kick);

    UFUNCTION(BlueprintCallable)
    void UpdateCrosshairPosition(FVector2D NewPos);

    UFUNCTION(BlueprintCallable)
    void SetDistanceWidgetVisible(bool bVisible);

    UFUNCTION(BlueprintCallable)
    void ShowDirectionIndicatorFromLocation(FVector AttackerLocation, FVector PlayerLocation);

    UFUNCTION(BlueprintCallable)
    void ToggleInfoControllerText();


    // ── 델리게이트 콜백 ────────────────────────
    UFUNCTION()
    void OnPlayerHPChanged(float CurrentHP, float MaxHP);

    UFUNCTION()
    void OnPlayerStaminaChanged(float CurrentStamina, float MaxStamina);

    UFUNCTION()
    void OnPlayerHit(float DamageStrength);

    UFUNCTION()
    void OnPlayerShieldChanged(float CurrentShield, float MaxShield);

    UFUNCTION()
    void OnPlayerAimingChanged(bool bNewAiming);

    UFUNCTION()
    void OnPlayerDirectionalHit(FVector ShotOrigin);

    UFUNCTION()
    void OnPlayerAmmoChanged(int32 CurrentAmmo, int32 MaxAmmo, EWeaponType WeaponType);

    UFUNCTION()
    void OnPlayerLevelUp(int32 NewLevel);

    UFUNCTION()
    void OnPlayerLevelChanged(float NewLevelValue);

    // 재장전 링 진행도 콜백 (GunActor → PlayerCharacter → 여기 → CrosshairWidget)
    UFUNCTION()
    void OnReloadProgress(float Progress);

    UFUNCTION()
    void OnInteractFocus(FString ActionName, FString ObjectName, bool bLocked);

    UFUNCTION()
    void OnInteractBlur();

    UFUNCTION()
    void OnInteractLocked();

    UFUNCTION()
    void OnInteractUnlocking(float Progress);

    UFUNCTION()
    void OnInteractUnlocked();

    // 이동 상태 변경 콜백 — Walk/Sprint/Idle 크로스헤어 전환
    UFUNCTION()
    void OnPlayerWalkChanged(bool bIsWalking);

    UFUNCTION()
    void OnPlayerCritRateChanged(float NewCritRate);

    UFUNCTION()
    void OnToggleHelpUIRequested();


    UFUNCTION()
    void TryBindAIDamageEvents();

    UFUNCTION()
    void OnAIDamagedAtLocation(float DamageAmount, FVector WorldLocation, bool bCritical);

    void UpdateHideoutOnlyWidgetVisibility();
    ENGamePhase ResolveCurrentGamePhase() const;

protected:
    UFUNCTION()
    void HandleMenuRootOpened(int32 TabIndex);

    UFUNCTION()
    void HandleMenuRootClosed();

    void BindMessageOwnerState();

    UFUNCTION()
    void HandleGlobalMessageAnimationFinished();

    void HandleInventoryActionMessage(const FString& InMessage);
    void HandleControllerGlobalMessage(const FString& InMessage);
    void ShowGlobalMessageInternal(const FString& InMessage);

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UUserWidget> InfoWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> GlobalMessageText;

    UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
    TObjectPtr<UWidgetAnimation> GlobalMessageAnim;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> TxtHealth;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> TxtAmmo;

    // ★ 기존 HPWidget + ShieldWidget + StaminaWidget → StatusWidget 하나로
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_StatusWidget> StatusWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_CrossHairWidget> CrosshairWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_CursorDistanceWidget> CursorDistanceWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_HitEffectWidget> HitEffectWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_BulletCountWidget> BulletCountWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_QuickSlotPanel> QuickSlotPanel;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DirectionUI")
    TSubclassOf<UNUI_DirectionalVignetteWidget> DirectionWidgetClass;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_MiniMapWidget> MiniMapWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_EscapeWidget> EscapeWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_InteractWidget> InteractWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_LockInteractWidget> InteractWidget_Locked;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_ReloadBarWidget> ReloadBarWidget;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_BossZoneWidget> BossZoneWidget;

    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UNUI_DamageNumberWidget> DamageNumberWidgetClass;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UNUI_BossHPBarWidget> BossHPBarWidget;

    FTimerHandle BossZoneTimerHandle;

    UFUNCTION()
    void TryBindBossZone();

    UFUNCTION(BlueprintCallable)
    void PlayDamageFlash(float Strength);

    // Pawn 빙의 시 한번만 호출
    UFUNCTION()
    void TryBindDelegates();

    // 타이머로 한번만 호출
    UFUNCTION()
    void TryBindEscapeZone();

    FTimerHandle EscapeZoneTimerHandle;

    UPROPERTY()
    TArray<FDirectionIndicator> DirectionIndicators;

    UPROPERTY()
    TObjectPtr<ANPlayerController> CachedPC;


    UPROPERTY()
    TObjectPtr<ANPlayerState> MessageOwnerState;

    UFUNCTION()
    void OnPossessedPawnChanged_HUD(APawn* OldPawn, APawn* NewPawn);

    UFUNCTION()
    void OnPlayerSpreadChanged(float SpreadDeg);

    UFUNCTION()
    void OnPlayerCrosshairKick(float KickAmount);

    UFUNCTION()
    void OnPlayerFiringChanged(bool bIsFiring);

    UFUNCTION()
    void OnBossIntroFinished();


    UFUNCTION() 
    void TryBindBossHP();
    UFUNCTION() 
    void OnBossHPChanged(float CurrentHP, float MaxHP);
    UFUNCTION() 
    void OnBossPhaseTransitionStarted();
    UFUNCTION() 
    void OnBossPhase2Activated();
    UFUNCTION()
    void OnBossDied();

    UFUNCTION()
    void OnBossZoneStateChanged(float HoldTime, int32 PlayerCount, EBossZoneType ZoneType);


    bool bDelegateBound = false;
    bool bEscapeZoneBound = false;
    bool bInteractBound = false;
    bool bIsAiming = false;
    bool bBossZoneBound = false;

    private:

     TSet<TWeakObjectPtr<AAICharacterBase>> BoundAIActors;
     FTimerHandle AIBindTimerHandle;


     static constexpr int32  FountainCount = 4;
     static constexpr float  FountainSpread = 50.f;  // px, 퍼짐 반경
     static constexpr float  FountainRise = 50.f;  // px, 상승 높이
     static constexpr float  FountainDur = 0.8f;  // Duration과 동일
     float CachedCritRate = 0.05f;      // 플레이어 치명타 확률 캐시

     bool bBossHPBarBound = false;
     FTimerHandle BossHPBindTimerHandle;
     FTimerHandle BossHPHideTimerHandle;
     bool bMenuRootOpen = false;
     bool bGlobalMessageAnimationPlaying = false;
     TObjectPtr<AMechBossAICharacter> CachedBoss;
     float GlobalMessageDuration = 2.0f;
     float GlobalMessageRemainingTime = 0.0f;


     // AI HP바 위젯 클래스 (BP에서 지정)
     UPROPERTY(EditDefaultsOnly, Category = "UI")
     TSubclassOf<UNUI_AIHPBarWidget> AIHPBarWidgetClass;

public:
     // NPC 인터랙션 시 외부에서 호출
     void OpenQuestAcceptWidget(const TArray<FName>& QuestIds);

protected:
     UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
     TObjectPtr<UNUI_QuestAcceptWidget> QuestAcceptWidget;

     UPROPERTY(BlueprintReadOnly)
     TObjectPtr<UNUI_Level_UPWidget> LevelUpWidget;

     UPROPERTY(EditDefaultsOnly, Category = "UI")
     TSubclassOf<UNUI_Level_UPWidget> LevelUpWidgetClass;

     // AI → HP바 매핑
     struct FAIHPBarEntry
     {
         TWeakObjectPtr<AAICharacterBase> AI;
         TObjectPtr<UNUI_AIHPBarWidget>   Widget;
     };
     TArray<FAIHPBarEntry> AIHPBars;

     // HP바 머리 위 Z 오프셋
     static constexpr float AIHPBarHeadZ = 110.f;  // 머리 위로
     static constexpr float AIHPBarHalfW = 40.f;   // 중앙 정렬 (음수 제거)
     static constexpr float AIHPBarHalfH = 15.f;

private:
     void EnsureLevelUpWidget();
     void UpdateLevelUpWidgetPosition();

     static constexpr float LevelUpHeadOffsetZ = 120.f;
     static constexpr float LevelUpHalfW = 100.f;
     static constexpr float LevelUpHalfH = 40.f;
};
