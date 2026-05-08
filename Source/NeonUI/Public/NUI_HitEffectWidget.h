#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_HitEffectWidget.generated.h"

UCLASS()
class NEONUI_API UNUI_HitEffectWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    // 화면 전체를 덮는 데미지 이펙트 RetainerBox (머티리얼 적용)
    UPROPERTY(meta = (BindWidget))
    class URetainerBox* DamageRetainerBox;

    // RetainerBox에서 꺼낸 동적 머티리얼 인스턴스
    UPROPERTY()
    UMaterialInstanceDynamic* DamageMID;

public:
    // 피격 시 외부에서 호출 — Strength만큼 Opacity 누적
    UFUNCTION(BlueprintCallable)

    void PlayDamageFlash(float Strength = 1.f);

    // 현재 화면 Opacity (0이면 틱 스킵)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitEffect")
    float CurrentOpacity = 0.f;

    // Opacity가 0으로 수렴하는 속도
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitEffect")
    float FadeSpeed = 0.8f;

    // 이 값 이하면 0으로 스냅 (잔상 방지)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitEffect")
    float OpacityCutoff = 0.01f;

    // Opacity 최대치 (누적 상한선)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitEffect")
    float MaxOpacity = 1.f;
};