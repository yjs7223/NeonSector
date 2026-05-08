#include "NUI_LockInteractWidget.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Border.h"
#include "Engine/Texture2D.h"

const FLinearColor UNUI_LockInteractWidget::Color_Red = FLinearColor(0.8f, 0.1f, 0.1f, 1.0f);
const FLinearColor UNUI_LockInteractWidget::Color_RedBG = FLinearColor(0.8f, 0.1f, 0.1f, 0.15f);
const FLinearColor UNUI_LockInteractWidget::Color_Orange = FLinearColor(1.0f, 0.45f, 0.0f, 1.0f);
const FLinearColor UNUI_LockInteractWidget::Color_OrangeBG = FLinearColor(1.0f, 0.45f, 0.0f, 0.15f);
const FLinearColor UNUI_LockInteractWidget::Color_Green = FLinearColor(0.113f, 0.620f, 0.459f, 1.0f);
const FLinearColor UNUI_LockInteractWidget::Color_GreenBG = FLinearColor(0.113f, 0.620f, 0.459f, 0.15f);
const FLinearColor UNUI_LockInteractWidget::Color_White = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
const FLinearColor UNUI_LockInteractWidget::Color_WhiteSub = FLinearColor(0.75f, 0.75f, 0.75f, 1.0f);

void UNUI_LockInteractWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Txt_Key)
    {
        Txt_Key->SetText(FText::FromString(TEXT("F")));
        Txt_Key->SetColorAndOpacity(FSlateColor(Color_Red));
    }
    if (Txt_MainLabel)
    {
        Txt_MainLabel->SetText(FText::FromString(TEXT("Can't Open")));
        Txt_MainLabel->SetColorAndOpacity(FSlateColor(Color_White));
    }
    if (Txt_SubLabel)
    {
        Txt_SubLabel->SetText(FText::FromString(TEXT("Need Key")));
        Txt_SubLabel->SetColorAndOpacity(FSlateColor(Color_WhiteSub));
    }
    if (ProgressBar_Gauge) ProgressBar_Gauge->SetPercent(0.f);
    if (Border_Container)  Border_Container->SetBrushColor(Color_RedBG);
    if (Border_KeyBadge)   Border_KeyBadge->SetBrushColor(Color_RedBG);

    SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_LockInteractWidget::ApplyContainerImage(UTexture2D* Texture)
{
    if (!Border_Container) return;

    if (Texture)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(Texture);
        Brush.ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Border_Container->SetBrushFromTexture(Texture);
    }
}

void UNUI_LockInteractWidget::ShowLockInteract(const FString& ObjectName)
{
    if (Txt_Key)       Txt_Key->SetColorAndOpacity(FSlateColor(Color_Red));
    if (Txt_MainLabel) Txt_MainLabel->SetText(FText::FromString(TEXT("Can't Open")));
    if (ProgressBar_Gauge) ProgressBar_Gauge->SetPercent(0.f);
    if (Border_Container)  Border_Container->SetBrushColor(Color_RedBG);
    if (Border_KeyBadge)   Border_KeyBadge->SetBrushColor(Color_RedBG);

    ApplyContainerImage(Img_Locked);

    if (Txt_SubLabel)
        Txt_SubLabel->SetText(FText::FromString(
            ObjectName.IsEmpty() ? TEXT("Need Key") : ObjectName));

    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNUI_LockInteractWidget::HideLockInteract()
{
    SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_LockInteractWidget::SetUnlockingState(float Progress)
{
    if (Txt_Key)       Txt_Key->SetColorAndOpacity(FSlateColor(Color_Orange));
    if (Txt_MainLabel) Txt_MainLabel->SetText(FText::FromString(TEXT("UnLock...")));
    if (Border_Container)  Border_Container->SetBrushColor(Color_OrangeBG);
    if (Border_KeyBadge)   Border_KeyBadge->SetBrushColor(Color_OrangeBG);
    if (ProgressBar_Gauge) ProgressBar_Gauge->SetPercent(Progress);

    ApplyContainerImage(Img_Unlocking);

    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNUI_LockInteractWidget::SetUnlockedState()
{
    if (Txt_Key)       Txt_Key->SetColorAndOpacity(FSlateColor(Color_Green));
    if (Txt_MainLabel) Txt_MainLabel->SetText(FText::FromString(TEXT("Open!")));
    if (Border_Container)  Border_Container->SetBrushColor(Color_GreenBG);
    if (Border_KeyBadge)   Border_KeyBadge->SetBrushColor(Color_GreenBG);
    if (ProgressBar_Gauge) ProgressBar_Gauge->SetPercent(1.f);

    ApplyContainerImage(Img_Unlocked);

    SetVisibility(ESlateVisibility::HitTestInvisible);
}