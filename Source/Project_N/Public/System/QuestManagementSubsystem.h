#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "Engine/AssetManager.h"
#include "NQuestDefinition.h"
#include "NQuestProgress.h"
#include "QuestManagementSubsystem.generated.h"

// 로딩 완료 이벤트 (선택이지만 추천)
DECLARE_MULTICAST_DELEGATE(FOnQuestLoaded);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnQuestAdded, APlayerState*, FName);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnQuestCompleted, APlayerState*, FName);
DECLARE_MULTICAST_DELEGATE_FiveParams(FOnQuestProgressUpdated, APlayerState*, FName, FName, int32, int32);

UCLASS()
class PROJECT_N_API UQuestManagementSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    // 퀘스트 가져오기
    const UNQuestDefinition* GetQuest(FName QuestId) const;
    void GetPlayerQuests(APlayerState* Player, TArray<UNQuestProgress*>& OutQuests) const;

    // 퀘스트 추가
    void AddQuest(APlayerState* Player, FName QuestId);

    // 이벤트 (킬 상승)
    void HandleKill(APlayerState* Player, FName TargetId, FName Category);

    // 이벤트 (아이템 획득)
    void HandleCollect(APlayerState* Player, FName ItemId, int32 Count);

    // 이벤트 (상호작용)
    void HandleInteract(APlayerState* Player, FName TargetId);

    // 이벤트 (탈출)
    void HandleExtract(APlayerState* Player);

    // 이벤트 (위치 도달)
    void HandleReachLocation(APlayerState* Player, FName ZoneId);

    // 로딩 완료 여부
    bool IsLoaded() const { return bIsLoaded; }


    FString MakePlayerKey(const APlayerState* Player) const;

    bool BuildQuestSyncData(APlayerState* Player, FName QuestId, FQuestProgressSyncData& OutData) const;

    void ApplyQuestSyncData(const FQuestProgressSyncData& InData);

    APlayerState* GetQuestOwnerPlayerState() const;

    FString GetQuestOwnerPlayerId() const;

    //npc에게 가서 완료받는 함수
    void TurnInQuest(APlayerState* Player, FName QuestId);

    //아이템 모으기 퀘스트는 완료 시 해당 요구 아이템이 사라져야 함
    bool TryConsumeQuestItems(APlayerState* Submitter, const UNQuestDefinition* Def);

    //아이템 모으기 퀘스트는 인벤토리와 연관 있어 따로 만듦
    void RefreshCollectObjectives(APlayerState* Player);

    //이미 수락된 퀘스트의 진행도/완료 상태 동기화
    void BroadcastQuestSyncToAll(FName QuestId);

    //기존 퀘스트 완료 후 다음 퀘스트 수락 가능하게 함
    void BroadcastUnlockedQuestToAll(FName QuestId);
    //연계 퀘스트 해금
    bool IsQuestUnlocked(FName QuestId) const;

    void UnlockQuest(FName QuestId);

public:
    // 로딩 완료 이벤트
    FOnQuestLoaded OnQuestLoaded;
    FOnQuestAdded OnQuestAdded;
    FOnQuestCompleted OnQuestCompleted;
    FOnQuestProgressUpdated OnQuestProgressUpdated;

private:
    void BuildQuestCache();

    //퀘스트 공통 처리 함수
    void ProcessObjective(APlayerState* Player, EQuestObjectiveType Type, FName TargetId, FName Category, int32 Count);

    //퀘스트 완료
    void CheckQuestComplete(APlayerState* Player,UNQuestProgress* Progress, const UNQuestDefinition* Def);

    //퀘스트 보상 받기
    void GiveReward(APlayerState* Player, const UNQuestDefinition* Def);

    //인벤토리 변경 시 호출
    void CheckAllQuests(APlayerState* Player);

private:
    // 퀘스트 캐시
    UPROPERTY()
    TMap<FName, TObjectPtr<UNQuestDefinition>> QuestMap;

    // 플레이어별 진행도
    UPROPERTY()
    TArray<TObjectPtr<UNQuestProgress>> PlayerQuests;

    // 로딩 대상 ID
    TArray<FPrimaryAssetId> PendingQuestIds;

    // 비동기 핸들
    TSharedPtr<FStreamableHandle> QuestLoadHandle;

    //연계 퀘스트 해금
    UPROPERTY()
    TSet<FName> UnlockedQuestIds;

    // 호스트 수락 퀘스트가 클라이언트 퀘스트창에도 보이도록 공유 퀘스트 owner를 캐시한다.
    mutable TWeakObjectPtr<APlayerState> CachedQuestOwnerPlayerState;
    mutable FString CachedQuestOwnerPlayerId;

    // 로딩 완료 여부
    bool bIsLoaded = false;
};
