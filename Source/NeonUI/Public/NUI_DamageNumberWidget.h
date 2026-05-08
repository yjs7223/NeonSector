#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_DamageNumberWidget.generated.h"

class UTextBlock;

// 파티클 하나 = 위젯 인스턴스 하나
// HUD에서 count만큼 CreateWidget 후 각각 Play() 호출
UCLASS()
class NEONUI_API UNUI_DamageNumberWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Velocity: 초기 속도(px/s), GravityY: 중력 가속도(px/s²)
    void Play(float Damage, FVector2D ScreenPos, FVector2D Velocity, float InFontSize, bool bCritical);

protected:
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> TxtDamage;

    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    static constexpr float Duration = 0.8f;
    static constexpr float FadeStart = 0.35f;
    static constexpr float PunchEnd = 0.12f;
    static constexpr float GravityY = 117.f; // 1.5 * rise(50) / DUR²(0.64)

    // #9AA0A8
    static constexpr float NormColor[3] = { 0.604f, 0.627f, 0.659f };
    // #C97A1A
    static constexpr float CritColor[3] = { 0.788f, 0.478f, 0.102f };

    bool      bActive = false;
    float     ElapsedTime = 0.f;
    FVector2D CurrentPos;
    FVector2D Vel;        // px/s
    float     PunchScale = 1.5f;
};