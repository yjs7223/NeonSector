#include "NUI_QuestAcceptWidget.h"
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
#include "Components/ContentWidget.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "GameFramework/PlayerState.h"
#include "PlayerCharacter.h"
#include "Project_N/AI/QuestNPCCharacter.h"
#include "PlayerController/NPlayerController.h"
#include "NPlayerState.h"
#include "NInventoryComponent.h"
#include "System/ItemDefinitionSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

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

	UTextBlock* FindFirstTextBlock(UWidget* Widget)
	{
		if (!Widget)
		{
			return nullptr;
		}

		if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
		{
			return TextBlock;
		}

		if (UContentWidget* ContentWidget = Cast<UContentWidget>(Widget))
		{
			return FindFirstTextBlock(ContentWidget->GetContent());
		}

		if (UPanelWidget* PanelWidget = Cast<UPanelWidget>(Widget))
		{
			const int32 ChildCount = PanelWidget->GetChildrenCount();
			for (int32 ChildIndex = 0; ChildIndex < ChildCount; ++ChildIndex)
			{
				if (UTextBlock* FoundText = FindFirstTextBlock(PanelWidget->GetChildAt(ChildIndex)))
				{
					return FoundText;
				}
			}
		}

		return nullptr;
	}
}

// 위젯 생성 시 버튼 이벤트와 퀘스트 서브시스템 이벤트를 바인딩하고, 초기 상태를 숨김으로 시작
void UNUI_QuestAcceptWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Collapsed);

	if (Panel_Detail)  Panel_Detail->SetVisibility(ESlateVisibility::Collapsed);
	if (Button_Accept) Button_Accept->SetVisibility(ESlateVisibility::Collapsed);

	if (Button_Available)  Button_Available->OnClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnClickedAvailable);
	if (Button_InProgress) Button_InProgress->OnClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnClickedInProgress);
	if (Button_Completed)  Button_Completed->OnClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnClickedCompleted);
	if (Button_Accept)     Button_Accept->OnClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnClickedAccept);
	if (Button_Close)      Button_Close->OnClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnClickedClose);

	CacheDefaultTabButtonStyles();

	if (UQuestManagementSubsystem* Sub = GetQuestSubsystem())
	{
		Sub->OnQuestAdded.AddUObject(this, &UNUI_QuestAcceptWidget::OnQuestAddedCallback);
		Sub->OnQuestCompleted.AddUObject(this, &UNUI_QuestAcceptWidget::OnQuestCompletedCallback);
		Sub->OnQuestProgressUpdated.AddUObject(this, &UNUI_QuestAcceptWidget::OnQuestProgressUpdatedCallback);
	}

	UpdateFilterButtonStyles();
}

void UNUI_QuestAcceptWidget::NativeDestruct()
{
	Super::NativeDestruct();
}

// 현재 게임 인스턴스에서 퀘스트 관리 서브시스템을 가져옴
UQuestManagementSubsystem* UNUI_QuestAcceptWidget::GetQuestSubsystem() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UQuestManagementSubsystem>() : nullptr;
}

// NPC가 제공하는 퀘스트 ID 목록을 위젯에 저장하고 목록을 다시 그림
void UNUI_QuestAcceptWidget::SetNPCQuests(const TArray<FName>& InQuestIds)
{
	NPCQuestIds = InQuestIds;
	RefreshQuestList();
}

void UNUI_QuestAcceptWidget::OpenWidget()
{
	CurrentFilter = EAcceptFilter::Available;
	SelectedQuestId = NAME_None;

	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();

	SetVisibility(ESlateVisibility::Visible);

	if (ANPlayerController* PC = GetOwningPlayer<ANPlayerController>())
	{
		PC->SetCursorUIReason(ANPlayerController::ECursorUIReason::QuestAccept, true);
	}
}

void UNUI_QuestAcceptWidget::CloseWidget()
{
	SetVisibility(ESlateVisibility::Collapsed);

	if (ANPlayerController* PC = GetOwningPlayer<ANPlayerController>())
	{
		PC->SetCursorUIReason(ANPlayerController::ECursorUIReason::QuestAccept, false);
	}
}

void UNUI_QuestAcceptWidget::OnClickedAvailable()
{
	CurrentFilter = EAcceptFilter::Available;
	SelectedQuestId = NAME_None;
	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();
}

void UNUI_QuestAcceptWidget::OnClickedInProgress()
{
	CurrentFilter = EAcceptFilter::InProgress;
	SelectedQuestId = NAME_None;
	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();
}

void UNUI_QuestAcceptWidget::OnClickedCompleted()
{
	CurrentFilter = EAcceptFilter::Completed;
	SelectedQuestId = NAME_None;
	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();
}

void UNUI_QuestAcceptWidget::UpdateFilterButtonStyles()
{
	CacheDefaultTabButtonStyles();

	ApplyFilterButtonStyle(Button_Available, EAcceptFilter::Available, DefaultAvailableButtonStyle);
	ApplyFilterButtonStyle(Button_InProgress, EAcceptFilter::InProgress, DefaultInProgressButtonStyle);
	ApplyFilterButtonStyle(Button_Completed, EAcceptFilter::Completed, DefaultCompletedButtonStyle);
}

void UNUI_QuestAcceptWidget::CacheDefaultTabButtonStyles()
{
	if (bHasCachedDefaultTabButtonStyles) return;

	if (Button_Available)
	{
		DefaultAvailableButtonStyle = Button_Available->GetStyle();
	}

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

void UNUI_QuestAcceptWidget::ApplyFilterButtonStyle(UButton* Button, EAcceptFilter ButtonFilter, const FButtonStyle& DefaultStyle)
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

// PlayerController에 임시 저장된 NPC 퀘스트 목록을 읽어와
// 현재 수락창에 표시할 퀘스트 데이터를 초기화
void UNUI_QuestAcceptWidget::UpdateTabCountTexts(int32 AvailableCount, int32 InProgressCount, int32 CompletedCount)
{
	if (Text_AvailableCount)
	{
		Text_AvailableCount->SetText(FText::Format(FText::FromString(TEXT("({0})")), FText::AsNumber(AvailableCount)));
	}

	if (Text_InProgressCount)
	{
		Text_InProgressCount->SetText(FText::Format(FText::FromString(TEXT("({0})")), FText::AsNumber(InProgressCount)));
	}

	if (Text_CompletedCount)
	{
		Text_CompletedCount->SetText(FText::Format(FText::FromString(TEXT("({0})")), FText::AsNumber(CompletedCount)));
	}
}

void UNUI_QuestAcceptWidget::InitQuestUI()
{
	ANPlayerController* PC = GetOwningPlayer<ANPlayerController>();
	if (!PC)
		return;

	CurrentFilter = EAcceptFilter::Available;
	SelectedQuestId = NAME_None;
	NPCQuestIds = PC->GetPendingQuestIdsForUI();
	ClearDetailPanel();
	UpdateFilterButtonStyles();
	RefreshQuestList();
	SetVisibility(ESlateVisibility::Visible);
}

// 현재 필터 상태에 맞춰 퀘스트 리스트를 다시 구성
// 수락 가능 탭은 NPC 제공 퀘스트 중 아직 수락하지 않은 퀘스트만,
// 진행 중/완료 탭은 현재 활성 퀘스트 상태를 기준으로 표시
void UNUI_QuestAcceptWidget::RefreshQuestList()
{

	if (!ScrollBox_QuestList || !QuestListEntryClass) return;

	ScrollBox_QuestList->ClearChildren();
	EntryWidgets.Empty();

	UQuestManagementSubsystem* Sub = GetQuestSubsystem();
	if (!Sub || !Sub->IsLoaded()) return;

	APlayerController* PC = GetOwningPlayer();
	if (!PC || !PC->PlayerState) return;

	APlayerState* PS = PC->PlayerState;

	//아이템 요구 퀘스트 ui 진행도 최신화
	Sub->RefreshCollectObjectives(PS);

	TArray<UNQuestProgress*> PlayerQuests;
	Sub->GetPlayerQuests(PS, PlayerQuests);

	int32 AvailableCount = 0;
	for (const FName& QuestId : NPCQuestIds)
	{
		bool bAlreadyAccepted = false;
		for (UNQuestProgress* Q : PlayerQuests)
		{
			if (Q && Q->QuestId == QuestId)
			{
				bAlreadyAccepted = true;
				break;
			}
		}

		if (bAlreadyAccepted)
		{
			continue;
		}

		const UNQuestDefinition* Def = Sub->GetQuest(QuestId);
		if (!Def)
		{
			continue;
		}

		const bool bVisibleInAvailable = !Def->bRequireUnlock || Sub->IsQuestUnlocked(QuestId);
		if (bVisibleInAvailable)
		{
			++AvailableCount;
		}
	}

	int32 InProgressCount = 0;
	int32 CompletedCount = 0;
	for (UNQuestProgress* Progress : PlayerQuests)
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

	UpdateTabCountTexts(AvailableCount, InProgressCount, CompletedCount);

	FName FirstQuestId = NAME_None;
	bool bSelectedQuestVisible = false;

	if (CurrentFilter == EAcceptFilter::Available)
	{
		for (const FName& QuestId : NPCQuestIds)
		{
			bool bAlreadyAccepted = false;
			for (UNQuestProgress* Q : PlayerQuests)
			{
				if (Q && Q->QuestId == QuestId)
				{
					bAlreadyAccepted = true;
					break;
				}
			}
			if (bAlreadyAccepted) 
				continue;

			const UNQuestDefinition* Def = Sub->GetQuest(QuestId);
			if (!Def)
				continue;

			const bool bVisibleInAvailable = !Def->bRequireUnlock || Sub->IsQuestUnlocked(QuestId);
			if (!bVisibleInAvailable)
				continue;

			UNQuestProgress* DummyProgress = NewObject<UNQuestProgress>(this);
			DummyProgress->QuestId = QuestId;
			DummyProgress->bCompleted = false;

			UNUI_QuestListEntry* Entry = CreateWidget<UNUI_QuestListEntry>(this, QuestListEntryClass);
			if (!Entry) continue;

			Entry->SetQuestData(Def, DummyProgress);
			//Entry->SetStatusText(FText::FromString(TEXT("수락 가능")));
			Entry->OnEntryClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnEntryClicked);

			ScrollBox_QuestList->AddChild(Entry);
			EntryWidgets.Add(Entry);

			if (FirstQuestId.IsNone()) FirstQuestId = QuestId;
			if (SelectedQuestId == QuestId)
			{
				bSelectedQuestVisible = true;
			}
		}
	}
	else
	{
		for (UNQuestProgress* Progress : PlayerQuests)
		{
			if (!Progress) continue;

			const bool bMatch = (CurrentFilter == EAcceptFilter::InProgress && !Progress->bCompleted)
				|| (CurrentFilter == EAcceptFilter::Completed && Progress->bCompleted);
			if (!bMatch) continue;

			const UNQuestDefinition* Def = Sub->GetQuest(Progress->QuestId);
			if (!Def) continue;

			UNUI_QuestListEntry* Entry = CreateWidget<UNUI_QuestListEntry>(this, QuestListEntryClass);
			if (!Entry) continue;

			Entry->SetQuestData(Def, Progress);
			Entry->OnEntryClicked.AddDynamic(this, &UNUI_QuestAcceptWidget::OnEntryClicked);

			ScrollBox_QuestList->AddChild(Entry);
			EntryWidgets.Add(Entry);

			if (FirstQuestId.IsNone()) FirstQuestId = Progress->QuestId;
			if (SelectedQuestId == Progress->QuestId)
			{
				bSelectedQuestVisible = true;
			}
		}
	}

	if (bSelectedQuestVisible)
	{
		ShowQuestDetail(SelectedQuestId);
	}
	else if (!FirstQuestId.IsNone())
	{
		OnEntryClicked(FirstQuestId);
	}
	else
	{
		SelectedQuestId = NAME_None;
		ClearDetailPanel();
	}
}

// 리스트에서 선택된 퀘스트를 현재 선택 상태로 저장하고,
// 해당 퀘스트 상세 정보 패널을 표시
void UNUI_QuestAcceptWidget::OnEntryClicked(FName QuestId)
{
	SelectedQuestId = QuestId;

	for (UNUI_QuestListEntry* Entry : EntryWidgets)
	{
		if (!Entry) continue;
		Entry->SetSelected(Entry->GetQuestId() == QuestId);
	}

	ShowQuestDetail(QuestId);
}

// 선택한 퀘스트의 제목, 설명, 목표, 보상을 상세 패널에 표시
// 현재 진행도가 있으면 Objective별 카운트도 함께 갱신
void UNUI_QuestAcceptWidget::ShowQuestDetail(FName QuestId)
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

	if (Button_Accept)
	{
		bool bCanTurnIn = false;

		if (CurrentFilter == EAcceptFilter::InProgress && Progress && !Progress->bCompleted)
		{
			bool bRequiresLocalItems = false;
			bool bHasEnoughLocalItems = true;

			ANPlayerState* NPS = Cast<ANPlayerState>(PS);
			UNInventoryComponent* Inv = NPS ? NPS->Inventory : nullptr;

			for (const FQuestObjective& Obj : Def->Objectives)
			{
				if (Obj.Type != EQuestObjectiveType::Collect || Obj.bCheckInventoryOnly)
				{
					continue;
				}

				bRequiresLocalItems = true;

				if (!Inv || Inv->GetTotalItemQuantityById(Obj.TargetId) < Obj.RequiredCount)
				{
					bHasEnoughLocalItems = false;
					break;
				}
			}

			if (bRequiresLocalItems)
			{
				bCanTurnIn = bHasEnoughLocalItems;
			}
			else
			{
				bCanTurnIn = Progress->bObjectivesCompleted;
			}
		}

		const bool bShowAcceptButton =
			(CurrentFilter == EAcceptFilter::Available) || bCanTurnIn;

		Button_Accept->SetVisibility(
			bShowAcceptButton
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);

		if (UTextBlock* AcceptLabel = FindFirstTextBlock(Button_Accept))
		{
			const FText ButtonText = (CurrentFilter == EAcceptFilter::InProgress)
				? FText::FromString(TEXT("Quest Complete"))
				: FText::FromString(TEXT("Accept"));
			AcceptLabel->SetText(ButtonText);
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

// 상세 패널의 텍스트와 리스트를 모두 비우고 패널을 숨김
void UNUI_QuestAcceptWidget::ClearDetailPanel()
{
	if (Text_DetailTitle)       Text_DetailTitle->SetText(FText::GetEmpty());
	if (Text_DetailDescription) Text_DetailDescription->SetText(FText::GetEmpty());
	if (Text_ObjectivesHeader)  Text_ObjectivesHeader->SetText(FText::GetEmpty());
	if (Text_RewardsHeader)     Text_RewardsHeader->SetText(FText::GetEmpty());
	if (VBox_Objectives)        VBox_Objectives->ClearChildren();
	if (VBox_Rewards)           VBox_Rewards->ClearChildren();
	if (Panel_Detail)           Panel_Detail->SetVisibility(ESlateVisibility::Collapsed);
	if (Button_Accept)          Button_Accept->SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_QuestAcceptWidget::OnClickedAccept()
{
	if (SelectedQuestId.IsNone())
		return;

	ANPlayerController* PC = GetOwningPlayer<ANPlayerController>();
	if (!PC)
		return;

	UQuestManagementSubsystem* Sub = GetQuestSubsystem();
	APlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->PlayerState : nullptr;

	UNQuestProgress* Progress = nullptr;
	if (Sub && PS)
	{
		TArray<UNQuestProgress*> Quests;
		Sub->GetPlayerQuests(PS, Quests);

		for (UNQuestProgress* Q : Quests)
		{
			if (Q && Q->QuestId == SelectedQuestId)
			{
				Progress = Q;
				break;
			}
		}
	}

	const bool bCanTurnIn =
		CurrentFilter == EAcceptFilter::InProgress &&
		Progress &&
		Progress->bObjectivesCompleted &&
		!Progress->bCompleted;


	if (bCanTurnIn)
	{
		PC->Server_RequestTurnInQuest(SelectedQuestId);
	}
	else
	{
		//2026-04-21 퀘스트 수락 사운드 재생
		if (AcceptSound)
		{
			UGameplayStatics::PlaySound2D(this, AcceptSound);
		}

		PC->Server_RequestAcceptQuest(SelectedQuestId);
	}
}

void UNUI_QuestAcceptWidget::OnClickedClose()
{
	CloseWidget();
}

// 서브시스템 기준으로 이벤트를 보낸 플레이어와 현재 위젯 소유 플레이어가
// 같은 플레이어인지 PlayerId 기준으로 비교
bool UNUI_QuestAcceptWidget::IsSameOwningPlayer(APlayerState* Player) const
{
	UQuestManagementSubsystem* Sub = GetQuestSubsystem();
	APlayerState* LocalPS = GetOwningPlayer() ? GetOwningPlayer()->PlayerState : nullptr;

	if (!Sub || !Player || !LocalPS)
	{
		return false;
	}
	//PC->server_addquest()
	return Sub->MakePlayerKey(Player) == Sub->MakePlayerKey(LocalPS);
}

void UNUI_QuestAcceptWidget::ApplyGeneratedTextFont(UTextBlock* Label, bool bRewardText) const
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

void UNUI_QuestAcceptWidget::AddGeneratedSpacer(UVerticalBox* TargetBox, float Height)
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

// 퀘스트가 새로 추가되었을 때 현재 플레이어의 이벤트라면
// 리스트를 다시 그린 뒤 해당 퀘스트 상세 정보를 표시
void UNUI_QuestAcceptWidget::AddObjectiveRow(const FQuestObjective& Obj, int32 Current)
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

void UNUI_QuestAcceptWidget::AddRewardChip(UHorizontalBox* RewardRow, const FString& RewardText)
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

FText UNUI_QuestAcceptWidget::ResolveObjectiveDisplayName(const FQuestObjective& Obj) const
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

void UNUI_QuestAcceptWidget::OnQuestAddedCallback(APlayerState* Player, FName QuestId)
{
	RefreshQuestList();
	ShowQuestDetail(QuestId);
}

// 퀘스트 완료 이벤트를 받으면 리스트를 갱신하고,
// 현재 선택된 퀘스트가 완료된 퀘스트라면 상세 정보도 다시 그림
void UNUI_QuestAcceptWidget::OnQuestCompletedCallback(APlayerState* Player, FName QuestId)
{
	if (CompleteSound)
	{
		UGameplayStatics::PlaySound2D(this, CompleteSound);
	}

	RefreshQuestList();
	if (SelectedQuestId == QuestId) ShowQuestDetail(QuestId);
}

// 퀘스트 진행도 갱신 이벤트를 받으면 리스트를 새로 그리고,
// 현재 선택된 퀘스트라면 상세 목표 진행도도 다시 표시
void UNUI_QuestAcceptWidget::OnQuestProgressUpdatedCallback(APlayerState* Player, FName QuestId, FName ObjectiveId, int32 Current, int32 Required)
{
	RefreshQuestList();
	if (SelectedQuestId == QuestId) ShowQuestDetail(QuestId);
}
