#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NQuestDefinition.h"
#include "NQuestProgress.generated.h"

UCLASS()
class PROJECT_N_API UNQuestProgress : public UObject
{
    GENERATED_BODY()

public:

    //플레이어 Id
    UPROPERTY()
    FString OwnerPlayerId;

    // 어떤 퀘스트인지?
    UPROPERTY()
    FName QuestId;

    // 목표별 진행도
    UPROPERTY()
    TMap<FName, int32> CurrentCounts;

    //퀘스트 오브젝트 완료, 이게 true가 된다고 해서 완료가 되는건 아님
    UPROPERTY()
    bool bObjectivesCompleted = false;

    // NPC 보고까지 끝난 최종 완료
    UPROPERTY()
    bool bCompleted = false;

public:

    void Init(const UNQuestDefinition* Def, const FString& InPlayerId)
    {
        if (!Def)
            return;

        OwnerPlayerId = InPlayerId;
        QuestId = Def->QuestId;
        CurrentCounts.Empty();

        for (const FQuestObjective& Obj : Def->Objectives)
        {
            CurrentCounts.Add(Obj.ObjectiveId, 0);
        }
    }
};