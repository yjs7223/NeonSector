#include "NUI_QuestWidget.h"
#include "NUI_QuestListEntry.h"
#include "System/QuestManagementSubsystem.h"
#include "NQuestDefinition.h"
#include "NQuestProgress.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "GameFramework/PlayerState.h"
#include "System/ItemDefinitionSubsystem.h"
#include "NInventoryComponent.h"
#include "NPlayerState.h"

namespace
{
	FText ResolveItemDisplayName(UUserWidget* Widget, FName ItemId)
	{
		if (Widget && !ItemId.IsNone())
		{
			if (UGameInstance* GI = Widget->GetGameInstance())
			{
				if (UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>())
				{
					if (const UNItemDefinition* ItemDef = IDS->FindItemDefinition(ItemId))
					{
						if (!ItemDef->DisplayName.IsEmpty())
						{
							return ItemDef->DisplayName;
						}
					}
				}
			}
		}

		return FText::FromName(ItemId);
	}
}

void UNUI_QuestWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Panel_Detail)
		Panel_Detail->SetVisibility(ESlateVisibility::Collapsed);

	if (Button_InProgress) Button_InProgress->OnClicked.AddDynamic(this, &UNUI_QuestWidget::OnClickedInProgress);
	if (Button_Completed)  Button_Completed->OnClicked.AddDynamic(this, &UNUI_QuestWidget::OnClickedCompleted);

	CacheDefaultTabButtonStyles();

	if (UQuestManagementSubsystem* Sub = GetQuestSubsystem())
	{
		Sub->OnQuestAdded.AddUObject(this, &UNUI_QuestWidget::OnQuestAddedCallback);
		Sub->OnQuestCompleted.AddUObject(this, &UNUI_QuestWidget::OnQuestCompletedCallback);
		Sub->OnQuestProgressUpdated.AddUObject(this, &UNUI_QuestWidget::OnQuestProgressUpdatedCallback);
	}

	UpdateFilterButtonStyles();
	RefreshQuestList();
}

void UNUI_QuestWidget::NativeDestruct()
{
	if (UQuestManagementSubsystem* Sub = GetQuestSubsystem())
	{
		Sub->OnQuestAdded.RemoveAll(this);
		Sub->OnQuestCompleted.RemoveAll(this);
		Sub->OnQuestProgressUpdated.RemoveAll(this);
	}

	Super::NativeDestruct();
}

UQuestManagementSubsystem* UNUI_QuestWidget::GetQuestSubsystem() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UQuestManagementSubsystem>() : nullptr;
}

bool UNUI_QuestWidget::IsSameOwningPlayer(APlayerState* Player) const
{
	UQuestManagementSubsystem* Sub = GetQuestSubsystem();
	APlayerState* LocalPS = GetOwningPlayer() ? GetOwningPlayer()->PlayerState : nullptr;

	if (!Sub || !Player || !LocalPS)
	{
		return false;
	}

	return Sub->MakePlayerKey(Player) == Sub->MakePlayerKey(LocalPS);
}

void UNUI_QuestWidget::ApplyGeneratedTextFont(UTextBlock* Label, bool bRewardText) const
{
	if (!Label)
	{
		return;
	}

	// 목표/보상 텍스트는 C++에서 생성되므로 에디터에서 지정한 폰트를 여기서 적용한다.
	if (bRewardText)
	{
		if (bOverrideRewardFont)
		{
			Label->SetFont(RewardFont);
		}
	}
	else if (bOverrideObjectiveFont)
	{
		Label->SetFont(ObjectiveFont);
	}
}

void UNUI_QuestWidget::AddGeneratedSpacer(UVerticalBox* TargetBox, float Height)
{
	if (!TargetBox)
	{
		return;
	}

	// VBox 안에 실제 빈 공간 위젯을 추가해 줄바꿈보다 확실한 세로 간격을 만든다.
	USpacer* Spacer = NewObject<USpacer>(this);
	Spacer->SetSize(FVector2D(1.f, Height));
	TargetBox->AddChild(Spacer);
}

void UNUI_QuestWidget::OnClickedInProgress()
{
	CurrentFilter = EQuestFilter::InProgress;
	SelectedQuestId = NAME_None;
	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();
}

void UNUI_QuestWidget::OnClickedCompleted()
{
	CurrentFilter = EQuestFilter::Completed;
	SelectedQuestId = NAME_None;
	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();
}

void UNUI_QuestWidget::UpdateFilterButtonStyles()
{
	const FLinearColor Active   = FLinearColor(1.f, 0.55f, 0.f, 1.f); // 오렌지 (사진 참고)
	const FLinearColor Inactive = FLinearColor(0.3f, 0.3f, 0.3f, 1.f);

	CacheDefaultTabButtonStyles();
	ApplyFilterButtonStyle(Button_InProgress, EQuestFilter::InProgress, DefaultInProgressButtonStyle);
	ApplyFilterButtonStyle(Button_Completed, EQuestFilter::Completed, DefaultCompletedButtonStyle);
}

void UNUI_QuestWidget::CacheDefaultTabButtonStyles()
{
	if (bHasCachedDefaultTabButtonStyles) return;

	if (Button_InProgress)
	{
		DefaultInProgressButtonStyle = Button_InProgress->GetStyle();
	}

	if (Button_Completed)
	{
		DefaultCompletedButtonStyle = Button_Completed->GetStyle();
	}

	bHasCachedDefaultTabButtonStyles = true;
}

void UNUI_QuestWidget::ApplyFilterButtonStyle(UButton* Button, EQuestFilter ButtonFilter, const FButtonStyle& DefaultStyle)
{
	if (!Button) return;

	const bool bSelected = CurrentFilter == ButtonFilter;

	if (bUseSelectedTabButtonBrush)
	{
		if (bSelected)
		{
			FButtonStyle SelectedStyle = DefaultStyle;
			FSlateBrush NormalBrush = DefaultStyle.Normal;
			FSlateBrush HoveredBrush = DefaultStyle.Hovered;
			FSlateBrush PressedBrush = DefaultStyle.Pressed;

			NormalBrush.SetResourceObject(SelectedTabButtonBrush.GetResourceObject());
			HoveredBrush.SetResourceObject(SelectedTabButtonBrush.GetResourceObject());
			PressedBrush.SetResourceObject(SelectedTabButtonBrush.GetResourceObject());

			if (SelectedTabButtonBrush.ImageSize != FVector2D::ZeroVector)
			{
				NormalBrush.ImageSize = SelectedTabButtonBrush.ImageSize;
				HoveredBrush.ImageSize = SelectedTabButtonBrush.ImageSize;
				PressedBrush.ImageSize = SelectedTabButtonBrush.ImageSize;
			}

			NormalBrush.TintColor = SelectedTabButtonBrush.TintColor;
			HoveredBrush.TintColor = SelectedTabButtonBrush.TintColor;
			PressedBrush.TintColor = SelectedTabButtonBrush.TintColor;

			SelectedStyle.SetNormal(NormalBrush);
			SelectedStyle.SetHovered(HoveredBrush);
			SelectedStyle.SetPressed(PressedBrush);
			Button->SetStyle(SelectedStyle);
		}
		else
		{
			Button->SetStyle(DefaultStyle);
		}

		Button->SetBackgroundColor(FLinearColor::White);
		return;
	}

	Button->SetStyle(DefaultStyle);
	Button->SetBackgroundColor(bSelected ? ActiveTabBackgroundColor : InactiveTabBackgroundColor);
}

void UNUI_QuestWidget::UpdateTabCountTexts(int32 InProgressCount, int32 CompletedCount)
{
	if (Text_InProgressCount)
	{
		Text_InProgressCount->SetText(FText::Format(FText::FromString(TEXT("({0})")), FText::AsNumber(InProgressCount)));
	}

	if (Text_CompletedCount)
	{
		Text_CompletedCount->SetText(FText::Format(FText::FromString(TEXT("({0})")), FText::AsNumber(CompletedCount)));
	}
}

void UNUI_QuestWidget::RefreshQuestList()
{
	if (!ScrollBox_QuestList || !QuestListEntryClass) return;

	ScrollBox_QuestList->ClearChildren();
	EntryWidgets.Empty();

	UQuestManagementSubsystem* Sub = GetQuestSubsystem();
	if (!Sub || !Sub->IsLoaded()) return;

	APlayerController* PC = GetOwningPlayer();
	if (!PC || !PC->PlayerState) return;

	APlayerState* PS = PC->PlayerState;
	TArray<UNQuestProgress*> Quests;
	Sub->GetPlayerQuests(PS, Quests);

	int32 InProgressCount = 0;
	int32 CompletedCount = 0;
	for (UNQuestProgress* Progress : Quests)
	{
		if (!Progress) continue;

		if (Progress->bCompleted)
		{
			++CompletedCount;
		}
		else
		{
			++InProgressCount;
		}
	}

	UpdateTabCountTexts(InProgressCount, CompletedCount);

	if (Quests.IsEmpty())
	{
		SelectedQuestId = NAME_None;
		ClearDetailPanel();
		return;
	}

	FName FirstQuestId = NAME_None;
	bool bSelectedQuestVisible = false;

	for (UNQuestProgress* Progress : Quests)
	{
		if (!Progress) continue;

		const bool bMatchFilter = (CurrentFilter == EQuestFilter::InProgress && !Progress->bCompleted)
			|| (CurrentFilter == EQuestFilter::Completed && Progress->bCompleted);
		if (!bMatchFilter) continue;

		const UNQuestDefinition* Def = Sub->GetQuest(Progress->QuestId);
		if (!Def) continue;

		UNUI_QuestListEntry* Entry = CreateWidget<UNUI_QuestListEntry>(this, QuestListEntryClass);
		if (!Entry) continue;

		Entry->SetQuestData(Def, Progress);
		Entry->OnEntryClicked.AddDynamic(this, &UNUI_QuestWidget::OnEntryClicked);

		ScrollBox_QuestList->AddChild(Entry);
		EntryWidgets.Add(Entry);

		if (FirstQuestId.IsNone()) FirstQuestId = Def->QuestId;
		if (SelectedQuestId == Def->QuestId)
		{
			bSelectedQuestVisible = true;
		}
	}

	if (bSelectedQuestVisible)
		ShowQuestDetail(SelectedQuestId);
	else if (!FirstQuestId.IsNone())
		OnEntryClicked(FirstQuestId);
	else
	{
		SelectedQuestId = NAME_None;
		ClearDetailPanel();
	}
}

void UNUI_QuestWidget::OnEntryClicked(FName QuestId)
{
	SelectedQuestId = QuestId;

	for (UNUI_QuestListEntry* Entry : EntryWidgets)
	{
		if (!Entry) continue;
		Entry->SetSelected(Entry->GetQuestId() == QuestId);
	}

	ShowQuestDetail(QuestId);
}

void UNUI_QuestWidget::ShowQuestDetail(FName QuestId)
{
	UQuestManagementSubsystem* Sub = GetQuestSubsystem();
	if (!Sub) return;

	const UNQuestDefinition* Def = Sub->GetQuest(QuestId);
	if (!Def) return;

	APlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->PlayerState : nullptr;

	TArray<UNQuestProgress*> Quests;
	Sub->GetPlayerQuests(PS, Quests);

	UNQuestProgress* Progress = nullptr;
	for (UNQuestProgress* Q : Quests)
	{
		if (Q && Q->QuestId == QuestId)
		{
			Progress = Q;
			break;
		}
	}

	if (Text_DetailTitle)
		Text_DetailTitle->SetText(Def->Title);

	if (Text_DetailDescription)
		Text_DetailDescription->SetText(Def->Description);

	if (Text_ObjectivesHeader)
		Text_ObjectivesHeader->SetText(FText::FromString(TEXT("OBJECTIVES")));

	if (Text_RewardsHeader)
		Text_RewardsHeader->SetText(FText::FromString(TEXT("REWARDS")));

	if (VBox_Objectives)
	{
		VBox_Objectives->ClearChildren();
		if (!Def->Objectives.IsEmpty())
		{
			// 설명 영역 아래에서 목표 목록이 바로 붙지 않도록 목표 VBox 첫 줄에 여백을 추가한다.
			AddGeneratedSpacer(VBox_Objectives, 8.f);
		}

		for (const FQuestObjective& Obj : Def->Objectives)
		{
			int32 Current = 0;

			// 아이템 요구 퀘스트는 로컬 인벤토리 기준
			// 완료된 퀘스트는 저장된 최종 진행도를 표시
			if (Progress && Progress->bCompleted)
			{
				const int32* Found = Progress->CurrentCounts.Find(Obj.ObjectiveId);
				if (Found)
				{
					Current = *Found;
				}
			}
			// 진행 중인 아이템 요구 퀘스트는 로컬 인벤토리 기준
			else if (Obj.Type == EQuestObjectiveType::Collect)
			{
				ANPlayerState* NPS = Cast<ANPlayerState>(PS);
				UNInventoryComponent* Inv = NPS ? NPS->Inventory : nullptr;
				if (Inv)
				{
					Current = Inv->GetTotalItemQuantityById(Obj.TargetId);
				}
			}
			else if (Progress)
			{
				const int32* Found = Progress->CurrentCounts.Find(Obj.ObjectiveId);
				if (Found)
				{
					Current = *Found;
				}
			}

			AddObjectiveRow(Obj, Current);
		}
	}

	if (VBox_Rewards)
	{
		VBox_Rewards->ClearChildren();
		bool bHasRewards = false;
		for (const FQuestReward& Reward : Def->Rewards)
		{
			if (Reward.Exp > 0 || !Reward.ItemId.IsNone())
			{
				bHasRewards = true;
				break;
			}
		}
		if (bHasRewards)
		{
			// 목표 목록과 보상 목록 사이가 구분되도록 보상 VBox 첫 줄에 여백을 추가한다.
			AddGeneratedSpacer(VBox_Rewards, 8.f);
		}

		UHorizontalBox* RewardRow = nullptr;
		for (const FQuestReward& Reward : Def->Rewards)
		{
			if (Reward.Exp > 0)
			{
				if (!RewardRow)
				{
					RewardRow = NewObject<UHorizontalBox>(this);
					VBox_Rewards->AddChild(RewardRow);
				}
				AddRewardChip(RewardRow, FString::Printf(TEXT("EXP  +%d"), Reward.Exp));
			}

			if (!Reward.ItemId.IsNone())
			{
				if (!RewardRow)
				{
					RewardRow = NewObject<UHorizontalBox>(this);
					VBox_Rewards->AddChild(RewardRow);
				}
				const FText ItemDisplayName = ResolveItemDisplayName(this, Reward.ItemId);
				AddRewardChip(RewardRow, FString::Printf(TEXT("%s  x%d"), *ItemDisplayName.ToString(), Reward.Count));
			}
		}
	}

	if (Panel_Detail)
		Panel_Detail->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UNUI_QuestWidget::ClearDetailPanel()
{
	if (Text_DetailTitle)       Text_DetailTitle->SetText(FText::GetEmpty());
	if (Text_DetailDescription) Text_DetailDescription->SetText(FText::GetEmpty());
	if (Text_ObjectivesHeader)  Text_ObjectivesHeader->SetText(FText::GetEmpty());
	if (Text_RewardsHeader)     Text_RewardsHeader->SetText(FText::GetEmpty());
	if (VBox_Objectives)        VBox_Objectives->ClearChildren();
	if (VBox_Rewards)           VBox_Rewards->ClearChildren();
	if (Panel_Detail)           Panel_Detail->SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_QuestWidget::AddObjectiveRow(const FQuestObjective& Obj, int32 Current)
{
	if (!VBox_Objectives) return;

	const int32 RequiredCount = FMath::Max(Obj.RequiredCount, 1);
	const bool bDone = Current >= RequiredCount;
	const float Percent = FMath::Clamp(static_cast<float>(Current) / static_cast<float>(RequiredCount), 0.f, 1.f);

	UHorizontalBox* Row = NewObject<UHorizontalBox>(this);
	if (!Row) return;

	if (UVerticalBoxSlot* RowSlot = VBox_Objectives->AddChildToVerticalBox(Row))
	{
		RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	}

	UTextBlock* NameLabel = NewObject<UTextBlock>(this);
	if (NameLabel)
	{
		NameLabel->SetText(FText::Format(
			FText::FromString(TEXT("[ {0} ] {1}")),
			bDone ? FText::FromString(TEXT("V")) : FText::FromString(TEXT(" ")),
			ResolveObjectiveDisplayName(Obj)));
		ApplyGeneratedTextFont(NameLabel, false);
		NameLabel->SetColorAndOpacity(FSlateColor(bDone ? DetailCompletedColor : DetailTextColor));

		if (UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(NameLabel))
		{
			NameSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
			NameSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	USizeBox* ProgressSizeBox = NewObject<USizeBox>(this);
	UProgressBar* ProgressBar = NewObject<UProgressBar>(this);
	if (ProgressSizeBox && ProgressBar)
	{
		ProgressBar->SetPercent(Percent);
		ProgressBar->SetFillColorAndOpacity(bDone ? DetailCompletedColor : ObjectiveProgressFillColor);
		ProgressSizeBox->SetWidthOverride(ObjectiveProgressBarWidth);
		ProgressSizeBox->SetHeightOverride(ObjectiveProgressBarHeight);
		ProgressSizeBox->AddChild(ProgressBar);

		if (UHorizontalBoxSlot* ProgressSlot = Row->AddChildToHorizontalBox(ProgressSizeBox))
		{
			ProgressSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
			ProgressSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	UTextBlock* CountLabel = NewObject<UTextBlock>(this);
	if (CountLabel)
	{
		CountLabel->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Current, RequiredCount)));
		ApplyGeneratedTextFont(CountLabel, false);
		CountLabel->SetColorAndOpacity(FSlateColor(bDone ? DetailCompletedColor : DetailTextColor));

		if (UHorizontalBoxSlot* CountSlot = Row->AddChildToHorizontalBox(CountLabel))
		{
			CountSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UNUI_QuestWidget::AddRewardChip(UHorizontalBox* RewardRow, const FString& RewardText)
{
	if (!RewardRow || RewardText.IsEmpty()) return;

	UBorder* Border = NewObject<UBorder>(this);
	UTextBlock* Label = NewObject<UTextBlock>(this);
	if (!Border || !Label) return;

	Label->SetText(FText::FromString(RewardText));
	ApplyGeneratedTextFont(Label, true);
	Label->SetColorAndOpacity(FSlateColor(DetailAccentColor));
	Border->SetContent(Label);
	Border->SetBrushColor(RewardBoxTintColor);
	Border->SetPadding(FMargin(14.f, 6.f));

	if (UHorizontalBoxSlot* ChipSlot = RewardRow->AddChildToHorizontalBox(Border))
	{
		ChipSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		ChipSlot->SetVerticalAlignment(VAlign_Center);
	}
}

FText UNUI_QuestWidget::ResolveObjectiveDisplayName(const FQuestObjective& Obj) const
{
	FText ObjectiveLabel = Obj.ObjectiveName;

	if (ObjectiveLabel.IsEmpty())
	{
		if (Obj.Type == EQuestObjectiveType::Collect && !Obj.TargetId.IsNone())
		{
			if (UItemDefinitionSubsystem* IDS = GetGameInstance()->GetSubsystem<UItemDefinitionSubsystem>())
			{
				if (const UNItemDefinition* ItemDef = IDS->FindItemDefinition(Obj.TargetId))
				{
					ObjectiveLabel = ItemDef->DisplayName;
				}
			}
		}

		if (ObjectiveLabel.IsEmpty() && !Obj.TargetId.IsNone())
		{
			ObjectiveLabel = FText::FromName(Obj.TargetId);
		}

		if (ObjectiveLabel.IsEmpty() && !Obj.TargetCategory.IsNone())
		{
			ObjectiveLabel = FText::FromName(Obj.TargetCategory);
		}
	}

	return ObjectiveLabel;
}

void UNUI_QuestWidget::OnQuestAddedCallback(APlayerState* Player, FName QuestId)
{
	if (!IsSameOwningPlayer(Player)) return;
	RefreshQuestList();
}

void UNUI_QuestWidget::OnQuestCompletedCallback(APlayerState* Player, FName QuestId)
{
	if (!IsSameOwningPlayer(Player)) return;
	RefreshQuestList();
	if (SelectedQuestId == QuestId) ShowQuestDetail(QuestId);
}

void UNUI_QuestWidget::OnQuestProgressUpdatedCallback(APlayerState* Player, FName QuestId, FName ObjectiveId, int32 Current, int32 Required)
{
	if (!IsSameOwningPlayer(Player)) return;
	RefreshQuestList();
	if (SelectedQuestId == QuestId) ShowQuestDetail(QuestId);
}
