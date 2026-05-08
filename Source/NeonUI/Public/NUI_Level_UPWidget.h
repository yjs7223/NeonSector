// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_Level_UPWidget.generated.h"

class USoundBase;

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_Level_UPWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
    UFUNCTION(BlueprintCallable)
    void ShowLevelUp(int32 NewLevel);

    UFUNCTION(BlueprintCallable)
    void SetScreenPosition(const FVector2D& ScreenPosition);

    UFUNCTION(BlueprintCallable)
    bool IsShowingLevelUp() const;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidgetOptional))
    class UTextBlock* Text_Main;

    UPROPERTY(meta = (BindWidgetOptional))
    class UTextBlock* Text_GlitchR;

    UPROPERTY(meta = (BindWidgetOptional))
    class UTextBlock* Text_GlitchB;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelUp Sound", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USoundBase> LevelUpSound;

private:
    void StepGlitch();
    void StartFadeOut();
    void PlayOutro();

    FTimerHandle GlitchTimer;
    FTimerHandle HideTimer;
    int32 GlitchStep = 0;

    static constexpr float GlitchInterval = 0.05f;
    static constexpr float HoldDuration = 1.2f;
    static constexpr float FadeDuration = 0.4f;

    const TArray<float> GlitchOffsets = { -6.f, 6.f, -3.f, 3.f, -1.5f, 0.f };

};
