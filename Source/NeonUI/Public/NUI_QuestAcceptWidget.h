#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "NQuestDefinition.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "NUI_QuestAcceptWidget.generated.h"

class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWidget;
class UButton;
class UNUI_QuestListEntry;
class UQuestManagementSubsystem;
class APlayerState;

UENUM()
enum class EAcceptFilter : uint8
{
	Available,   // 수락 가능
	InProgress,  // 진행 중
	Completed,   // 완료
};

UCLASS()
class NEONUI_API UNUI_QuestAcceptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// NPC가 제공하는 퀘스트 ID 목록을 위젯에 저장하고 목록을 다시 그림
	void SetNPCQuests(const TArray<FName>& InQuestIds);

	void OpenWidget();
	void CloseWidget();

	// NPC가 제공하는 퀘스트 ID 목록
	TArray<FName> NPCQuestIds;
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TSubclassOf<UNUI_QuestListEntry> QuestListEntryClass;

	// ── 탭 버튼 ────────────────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Available;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_InProgress;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Completed;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_AvailableCount;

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

	// 수락 버튼 (수락 가능 탭에서만 활성화)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Accept;

	// 닫기 버튼
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Close;

	//2026-04-21 퀘스트 수락 사운드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundBase> AcceptSound;

	//2026-04-21 퀘스트 완료 사운드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundBase> CompleteSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style")
	bool bOverrideObjectiveFont = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style", meta = (EditCondition = "bOverrideObjectiveFont"))
	FSlateFontInfo ObjectiveFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style")
	bool bOverrideRewardFont = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Text Style", meta = (EditCondition = "bOverrideRewardFont"))
	FSlateFontInfo RewardFont;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style")
	bool bUseSelectedTabButtonBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style", meta = (EditCondition = "bUseSelectedTabButtonBrush"))
	FSlateBrush SelectedTabButtonBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style", meta = (EditCondition = "!bUseSelectedTabButtonBrush"))
	FLinearColor ActiveTabBackgroundColor = FLinearColor(1.f, 0.55f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Tab Style", meta = (EditCondition = "!bUseSelectedTabButtonBrush"))
	FLinearColor InactiveTabBackgroundColor = FLinearColor(0.3f, 0.3f, 0.3f, 1.f);

	// PlayerController에 임시 저장된 NPC 퀘스트 목록을 읽어와
    // 현재 수락창에 표시할 퀘스트 데이터를 초기화
	UFUNCTION()
	void InitQuestUI();
private:
	// 현재 필터 상태에 맞춰 퀘스트 리스트를 다시 구성
	// 수락 가능 탭은 NPC 제공 퀘스트 중 아직 수락하지 않은 퀘스트만,
	// 진행 중/완료 탭은 현재 활성 퀘스트 상태를 기준으로 표시
	void RefreshQuestList();

	// 선택한 퀘스트의 제목, 설명, 목표, 보상을 상세 패널에 표시
    // 현재 진행도가 있으면 Objective별 카운트도 함께 갱신
	void ShowQuestDetail(FName QuestId);

	// 상세 패널의 텍스트와 리스트를 모두 비우고 패널을 숨김
	void ClearDetailPanel();
	void UpdateFilterButtonStyles();
	void UpdateTabCountTexts(int32 AvailableCount, int32 InProgressCount, int32 CompletedCount);
	void CacheDefaultTabButtonStyles();
	void ApplyFilterButtonStyle(UButton* Button, EAcceptFilter ButtonFilter, const FButtonStyle& DefaultStyle);
	void ApplyGeneratedTextFont(UTextBlock* Label, bool bRewardText) const;
	void AddGeneratedSpacer(UVerticalBox* TargetBox, float Height);
	void AddObjectiveRow(const FQuestObjective& Obj, int32 Current);
	void AddRewardChip(class UHorizontalBox* RewardRow, const FString& RewardText);
	FText ResolveObjectiveDisplayName(const FQuestObjective& Obj) const;

	// 리스트에서 선택된 퀘스트를 현재 선택 상태로 저장하고,
    // 해당 퀘스트 상세 정보 패널을 표시
	UFUNCTION() void OnEntryClicked(FName QuestId);

	// '수락 가능' 탭 선택 시 필터를 변경하고 UI를 다시 갱신
	UFUNCTION() void OnClickedAvailable();
	// '진행 중' 탭 선택 시 필터를 변경하고 UI를 다시 갱신
	UFUNCTION() void OnClickedInProgress();
	// '완료' 탭 선택 시 필터를 변경하고 UI를 다시 갱신
	UFUNCTION() void OnClickedCompleted();
	UFUNCTION() void OnClickedAccept();
	UFUNCTION() void OnClickedClose();

	// 현재 게임 인스턴스에서 퀘스트 관리 서브시스템을 가져옴
	UQuestManagementSubsystem* GetQuestSubsystem() const;

	EAcceptFilter CurrentFilter = EAcceptFilter::Available;
	FName SelectedQuestId;

	FButtonStyle DefaultAvailableButtonStyle;
	FButtonStyle DefaultInProgressButtonStyle;
	FButtonStyle DefaultCompletedButtonStyle;
	bool bHasCachedDefaultTabButtonStyles = false;

	UPROPERTY()
	TArray<TObjectPtr<UNUI_QuestListEntry>> EntryWidgets;

	// 퀘스트가 새로 추가되었을 때 현재 플레이어의 이벤트라면
    // 리스트를 다시 그린 뒤 해당 퀘스트 상세 정보를 표시
	void OnQuestAddedCallback(APlayerState* Player, FName QuestId);

	// 퀘스트 완료 이벤트를 받으면 리스트를 갱신하고,
    // 현재 선택된 퀘스트가 완료된 퀘스트라면 상세 정보도 다시 그림
	void OnQuestCompletedCallback(APlayerState* Player, FName QuestId);

	// 퀘스트 진행도 갱신 이벤트를 받으면 리스트를 새로 그리고,
    // 현재 선택된 퀘스트라면 상세 목표 진행도도 다시 표시
	void OnQuestProgressUpdatedCallback(APlayerState* Player, FName QuestId, FName ObjectiveId, int32 Current, int32 Required);

	// 서브시스템 기준으로 이벤트를 보낸 플레이어와 현재 위젯 소유 플레이어가
    // 같은 플레이어인지 PlayerId 기준으로 비교
	bool IsSameOwningPlayer(APlayerState* Player) const;
};
