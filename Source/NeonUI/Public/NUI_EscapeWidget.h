#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_EscapeWidget.generated.h"

class UTextBlock;
class UImage;
class UBorder;
class ANExtractZone;

UCLASS()
class NEONUI_API UNUI_EscapeWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // ── NUI_HUDWidget에서 호출: ExtractZone 델리게이트 바인딩 ──
    UFUNCTION(BlueprintCallable)
    void BindToExtractZone(ANExtractZone* InZone);

    // ── NExtractZone 델리게이트 콜백 (1개로 통합) ────────────
    UFUNCTION()
    void OnExtractStateChanged(float HoldTime, int32 PlayerCount, int32 RequiredCount);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual void NativeDestruct() override;

    // ── BindWidget — WBP 변수명과 반드시 동일해야 함 ──────────
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_Timer;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_Label;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_PlayerCount;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_ResetMsg;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_PanelBG;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Icon;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Dot_1;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Dot_2;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Pip_1;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Pip_2;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Pip_3;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Pip_4;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UImage> Img_Pip_5;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UBorder> Border_Divider;

    // ── 텍스처 에셋 (WBP 에디터에서 할당) ─────────────────────
    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_EscapeIcon_Warning;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_EscapeIcon_Reset;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_PlayerDot_Active;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_PlayerDot_Inactive;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_PipBar_Active;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_PipBar_Inactive;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_Panel_BG_Normal;

    UPROPERTY(EditAnywhere, Category = "N|EscapeUI|Textures")
    TObjectPtr<UTexture2D> T_Panel_BG_Reset;

private:
    float TotalTime = 5.0f;
    float RemainingTime = 5.0f;
    int32 RequiredCount = 1;
    bool  bCounting = false;
    bool  bIsReset = false;

    // Zone 1개가 아닌 레벨 내 모든 Zone에 바인딩
    UPROPERTY()
    TArray<TObjectPtr<ANExtractZone>> BoundZones;

    void ApplyNormalState();
    void ApplyResetState();
    void UpdateTimerText(float InTime);
    void UpdatePips(float InTime);
    void UpdateDots(int32 InCount);
    void UpdatePlayerCountText(int32 InCount);
    void SetDotTexture(UImage* Dot, bool bActive);
    void SetPipTexture(UImage* Pip, bool bActive);

    static const FLinearColor Color_Amber;
    static const FLinearColor Color_AmberLabel;
    static const FLinearColor Color_AmberSub;
    static const FLinearColor Color_AmberDivider;
    static const FLinearColor Color_Red;
    static const FLinearColor Color_RedLabel;
    static const FLinearColor Color_RedSub;
};