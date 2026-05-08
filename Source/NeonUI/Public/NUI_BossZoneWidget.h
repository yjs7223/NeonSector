#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NBossZone.h"
#include "NUI_BossZoneWidget.generated.h"

class ANExtractZone;
class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;

UENUM()
enum class EBossZoneDisplayMode : uint8
{
    None,
    BossEnter,
    Extract
};

UCLASS()
class NEONUI_API UNUI_BossZoneWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "BossZone|UI")
    void OnBossZoneStateChanged(float HoldTime, int32 PlayerCount, EBossZoneType ZoneType);

    UFUNCTION(BlueprintCallable, Category = "BossZone|UI")
    void BindToExtractZone(ANExtractZone* InZone);

    UFUNCTION()
    void OnExtractStateChanged(float HoldTime, int32 PlayerCount, int32 RequiredCount);

    UFUNCTION(BlueprintCallable, Category = "BossZone|UI")
    void SetStatusMessage(const FString& Message);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_ZoneName;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_StatusMessage;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_PlayerCount;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ProgressBar_CountDown;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UImage> Img_PrimaryState;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UImage> Img_SecondaryState;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_PrimaryHeadline;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_SecondaryMessage;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_CountdownLabel;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_CountdownTime;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_StateLabel;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI|Textures")
    TObjectPtr<UTexture2D> BossEnterPrimaryImage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI|Textures")
    TObjectPtr<UTexture2D> BossEnterSecondaryImage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI|Textures")
    TObjectPtr<UTexture2D> ExtractPrimaryImage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI|Textures")
    TObjectPtr<UTexture2D> ExtractSecondaryImage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI")
    FText ZoneName = FText::FromString(TEXT("BOSS ZONE"));

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI")
    float DefaultBossEnterTime = 5.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossZone|UI")
    float DefaultExtractTime = 5.f;

private:
    bool bIsCounting = false;
    float RemainingTime = 0.f;
    float TotalHoldTime = 0.f;
    float BlinkElapsed = 0.f;
    int32 CachedPlayerCount = 0;
    int32 CachedRequiredCount = 0;
    bool bBlinkPrimaryImage = false;
    EBossZoneDisplayMode CurrentMode = EBossZoneDisplayMode::None;

    UPROPERTY()
    TArray<TObjectPtr<ANExtractZone>> BoundExtractZones;

    void ApplyBossLockedState();
    void ApplyBossCountingState();
    void ApplyExtractState(bool bUseCountdown);
    void UpdateCountdownVisuals();
    void UpdatePrimaryImageBlink();
    void ApplyModeImages();
    void UpdatePlayerCount(int32 Current);
    void SetTextSafe(UTextBlock* TargetText, const FString& InText) const;
    void SetTextColorSafe(UTextBlock* TargetText, const FLinearColor& InColor) const;
    void SetImageTextureSafe(UImage* TargetImage, UTexture2D* InTexture) const;
};
