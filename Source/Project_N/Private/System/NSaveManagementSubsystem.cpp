// Fill out your copyright notice in the Description page of Project Settings.


#include "System/NSaveManagementSubsystem.h"
#include "NSaveGame_Profile.h"
#include "Kismet/GameplayStatics.h"

void UNSaveManagementSubsystem::SavePlayerProfileData(FString p_PlayerId, UNSaveGame_Profile* p_SaveProfile)
{
    //UGameplayStatics::DoesSaveGameExist(p_PlayerId, 0);
    //PS에서 생성한 세이브데이터 가져오기
    UNSaveGame_Profile* saveObj = p_SaveProfile;

    if (saveObj)
    {   
        //비동기 저장 성공여부를 알려주는 델리게이트 생성 및 바인딩
        FAsyncSaveGameToSlotDelegate SavedDelegate;
        SavedDelegate.BindUObject(this, &UNSaveManagementSubsystem::OnSaveSuccess);

        //비동기 저장 실행
        UGameplayStatics::AsyncSaveGameToSlot(saveObj, p_PlayerId, 0, SavedDelegate);

        UE_LOG(LogTemp, Log, TEXT("[SaveGSS]SavePlayerInvenData: Start Save! PlayerId = %s"), *p_PlayerId);
    }
}

void UNSaveManagementSubsystem::LoadPlayerProfileData(FString p_PlayerId)
{
    //비동기 불러오기 성공여부를 알려주는 델리게이트 생성 및 바인딩
    FAsyncLoadGameFromSlotDelegate LoadedDelegate;
    LoadedDelegate.BindUObject(this, &UNSaveManagementSubsystem::OnLoadSuccess);

    //비동기 불러오기 실행
    UGameplayStatics::AsyncLoadGameFromSlot(p_PlayerId, 0, LoadedDelegate);

    UE_LOG(LogTemp, Log, TEXT("[SaveGSS]LoadPlayerProfileData: Start Load! PlayerId = %s"), *p_PlayerId);
    return;
}

bool UNSaveManagementSubsystem::Debug_DeletePlayerProfileData(FString p_PlayerId)
{
    if (p_PlayerId.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[SaveGSS]Debug_DeletePlayerProfileData: PlayerId is Empty"));
        return false;
    }

    ProfileCaches.Remove(p_PlayerId);

    const bool bDeleted = UGameplayStatics::DeleteGameInSlot(p_PlayerId, 0);
    UE_LOG(LogTemp, Log, TEXT("[SaveGSS]Debug_DeletePlayerProfileData: PlayerId=%s Deleted=%d"), *p_PlayerId, bDeleted ? 1 : 0);
    return bDeleted;
}

void UNSaveManagementSubsystem::Debug_ClearProfileCache()
{
    ProfileCaches.Empty();
    UE_LOG(LogTemp, Log, TEXT("[SaveGSS]Debug_ClearProfileCache: Cleared profile cache"));
}

UNSaveGame_Profile* UNSaveManagementSubsystem::GetProfileCacheDataById(FString p_PlayerId)
{
    UNSaveGame_Profile* profile = nullptr;
    const TObjectPtr<UNSaveGame_Profile>* Found = ProfileCaches.Find(p_PlayerId);
    if (Found)
    {
        profile = Found->Get();
    }

    return profile;
}

void UNSaveManagementSubsystem::OnSaveSuccess(const FString& p_PlayerId, int32 p_Index, bool p_bIsSuccess)
{
    if (p_bIsSuccess)
    {   
        //저장 성공 처리
        UE_LOG(LogTemp, Log, TEXT("[SaveGSS]OnSaveSuccess: Save Success! PlayerId = %s"), *p_PlayerId);
    }
    else
    {
        //저장 실패 처리
        UE_LOG(LogTemp, Warning, TEXT("[SaveGSS]OnSaveSuccess: Save Can't Success! PlayerId = %s"), *p_PlayerId);
    }

    OnPlayerSaveFinished.Broadcast(p_PlayerId, p_bIsSuccess);
}

void UNSaveManagementSubsystem::OnLoadSuccess(const FString& p_PlayerId, const int32 p_Index, USaveGame* p_Save)
{
    //불러오기 실패시 p_Save == nullptr
    if (p_Save)
    {
        UNSaveGame_Profile* loadObj = Cast<UNSaveGame_Profile>(p_Save);
        if (!loadObj)
        {
            OnUpdateSlotByCache.Broadcast(p_PlayerId);
            OnPlayerLoadFinished.Broadcast(p_PlayerId, false);
            return;
        }
        
        const FString CachePlayerId = p_PlayerId;
        if (loadObj->PlayerID.IsEmpty() || loadObj->PlayerID != CachePlayerId)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("[SaveGSS]OnLoadSuccess: Normalize save PlayerID. Slot=%s SavePlayerID=%s"),
                *CachePlayerId,
                *loadObj->PlayerID);
            loadObj->PlayerID = CachePlayerId;
        }

        //같은 id로 불러오기한 세이브데이터가 존재하면 삭제하고 다시 저장
        if (ProfileCaches.Contains(CachePlayerId))
        {
            ProfileCaches.Remove(CachePlayerId);
            ProfileCaches.Add(CachePlayerId, loadObj);
        }
        else
        {
            ProfileCaches.Add(CachePlayerId, loadObj);
        }
        
        UE_LOG(LogTemp, Log, TEXT("[SaveGSS]OnLoadSuccess: Load Success! PlayerId = %s"), *p_PlayerId);
        
        //PS의 함수를 호출할 델리게이트 PS의 인벤토리값 변경
        OnUpdateSlotByCache.Broadcast(p_PlayerId);
        OnPlayerLoadFinished.Broadcast(p_PlayerId, true);
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[SaveGSS]OnLoadSuccess: No existing save. PlayerId = %s"), *p_PlayerId);
        
        // 저장 파일이 없는 첫 접속은 PlayerState에서 기본 데이터로 초기화한다.
        OnUpdateSlotByCache.Broadcast(p_PlayerId);
        OnPlayerLoadFinished.Broadcast(p_PlayerId, true);
    }
}
