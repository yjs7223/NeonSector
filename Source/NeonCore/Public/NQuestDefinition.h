#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NQuestDefinition.generated.h"


/* 퀘스트 목표
    1. 적 처치 퀘스트 - Kill
    2. 아이템 가져오기 퀘스트 - Collect
    3. 물체 상호작용 - Interact
    4. 탈출 - Extract
    5. 해당 위치 도착 - ReachLocation
*/
UENUM(BlueprintType)
enum class EQuestObjectiveType : uint8
{

    Kill        UMETA(DisplayName = "Kill"),
    Collect     UMETA(DisplayName = "Collect"),
    Interact    UMETA(DisplayName = "Interact"),
    Extract     UMETA(DisplayName = "Extract"),
    ReachLocation UMETA(DisplayName = "Reach Location")
};

// Objective Struct 
USTRUCT(BlueprintType)
struct FQuestObjective
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
    FText ObjectiveName;

    UPROPERTY(EditAnywhere)
    FName ObjectiveId;

    // 목표 타입
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
    EQuestObjectiveType Type = EQuestObjectiveType::Kill;

    // 대상 ID (EnemyType, ItemId, ZoneId 등)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
    FName TargetId = NAME_None;

    // 대상 카테고리 모든 적 처치 같은 퀘스트 등 필요
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName TargetCategory = NAME_None;

    // 필요한 수량
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
    int32 RequiredCount = 1;

    UPROPERTY(EditAnywhere)
    bool bCheckInventoryOnly = false;
};

//목표별 진행 수치 한 칸을 담는 구조체
USTRUCT(BlueprintType)
struct FQuestObjectiveCountSyncData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    FName ObjectiveId = NAME_None;

    UPROPERTY(BlueprintReadWrite)
    int32 CurrentCount = 0;
};

//실행 중 상태를 서버 -> 클라로 보내기 위한 임시 전송 데이터
USTRUCT(BlueprintType)
struct FQuestProgressSyncData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    FString OwnerPlayerId;

    UPROPERTY(BlueprintReadWrite)
    FName QuestId = NAME_None;

    UPROPERTY(BlueprintReadWrite)
    TArray<FQuestObjectiveCountSyncData> ObjectiveCounts;


    UPROPERTY(BlueprintReadWrite)
    bool bObjectivesCompleted = false;

    UPROPERTY(BlueprintReadWrite)
    bool bCompleted = false;
};

// Reward Struct
USTRUCT(BlueprintType)
struct FQuestReward
{
    GENERATED_BODY()

    // 경험치
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "0"))
    int32 Exp = 0;

    // 보상 아이템 ID
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
    FName ItemId = NAME_None;

    // 개수
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
    int32 Count = 1;
};


// Quest Definition, 실제 원본 데이터
UCLASS(BlueprintType)
class NEONCORE_API UNQuestDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:

    // 퀘스트 ID (중복 절대 금지)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    FName QuestId;

    // 퀘스트 이름
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    FText Title;

    // 퀘스트 설명
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (MultiLine = true), Category = "Quest")
    FText Description;

    // 목표 리스트
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    TArray<FQuestObjective> Objectives;

    // 퀘스트 보상
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    TArray<FQuestReward> Rewards;

    // 다음 퀘스트 (체인)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    TArray<FName> NextQuestIds;

    // 연계 퀘스트처럼 선행 완료 전에는 표시하지 않을 퀘스트인지
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    bool bRequireUnlock = false;

    // 반복 가능 여부,사용할수도 안 사용할수도?
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
    bool bRepeatable = false;
};
