#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_LockInteractWidget.generated.h"

class UTextBlock;
class UProgressBar;
class UBorder;
class UImage;

UCLASS()
class NEONUI_API UNUI_LockInteractWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 잠긴 상태로 표시
    UFUNCTION(BlueprintCallable)
    void ShowLockInteract(const FString& ObjectName);

    UFUNCTION(BlueprintCallable)
    void HideLockInteract();

    // 해제 중 — 프로그레스바 + 주황색
    UFUNCTION(BlueprintCallable)
    void SetUnlockingState(float Progress);

    // 해제 완료 — 초록색
    UFUNCTION(BlueprintCallable)
    void SetUnlockedState();

    // Border_Container 이미지 교체
    // 잠김/해제중/해제완료 상태별로 에디터에서 텍스처 지정
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interact|Images")
    TObjectPtr<UTexture2D> Img_Locked;       // 잠김 (빨간)

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interact|Images")
    TObjectPtr<UTexture2D> Img_Unlocking;    // 해제 중 (주황)

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interact|Images")
    TObjectPtr<UTexture2D> Img_Unlocked;     // 해제 완료 (초록)

protected:
    virtual void NativeConstruct() override;

    // WBP_LockInteractWidget 변수명과 반드시 동일
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_Key;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_MainLabel;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UTextBlock> Txt_SubLabel;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UProgressBar> ProgressBar_Gauge;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UBorder> Border_Container;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    TObjectPtr<UBorder> Border_KeyBadge;

private:
    void ApplyContainerImage(UTexture2D* Texture);

    static const FLinearColor Color_Red;
    static const FLinearColor Color_RedBG;
    static const FLinearColor Color_Orange;
    static const FLinearColor Color_OrangeBG;
    static const FLinearColor Color_Green;
    static const FLinearColor Color_GreenBG;
    static const FLinearColor Color_White;
    static const FLinearColor Color_WhiteSub;
};