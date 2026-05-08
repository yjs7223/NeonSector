#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_AIHPBarWidget.generated.h"

class UProgressBar;
class UImage;
class UWidgetAnimation;

UCLASS()
class NEONUI_API UNUI_AIHPBarWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION()
    void OnHPChanged(float CurrentHP, float MaxHP);

    UFUNCTION()
    void OnDamaged(float DamageAmount, FVector WorldLocation, bool bCritical);

    virtual void NativeConstruct() override;

protected:
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> HPBar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> GhostBar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> SlashLine;

    UPROPERTY(meta = (BindWidgetAnim), Transient)
    TObjectPtr<UWidgetAnimation> FlashAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Ghost")
    float GhostDecaySpeed = 0.8f;

    UPROPERTY(EditAnywhere, Category = "UI|Slash")
    float SlashDuration = 0.4f;

    UPROPERTY(EditAnywhere, Category = "UI|Slash")
    float SlashMaxScale = 1.5f;

    // HP바 자동 숨김 시간
    UPROPERTY(EditAnywhere, Category = "UI")
    float HideDuration = 2.f;

private:
    float TargetHPRatio = 1.f;
    float GhostHPRatio = 1.f;
    float CachedMaxHP = 100.f;
    float SlashHPRatio = 1.f;

    bool  bSlashActive = false;
    float SlashTimer = 0.f;
    float BarWidth = 0.f;
    bool  bNeedsTick = false;

    FTimerHandle HideTimer;
};
