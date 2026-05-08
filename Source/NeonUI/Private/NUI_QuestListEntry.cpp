#include "NUI_QuestListEntry.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "NQuestDefinition.h"
#include "NQuestProgress.h"

void UNUI_QuestListEntry::NativeConstruct()
{
	Super::NativeConstruct();

	if (Button_Quest)
	{
		CacheDefaultButtonStyle();
		Button_Quest->OnClicked.AddDynamic(this, &UNUI_QuestListEntry::OnButtonClicked);
		ApplySelectedVisual();
	}
}

void UNUI_QuestListEntry::SetQuestData(const UNQuestDefinition* Def, const UNQuestProgress* Progress)
{
	if (!Def || !Progress) return;

	CachedQuestId = Def->QuestId;

	if (Text_QuestTitle)
		Text_QuestTitle->SetText(Def->Title);


	SetSelected(false);
}

void UNUI_QuestListEntry::SetStatusText(const FText& InText)
{
	if (Text_QuestStatus)
		Text_QuestStatus->SetText(InText);
}

void UNUI_QuestListEntry::SetSelected(bool bSelected)
{
	bIsSelected = bSelected;
	ApplySelectedVisual();
}

void UNUI_QuestListEntry::CacheDefaultButtonStyle()
{
	if (!Button_Quest || bHasCachedDefaultButtonStyle) return;

	DefaultButtonStyle = Button_Quest->GetStyle();
	bHasCachedDefaultButtonStyle = true;
}

void UNUI_QuestListEntry::ApplySelectedVisual()
{
	if (!Button_Quest) return;

	CacheDefaultButtonStyle();

	if (bUseSelectedButtonBrush && bHasCachedDefaultButtonStyle)
	{
		if (bIsSelected)
		{
			FButtonStyle SelectedStyle = DefaultButtonStyle;
			FSlateBrush NormalBrush = DefaultButtonStyle.Normal;
			FSlateBrush HoveredBrush = DefaultButtonStyle.Hovered;
			FSlateBrush PressedBrush = DefaultButtonStyle.Pressed;

			NormalBrush.SetResourceObject(SelectedButtonBrush.GetResourceObject());
			HoveredBrush.SetResourceObject(SelectedButtonBrush.GetResourceObject());
			PressedBrush.SetResourceObject(SelectedButtonBrush.GetResourceObject());

			if (SelectedButtonBrush.ImageSize != FVector2D::ZeroVector)
			{
				NormalBrush.ImageSize = SelectedButtonBrush.ImageSize;
				HoveredBrush.ImageSize = SelectedButtonBrush.ImageSize;
				PressedBrush.ImageSize = SelectedButtonBrush.ImageSize;
			}

			NormalBrush.TintColor = SelectedButtonBrush.TintColor;
			HoveredBrush.TintColor = SelectedButtonBrush.TintColor;
			PressedBrush.TintColor = SelectedButtonBrush.TintColor;

			SelectedStyle.SetNormal(NormalBrush);
			SelectedStyle.SetHovered(HoveredBrush);
			SelectedStyle.SetPressed(PressedBrush);
			Button_Quest->SetStyle(SelectedStyle);
			Button_Quest->SetBackgroundColor(FLinearColor::White);
		}
		else
		{
			Button_Quest->SetStyle(DefaultButtonStyle);
			Button_Quest->SetBackgroundColor(FLinearColor::White);
		}
		return;
	}

	if (bHasCachedDefaultButtonStyle)
	{
		Button_Quest->SetStyle(DefaultButtonStyle);
	}

	Button_Quest->SetBackgroundColor(bIsSelected ? SelectedBackgroundColor : NormalBackgroundColor);
}

void UNUI_QuestListEntry::OnButtonClicked()
{
	OnEntryClicked.Broadcast(CachedQuestId);
}
