#include "Inventory/NUI_ContextMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"

void UNUI_ContextMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureWidgetTreeBuilt();
}

void UNUI_ContextMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTreeBuilt();

	if (PrimaryButton)
	{
		PrimaryButton->OnClicked.RemoveDynamic(this, &UNUI_ContextMenuWidget::HandlePrimaryClicked);
		PrimaryButton->OnClicked.AddDynamic(this, &UNUI_ContextMenuWidget::HandlePrimaryClicked);
	}

	if (SecondaryButton)
	{
		SecondaryButton->OnClicked.RemoveDynamic(this, &UNUI_ContextMenuWidget::HandleSecondaryClicked);
		SecondaryButton->OnClicked.AddDynamic(this, &UNUI_ContextMenuWidget::HandleSecondaryClicked);
	}

	if (TertiaryButton)
	{
		TertiaryButton->OnClicked.RemoveDynamic(this, &UNUI_ContextMenuWidget::HandleTertiaryClicked);
		TertiaryButton->OnClicked.AddDynamic(this, &UNUI_ContextMenuWidget::HandleTertiaryClicked);
	}

	if (QuaternaryButton)
	{
		QuaternaryButton->OnClicked.RemoveDynamic(this, &UNUI_ContextMenuWidget::HandleQuaternaryClicked);
		QuaternaryButton->OnClicked.AddDynamic(this, &UNUI_ContextMenuWidget::HandleQuaternaryClicked);
	}

	if (SplitConfirmButton)
	{
		SplitConfirmButton->OnClicked.RemoveDynamic(this, &UNUI_ContextMenuWidget::HandleSplitConfirmClicked);
		SplitConfirmButton->OnClicked.AddDynamic(this, &UNUI_ContextMenuWidget::HandleSplitConfirmClicked);
	}

	HideMenu();
}

void UNUI_ContextMenuWidget::ConfigureMenu(
	const FText& PrimaryLabel,
	bool bEnablePrimary,
	const FText& SecondaryLabel,
	bool bShowSecondary,
	bool bEnableSecondary,
	const FText& TertiaryLabel,
	bool bShowTertiary,
	bool bEnableTertiary,
	const FText& QuaternaryLabel,
	bool bShowQuaternary,
	bool bEnableQuaternary)
{
	EnsureWidgetTreeBuilt();

	if (PrimaryText)
	{
		PrimaryText->SetText(PrimaryLabel);
	}

	if (PrimaryButton)
	{
		PrimaryButton->SetIsEnabled(bEnablePrimary);
	}

	if (SecondaryText)
	{
		SecondaryText->SetText(SecondaryLabel);
	}

	if (SecondaryButton)
	{
		SecondaryButton->SetVisibility(bShowSecondary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		SecondaryButton->SetIsEnabled(bEnableSecondary);
	}

	if (TertiaryText)
	{
		TertiaryText->SetText(TertiaryLabel);
	}

	if (TertiaryButton)
	{
		TertiaryButton->SetVisibility(bShowTertiary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		TertiaryButton->SetIsEnabled(bEnableTertiary);
	}

	if (QuaternaryText)
	{
		QuaternaryText->SetText(QuaternaryLabel);
	}

	if (QuaternaryButton)
	{
		QuaternaryButton->SetVisibility(bShowQuaternary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		QuaternaryButton->SetIsEnabled(bEnableQuaternary);
	}
}

void UNUI_ContextMenuWidget::ShowAtViewportPosition(const FVector2D& ViewportPosition)
{
	EnsureWidgetTreeBuilt();
	LastViewportPosition = ViewportPosition;

	RefreshViewportPlacement();
	SetVisibility(ESlateVisibility::Visible);
}

void UNUI_ContextMenuWidget::HideMenu()
{
	CloseSplitEntry();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_ContextMenuWidget::OpenSplitEntry(int32 DefaultQuantity, int32 MaxQuantity)
{
	EnsureWidgetTreeBuilt();
	if (!SplitQuantityTextBox)
	{
		return;
	}

	CloseSplitEntry();
	SplitQuantityMax = FMath::Max(1, MaxQuantity);
	SplitQuantityTextBox->SetText(FText::AsNumber(FMath::Clamp(DefaultQuantity, 1, SplitQuantityMax)));
	SplitQuantityTextBox->SetVisibility(ESlateVisibility::Visible);
	if (SplitConfirmButton)
	{
		SplitConfirmButton->SetVisibility(ESlateVisibility::Visible);
	}
	RefreshViewportPlacement();
	SplitQuantityTextBox->SetKeyboardFocus();
}

void UNUI_ContextMenuWidget::CloseSplitEntry()
{
	if (SplitQuantityTextBox)
	{
		SplitQuantityTextBox->SetVisibility(ESlateVisibility::Collapsed);
		SplitQuantityTextBox->SetText(FText::GetEmpty());
	}

	if (SplitConfirmButton)
	{
		SplitConfirmButton->SetVisibility(ESlateVisibility::Collapsed);
	}

	SplitQuantityMax = 0;
}

bool UNUI_ContextMenuWidget::IsSplitEntryOpen() const
{
	return SplitQuantityTextBox && SplitQuantityTextBox->GetVisibility() != ESlateVisibility::Collapsed;
}

void UNUI_ContextMenuWidget::RefreshViewportPlacement()
{
	EnsureWidgetTreeBuilt();

	ForceLayoutPrepass();

	FVector2D MenuSize = GetDesiredSize();
	if (MenuSize.IsNearlyZero())
	{
		MenuSize = FallbackMenuSize;
	}

	if (!IsInViewport())
	{
		AddToViewport(2000);
	}

	FVector2D ViewportSize = FVector2D::ZeroVector;
	if (const UWorld* World = GetWorld())
	{
		ViewportSize = UWidgetLayoutLibrary::GetViewportWidgetGeometry(World).GetLocalSize();
	}

	FVector2D FinalPos = LastViewportPosition + FVector2D(12.f, 12.f);
	if (ViewportSize.X > 0.f && ViewportSize.Y > 0.f)
	{
		FinalPos.X = FMath::Clamp(FinalPos.X, 0.f, FMath::Max(0.f, ViewportSize.X - MenuSize.X));
		FinalPos.Y = FMath::Clamp(FinalPos.Y, 0.f, FMath::Max(0.f, ViewportSize.Y - MenuSize.Y));
	}

	SetAlignmentInViewport(FVector2D::ZeroVector);
	SetPositionInViewport(FinalPos, false);
	SetDesiredSizeInViewport(MenuSize);
}

void UNUI_ContextMenuWidget::HandlePrimaryClicked()
{
	OnPrimaryClicked.Broadcast();
}

void UNUI_ContextMenuWidget::HandleSecondaryClicked()
{
	OnSecondaryClicked.Broadcast();
}

void UNUI_ContextMenuWidget::HandleTertiaryClicked()
{
	OnTertiaryClicked.Broadcast();
}

void UNUI_ContextMenuWidget::HandleQuaternaryClicked()
{
	OnQuaternaryClicked.Broadcast();
}

void UNUI_ContextMenuWidget::HandleSplitConfirmClicked()
{
	if (!SplitQuantityTextBox)
	{
		return;
	}

	const FString RawText = SplitQuantityTextBox->GetText().ToString().TrimStartAndEnd();
	const int32 RequestedQuantity = FMath::Clamp(FCString::Atoi(*RawText), 1, SplitQuantityMax);
	if (RequestedQuantity <= 0)
	{
		if (SplitQuantityTextBox)
		{
			SplitQuantityTextBox->SetText(FText::GetEmpty());
		}
		return;
	}

	OnSplitSubmitted.Broadcast(RequestedQuantity);
}

void UNUI_ContextMenuWidget::EnsureWidgetTreeBuilt()
{
	if (!WidgetTree)
	{
		return;
	}

	if (PrimaryButton && PrimaryText && RootBox && RootSizeBox && QuaternaryButton && QuaternaryText && SplitQuantityTextBox && SplitConfirmButton && SplitConfirmText)
	{
		return;
	}

	if (WidgetTree->RootWidget && !RootSizeBox)
	{
		RootSizeBox = Cast<USizeBox>(WidgetTree->RootWidget);
	}

	if (RootSizeBox && !RootBox)
	{
		RootBox = Cast<UVerticalBox>(RootSizeBox->GetChildAt(0));
	}

	if (WidgetTree->RootWidget && RootSizeBox && RootBox && PrimaryButton && SecondaryButton && TertiaryButton && QuaternaryButton)
	{
		return;
	}

	if (!RootSizeBox)
	{
		RootSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ContextMenuSizeBox"));
		RootSizeBox->SetWidthOverride(FallbackMenuSize.X);
		WidgetTree->RootWidget = RootSizeBox;
	}

	if (!RootBox)
	{
		RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ContextMenuRoot"));
		RootSizeBox->AddChild(RootBox);
	}

	if (!PrimaryButton)
	{
		PrimaryButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("PrimaryButton"));
	}

	if (!PrimaryText)
	{
		PrimaryText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PrimaryText"));
		PrimaryText->SetText(FText::FromString(TEXT("Action")));
	}

	if (PrimaryButton->GetContent() == nullptr)
	{
		PrimaryButton->SetContent(PrimaryText);
	}

	if (RootBox->GetChildIndex(PrimaryButton) == INDEX_NONE)
	{
		if (UVerticalBoxSlot* PrimarySlot = RootBox->AddChildToVerticalBox(PrimaryButton))
		{
			PrimarySlot->SetPadding(FMargin(6.f));
		}
	}

	if (!SecondaryButton)
	{
		SecondaryButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SecondaryButton"));
	}

	if (!SecondaryText)
	{
		SecondaryText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SecondaryText"));
		SecondaryText->SetText(FText::FromString(TEXT("Secondary")));
	}

	if (SecondaryButton->GetContent() == nullptr)
	{
		SecondaryButton->SetContent(SecondaryText);
	}

	if (RootBox->GetChildIndex(SecondaryButton) == INDEX_NONE)
	{
		if (UVerticalBoxSlot* SecondarySlot = RootBox->AddChildToVerticalBox(SecondaryButton))
		{
			SecondarySlot->SetPadding(FMargin(6.f));
		}
	}

	if (!TertiaryButton)
	{
		TertiaryButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("TertiaryButton"));
	}

	if (!TertiaryText)
	{
		TertiaryText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TertiaryText"));
		TertiaryText->SetText(FText::FromString(TEXT("Third")));
	}

	if (TertiaryButton->GetContent() == nullptr)
	{
		TertiaryButton->SetContent(TertiaryText);
	}

	if (RootBox->GetChildIndex(TertiaryButton) == INDEX_NONE)
	{
		if (UVerticalBoxSlot* TertiarySlot = RootBox->AddChildToVerticalBox(TertiaryButton))
		{
			TertiarySlot->SetPadding(FMargin(6.f));
		}
	}

	if (!QuaternaryButton)
	{
		QuaternaryButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("QuaternaryButton"));
	}

	if (!QuaternaryText)
	{
		QuaternaryText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("QuaternaryText"));
		QuaternaryText->SetText(FText::FromString(TEXT("Split")));
	}

	if (QuaternaryButton->GetContent() == nullptr)
	{
		QuaternaryButton->SetContent(QuaternaryText);
	}

	if (RootBox->GetChildIndex(QuaternaryButton) == INDEX_NONE)
	{
		if (UVerticalBoxSlot* QuaternarySlot = RootBox->AddChildToVerticalBox(QuaternaryButton))
		{
			QuaternarySlot->SetPadding(FMargin(6.f));
		}
	}

	if (!SplitQuantityTextBox)
	{
		SplitQuantityTextBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("SplitQuantityTextBox"));
		SplitQuantityTextBox->SetHintText(FText::FromString(TEXT("Split amount")));
		SplitQuantityTextBox->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (RootBox->GetChildIndex(SplitQuantityTextBox) == INDEX_NONE)
	{
		if (UVerticalBoxSlot* SplitTextSlot = RootBox->AddChildToVerticalBox(SplitQuantityTextBox))
		{
			SplitTextSlot->SetPadding(FMargin(6.f, 2.f, 6.f, 6.f));
		}
	}

	if (!SplitConfirmButton)
	{
		SplitConfirmButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SplitConfirmButton"));
		SplitConfirmButton->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (!SplitConfirmText)
	{
		SplitConfirmText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SplitConfirmText"));
		SplitConfirmText->SetText(FText::FromString(TEXT("Confirm Split")));
	}

	if (SplitConfirmButton->GetContent() == nullptr)
	{
		SplitConfirmButton->SetContent(SplitConfirmText);
	}

	if (RootBox->GetChildIndex(SplitConfirmButton) == INDEX_NONE)
	{
		if (UVerticalBoxSlot* SplitConfirmSlot = RootBox->AddChildToVerticalBox(SplitConfirmButton))
		{
			SplitConfirmSlot->SetPadding(FMargin(6.f, 2.f, 6.f, 6.f));
		}
	}
}
