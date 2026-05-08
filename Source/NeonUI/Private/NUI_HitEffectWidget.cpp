#include "NUI_HitEffectWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/RetainerBox.h"

void UNUI_HitEffectWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // RetainerBox에서 머티리얼 인스턴스 추출
    if (DamageRetainerBox)
        DamageMID = DamageRetainerBox->GetEffectMaterial();

    // 시작 시 완전 투명
    CurrentOpacity = 0.f;
    if (DamageMID)
        DamageMID->SetScalarParameterValue(TEXT("Opacity"), CurrentOpacity);
}

void UNUI_HitEffectWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // Opacity가 이미 0이면 머티리얼 세팅 불필요 — 스킵
    if (!DamageMID || CurrentOpacity <= 0.f) return;

    // 0으로 부드럽게 감소
    CurrentOpacity = FMath::FInterpTo(CurrentOpacity, 0.f, InDeltaTime, FadeSpeed);

    // 잔상 방지: 컷오프 이하면 0으로 스냅
    if (CurrentOpacity < OpacityCutoff)
        CurrentOpacity = 0.f;

    DamageMID->SetScalarParameterValue(TEXT("Opacity"), CurrentOpacity);
}

void UNUI_HitEffectWidget::PlayDamageFlash(float Strength)
{
    if (!DamageMID) return;

    // 피격 강도만큼 Opacity 누적 (최대치 클램프)
    CurrentOpacity += Strength * 0.6f;
    CurrentOpacity = FMath::Clamp(CurrentOpacity, 0.f, MaxOpacity);
    DamageMID->SetScalarParameterValue(TEXT("Opacity"), CurrentOpacity);
}