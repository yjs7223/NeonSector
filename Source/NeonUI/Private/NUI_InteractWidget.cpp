#include "NUI_InteractWidget.h"

#include "Components/TextBlock.h"
#include "Components/Border.h"

// ── 컬러 상수 ────────────────────────────────────────────────────
const FLinearColor UNUI_InteractWidget::Color_Green = FLinearColor(0.113f, 0.620f, 0.459f, 1.0f);  // #1D9E75
const FLinearColor UNUI_InteractWidget::Color_GreenBG = FLinearColor(0.113f, 0.620f, 0.459f, 0.15f); // #1D9E75 15%
const FLinearColor UNUI_InteractWidget::Color_GreenBorder = FLinearColor(0.113f, 0.620f, 0.459f, 0.45f); // #1D9E75 45%
const FLinearColor UNUI_InteractWidget::Color_White = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
const FLinearColor UNUI_InteractWidget::Color_WhiteSub = FLinearColor(0.75f, 0.75f, 0.75f, 1.0f);

// ─────────────────────────────────────────────────────────────────
void UNUI_InteractWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 기본 텍스트 세팅
    if (Txt_KeyIcon)
    {
        Txt_KeyIcon->SetText(FText::FromString(TEXT("F")));
        Txt_KeyIcon->SetColorAndOpacity(FSlateColor(Color_Green));
    }

    if (Border_KeyBG)
        Border_KeyBG->SetBrushColor(Color_GreenBG);

    SetVisibility(ESlateVisibility::Collapsed);
}

// ─────────────────────────────────────────────────────────────────
void UNUI_InteractWidget::ShowInteract(const FString& ActionName, const FString& ObjectName, bool bLocked)
{
    // 잠김 상태면 액션명을 "잠김"으로 교체하고 색상을 빨간 계열로
    const FString DisplayAction = bLocked ? TEXT("Lock") : ActionName;
    const FLinearColor ActionColor = bLocked ? FLinearColor(0.8f, 0.1f, 0.1f, 1.0f) : Color_White;
    const FLinearColor KeyColor = bLocked ? FLinearColor(0.8f, 0.1f, 0.1f, 1.0f) : Color_Green;
    const FLinearColor KeyBGColor = bLocked ? FLinearColor(0.8f, 0.1f, 0.1f, 0.15f) : Color_GreenBG;

    if (Txt_ActionName)
    {
        Txt_ActionName->SetText(FText::FromString(DisplayAction));
        Txt_ActionName->SetColorAndOpacity(FSlateColor(ActionColor));
    }

    if (Txt_ObjectName)
    {
        Txt_ObjectName->SetText(FText::FromString(ObjectName));
        Txt_ObjectName->SetColorAndOpacity(FSlateColor(Color_WhiteSub));
    }

    if (Txt_KeyIcon)
        Txt_KeyIcon->SetColorAndOpacity(FSlateColor(KeyColor));

    if (Border_KeyBG)
        Border_KeyBG->SetBrushColor(KeyBGColor);

    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNUI_InteractWidget::HideInteract()
{
    SetVisibility(ESlateVisibility::Collapsed);
}