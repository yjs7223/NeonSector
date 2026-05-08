#include "NUI_Level_UPWidget.h"

#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UNUI_Level_UPWidget::NativeConstruct()
{
    Super::NativeConstruct();

    SetVisibility(ESlateVisibility::Hidden);
    SetRenderOpacity(0.f);

    if (Text_GlitchR)
    {
        Text_GlitchR->SetColorAndOpacity(FLinearColor(1.f, 0.f, 0.f, 0.6f));
    }

    if (Text_GlitchB)
    {
        Text_GlitchB->SetColorAndOpacity(FLinearColor(0.f, 0.8f, 1.f, 0.6f));
    }

    if (Text_Main)
    {
        Text_Main->SetRenderOpacity(0.f);
        Text_Main->SetRenderTranslation(FVector2D::ZeroVector);
    }

    if (Text_GlitchR)
    {
        Text_GlitchR->SetRenderOpacity(0.f);
        Text_GlitchR->SetRenderTranslation(FVector2D(4.f, 0.f));
    }

    if (Text_GlitchB)
    {
        Text_GlitchB->SetRenderOpacity(0.f);
        Text_GlitchB->SetRenderTranslation(FVector2D(-4.f, 0.f));
    }
}

void UNUI_Level_UPWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(GlitchTimer);
        World->GetTimerManager().ClearTimer(HideTimer);
    }

    Super::NativeDestruct();
}

void UNUI_Level_UPWidget::ShowLevelUp(int32 NewLevel)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    World->GetTimerManager().ClearTimer(GlitchTimer);
    World->GetTimerManager().ClearTimer(HideTimer);

    if (!IsShowingLevelUp() && LevelUpSound)
    {
        UGameplayStatics::PlaySound2D(this, LevelUpSound);
    }

    const FText LevelText = FText::Format(INVTEXT("LEVEL {0}"), FText::AsNumber(NewLevel));

    if (Text_Main)
    {
        Text_Main->SetText(LevelText);
        Text_Main->SetRenderOpacity(1.f);
        Text_Main->SetRenderTranslation(FVector2D::ZeroVector);
    }

    if (Text_GlitchR)
    {
        Text_GlitchR->SetText(LevelText);
        Text_GlitchR->SetRenderOpacity(1.f);
        Text_GlitchR->SetRenderTranslation(FVector2D(4.f, 0.f));
    }

    if (Text_GlitchB)
    {
        Text_GlitchB->SetText(LevelText);
        Text_GlitchB->SetRenderOpacity(1.f);
        Text_GlitchB->SetRenderTranslation(FVector2D(-4.f, 0.f));
    }

    GlitchStep = 0;
    SetVisibility(ESlateVisibility::HitTestInvisible);
    SetRenderOpacity(1.f);

    World->GetTimerManager().SetTimer(
        GlitchTimer,
        this,
        &UNUI_Level_UPWidget::StepGlitch,
        GlitchInterval,
        true);
}

void UNUI_Level_UPWidget::SetScreenPosition(const FVector2D& ScreenPosition)
{
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
    {
        CanvasSlot->SetPosition(ScreenPosition);
        return;
    }

    SetPositionInViewport(ScreenPosition, false);
}

bool UNUI_Level_UPWidget::IsShowingLevelUp() const
{
    return GetVisibility() != ESlateVisibility::Hidden
        && GetVisibility() != ESlateVisibility::Collapsed;
}

void UNUI_Level_UPWidget::StepGlitch()
{
    if (GlitchStep < GlitchOffsets.Num())
    {
        const float Offset = GlitchOffsets[GlitchStep];

        if (Text_GlitchR)
        {
            Text_GlitchR->SetRenderTranslation(FVector2D(Offset + 4.f, 0.f));
        }

        if (Text_GlitchB)
        {
            Text_GlitchB->SetRenderTranslation(FVector2D(-Offset - 4.f, 0.f));
        }

        ++GlitchStep;
        return;
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(GlitchTimer);
        World->GetTimerManager().SetTimer(
            HideTimer,
            this,
            &UNUI_Level_UPWidget::StartFadeOut,
            HoldDuration,
            false);
    }

    if (Text_GlitchR)
    {
        Text_GlitchR->SetRenderTranslation(FVector2D(4.f, 0.f));
    }

    if (Text_GlitchB)
    {
        Text_GlitchB->SetRenderTranslation(FVector2D(-4.f, 0.f));
    }
}

void UNUI_Level_UPWidget::StartFadeOut()
{
    PlayOutro();
}

void UNUI_Level_UPWidget::PlayOutro()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(GlitchTimer);
        World->GetTimerManager().ClearTimer(HideTimer);
    }

    if (Text_Main)
    {
        Text_Main->SetRenderOpacity(0.f);
        Text_Main->SetRenderTranslation(FVector2D::ZeroVector);
    }

    if (Text_GlitchR)
    {
        Text_GlitchR->SetRenderOpacity(0.f);
        Text_GlitchR->SetRenderTranslation(FVector2D(4.f, 0.f));
    }

    if (Text_GlitchB)
    {
        Text_GlitchB->SetRenderOpacity(0.f);
        Text_GlitchB->SetRenderTranslation(FVector2D(-4.f, 0.f));
    }

    SetRenderOpacity(0.f);
    SetVisibility(ESlateVisibility::Hidden);
}
