#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "NQuestDefinition.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "NUI_QuestWidget.generated.h"

class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWidget;
class UButton;
class UNUI_QuestListEntry;
class UQuestManagementSubsystem;
class APlayerState;

UENUM()
enum class EQuestFilter : uint8
{

	InProgress,
	Completed,
};

UCLASS()
class NEONUI_API UNUI_QuestWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void RefreshQuestList();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TSubclassOf<UNUI_QuestListEntry> QuestListEntryClass;

	// ── 탭 필터 버튼 ───────────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_InProgress;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Completed;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_InProgressCount;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_CompletedCount;

	// ── 좌측: 퀘스트 목록 ──────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> ScrollBox_QuestList;

	// ── 우측: 상세 패널 ────────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel_Detail;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_DetailTitle;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_DetailDescription;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_ObjectivesHeader;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_RewardsHeader;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> VBox_Objectives;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> VBox_Rewards;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style")
	bool bOverrideObjectiveFont = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style", meta = (EditCondition = "bOverrideObjectiveFont"))
	FSlateFontInfo ObjectiveFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style")
	bool bOverrideRewardFont = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style", meta = (EditCondition = "bOverrideRewardFont"))
	FSlateFontInfo RewardFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style")
	bool bUseSelectedTabButtonBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style", meta = (EditCondition = "bUseSelectedTabButtonBrush"))
	FSlateBrush SelectedTabButtonBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style", meta = (EditCondition = "!bUseSelectedTabButtonBrush"))
	FLinearColor ActiveTabBackgroundColor = FLinearColor(1.f, 0.55f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style", meta = (EditCondition = "!bUseSelectedTabButtonBrush"))
	FLinearColor InactiveTabBackgroundColor = FLinearColor(0.3f, 0.3f, 0.3f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	FLinearColor DetailTextColor = FLinearColor(0.75f, 0.95f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	FLinearColor DetailAccentColor = FLinearColor(0.f, 0.78f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	FLinearColor DetailCompletedColor = FLinearColor(0.5f, 1.f, 0.5f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	FLinearColor ObjectiveProgressFillColor = FLinearColor(0.f, 0.55f, 0.75f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	FLinearColor RewardBoxTintColor = FLinearColor(0.05f, 0.35f, 0.55f, 0.45f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	float ObjectiveProgressBarWidth = 230.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Detail Style")
	float ObjectiveProgressBarHeight = 4.f;

private:
	void ShowQuestDetail(FName QuestId);
	void ClearDetailPanel();
	void UpdateFilterButtonStyles();
	void UpdateTabCountTexts(int32 InProgressCount, int32 CompletedCount);
	void CacheDefaultTabButtonStyles();
	void ApplyFilterButtonStyle(UButton* Button, EQuestFilter ButtonFilter, const FButtonStyle& DefaultStyle);
	void ApplyGeneratedTextFont(UTextBlock* Label, bool bRewardText) const;
	void AddGeneratedSpacer(UVerticalBox* TargetBox, float Height);
	void AddObjectiveRow(const FQuestObjective& Obj, int32 Current);
	void AddRewardChip(class UHorizontalBox* RewardRow, const FString& RewardText);
	FText ResolveObjectiveDisplayName(const FQuestObjective& Obj) const;

	UFUNCTION() void OnEntryClicked(FName QuestId);
	UFUNCTION() void OnClickedInProgress();
	UFUNCTION() void OnClickedCompleted();

	void OnQuestAddedCallback(APlayerState* Player, FName QuestId);
	void OnQuestCompletedCallback(APlayerState* Player, FName QuestId);
	void OnQuestProgressUpdatedCallback(APlayerState* Player, FName QuestId, FName ObjectiveId, int32 Current, int32 Required);

	UQuestManagementSubsystem* GetQuestSubsystem() const;

	EQuestFilter CurrentFilter = EQuestFilter::InProgress;
	FName SelectedQuestId;

	FButtonStyle DefaultInProgressButtonStyle;
	FButtonStyle DefaultCompletedButtonStyle;
	bool bHasCachedDefaultTabButtonStyles = false;

	UPROPERTY()
	TArray<TObjectPtr<UNUI_QuestListEntry>> EntryWidgets;

	bool IsSameOwningPlayer(APlayerState* Player) const;
};
