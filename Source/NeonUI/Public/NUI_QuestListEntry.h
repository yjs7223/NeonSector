#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "NUI_QuestListEntry.generated.h"

class UButton;
class UTextBlock;
class UNQuestDefinition;
class UNQuestProgress;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestEntryClicked, FName, QuestId);

UCLASS()
class NEONUI_API UNUI_QuestListEntry : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetQuestData(const UNQuestDefinition* Def, const UNQuestProgress* Progress);
	void SetSelected(bool bSelected);
	void SetStatusText(const FText& InText);

	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FOnQuestEntryClicked OnEntryClicked;

	FName GetQuestId() const { return CachedQuestId; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Style")
	bool bUseSelectedButtonBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Style", meta = (EditCondition = "bUseSelectedButtonBrush"))
	FSlateBrush SelectedButtonBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Style", meta = (EditCondition = "!bUseSelectedButtonBrush"))
	FLinearColor NormalBackgroundColor = FLinearColor(0.3f, 0.3f, 0.3f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Style", meta = (EditCondition = "!bUseSelectedButtonBrush"))
	FLinearColor SelectedBackgroundColor = FLinearColor(1.f, 1.f, 1.f, 1.f);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Quest;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_QuestTitle;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_QuestStatus;

private:
	UFUNCTION()
	void OnButtonClicked();

	void CacheDefaultButtonStyle();
	void ApplySelectedVisual();

	UPROPERTY()
	FName CachedQuestId = NAME_None;

	FButtonStyle DefaultButtonStyle;
	bool bHasCachedDefaultButtonStyle = false;
	bool bIsSelected = false;
};
