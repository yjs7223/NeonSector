#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_InteractWidget.generated.h"

class UTextBlock;
class UImage;
class UBorder;
class UHorizontalBox;

UCLASS()
class NEONUI_API UNUI_InteractWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // ── HUDWidget에서 호출 ────────────────────────────────────
    UFUNCTION(BlueprintCallable)
    void ShowInteract(const FString& ActionName, const FString& ObjectName, bool bLocked = false);

    UFUNCTION(BlueprintCallable)
    void HideInteract();

protected:
    virtual void NativeConstruct() override;

    // ── BindWidget — WBP 변수명과 반드시 동일 ─────────────────
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_KeyIcon;      // "F"

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_ActionName;   // "열기"

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_ObjectName;   // "보급 상자"

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UBorder> Border_KeyBG;        // F 키 배경

private:
    // ── 컬러 상수 ─────────────────────────────────────────────
    static const FLinearColor Color_Green;       // #1D9E75
    static const FLinearColor Color_GreenBG;     // #1D9E75 15%
    static const FLinearColor Color_GreenBorder; // #1D9E75 45%
    static const FLinearColor Color_White;
    static const FLinearColor Color_WhiteSub;
};