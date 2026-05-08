#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_ReloadBarWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;

UCLASS()
class NEONUI_API UNUI_ReloadBarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Progress: 0.0 ~ 1.0, 1.0이면 완료 후 자동 숨김
    UFUNCTION(BlueprintCallable, Category = "ReloadBar")
    void SetReloadProgress(float Progress);

protected:
    virtual void NativeConstruct() override;

    void UpdateReloadDotFrame(float Progress);
    void ResetReloadVisual();

    // WBP에서 바인딩할 프로그레스바
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ReloadProgressBar;

    // WBP에서 바인딩할 도트 이미지
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UImage> ReloadDotImage;

    // WBP에서 바인딩할 텍스트 ("재장전 중")
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> TxtReloading;

    // 0~100% 단계별 도트 프레임. 11장을 넣으면 00~10 프레임으로 사용됨
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ReloadBar|Dots")
    TArray<TObjectPtr<UTexture2D>> ReloadDotFrames;

private:
    // 완료 후 숨김 타이머
    FTimerHandle HideTimerHandle;
};
