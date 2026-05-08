#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "NUI_StatusWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UImage;
class UHorizontalBox;
class UTexture2D;
class UWidgetAnimation;

UCLASS()
class NEONUI_API UNUI_StatusWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    // ── HP ──────────────────────────────────────────────────────────
    // 실제 HP 프로그레스 바
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UProgressBar* HPBar;

    // 피격 후 천천히 따라오는 HP 고스트 바
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UProgressBar* GhostBar;

    // HP 수치 텍스트 (옵션)
    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UTextBlock* HPText;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UTextBlock* Level_number;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UImage* HP_Icon;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status|HP Icon")
    TObjectPtr<UTexture2D> HP_Icon_Normal;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status|HP Icon")
    TObjectPtr<UTexture2D> HP_Icon_Damaged;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status|HP Icon", meta = (ClampMin = "0.0"))
    float HP_Icon_DamagedDuration = 0.35f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status|HP Icon")
    FVector2D HP_Icon_Size = FVector2D(32.f, 32.f);

    // HP바 끝에 붙어 피격 시 펄스 효과를 내는 슬래시 라인
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UImage* SlashLine;

    // 피격 시 재생되는 플래시 애니메이션
    UPROPERTY(meta = (BindWidgetAnim), Transient)
    UWidgetAnimation* FlashAnim;

    // ── Shield ──────────────────────────────────────────────────────
    // 실드 프로그레스 바
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UProgressBar* ShieldBar;

    // 피격 후 천천히 따라오는 실드 고스트 바
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UProgressBar* ShieldGhostBar;

    // 실드 수치 텍스트 (옵션)
    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UTextBlock* ShieldText;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UImage* Shield_Icon;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UTextBlock* ShieldTimer;

    // 실드 회복까지 남은 딜레이를 시각화하는 바 (0→1로 차오름)
    // ── Stamina ─────────────────────────────────────────────────────
    // 스태미나 프로그레스 바
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UProgressBar* StaminaBar;

    // 스태미나 수치 텍스트 (옵션)
    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UTextBlock* StaminaText;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UTextBlock* Text_StaminaTimer;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    UHorizontalBox* StaminaTimer;

    // ── 고스트 설정 ─────────────────────────────────────────────────
    // 피격 후 고스트 바가 움직이기 시작할 때까지의 딜레이
    UPROPERTY(EditAnywhere, Category = "Status|Ghost")
    float GhostDelay = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status|Shield")
    float ShieldRegenDelayDuration = 10.f;

    // 고스트 바 감소 속도 (클수록 빠르게 따라옴)
    UPROPERTY(EditAnywhere, Category = "Status|Ghost")
    float GhostDecaySpeed = 1.5f;

    // 고스트 바 투명도
    UPROPERTY(EditAnywhere, Category = "Status|Ghost", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float GhostOpacity = 0.5f;

    // 스태미나 고스트 딜레이
    UPROPERTY(EditAnywhere, Category = "Status|Ghost")
    float StaminaGhostDelay = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status|Stamina")
    float StaminaRegenDelayDuration = 5.f;

    // 스태미나 고스트 감소 속도
    UPROPERTY(EditAnywhere, Category = "Status|Ghost")
    float StaminaGhostDecaySpeed = 2.f;

    // ── SlashLine 설정 ──────────────────────────────────────────────
    // 슬래시 펄스 전체 지속 시간
    UPROPERTY(EditAnywhere, Category = "Status|Slash")
    float SlashDuration = 0.4f;

    // 슬래시 최대 ScaleY (클수록 위아래로 더 튀어나옴)
    UPROPERTY(EditAnywhere, Category = "Status|Slash")
    float SlashMaxScale = 1.5f;

private:
    // ── HP 내부 상태 ────────────────────────────────────────────────
    // 현재 HP 비율 (0~1), HPBar와 동기화
    float CachedHPPercent = 1.f;
    // 고스트 바 현재 비율 (CachedHPPercent보다 느리게 따라옴)
    float GhostPercent = 1.f;
    // 고스트 딜레이 카운트다운
    float GhostDelayTimer = 0.f;
    // 원시 HP 값 캐시 (이전 프레임과 비교용)
    float Chr_HP = 0.f;
    float Chr_HPMax = 0.f;
    FTimerHandle HP_Icon_ResetTimerHandle;

    // ── Shield 내부 상태 ────────────────────────────────────────────
    // 현재 실드 비율 (0~1)
    float CachedShieldPercent = 1.f;
    bool bShieldWaitingForRegen = false;
    // 실드 고스트 비율 (CachedShieldPercent보다 느리게 따라옴)
    float ShieldGhostPercent = 1.f;
    // 실드 고스트 딜레이 카운트다운
    float ShieldGhostDelayTimer = 0.f;
    // 원시 실드 값 캐시 (이전 프레임과 비교용)
    float Chr_Shield = 0.f;
    float Chr_ShieldMax = 0.f;
    // 실드 회복 딜레이 진행률 (0~1)
    // ── Stamina 내부 상태 ───────────────────────────────────────────
    // 현재 스태미나 비율
    float CachedStaminaPercent = 1.f;
    // 스태미나 고스트 비율
    float StaminaGhostPercent = 1.f;
    // 스태미나 고스트 딜레이 카운트다운
    float StaminaGhostDelayTimer = 0.f;
    // 원시 스태미나 값 캐시
    float Chr_Stamina = 0.f;
    float Chr_StaminaMax = 0.f;
    bool bStaminaWaitingForRegen = false;

    // ── SlashLine 내부 상태 ─────────────────────────────────────────
    // 슬래시 펄스 재생 중 여부
    bool bSlashActive = false;
    // 슬래시 경과 시간
    float SlashTimer = 0.f;
    // HP바 픽셀 너비 캐시 (슬래시 위치 계산용)
    float BarWidth = 0.f;

    // 고스트/슬래시 진행 중일 때만 true — 틱 스킵 여부 제어
    bool bNeedsTick = false;

    // HP 고스트 바 매 프레임 업데이트
    void TickGhost(float DeltaTime);
    // 실드 고스트 바 매 프레임 업데이트
    void TickShieldGhost(float DeltaTime);
    // 스태미나 고스트 매 프레임 업데이트
    void TickStaminaGhost(float DeltaTime);
    // 슬래시 펄스 매 프레임 업데이트
    void TickSlash(float DeltaTime);
    // 세 틱이 전부 완료됐으면 bNeedsTick = false로 틱 끄기
    void TryStopTick();
    void ApplyHPIconTexture(UTexture2D* Texture);
    void ResetHPIconToNormal();

public:
    // HP 변경 시 HUDWidget에서 호출
    UFUNCTION(BlueprintCallable)
    void SetHP(float CurrentHP, float MaxHP);

    UFUNCTION(BlueprintCallable)
    void SetShieldRegenDelayDuration(float InShieldRegenDelayDuration);

    UFUNCTION(BlueprintCallable)
    void SetLevel(int32 CurrentLevel);

    // 실드 변경 시 HUDWidget에서 호출
    UFUNCTION(BlueprintCallable)
    void SetShield(float CurrentShield, float MaxShield);

    // Progress: 0.0 (딜레이 시작) → 1.0 (딜레이 완료, 실드 회복 시작)
    UFUNCTION(BlueprintCallable)
    void SetShieldRegenProgress(float Progress);

    UFUNCTION(BlueprintCallable)
    void SetStaminaRegenDelayDuration(float InStaminaRegenDelayDuration);

    UFUNCTION(BlueprintCallable)
    void SetStaminaRegenProgress(float Progress);

    // 스태미나 변경 시 HUDWidget에서 호출
    UFUNCTION(BlueprintCallable)
    void SetStamina(float CurrentStamina, float MaxStamina);


};
