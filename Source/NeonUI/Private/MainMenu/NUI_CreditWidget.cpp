// Fill out your copyright notice in the Description page of Project Settings.

#include "MainMenu/NUI_CreditWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Layout/Margin.h"

void UNUI_CreditWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Btn_Back2)
    {
        Btn_Back2->OnClicked.RemoveDynamic(this, &UNUI_CreditWidget::OnBtn_Back2Clicked);
        Btn_Back2->OnClicked.AddDynamic(this, &UNUI_CreditWidget::OnBtn_Back2Clicked);
    }

    PrepareCreditScroll();

    if (bAutoStartCreditScroll)
    {
        StartCreditScroll();
    }
}

void UNUI_CreditWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (!bCreditScrollActive || !CreditTextBlock)
    {
        return;
    }

    CreditScrollOffset -= CreditScrollSpeed * InDeltaTime;
    ApplyCreditScrollOffset(CreditScrollOffset);

    if (CreditScrollOffset <= CreditScrollEndOffset)
    {
        if (bLoopCreditScroll)
        {
            ResetCreditScroll();
        }
        else
        {
            bCreditScrollActive = false;
        }
    }
}

void UNUI_CreditWidget::StartCreditScroll()
{
    if (!PrepareCreditScroll())
    {
        return;
    }

    ResetCreditScroll();
    bCreditScrollActive = true;
}

void UNUI_CreditWidget::ResetCreditScroll()
{
    if (!PrepareCreditScroll())
    {
        return;
    }

    ForceLayoutPrepass();

    const float MaskHeight = GetCreditMaskHeight();
    const float ContentHeight = GetCreditContentHeight();

    CreditScrollOffset = MaskHeight + CreditStartPadding;
    CreditScrollEndOffset = -ContentHeight - CreditEndPadding;

    ApplyCreditScrollOffset(CreditScrollOffset);
}

void UNUI_CreditWidget::OnBtn_Back2Clicked()
{
    OnBackClicked.Broadcast();
}

bool UNUI_CreditWidget::PrepareCreditScroll()
{
    if (bCreditScrollPrepared && CreditTextBlock)
    {
        return true;
    }

    CreditTextBlock = FindCreditTextBlock();
    if (!CreditTextBlock)
    {
        return false;
    }

    UPanelWidget* OriginalParent = CreditTextBlock->GetParent();
    UCanvasPanel* CanvasParent = Cast<UCanvasPanel>(OriginalParent);
    UCanvasPanelSlot* OriginalCanvasSlot = Cast<UCanvasPanelSlot>(CreditTextBlock->Slot);

    if (!RuntimeCreditMaskBox && WidgetTree && CanvasParent && OriginalCanvasSlot)
    {
        const FAnchors Anchors = OriginalCanvasSlot->GetAnchors();
        const FVector2D Alignment = OriginalCanvasSlot->GetAlignment();
        const FVector2D Position = OriginalCanvasSlot->GetPosition();
        const FVector2D Size = OriginalCanvasSlot->GetSize();
        const bool bAutoSize = OriginalCanvasSlot->GetAutoSize();
        const int32 ZOrder = OriginalCanvasSlot->GetZOrder();

        CanvasParent->RemoveChild(CreditTextBlock);

        RuntimeCreditMaskBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RuntimeCreditMaskBox"));
        RuntimeCreditContent = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("RuntimeCreditContent"));

        RuntimeCreditMaskBox->SetClipping(EWidgetClipping::ClipToBounds);
        RuntimeCreditMaskBox->SetWidthOverride(Size.X);
        RuntimeCreditMaskBox->SetHeightOverride(Size.Y);
        RuntimeCreditMaskBox->SetContent(RuntimeCreditContent);

        UCanvasPanelSlot* MaskSlot = Cast<UCanvasPanelSlot>(CanvasParent->AddChild(RuntimeCreditMaskBox));
        if (MaskSlot)
        {
            MaskSlot->SetAnchors(Anchors);
            MaskSlot->SetAlignment(Alignment);
            MaskSlot->SetPosition(Position);
            MaskSlot->SetSize(Size);
            MaskSlot->SetAutoSize(bAutoSize);
            MaskSlot->SetZOrder(ZOrder);
        }

        UOverlaySlot* TextSlot = RuntimeCreditContent->AddChildToOverlay(CreditTextBlock);
        if (TextSlot)
        {
            TextSlot->SetHorizontalAlignment(HAlign_Fill);
            TextSlot->SetVerticalAlignment(VAlign_Top);
            TextSlot->SetPadding(FMargin(0.0f));
        }
    }
    else if (OriginalParent)
    {
        OriginalParent->SetClipping(EWidgetClipping::ClipToBounds);
    }

    bCreditScrollPrepared = true;
    return true;
}

UTextBlock* UNUI_CreditWidget::FindCreditTextBlock() const
{
    if (!WidgetTree)
    {
        return nullptr;
    }

    UTextBlock* BestMatch = nullptr;
    int32 BestScore = 0;

    WidgetTree->ForEachWidget([&BestMatch, &BestScore](UWidget* Widget)
    {
        UTextBlock* TextBlock = Cast<UTextBlock>(Widget);
        if (!TextBlock)
        {
            return;
        }

        const FString Text = TextBlock->GetText().ToString();
        if (Text.IsEmpty())
        {
            return;
        }

        int32 Score = Text.Len();

        if (Text.Contains(TEXT("ASSORTROCK")) || Text.Contains(TEXT("SPECIAL THANKS")))
        {
            Score += 100000;
        }

        if (Text.Contains(TEXT("licensed under")) || Text.Contains(TEXT("This work")))
        {
            Score += 50000;
        }

        if (Text.Contains(TEXT("\n")))
        {
            Score += 10000;
        }

        if (Score > BestScore)
        {
            BestScore = Score;
            BestMatch = TextBlock;
        }
    });

    return BestMatch;
}

void UNUI_CreditWidget::ApplyCreditScrollOffset(float InOffsetY)
{
    if (!CreditTextBlock)
    {
        return;
    }

    FWidgetTransform Transform = CreditTextBlock->GetRenderTransform();
    Transform.Translation.Y = InOffsetY;
    CreditTextBlock->SetRenderTransform(Transform);
}

float UNUI_CreditWidget::GetCreditMaskHeight() const
{
    if (RuntimeCreditMaskBox)
    {
        const FVector2D Size = RuntimeCreditMaskBox->GetCachedGeometry().GetLocalSize();
        if (Size.Y > KINDA_SMALL_NUMBER)
        {
            return Size.Y;
        }
    }

    if (CreditTextBlock)
    {
        const UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(CreditTextBlock->Slot);
        if (CanvasSlot)
        {
            return CanvasSlot->GetSize().Y;
        }
    }

    return 435.0f;
}

float UNUI_CreditWidget::GetCreditContentHeight() const
{
    if (!CreditTextBlock)
    {
        return 0.0f;
    }

    const FVector2D DesiredSize = CreditTextBlock->GetDesiredSize();
    if (DesiredSize.Y > KINDA_SMALL_NUMBER)
    {
        return DesiredSize.Y;
    }

    return GetCreditMaskHeight();
}
