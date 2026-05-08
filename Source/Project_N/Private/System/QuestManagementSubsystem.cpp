#include "System/QuestManagementSubsystem.h"
#include "Engine/AssetManager.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "NInventoryComponent.h"
#include "NPlayerState.h"
#include "PlayerCharacter.h"
#include "PlayerController/NPlayerController.h"
#include "System/ItemDefinitionSubsystem.h"


// 게임 시작 시 QuestDefinition 에셋 목록을 찾아 비동기 로드를 시작
void UQuestManagementSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    BuildQuestCache();
}

void UQuestManagementSubsystem::BuildQuestCache()
{
    UAssetManager& Manager = UAssetManager::Get();
    static const FPrimaryAssetType QuestDefType(TEXT("NQuestDefinition"));

    QuestMap.Reset();
    PendingQuestIds.Reset();
    CachedQuestOwnerPlayerState.Reset();
    CachedQuestOwnerPlayerId.Reset();
    bIsLoaded = false;

    Manager.GetPrimaryAssetIdList(QuestDefType, PendingQuestIds);

    if (PendingQuestIds.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("[QuestSubsystem] No QuestDefinition assets found for type=%s"), *QuestDefType.ToString());
        return;
    }

    for (const FPrimaryAssetId& Id : PendingQuestIds)
    {
        const FSoftObjectPath Path = Manager.GetPrimaryAssetPath(Id);
        if (!Path.IsValid())
        {
            UE_LOG(LogTemp, Error, TEXT("[QuestSubsystem] Invalid primary asset path: %s"), *Id.ToString());
            continue;
        }

        TSoftObjectPtr<UNQuestDefinition> SoftQuest(Path);
        UNQuestDefinition* Quest = SoftQuest.Get();
        if (!Quest)
        {
            Quest = Cast<UNQuestDefinition>(SoftQuest.LoadSynchronous());
        }

        if (!Quest)
        {
            UE_LOG(LogTemp, Error, TEXT("[QuestSubsystem] Failed to load quest asset: %s Path=%s"), *Id.ToString(), *Path.ToString());
            continue;
        }

        if (Quest->QuestId.IsNone())
        {
            UE_LOG(LogTemp, Error, TEXT("[QuestSubsystem] Invalid QuestId (None) Asset=%s"), *Quest->GetName());
            continue;
        }

        if (!QuestMap.Contains(Quest->QuestId))
        {
            QuestMap.Add(Quest->QuestId, Quest);
            UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] Loaded: %s Asset=%s"), *Quest->QuestId.ToString(), *Quest->GetName());
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("[QuestSubsystem] Duplicate QuestId: %s"), *Quest->QuestId.ToString());
        }
    }

    UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] Total Loaded: %d"), QuestMap.Num());

    PendingQuestIds.Empty();
    bIsLoaded = true;
    OnQuestLoaded.Broadcast();
}

//QuestId로 퀘스트 정의 데이터를 찾아 반환
// 로드 전, None, 미등록, 무효 오브젝트면 nullptr을 반환
const UNQuestDefinition* UQuestManagementSubsystem::GetQuest(FName QuestId) const
{
    if (!bIsLoaded)
    {
        UE_LOG(LogTemp, Warning, TEXT("[QuestSubsystem] Not Loaded Yet"));
        return nullptr;
    }

    if (QuestId.IsNone())
    {
        UE_LOG(LogTemp, Warning, TEXT("[QuestSubsystem] GetQuest called with None"));
        return nullptr;
    }

    const TObjectPtr<UNQuestDefinition>* Found = QuestMap.Find(QuestId);
    if (!Found)
    {
        UE_LOG(LogTemp, Warning, TEXT("[QuestSubsystem] Quest Not Found"));
        return nullptr;
    }

    if (!IsValid(Found->Get()))
    {
        UE_LOG(LogTemp, Error, TEXT("[QuestSubsystem] Invalid Quest Object"));
        return nullptr;
    }

    return Found->Get();
}
// 현재 구조에서는 개인 퀘스트가 아니라 공유 퀘스트를 사용하므로,
// 호출한 플레이어와 상관없이 현재 활성화된 퀘스트 목록 전체를 반환
void UQuestManagementSubsystem::GetPlayerQuests(APlayerState* Player, TArray<UNQuestProgress*>& OutQuests) const
{
    OutQuests.Reset();

    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (OwnerPlayerId.IsEmpty())
    {
        return;
    }

    for (const TObjectPtr<UNQuestProgress>& Q : PlayerQuests)
    {
        if (IsValid(Q) && Q->OwnerPlayerId == OwnerPlayerId)
        {
            OutQuests.Add(Q.Get());
        }
    }
}

// 퀘스트 수락 요청이 들어오면 항상 호스트 플레이어를 소유자로 하여 공유 퀘스트를 추가
// 이미 같은 퀘스트가 존재하면 중복 추가하지 않음
void UQuestManagementSubsystem::AddQuest(APlayerState* Player, FName QuestId)
{
    if (!bIsLoaded || QuestId.IsNone())
        return;

    APlayerState* QuestOwnerPS = GetQuestOwnerPlayerState();
    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (!QuestOwnerPS || OwnerPlayerId.IsEmpty())
        return;

    // 공유 퀘스트 owner를 기억해 두어 클라이언트에서도 같은 퀘스트 목록을 조회하게 한다.
    CachedQuestOwnerPlayerState = QuestOwnerPS;
    CachedQuestOwnerPlayerId = OwnerPlayerId;

    const UNQuestDefinition* Def = GetQuest(QuestId);
    if (!Def)
        return;

    for (const TObjectPtr<UNQuestProgress>& Q : PlayerQuests)
    {
        if (IsValid(Q) && Q->OwnerPlayerId == OwnerPlayerId && Q->QuestId == QuestId)
        {
            return;
        }
    }

    UNQuestProgress* Progress = NewObject<UNQuestProgress>(this);
    Progress->OwnerPlayerId = OwnerPlayerId;
    Progress->QuestId = QuestId;
    Progress->Init(Def, OwnerPlayerId);

    PlayerQuests.Add(Progress);

    OnQuestAdded.Broadcast(QuestOwnerPS, QuestId);
    CheckQuestComplete(QuestOwnerPS, Progress, Def);
}

//킬, 상호작용, 탈출 같은 공통 목표 이벤트 처리
//현재 플레이어가 가진 퀘스트들만 대상으로 삼고, 이벤트 타입과 TargetId, Category가 맞는 Objective를 찾아 카운트를 증가
void UQuestManagementSubsystem::ProcessObjective(APlayerState* Player, EQuestObjectiveType Type, FName TargetId, FName Category, int32 Count)
{
    if (!IsValid(Player) || !Player->HasAuthority())
        return;

    APlayerState* QuestOwnerPS = GetQuestOwnerPlayerState();
    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (!QuestOwnerPS || OwnerPlayerId.IsEmpty())
        return;

    TArray<TObjectPtr<UNQuestProgress>> QuestListCopy = PlayerQuests;

    for (TObjectPtr<UNQuestProgress> Progress : QuestListCopy)
    {
        if (!IsValid(Progress) || Progress->OwnerPlayerId != OwnerPlayerId || Progress->bCompleted)
            continue;

        const UNQuestDefinition* Def = GetQuest(Progress->QuestId);
        if (!Def)
            continue;

        bool bUpdated = false;

        for (const FQuestObjective& Obj : Def->Objectives)
        {
            if (Obj.Type != Type)
                continue;

            bool bMatch = false;

            if (!Obj.TargetId.IsNone() && Obj.TargetId == TargetId)
                bMatch = true;

            if (!Obj.TargetCategory.IsNone() && Obj.TargetCategory == Category)
                bMatch = true;

            if (Obj.TargetId.IsNone() && Obj.TargetCategory.IsNone())
                bMatch = true;

            if (!bMatch)
                continue;

            int32* Found = Progress->CurrentCounts.Find(Obj.ObjectiveId);
            if (!Found)
            {
                UE_LOG(LogTemp, Error, TEXT("[QuestError] Missing CurrentCounts entry"));
                continue;
            }

            if (*Found >= Obj.RequiredCount)
                continue;
            
             *Found += Count;
             *Found = FMath::Clamp(*Found, 0, Obj.RequiredCount);
            
            OnQuestProgressUpdated.Broadcast(QuestOwnerPS, Progress->QuestId, Obj.ObjectiveId, *Found, Obj.RequiredCount);
            BroadcastQuestSyncToAll(Progress->QuestId);
            bUpdated = true;
            break;
        }

        if (bUpdated)
        {
            CheckQuestComplete(QuestOwnerPS, Progress.Get(), Def);
        }
    }
}

//아이템 모으기 퀘스트는 인벤토리와 연관 있어 따로 만듦
void UQuestManagementSubsystem::RefreshCollectObjectives(APlayerState* Player)
{   
    ANPlayerState* NPS = Cast<ANPlayerState>(Player);
    UNInventoryComponent* Inv = NPS ? NPS->Inventory : nullptr;
    if (!NPS || !Inv)
    {
        return;
    }

    APlayerState* QuestOwnerPS = GetQuestOwnerPlayerState();
    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (!QuestOwnerPS || OwnerPlayerId.IsEmpty())
    {
        return;
    }

    for (const TObjectPtr<UNQuestProgress>& Progress : PlayerQuests)
    {
        if (!IsValid(Progress) || Progress->OwnerPlayerId != OwnerPlayerId || Progress->bCompleted)
        {
            continue;
        }

        const UNQuestDefinition* Def = GetQuest(Progress->QuestId);
        if (!Def)
        {
            continue;
        }

        bool bProgressChanged = false;
        const bool bWasObjectivesCompleted = Progress->bObjectivesCompleted;

        for (const FQuestObjective& Obj : Def->Objectives)
        {
            if (Obj.Type != EQuestObjectiveType::Collect)
            {
                continue;
            }

            int32* Found = Progress->CurrentCounts.Find(Obj.ObjectiveId);
            if (!Found)
            {
                continue;
            }

            const int32 NewCount = FMath::Clamp(
                Inv->GetTotalItemQuantityById(Obj.TargetId),
                0,
                Obj.RequiredCount);

            if (*Found != NewCount)
            {
                *Found = NewCount;
                bProgressChanged = true;

                OnQuestProgressUpdated.Broadcast(
                    QuestOwnerPS,
                    Progress->QuestId,
                    Obj.ObjectiveId,
                    *Found,
                    Obj.RequiredCount);
            }
        }

        // 카운트 변화가 없더라도 완료 조건은 다시 검사
        CheckQuestComplete(QuestOwnerPS, Progress.Get(), Def);

        if (bProgressChanged || (bWasObjectivesCompleted != Progress->bObjectivesCompleted))
        {
            BroadcastQuestSyncToAll(Progress->QuestId);
        }
    }
}

//이벤트 킬 카운트
void UQuestManagementSubsystem::HandleKill(APlayerState* Player, FName TargetId, FName Category)
{
    UE_LOG(LogTemp, Warning, TEXT("[HandleKill] TargetId=%s Category=%s"),
        *TargetId.ToString(), *Category.ToString());

    ProcessObjective(Player, EQuestObjectiveType::Kill, TargetId, Category, 1);
}

//이벤트 아이템 획득 카운트
void UQuestManagementSubsystem::HandleCollect(APlayerState* Player, FName ItemId, int32 Count)
{
    RefreshCollectObjectives(Player);
}

//이벤트 상호작용 카운트
void UQuestManagementSubsystem::HandleInteract(APlayerState* Player, FName TargetId)
{
    ProcessObjective(Player, EQuestObjectiveType::Interact, TargetId, NAME_None,1);
}

//이벤트 탈출 카운트
void UQuestManagementSubsystem::HandleExtract(APlayerState* Player)
{
    ProcessObjective(Player, EQuestObjectiveType::Extract, NAME_None, NAME_None, 1);
}

//이벤트 위치 도달 카운트
void UQuestManagementSubsystem::HandleReachLocation(APlayerState* Player, FName ZoneId)
{

    ProcessObjective(Player, EQuestObjectiveType::ReachLocation, ZoneId, NAME_None, 1);
}

//APlayerState를 프로젝트 전용 ANPlayerState로 캐스팅한 뒤, 거기서 GetLocalPlayerId()를 읽어 플레이어 고유 키로 사용
FString UQuestManagementSubsystem::MakePlayerKey(const APlayerState* Player) const
{
    const ANPlayerState* NPS = Cast<ANPlayerState>(Player);
    if (!IsValid(NPS))
    {
        return FString();
    }

    const FString PlayerId = NPS->GetLocalPlayerId();
    UE_LOG(LogTemp, Warning, TEXT("[QuestUI] MakePlayerKey = %s"), *PlayerId);
    return PlayerId;
}

//특정 퀘스트가 모든 Objective를 만족했는지 검사
void UQuestManagementSubsystem::CheckQuestComplete(APlayerState* Player, UNQuestProgress* Progress, const UNQuestDefinition* Def)
{
    if (!IsValid(Progress) || !Def)
        return;

    if (Progress->bCompleted)
        return;

    //플레이어 상태 연동
    ANPlayerState* NPS = Cast<ANPlayerState>(Player);
    UNInventoryComponent* Inv = NPS ? NPS->Inventory : nullptr;

    bool bAllObjectivesSatisfied = true;

    for (const FQuestObjective& Obj : Def->Objectives)
    {
        int32 Current = 0;

        if (Obj.Type == EQuestObjectiveType::Collect)
        {
            if (!Inv)
            {
                bAllObjectivesSatisfied = false;
                break;
            }

            Current = Inv->GetTotalItemQuantityById(Obj.TargetId);
        }
        else
        {
            const int32* Found = Progress->CurrentCounts.Find(Obj.ObjectiveId);
            Current = Found ? *Found : 0;
        }

        if (Current < Obj.RequiredCount)
        {
            bAllObjectivesSatisfied = false;
            break;
        }
    }

    const bool bPrevReady = Progress->bObjectivesCompleted;
    Progress->bObjectivesCompleted = bAllObjectivesSatisfied;

    if (bPrevReady != Progress->bObjectivesCompleted)
    {
        OnQuestProgressUpdated.Broadcast(Player, Progress->QuestId, NAME_None, 0, 0);
        BroadcastQuestSyncToAll(Progress->QuestId);
    }
}

//npc에게 가서 완료받는 함수
void UQuestManagementSubsystem::TurnInQuest(APlayerState* Player, FName QuestId)
{
    if (!IsValid(Player) || QuestId.IsNone())
        return;

    APlayerState* QuestOwnerPS = GetQuestOwnerPlayerState();
    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (!QuestOwnerPS || OwnerPlayerId.IsEmpty())
        return;

    const UNQuestDefinition* Def = GetQuest(QuestId);
    if (!Def)
        return;

    for (const TObjectPtr<UNQuestProgress>& Progress : PlayerQuests)
    {
        if (!IsValid(Progress))
            continue;

        if (Progress->OwnerPlayerId != OwnerPlayerId || Progress->QuestId != QuestId)
            continue;

        if (!Progress->bObjectivesCompleted || Progress->bCompleted)
            return;

        // 아이템 요구 퀘스트 - 완료 버튼을 누른 플레이어 인벤토리에서 납품 아이템 차감 시도
        if (!TryConsumeQuestItems(Player, Def))
        {
            UE_LOG(LogTemp, Warning, TEXT("[Quest] Failed to consume submit items: %s"), *QuestId.ToString());
            return;
        }

        Progress->bCompleted = true;

        OnQuestCompleted.Broadcast(QuestOwnerPS, QuestId);

        // 파티 전원 보상 지급
        if (UWorld* World = GetWorld())
        {
            for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
            {
                APlayerController* PC = It->Get();
                if (!PC || !PC->PlayerState)
                    continue;

                GiveReward(PC->PlayerState, Def);
            }
        }

        // 완료 퀘스트 상태 동기화
        BroadcastQuestSyncToAll(QuestId);

        // 다음 퀘스트도 공유 퀘스트로 추가
        for (const FName& NextQuestId : Def->NextQuestIds)
        {
            if (NextQuestId.IsNone())
            {
                continue;
            }

            UnlockQuest(NextQuestId);
            BroadcastUnlockedQuestToAll(NextQuestId);
        }

        return;
    }
}

bool UQuestManagementSubsystem::TryConsumeQuestItems(APlayerState* Submitter, const UNQuestDefinition* Def)
{
    ANPlayerState* NPS = Cast<ANPlayerState>(Submitter);
    UNInventoryComponent* Inv = NPS ? NPS->Inventory : nullptr;
    if (!NPS || !Inv || !Def)
    {
        return false;
    }

    // 먼저 전부 제출 가능한지 검사
    for (const FQuestObjective& Obj : Def->Objectives)
    {

        if (Obj.Type != EQuestObjectiveType::Collect || Obj.bCheckInventoryOnly)
        {
            continue;
        }

        if (Inv->GetTotalItemQuantityById(Obj.TargetId) < Obj.RequiredCount)
        {
            return false;
        }
    }

    //제출 가능하면 인벤토리에 해당 요구 갯수만큼 차감
    for (const FQuestObjective& Obj : Def->Objectives)
    {
        if (Obj.Type != EQuestObjectiveType::Collect || Obj.bCheckInventoryOnly)
        {
            continue;
        }

        UE_LOG(LogTemp, Warning, TEXT("[QuestConsume] Need Item=%s Count=%d Have=%d"),
            *Obj.TargetId.ToString(),
            Obj.RequiredCount,
            Inv->GetTotalItemQuantityById(Obj.TargetId));

        int32 RemainingToRemove = Obj.RequiredCount;

        for (int32 SlotIndex = 0; SlotIndex < Inv->Slots.Num() && RemainingToRemove > 0; ++SlotIndex)
        {
            const FItemSlot& Slot = Inv->Slots[SlotIndex];

            if (Slot.IsEmpty())
            {
                continue;
            }

            if (Slot.GetDefId() != Obj.TargetId)
            {
                continue;
            }

            const int32 SlotQuantity = Slot.GetQuantity();
            if (SlotQuantity <= 0)
            {
                continue;
            }

            UE_LOG(LogTemp, Warning, TEXT("[QuestConsume] Slot=%d DefId=%s Qty=%d"),
                SlotIndex,
                *Slot.GetDefId().ToString(),
                Slot.GetQuantity());

            const int32 RemoveCount = FMath::Min(SlotQuantity, RemainingToRemove);

            NPS->Request_RemoveItemBySlotToInven(SlotIndex, RemoveCount);
            RemainingToRemove -= RemoveCount;


            UE_LOG(LogTemp, Warning, TEXT("[QuestConsume] After Remove Item=%s Left=%d"),
                *Obj.TargetId.ToString(),
                Inv->GetTotalItemQuantityById(Obj.TargetId));
        }
    }

    return true;
}

//보상 지급
void UQuestManagementSubsystem::GiveReward(APlayerState* Player, const UNQuestDefinition* Def)
{

    if (!Player || !Player->HasAuthority() || !Def)
        return;

    ANPlayerState* NPS = Cast<ANPlayerState>(Player);
    APlayerCharacter* PlayerChar = Player ? Cast<APlayerCharacter>(Player->GetPawn()) : nullptr;

    // 퀘스트 완료 시 보상 지급
    for (const FQuestReward& Reward : Def->Rewards)
    {
        //아이템 지급
        if (!Reward.ItemId.IsNone() && Reward.Count > 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Reward] %s x%d"),
                *Reward.ItemId.ToString(), Reward.Count);

            // 프로젝트에 맞는 실제 인벤토리 지급 함수로 교체
            NPS->Request_AddItemByIdToInven(Reward.ItemId, Reward.Count);
        }
        // 경험치 지급
        if (Reward.Exp > 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Reward] Exp +%d"), Reward.Exp);

            // 프로젝트에 맞는 실제 경험치 지급 함수로 교체
            if (PlayerChar)
            {
                PlayerChar->Server_AddExp(Reward.Exp);
            }
        }
    }
}

//인벤토리 변경 같은 “여러 퀘스트를 한 번에 재검사해야 하는 상황”에서 호출하는 함수
void UQuestManagementSubsystem::CheckAllQuests(APlayerState* Player)
{
    APlayerState* QuestOwnerPS = GetQuestOwnerPlayerState();
    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (!QuestOwnerPS || OwnerPlayerId.IsEmpty())
        return;

    TArray<TObjectPtr<UNQuestProgress>> QuestListCopy = PlayerQuests;

    for (TObjectPtr<UNQuestProgress> Progress : QuestListCopy)
    {
        if (!IsValid(Progress) || Progress->OwnerPlayerId != OwnerPlayerId)
            continue;

        const UNQuestDefinition* Def = GetQuest(Progress->QuestId);
        if (!Def)
            continue;

        CheckQuestComplete(QuestOwnerPS, Progress.Get(), Def);
    }
}

bool UQuestManagementSubsystem::BuildQuestSyncData(APlayerState* Player, FName QuestId, FQuestProgressSyncData& OutData) const
{
    const FString OwnerPlayerId = GetQuestOwnerPlayerId();
    if (OwnerPlayerId.IsEmpty() || QuestId.IsNone())
    {
        return false;
    }

    for (const TObjectPtr<UNQuestProgress>& Q : PlayerQuests)
    {
        if (!IsValid(Q))
            continue;

        if (Q->OwnerPlayerId == OwnerPlayerId && Q->QuestId == QuestId)
        {
            OutData.OwnerPlayerId = Q->OwnerPlayerId;
            OutData.QuestId = Q->QuestId;
            OutData.ObjectiveCounts.Empty();
            OutData.bObjectivesCompleted = Q->bObjectivesCompleted;
            OutData.bCompleted = Q->bCompleted;

            for (const TPair<FName, int32>& Pair : Q->CurrentCounts)
            {
                FQuestObjectiveCountSyncData CountData;
                CountData.ObjectiveId = Pair.Key;
                CountData.CurrentCount = Pair.Value;
                OutData.ObjectiveCounts.Add(CountData);
            }

            return true;
        }
    }

    return false;
}

void UQuestManagementSubsystem::ApplyQuestSyncData(const FQuestProgressSyncData& InData)
{
    if (InData.OwnerPlayerId.IsEmpty() || InData.QuestId.IsNone())
    {
        return;
    }

    // 서버에서 받은 owner id를 캐시해 클라이언트 owner 판별 실패를 막는다.
    CachedQuestOwnerPlayerId = InData.OwnerPlayerId;

    APlayerState* LocalPlayerState = nullptr;
    if (UWorld* World = GetWorld())
    {
        if (APlayerController* PC = World->GetFirstPlayerController())
        {
            LocalPlayerState = PC->PlayerState;
        }
    }

    if (LocalPlayerState && MakePlayerKey(LocalPlayerState) == InData.OwnerPlayerId)
    {
        CachedQuestOwnerPlayerState = LocalPlayerState;
    }

    for (const TObjectPtr<UNQuestProgress>& Q : PlayerQuests)
    {
        if (!IsValid(Q))
            continue;

        if (Q->OwnerPlayerId == InData.OwnerPlayerId && Q->QuestId == InData.QuestId)
        {
            const bool bWasCompleted = Q->bCompleted;

            Q->CurrentCounts.Empty();

            for (const FQuestObjectiveCountSyncData& CountData : InData.ObjectiveCounts)
            {
                Q->CurrentCounts.Add(CountData.ObjectiveId, CountData.CurrentCount);
            }

            Q->bObjectivesCompleted = InData.bObjectivesCompleted;
            Q->bCompleted = InData.bCompleted;

            if (LocalPlayerState)
            {
                OnQuestProgressUpdated.Broadcast(LocalPlayerState, Q->QuestId, NAME_None, 0, 0);

                if (!bWasCompleted && Q->bCompleted)
                {
                    OnQuestCompleted.Broadcast(LocalPlayerState, Q->QuestId);
                }
            }
            return;
        }
    }

    const UNQuestDefinition* Def = GetQuest(InData.QuestId);
    if (!Def)
    {
        return;
    }

    UNQuestProgress* NewProgress = NewObject<UNQuestProgress>(this);
    NewProgress->OwnerPlayerId = InData.OwnerPlayerId;
    NewProgress->QuestId = InData.QuestId;
    NewProgress->Init(Def, InData.OwnerPlayerId);
    NewProgress->CurrentCounts.Empty();

    for (const FQuestObjectiveCountSyncData& CountData : InData.ObjectiveCounts)
    {
        NewProgress->CurrentCounts.Add(CountData.ObjectiveId, CountData.CurrentCount);
    }

    NewProgress->bObjectivesCompleted = InData.bObjectivesCompleted;
    NewProgress->bCompleted = InData.bCompleted;
    PlayerQuests.Add(NewProgress);

    if (LocalPlayerState)
    {
        OnQuestAdded.Broadcast(LocalPlayerState, NewProgress->QuestId);

        // 새로 생성된 완료 퀘스트는 저장/동기화 복원일 수 있으므로
        // 여기서는 OnQuestCompleted를 보내지 않음
    }
}

APlayerState* UQuestManagementSubsystem::GetQuestOwnerPlayerState() const
{
    if (CachedQuestOwnerPlayerState.IsValid())
    {
        return CachedQuestOwnerPlayerState.Get();
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    if (!CachedQuestOwnerPlayerId.IsEmpty())
    {
        if (AGameStateBase* GameState = World->GetGameState())
        {
            for (APlayerState* PlayerState : GameState->PlayerArray)
            {
                if (!IsValid(PlayerState))
                {
                    continue;
                }

                if (MakePlayerKey(PlayerState) == CachedQuestOwnerPlayerId)
                {
                    CachedQuestOwnerPlayerState = PlayerState;
                    return PlayerState;
                }
            }
        }
    }

    for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* PC = It->Get();
        if (!PC || !PC->PlayerState)
        {
            continue;
        }

        if (PC->HasAuthority() && PC->IsLocalController())
        {
            CachedQuestOwnerPlayerState = PC->PlayerState;
            CachedQuestOwnerPlayerId = MakePlayerKey(PC->PlayerState);
            return PC->PlayerState;
        }
    }

    for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* PC = It->Get();
        if (PC && PC->PlayerState && PC->HasAuthority())
        {
            CachedQuestOwnerPlayerState = PC->PlayerState;
            CachedQuestOwnerPlayerId = MakePlayerKey(PC->PlayerState);
            return PC->PlayerState;
        }
    }

    return nullptr;
}

void UQuestManagementSubsystem::BroadcastQuestSyncToAll(FName QuestId)
{
    APlayerState* QuestOwnerPS = GetQuestOwnerPlayerState();
    if (!QuestOwnerPS || QuestId.IsNone())
    {
        return;
    }

    FQuestProgressSyncData SyncData;
    if (!BuildQuestSyncData(QuestOwnerPS, QuestId, SyncData))
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
        {
            ANPlayerController* PC = Cast<ANPlayerController>(It->Get());
            if (!PC)
                continue;

            PC->Client_SyncAcceptedQuest(SyncData);
        }
    }
}

FString UQuestManagementSubsystem::GetQuestOwnerPlayerId() const
{
    if (!CachedQuestOwnerPlayerId.IsEmpty())
    {
        return CachedQuestOwnerPlayerId;
    }

    if (CachedQuestOwnerPlayerState.IsValid())
    {
        CachedQuestOwnerPlayerId = MakePlayerKey(CachedQuestOwnerPlayerState.Get());
        if (!CachedQuestOwnerPlayerId.IsEmpty())
        {
            return CachedQuestOwnerPlayerId;
        }
    }

    for (const TObjectPtr<UNQuestProgress>& Progress : PlayerQuests)
    {
        if (IsValid(Progress) && !Progress->OwnerPlayerId.IsEmpty())
        {
            CachedQuestOwnerPlayerId = Progress->OwnerPlayerId;
            return CachedQuestOwnerPlayerId;
        }
    }

    CachedQuestOwnerPlayerId = MakePlayerKey(GetQuestOwnerPlayerState());
    return CachedQuestOwnerPlayerId;
}

bool UQuestManagementSubsystem::IsQuestUnlocked(FName QuestId) const
{
    return UnlockedQuestIds.Contains(QuestId);
}

void UQuestManagementSubsystem::UnlockQuest(FName QuestId)
{
    if (!QuestId.IsNone())
    {
        UnlockedQuestIds.Add(QuestId);
    }
}

void UQuestManagementSubsystem::BroadcastUnlockedQuestToAll(FName QuestId)
{
    if (QuestId.IsNone())
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
        {
            ANPlayerController* PC = Cast<ANPlayerController>(It->Get());
            if (!PC)
                continue;

            PC->Client_UnlockQuest(QuestId);
        }
    }
}
